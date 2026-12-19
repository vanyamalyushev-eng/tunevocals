#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class TunevocalsAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit TunevocalsAudioProcessorEditor (TunevocalsAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    juce::String noteName (float midi) const;
    TunevocalsAudioProcessor& audioProcessor;

    juce::Label title, subtitle, noteLabel, statusLabel;
    juce::Slider retune, humanize, compThreshold, compRatio, reverbMix, delayMix, delayTime;
    juce::ComboBox key, scale;
    juce::ToggleButton pitchOn, compOn, reverbOn, delayOn;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAttachment, scaleAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TunevocalsAudioProcessorEditor)
};
