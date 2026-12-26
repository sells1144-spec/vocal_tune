#include "PluginEditor.h"

OpenTuneAudioProcessorEditor::OpenTuneAudioProcessorEditor(OpenTuneAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(pitchMeter);
    addAndMakeVisible(atmosViz);

    // Header
    channelModeBox.addItemList({"Stereo", "Dual Mono", "Mid/Side"}, 1);
    addAndMakeVisible(channelModeBox);
    bypassButton.setButtonText("BYPASS");
    bypassButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFFFF5252));
    addAndMakeVisible(bypassButton);

    // Key Detection
    setupToggle(autoKeyButton, "ON");
    keyBox.addItemList({"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 1);
    scaleBox.addItemList({"Chromatic", "Major", "Minor"}, 1);
    addAndMakeVisible(keyBox);
    addAndMakeVisible(scaleBox);
    keyLabel.setText("KEY", juce::dontSendNotification);
    keyLabel.setJustificationType(juce::Justification::centredLeft);
    scaleLabel.setText("SCALE", juce::dontSendNotification);
    scaleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(keyLabel);
    addAndMakeVisible(scaleLabel);

    // Tuning Mode
    tuningModeBox.addItemList({"Hard Tune", "Med Tune", "Advanced"}, 1);
    addAndMakeVisible(tuningModeBox);

    // Card ON/OFF Toggles
    setupToggle(retuneOnBtn, "ON");
    setupToggle(pitchShiftOnBtn, "ON");
    setupToggle(formantOnBtn, "ON");
    setupToggle(chorusOnBtn, "ON");
    setupToggle(doublerOnBtn, "ON");
    setupToggle(harmonizerOnBtn, "ON");
    setupToggle(reverbOnBtn, "ON");
    setupToggle(atmosOnBtn, "ON");

    // Knobs
    setupKnob(retuneSlider, retuneLabel, "RETUNE", " ms");
    setupKnob(humanizeSlider, humanizeLabel, "HUMANIZE", " %");
    setupKnob(flexTuneSlider, flexTuneLabel, "FLEX-TUNE", " %");
    setupKnob(transposeSlider, transposeLabel, "PITCH SHIFT", " st");
    setupKnob(formantSlider, formantLabel, "FORMANT", " st");
    setupKnob(chorusSlider, chorusLabel, "CHORUS", " %");
    setupKnob(doublerSlider, doublerLabel, "DOUBLER", " %");
    setupKnob(doublerDetuneSlider, doublerDetuneLabel, "DETUNE", " ct");
    setupKnob(harmonySlider, harmonyLabel, "HARMONY", " %");

    harmonyIntervalBox.addItemList({"+3rd", "-3rd", "+5th", "-5th", "+Oct", "-Oct"}, 1);
    addAndMakeVisible(harmonyIntervalBox);
    intervalLabel.setText("INTERVAL", juce::dontSendNotification);
    intervalLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(intervalLabel);

    setupKnob(atmosSpreadSlider, atmosSpreadLabel, "SPREAD", " %");
    setupKnob(atmosElevSlider, atmosElevLabel, "ELEVATION", " deg");
    setupKnob(atmosDepthSlider, atmosDepthLabel, "DEPTH", " %");
    setupKnob(reverbRoomSlider, reverbRoomLabel, "ROOM", " %");
    setupKnob(reverbDecaySlider, reverbDecayLabel, "DECAY", " s");

    reverbMixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    reverbMixSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 18);
    reverbMixSlider.setTextValueSuffix(" % WET");
    reverbMixSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xFF00D8FF));
    reverbMixSlider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    addAndMakeVisible(reverbMixSlider);
    reverbMixLabel.setText("MIX", juce::dontSendNotification);
    reverbMixLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(reverbMixLabel);

    // Attachments
    channelModeAtt     = std::make_unique<CA>(audioProcessor.apvts, "channelMode", channelModeBox);
    keyAtt             = std::make_unique<CA>(audioProcessor.apvts, "key", keyBox);
    scaleAtt           = std::make_unique<CA>(audioProcessor.apvts, "scale", scaleBox);
    tuningModeAtt      = std::make_unique<CA>(audioProcessor.apvts, "tuningMode", tuningModeBox);
    harmonyIntervalAtt = std::make_unique<CA>(audioProcessor.apvts, "harmonyInterval", harmonyIntervalBox);

    bypassAtt       = std::make_unique<BA>(audioProcessor.apvts, "bypass", bypassButton);
    autoKeyAtt      = std::make_unique<BA>(audioProcessor.apvts, "autoKey", autoKeyButton);
    retuneOnAtt     = std::make_unique<BA>(audioProcessor.apvts, "retuneOn", retuneOnBtn);
    pitchShiftOnAtt = std::make_unique<BA>(audioProcessor.apvts, "pitchShiftOn", pitchShiftOnBtn);
    formantOnAtt    = std::make_unique<BA>(audioProcessor.apvts, "formantOn", formantOnBtn);
    chorusOnAtt     = std::make_unique<BA>(audioProcessor.apvts, "chorusOn", chorusOnBtn);
    doublerOnAtt    = std::make_unique<BA>(audioProcessor.apvts, "doublerOn", doublerOnBtn);
    harmonizerOnAtt = std::make_unique<BA>(audioProcessor.apvts, "harmonizerOn", harmonizerOnBtn);
    reverbOnAtt     = std::make_unique<BA>(audioProcessor.apvts, "reverbOn", reverbOnBtn);
    atmosOnAtt      = std::make_unique<BA>(audioProcessor.apvts, "atmosOn", atmosOnBtn);

    retuneAtt        = std::make_unique<SA>(audioProcessor.apvts, "retuneSpeed", retuneSlider);
    humanizeAtt      = std::make_unique<SA>(audioProcessor.apvts, "humanize", humanizeSlider);
    flexTuneAtt      = std::make_unique<SA>(audioProcessor.apvts, "flexTune", flexTuneSlider);
    transposeAtt     = std::make_unique<SA>(audioProcessor.apvts, "transpose", transposeSlider);
    formantAtt       = std::make_unique<SA>(audioProcessor.apvts, "formant", formantSlider);
    chorusAtt        = std::make_unique<SA>(audioProcessor.apvts, "chorusMix", chorusSlider);
    doublerAtt       = std::make_unique<SA>(audioProcessor.apvts, "doublerMix", doublerSlider);
    doublerDetuneAtt = std::make_unique<SA>(audioProcessor.apvts, "doublerDetune", doublerDetuneSlider);
    harmonyAtt       = std::make_unique<SA>(audioProcessor.apvts, "harmonyMix", harmonySlider);
    atmosSpreadAtt   = std::make_unique<SA>(audioProcessor.apvts, "atmosSpread", atmosSpreadSlider);
    atmosElevAtt     = std::make_unique<SA>(audioProcessor.apvts, "atmosElevation", atmosElevSlider);
    atmosDepthAtt    = std::make_unique<SA>(audioProcessor.apvts, "atmosDepth", atmosDepthSlider);
    reverbRoomAtt    = std::make_unique<SA>(audioProcessor.apvts, "reverbRoomSize", reverbRoomSlider);
    reverbDecayAtt   = std::make_unique<SA>(audioProcessor.apvts, "reverbDecay", reverbDecaySlider);
    reverbMixAtt     = std::make_unique<SA>(audioProcessor.apvts, "reverbMix", reverbMixSlider);

    setSize(960, 540);
    startTimerHz(40);
}

