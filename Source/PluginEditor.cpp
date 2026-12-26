#include "PluginEditor.h"

OpenTuneAudioProcessorEditor::OpenTuneAudioProcessorEditor(OpenTuneAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(pitchMeter);

    // Header Controls
    channelModeBox.addItemList({"Stereo", "Dual Mono", "Mid/Side"}, 1);
    channelModeBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E232B));
    channelModeBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF343C48));
    addAndMakeVisible(channelModeBox);

    bypassButton.setButtonText("BYPASS");
    bypassButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFFFF5252));
    addAndMakeVisible(bypassButton);

    // Key Detection Panel
    autoKeyButton.setButtonText("AUTO KEY");
    autoKeyButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFF00D8FF));
    addAndMakeVisible(autoKeyButton);

    keyBox.addItemList({"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 1);
    keyBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E232B));
    keyBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF343C48));
    addAndMakeVisible(keyBox);

    scaleBox.addItemList({"Chromatic", "Major", "Minor"}, 1);
    scaleBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E232B));
    scaleBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF343C48));
    addAndMakeVisible(scaleBox);

    keyLabel.setText("KEY", juce::Justification::centredLeft);
    scaleLabel.setText("SCALE", juce::Justification::centredLeft);
    addAndMakeVisible(keyLabel);
    addAndMakeVisible(scaleLabel);

    // Main Row Knobs
    setupKnob(retuneSlider, retuneLabel, "RETUNE SPEED", " ms");
    setupKnob(transposeSlider, transposeLabel, "PITCH SHIFT", " st");
    setupKnob(formantSlider, formantLabel, "FORMANT", " st");
    setupKnob(chorusSlider, chorusLabel, "CHORUS", " %");

    // Bottom Row: Doubler, Harmonizer, Reverb
    setupKnob(doublerSlider, doublerLabel, "DOUBLER", " %");
    setupKnob(doublerDetuneSlider, doublerDetuneLabel, "DETUNE", " ct");
    setupKnob(harmonySlider, harmonyLabel, "HARMONY", " %");

    harmonyIntervalBox.addItemList({"+3rd", "-3rd", "+5th", "-5th", "+Oct", "-Oct"}, 1);
    harmonyIntervalBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E232B));
    harmonyIntervalBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF343C48));
    addAndMakeVisible(harmonyIntervalBox);

    intervalLabel.setText("INTERVAL", juce::Justification::centred);
    addAndMakeVisible(intervalLabel);

    setupKnob(reverbDecaySlider, reverbDecayLabel, "DECAY", " s");

    reverbMixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    reverbMixSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    reverbMixSlider.setTextValueSuffix(" % WET");
    reverbMixSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xFF00D8FF));
    reverbMixSlider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    addAndMakeVisible(reverbMixSlider);

    reverbMixLabel.setText("DRY / WET MIX", juce::Justification::centred);
    addAndMakeVisible(reverbMixLabel);

    // APVTS Attachments
    retuneAttachment          = std::make_unique<SliderAttachment>(audioProcessor.apvts, "retuneSpeed", retuneSlider);
    transposeAttachment       = std::make_unique<SliderAttachment>(audioProcessor.apvts, "transpose", transposeSlider);
    formantAttachment         = std::make_unique<SliderAttachment>(audioProcessor.apvts, "formant", formantSlider);
    chorusAttachment          = std::make_unique<SliderAttachment>(audioProcessor.apvts, "chorusMix", chorusSlider);
    doublerAttachment         = std::make_unique<SliderAttachment>(audioProcessor.apvts, "doublerMix", doublerSlider);
    doublerDetuneAttachment   = std::make_unique<SliderAttachment>(audioProcessor.apvts, "doublerDetune", doublerDetuneSlider);
    harmonyAttachment         = std::make_unique<SliderAttachment>(audioProcessor.apvts, "harmonyMix", harmonySlider);
    reverbDecayAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "reverbDecay", reverbDecaySlider);
    reverbMixAttachment       = std::make_unique<SliderAttachment>(audioProcessor.apvts, "reverbMix", reverbMixSlider);

    channelModeAttachment     = std::make_unique<ComboAttachment>(audioProcessor.apvts, "channelMode", channelModeBox);
    keyAttachment             = std::make_unique<ComboAttachment>(audioProcessor.apvts, "key", keyBox);
    scaleAttachment           = std::make_unique<ComboAttachment>(audioProcessor.apvts, "scale", scaleBox);
    harmonyIntervalAttachment = std::make_unique<ComboAttachment>(audioProcessor.apvts, "harmonyInterval", harmonyIntervalBox);

    autoKeyAttachment         = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "autoKey", autoKeyButton);
    bypassAttachment          = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "bypass", bypassButton);

    setSize(860, 440);
    startTimerHz(45);
}

void OpenTuneAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& label,
                                             const juce::String& title, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    slider.setTextValueSuffix(suffix);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFF00D8FF));
    slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    addAndMakeVisible(slider);

    label.setText(title, juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colour(0xFFE6ECF2));
    addAndMakeVisible(label);
}

void OpenTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF161A21));

    // Header
    g.setColour(juce::Colour(0xFF111419));
    g.fillRect(0, 0, getWidth(), 48);

    g.setColour(juce::Colour(0xFF00D8FF));
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("OPENTUNE", 20, 10, 180, 28, juce::Justification::centredLeft);

    // Card backgrounds
    g.setColour(juce::Colour(0xFF1E232B));
    g.fillRoundedRectangle(16.0f, 62.0f, 560.0f, 96.0f, 10.0f);
    g.fillRoundedRectangle(588.0f, 62.0f, 256.0f, 96.0f, 10.0f);
    g.fillRoundedRectangle(16.0f, 174.0f, 828.0f, 134.0f, 10.0f);
    g.fillRoundedRectangle(16.0f, 322.0f, 260.0f, 102.0f, 10.0f);
    g.fillRoundedRectangle(288.0f, 322.0f, 260.0f, 102.0f, 10.0f);
    g.fillRoundedRectangle(560.0f, 322.0f, 284.0f, 102.0f, 10.0f);

    g.setColour(juce::Colour(0xFF343C48));
    g.drawRoundedRectangle(16.0f, 62.0f, 560.0f, 96.0f, 10.0f, 1.0f);
    g.drawRoundedRectangle(588.0f, 62.0f, 256.0f, 96.0f, 10.0f, 1.0f);
    g.drawRoundedRectangle(16.0f, 174.0f, 828.0f, 134.0f, 10.0f, 1.0f);
    g.drawRoundedRectangle(16.0f, 322.0f, 260.0f, 102.0f, 10.0f, 1.0f);
    g.drawRoundedRectangle(288.0f, 322.0f, 260.0f, 102.0f, 10.0f, 1.0f);
    g.drawRoundedRectangle(560.0f, 322.0f, 284.0f, 102.0f, 10.0f, 1.0f);
}

void OpenTuneAudioProcessorEditor::resized()
{
    channelModeBox.setBounds(getWidth() - 230, 10, 120, 28);
    bypassButton.setBounds(getWidth() - 98, 10, 84, 28);

    pitchMeter.setBounds(26, 72, 540, 76);

    autoKeyButton.setBounds(600, 76, 100, 28);
    keyLabel.setBounds(712, 68, 50, 16);
    keyBox.setBounds(712, 84, 56, 26);
    scaleLabel.setBounds(774, 68, 60, 16);
    scaleBox.setBounds(774, 84, 60, 26);

    // Middle Row: 4 Knobs
    int colW = 200;
    auto placeMainKnob = [&](int col, juce::Slider& s, juce::Label& l)
    {
        int x = 26 + col * colW;
        l.setBounds(x, 184, colW - 10, 18);
        s.setBounds(x + 30, 204, 130, 96);
    };
    placeMainKnob(0, retuneSlider, retuneLabel);
    placeMainKnob(1, transposeSlider, transposeLabel);
    placeMainKnob(2, formantSlider, formantLabel);
    placeMainKnob(3, chorusSlider, chorusLabel);

    // Bottom Left: Doubler
    doublerLabel.setBounds(30, 330, 110, 18);
    doublerSlider.setBounds(35, 348, 100, 70);
    doublerDetuneLabel.setBounds(150, 330, 110, 18);
    doublerDetuneSlider.setBounds(155, 348, 100, 70);

    // Bottom Center: Harmonizer
    harmonyLabel.setBounds(302, 330, 110, 18);
    harmonySlider.setBounds(307, 348, 100, 70);
    intervalLabel.setBounds(430, 342, 100, 18);
    harmonyIntervalBox.setBounds(430, 364, 100, 28);

    // Bottom Right: Reverb
    reverbDecayLabel.setBounds(572, 330, 100, 18);
    reverbDecaySlider.setBounds(572, 348, 100, 70);
    reverbMixLabel.setBounds(682, 340, 148, 18);
    reverbMixSlider.setBounds(682, 360, 148, 48);
}

void OpenTuneAudioProcessorEditor::timerCallback()
{
    float cents = audioProcessor.currentCorrectionCents.load(std::memory_order_relaxed);
    pitchMeter.setCents(cents);
}
