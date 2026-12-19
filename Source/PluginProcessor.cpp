#include "PluginProcessor.h"
#include "PluginEditor.h"

TunevocalsAudioProcessor::TunevocalsAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TunevocalsAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto addFloat = [&p] (const char* id, const char* name, float lo, float hi, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (id, name,
            NormalisableRange<float> (lo, hi, 0.01f), def));
    };
    auto addBool = [&p] (const char* id, const char* name, bool def)
    {
        p.push_back (std::make_unique<AudioParameterBool> (id, name, def));
    };
    addBool ("pitchOn", "Pitch Correction", true);
    addFloat ("retune", "Retune Speed", 0.0f, 100.0f, 35.0f);
    addFloat ("humanize", "Humanize", 0.0f, 100.0f, 20.0f);
    p.push_back (std::make_unique<AudioParameterChoice> ("key", "Key",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> ("scale", "Scale",
        StringArray { "Major", "Minor", "Chromatic" }, 0));

    addBool ("compOn", "Compressor On", true);
    addFloat ("compThreshold", "Comp Threshold", -48.0f, 0.0f, -18.0f);
    addFloat ("compRatio", "Comp Ratio", 1.0f, 20.0f, 3.0f);
    addFloat ("compAttack", "Comp Attack", 1.0f, 100.0f, 10.0f);
    addFloat ("compRelease", "Comp Release", 10.0f, 500.0f, 100.0f);

    addBool ("reverbOn", "Reverb On", false);
    addFloat ("reverbMix", "Reverb Mix", 0.0f, 100.0f, 18.0f);
    addFloat ("reverbSize", "Reverb Size", 0.0f, 100.0f, 45.0f);
    addFloat ("reverbDamp", "Reverb Damping", 0.0f, 100.0f, 50.0f);

    addBool ("delayOn", "Delay On", false);
    addFloat ("delayMix", "Delay Mix", 0.0f, 100.0f, 15.0f);
    addFloat ("delayTime", "Delay Time", 20.0f, 1000.0f, 280.0f);
    addFloat ("delayFeedback", "Delay Feedback", 0.0f, 95.0f, 25.0f);
    addFloat ("input", "Input", -24.0f, 24.0f, 0.0f);
    addFloat ("output", "Output", -24.0f, 24.0f, 0.0f);
    return { p.begin(), p.end() };
}

bool TunevocalsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void TunevocalsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) getTotalNumOutputChannels();
    compressor.prepare (spec);
    reverb.reset();
    delayLine.setMaximumDelayInSamples ((int) sampleRate + 1);
    delayLine.prepare (spec);
    delayLine.reset();
    analysisBuffer.assign (4096, 0.0f);
    pitchBuffers.assign ((size_t) getTotalNumOutputChannels(), std::vector<float> (8192, 0.0f));
    analysisWrite = pitchWrite = samplesUntilAnalysis = 0;
    pitchPhase = 0.0;
    smoothedPitchRatio = 1.0f;
}

void TunevocalsAudioProcessor::releaseResources()
{
    compressor.reset();
    reverb.reset();
    delayLine.reset();
}

int TunevocalsAudioProcessor::quantizeMidiNote (float midi) const noexcept
{
    const int key = (int) parameters.getRawParameterValue ("key")->load();
    const int scale = (int) parameters.getRawParameterValue ("scale")->load();
    if (scale == 2) return (int) std::round (midi);
    static constexpr int major[] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr int minor[] = { 0, 2, 3, 5, 7, 8, 10 };
    const int* intervals = scale == 0 ? major : minor;
    int best = (int) std::round (midi);
    float bestDistance = 1000.0f;
    const int base = (int) std::floor (midi) - 12;
    for (int octave = -1; octave <= 1; ++octave)
        for (int i = 0; i < 7; ++i)
        {
            const int candidate = key + (base / 12 + octave) * 12 + intervals[i];
            const float distance = std::abs (midi - (float) candidate);
            if (distance < bestDistance) { bestDistance = distance; best = candidate; }
        }
    return best;
}

void TunevocalsAudioProcessor::updatePitchRatio() noexcept
{
    const auto midi = detectedMidiNote.load();
    if (midi < 0.0f) { pitchRatio.store (1.0f); return; }
    const int target = quantizeMidiNote (midi);
    const float correction = (float) target - midi;
    const float humanize = parameters.getRawParameterValue ("humanize")->load() / 100.0f;
    const float amount = 1.0f - humanize * 0.65f;
    pitchRatio.store (std::pow (2.0f, correction * amount / 12.0f));
}

void TunevocalsAudioProcessor::analysePitch (const juce::AudioBuffer<float>& buffer) noexcept
{
    const int channels = juce::jmax (1, buffer.getNumChannels());
    float peak = 0.0f;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch) mono += buffer.getReadPointer (ch)[i];
        mono /= (float) channels;
        peak = juce::jmax (peak, std::abs (mono));
        analysisBuffer[(size_t) analysisWrite] = mono;
        analysisWrite = (analysisWrite + 1) % (int) analysisBuffer.size();
    }
    inputLevelDb.store (juce::Decibels::gainToDecibels (peak, -60.0f));
    samplesUntilAnalysis += buffer.getNumSamples();
    if (samplesUntilAnalysis < 1024 || peak < 0.003f) return;
    samplesUntilAnalysis = 0;

    constexpr int window = 2048;
    const int minLag = juce::jmax (2, (int) (currentSampleRate / 1000.0));
    const int maxLag = juce::jmin ((int) (currentSampleRate / 65.0), window / 2);
    float bestCorrelation = 0.0f;
    int bestLag = 0;
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double cross = 0.0, energyA = 0.0, energyB = 0.0;
        for (int n = 0; n < window - lag; n += 2)
        {
            const int a = (analysisWrite - window + n + (int) analysisBuffer.size()) % (int) analysisBuffer.size();
            const int b = (a + lag) % (int) analysisBuffer.size();
            const float x = analysisBuffer[(size_t) a], y = analysisBuffer[(size_t) b];
            cross += x * y; energyA += x * x; energyB += y * y;
        }
        const float corr = (float) (cross / std::sqrt (juce::jmax (1.0e-12, energyA * energyB)));
        if (corr > bestCorrelation) { bestCorrelation = corr; bestLag = lag; }
    }
    if (bestLag > 0 && bestCorrelation > 0.72f)
    {
        const float hz = (float) currentSampleRate / (float) bestLag;
        detectedMidiNote.store (69.0f + 12.0f * std::log2 (hz / 440.0f));
        updatePitchRatio();
    }
    else { detectedMidiNote.store (-1.0f); pitchRatio.store (1.0f); }
}

void TunevocalsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumOutputChannels();
    for (int ch = getTotalNumInputChannels(); ch < channels; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const float inputGain = juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("input")->load());
    const float outputGain = juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("output")->load());
    for (int ch = 0; ch < getTotalNumInputChannels(); ++ch)
        buffer.applyGain (ch, 0, buffer.getNumSamples(), inputGain);

    analysePitch (buffer);

    if (parameters.getRawParameterValue ("pitchOn")->load() > 0.5f)
    {
        const float targetRatio = pitchRatio.load();
        const float retune = parameters.getRawParameterValue ("retune")->load();
        const float smoothing = juce::jlimit (0.001f, 0.25f, 0.002f + retune * 0.0018f);
        const int size = (int) pitchBuffers.front().size();
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            smoothedPitchRatio += (targetRatio - smoothedPitchRatio) * smoothing;
            const float ratio = juce::jlimit (0.5f, 2.0f, smoothedPitchRatio);
            const float phaseRate = std::abs (1.0f - ratio) / 1800.0f;
            pitchPhase += phaseRate;
            if (pitchPhase >= 1.0) pitchPhase -= 1.0;
            const float delayA = 128.0f + (float) pitchPhase * 1700.0f;
            const float delayB = 128.0f + (float) std::fmod (pitchPhase + 0.5, 1.0) * 1700.0f;
            const float blend = 0.5f - 0.5f * std::cos ((float) pitchPhase * juce::MathConstants<float>::twoPi);
            for (int ch = 0; ch < channels; ++ch)
            {
                const float in = buffer.getSample (ch, i);
                pitchBuffers[(size_t) ch][(size_t) pitchWrite] = in;
                auto read = [&] (float delay)
                {
                    float pos = (float) pitchWrite - delay;
                    while (pos < 0.0f) pos += (float) size;
                    const int idx0 = (int) pos % size, idx1 = (idx0 + 1) % size;
                    const float frac = pos - std::floor (pos);
                    const auto& channelBuffer = pitchBuffers[(size_t) ch];
                    return channelBuffer[(size_t) idx0] + frac * (channelBuffer[(size_t) idx1] - channelBuffer[(size_t) idx0]);
                };
                const float shifted = read (delayA) * (1.0f - blend) + read (delayB) * blend;
                buffer.setSample (ch, i, shifted);
            }
            pitchWrite = (pitchWrite + 1) % size;
        }
    }

    if (parameters.getRawParameterValue ("compOn")->load() > 0.5f)
    {
        compressor.setThreshold (parameters.getRawParameterValue ("compThreshold")->load());
        compressor.setRatio (parameters.getRawParameterValue ("compRatio")->load());
        compressor.setAttack (parameters.getRawParameterValue ("compAttack")->load());
        compressor.setRelease (parameters.getRawParameterValue ("compRelease")->load());
        juce::dsp::AudioBlock<float> block (buffer);
        compressor.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    if (parameters.getRawParameterValue ("delayOn")->load() > 0.5f)
    {
        const float mix = parameters.getRawParameterValue ("delayMix")->load() / 100.0f;
        const float feedback = parameters.getRawParameterValue ("delayFeedback")->load() / 100.0f;
        const int delaySamples = juce::jlimit (1, (int) currentSampleRate,
            (int) (currentSampleRate * parameters.getRawParameterValue ("delayTime")->load() / 1000.0f));
        delayLine.setDelay ((float) delaySamples);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            for (int ch = 0; ch < channels; ++ch)
            {
                const float dry = buffer.getSample (ch, i);
                const float wet = delayLine.popSample (ch);
                delayLine.pushSample (ch, dry + wet * feedback);
                buffer.setSample (ch, i, dry * (1.0f - mix) + wet * mix);
            }
    }

    if (parameters.getRawParameterValue ("reverbOn")->load() > 0.5f)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = parameters.getRawParameterValue ("reverbSize")->load() / 100.0f;
        rp.damping = parameters.getRawParameterValue ("reverbDamp")->load() / 100.0f;
        rp.wetLevel = parameters.getRawParameterValue ("reverbMix")->load() / 100.0f;
        rp.dryLevel = 1.0f - rp.wetLevel;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.processStereo (buffer.getWritePointer (0),
                              buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : buffer.getWritePointer (0),
                              buffer.getNumSamples());
    }

    for (int ch = 0; ch < channels; ++ch)
        buffer.applyGain (ch, 0, buffer.getNumSamples(), outputGain);
}

juce::AudioProcessorEditor* TunevocalsAudioProcessor::createEditor()
{
    return new TunevocalsAudioProcessorEditor (*this);
}

void TunevocalsAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}

void TunevocalsAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TunevocalsAudioProcessor();
}