void OpenTuneAudioProcessorEditor::setupKnob(juce::Slider& s, juce::Label& l,
                                             const juce::String& title, const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    s.setTextValueSuffix(suffix);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xFF00D8FF));
    s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    addAndMakeVisible(s);

    l.setText(title, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(11.0f);
    l.setColour(juce::Label::textColourId, juce::Colour(0xFFE6ECF2));
    addAndMakeVisible(l);
}

void OpenTuneAudioProcessorEditor::setupToggle(juce::ToggleButton& b, const juce::String& text)
{
    b.setButtonText(text);
    b.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xFF00D8FF));
    addAndMakeVisible(b);
}

void OpenTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF161A21));

    // Top bar
    g.setColour(juce::Colour(0xFF111419));
    g.fillRect(0, 0, getWidth(), 46);
    g.setColour(juce::Colour(0xFF00D8FF));
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("OPENTUNE", 18, 8, 160, 30, juce::Justification::centredLeft);

    auto drawCard = [&](float x, float y, float w, float h, const juce::String& title = {})
    {
        g.setColour(juce::Colour(0xFF1E232B));
        g.fillRoundedRectangle(x, y, w, h, 9.0f);
        g.setColour(juce::Colour(0xFF343C48));
        g.drawRoundedRectangle(x, y, w, h, 9.0f, 1.0f);
        if (title.isNotEmpty())
        {
            g.setColour(juce::Colour(0xFFE6ECF2));
            g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            g.drawText(title, static_cast<int>(x + 12), static_cast<int>(y + 8), 180, 18, juce::Justification::left);
        }
    };

    // Row 1
    drawCard(16, 58, 610, 90);
    drawCard(638, 58, 306, 90, "KEY DETECTION");

    // Row 2: Tuning Mode + Formant + Chorus
    drawCard(16, 160, 444, 44, "TUNING MODE");
    drawCard(472, 160, 230, 44, "FORMANT");
    drawCard(714, 160, 230, 44, "CHORUS");

    // Row 3 Left: Retune Speed + Pitch Shift
    drawCard(16, 216, 250, 148, "RETUNE SPEED");
    drawCard(278, 216, 182, 148, "PITCH SHIFT");

    // Row 4 Left: Doubler + Harmonizer
    drawCard(16, 376, 240, 148, "DOUBLER");
    drawCard(268, 376, 192, 148, "HARMONIZER");

    // Right Mega Card: 3D Atmos Room
    drawCard(472, 216, 472, 308, "3D ATMOS ROOM");
}

