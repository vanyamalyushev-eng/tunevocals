#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

class TunevocalsAudioProcessor final : public juce::AudioProcessor
{
public:
    TunevocalsAudioProcessor();
    ~TunevocalsAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "tunevocals"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    float getDetectedMidiNote() const noexcept { return detectedMidiNote.load(); }
    float getInputLevelDb() const noexcept { return inputLevelDb.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void analysePitch (const juce::AudioBuffer<float>& buffer) noexcept;
    int quantizeMidiNote (float midi) const noexcept;
    void updatePitchRatio() noexcept;

    juce::dsp::Compressor<float> compressor;
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 192000 };
    juce::dsp::ProcessSpec spec {};

    std::vector<float> analysisBuffer;
    int analysisWrite = 0;
    int samplesUntilAnalysis = 0;
    double currentSampleRate = 44100.0;
    std::atomic<float> detectedMidiNote { -1.0f };
    std::atomic<float> inputLevelDb { -60.0f };
    std::atomic<float> pitchRatio { 1.0f };
    float smoothedPitchRatio = 1.0f;

    std::vector<std::vector<float>> pitchBuffers;
    int pitchWrite = 0;
    double pitchPhase = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TunevocalsAudioProcessor)
};
