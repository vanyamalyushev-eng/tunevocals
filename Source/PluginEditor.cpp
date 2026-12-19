#include "PluginEditor.h"

static const juce::Colour bg (0xff10131b), panel (0xff191f2b), accent (0xff8a78ff), muted (0xff929bad);

TunevocalsAudioProcessorEditor::TunevocalsAudioProcessorEditor (TunevocalsAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (760, 600);
    title.setText ("tunevocals", juce::dontSendNotification);
    title.setFont (juce::Font (29.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, juce::Colours::white);
    subtitle.setText ("ALL-IN-ONE VOCAL CHANNEL STRIP  /  VST3", juce::dontSendNotification);
    subtitle.setFont (juce::Font (10.0f, juce::Font::bold));
    subtitle.setColour (juce::Label::textColourId, muted);
    noteLabel.setFont (juce::Font (42.0f, juce::Font::bold));
    noteLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    statusLabel.setColour (juce::Label::textColourId, muted);
    for (auto* l : { &title, &subtitle, &noteLabel, &statusLabel }) addAndMakeVisible (l);

    auto setupSlider = [this] (juce::Slider& s, const juce::String& name)
    {
        s.setName (name);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 65, 18);
        s.setColour (juce::Slider::rotarySliderFillColourId, accent);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxBackgroundColourId, panel);
        addAndMakeVisible (s);
    };
    setupSlider (retune, "Retune Speed");
    setupSlider (humanize, "Humanize");
    setupSlider (compThreshold, "Comp Threshold");
    setupSlider (compRatio, "Comp Ratio");
    setupSlider (reverbMix, "Reverb Mix");
    setupSlider (delayMix, "Delay Mix");
    setupSlider (delayTime, "Delay Time");

    for (auto* b : { &pitchOn, &compOn, &reverbOn, &delayOn })
    {
        b->setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        addAndMakeVisible (*b);
    }
    pitchOn.setButtonText ("PITCH CORRECTION");
    compOn.setButtonText ("COMPRESSOR");
    reverbOn.setButtonText ("REVERB");
    delayOn.setButtonText ("DELAY");

    key.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scale.addItemList ({ "Major", "Minor", "Chromatic" }, 1);
    for (auto* c : { &key, &scale })
    {
        c->setColour (juce::ComboBox::backgroundColourId, panel);
        c->setColour (juce::ComboBox::textColourId, juce::Colours::white);
        addAndMakeVisible (*c);
    }

    auto& state = audioProcessor.parameters;
    auto attachSlider = [&] (juce::Slider& s, const char* id)
    {
        sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, s));
    };
    attachSlider (retune, "retune"); attachSlider (humanize, "humanize");
    attachSlider (compThreshold, "compThreshold"); attachSlider (compRatio, "compRatio");
    attachSlider (reverbMix, "reverbMix"); attachSlider (delayMix, "delayMix");
    attachSlider (delayTime, "delayTime");
    auto attachButton = [&] (juce::ToggleButton& b, const char* id)
    {
        buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, b));
    };
    attachButton (pitchOn, "pitchOn"); attachButton (compOn, "compOn");
    attachButton (reverbOn, "reverbOn"); attachButton (delayOn, "delayOn");
    keyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "key", key);
    scaleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "scale", scale);
    startTimerHz (12);
}

void TunevocalsAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto card = [&g] (juce::Rectangle<float> r, const juce::String& heading)
    {
        g.setColour (panel); g.fillRoundedRectangle (r, 13.0f);
        g.setColour (accent); g.fillRoundedRectangle (r.getX(), r.getY(), 4.0f, r.getHeight(), 2.0f);
        g.setColour (muted); g.setFont (juce::Font (11.0f, juce::Font::bold));
        g.drawText (heading, r.withTrimmedLeft (16.0f).withHeight (22.0f), juce::Justification::left);
    };
    card ({ 18, 88, 724, 142 }, "PITCH CORRECTION");
    card ({ 18, 244, 352, 338 }, "DYNAMICS  /  COMPRESSOR");
    card ({ 382, 244, 360, 158 }, "SPACE  /  REVERB");
    card ({ 382, 414, 360, 168 }, "TIME  /  DELAY");
    g.setColour (muted); g.setFont (10.0f);
    g.drawText ("MONO VOCAL TRACKING  -  LIVE NOTE ESTIMATE", 38, 190, 310, 18, juce::Justification::left);
    const float db = audioProcessor.getInputLevelDb();
    g.setColour (juce::Colour (0xff303849)); g.fillRoundedRectangle (400.0f, 208.0f, 315.0f, 7.0f, 3.0f);
    g.setColour (accent); g.fillRoundedRectangle (400.0f, 208.0f, juce::jlimit (0.0f, 315.0f, (db + 60.0f) / 60.0f * 315.0f), 7.0f, 3.0f);
}

void TunevocalsAudioProcessorEditor::resized()
{
    title.setBounds (26, 16, 280, 40); subtitle.setBounds (29, 55, 360, 20);
    pitchOn.setBounds (38, 101, 175, 26); noteLabel.setBounds (38, 126, 150, 58);
    statusLabel.setBounds (190, 143, 300, 22);
    key.setBounds (530, 112, 82, 27); scale.setBounds (620, 112, 105, 27);
    retune.setBounds (330, 105, 105, 112); humanize.setBounds (440, 105, 105, 112);
    compOn.setBounds (38, 250, 150, 24);
    compThreshold.setBounds (38, 438, 135, 125); compRatio.setBounds (190, 438, 135, 125);
    reverbOn.setBounds (402, 250, 140, 24); reverbMix.setBounds (410, 278, 135, 115);
    delayOn.setBounds (402, 420, 140, 24); delayMix.setBounds (410, 450, 135, 115);
    delayTime.setBounds (570, 450, 135, 115);
}

juce::String TunevocalsAudioProcessorEditor::noteName (float midi) const
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int n = (int) std::round (midi);
    return juce::String (names[(n % 12 + 12) % 12]) + juce::String (n / 12 - 1);
}

void TunevocalsAudioProcessorEditor::timerCallback()
{
    const auto midi = audioProcessor.getDetectedMidiNote();
    noteLabel.setText (midi >= 0.0f ? noteName (midi) : "--", juce::dontSendNotification);
    statusLabel.setText (midi >= 0.0f ? "PITCH DETECTED" : "WAITING FOR VOCAL", juce::dontSendNotification);
}