void OpenTuneAudioProcessorEditor::resized()
{
    channelModeBox.setBounds(getWidth() - 230, 10, 115, 26);
    bypassButton.setBounds(getWidth() - 104, 10, 88, 26);

    pitchMeter.setBounds(26, 68, 590, 70);

    autoKeyButton.setBounds(650, 92, 54, 24);
    keyLabel.setBounds(726, 72, 50, 14);
    keyBox.setBounds(726, 88, 86, 26);
    scaleLabel.setBounds(826, 72, 60, 14);
    scaleBox.setBounds(826, 88, 104, 26);

    tuningModeBox.setBounds(140, 169, 300, 26);
    formantOnBtn.setBounds(644, 170, 50, 24);
    chorusOnBtn.setBounds(886, 170, 50, 24);

    // Retune Speed Card
    retuneOnBtn.setBounds(210, 222, 50, 22);
    retuneLabel.setBounds(24, 250, 78, 16);
    retuneSlider.setBounds(24, 268, 78, 82);
    humanizeLabel.setBounds(106, 250, 74, 16);
    humanizeSlider.setBounds(106, 268, 74, 82);
    flexTuneLabel.setBounds(184, 250, 74, 16);
    flexTuneSlider.setBounds(184, 268, 74, 82);

    // Pitch Shift Card
    pitchShiftOnBtn.setBounds(404, 222, 50, 22);
    transposeLabel.setBounds(290, 250, 158, 16);
    transposeSlider.setBounds(318, 268, 102, 86);

    // Doubler Card
    doublerOnBtn.setBounds(200, 382, 50, 22);
    doublerLabel.setBounds(28, 412, 100, 16);
    doublerSlider.setBounds(28, 430, 100, 84);
    doublerDetuneLabel.setBounds(140, 412, 100, 16);
    doublerDetuneSlider.setBounds(140, 430, 100, 84);

    // Harmonizer Card
    harmonizerOnBtn.setBounds(404, 382, 50, 22);
    harmonyLabel.setBounds(276, 412, 86, 16);
    harmonySlider.setBounds(276, 430, 86, 84);
    intervalLabel.setBounds(368, 424, 82, 16);
    harmonyIntervalBox.setBounds(368, 444, 82, 26);

    // 3D Atmos Room Card
    atmosOnBtn.setBounds(884, 222, 50, 22);
    reverbOnBtn.setBounds(826, 222, 50, 22);

    atmosSpreadLabel.setBounds(484, 250, 84, 14);
    atmosSpreadSlider.setBounds(484, 266, 84, 72);
    atmosElevLabel.setBounds(484, 342, 84, 14);
    atmosElevSlider.setBounds(484, 358, 84, 72);
    atmosDepthLabel.setBounds(484, 432, 84, 14);
    atmosDepthSlider.setBounds(484, 448, 84, 70);

    atmosViz.setBounds(576, 258, 260, 180);
    formantLabel.setBounds(576, 444, 78, 14);
    formantSlider.setBounds(576, 458, 78, 60);
    chorusLabel.setBounds(668, 444, 78, 14);
    chorusSlider.setBounds(668, 458, 78, 60);

    reverbRoomLabel.setBounds(846, 250, 88, 14);
    reverbRoomSlider.setBounds(846, 266, 88, 72);
    reverbDecayLabel.setBounds(846, 342, 88, 14);
    reverbDecaySlider.setBounds(846, 358, 88, 72);
    reverbMixLabel.setBounds(838, 444, 98, 14);
    reverbMixSlider.setBounds(838, 458, 98, 56);
}

void OpenTuneAudioProcessorEditor::timerCallback()
{
    pitchMeter.setCents(audioProcessor.currentCorrectionCents.load(std::memory_order_relaxed));

    bool isAdv = (static_cast<int>(*audioProcessor.apvts.getRawParameterValue("tuningMode")) == 2);
    retuneSlider.setEnabled(isAdv);
    humanizeSlider.setEnabled(isAdv);
    flexTuneSlider.setEnabled(isAdv);

    atmosViz.setParams(
        *audioProcessor.apvts.getRawParameterValue("atmosSpread") / 100.0f,
        *audioProcessor.apvts.getRawParameterValue("atmosElevation"),
        *audioProcessor.apvts.getRawParameterValue("atmosDepth") / 100.0f
    );
}
