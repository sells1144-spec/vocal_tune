#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class PitchMeter : public juce::Component
{
public:
    void setCents(float newCents)
    {
        cents = juce::jlimit(-50.0f, 50.0f, newCents);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(juce::Colour(0xFF14171D));
        g.fillRoundedRectangle(b, 8.0f);
        g.setColour(juce::Colour(0xFF343C48));
        g.drawRoundedRectangle(b, 8.0f, 1.0f);

        float cx = b.getCentreX();
        float cy = b.getCentreY();

        g.setColour(juce::Colour(0xFF00D8FF).withAlpha(0.7f));
        g.drawLine(cx, b.getY() + 14.0f, cx, b.getBottom() - 16.0f, 2.0f);

        float norm = cents / 50.0f;
        float maxW = (b.getWidth() * 0.5f) - 16.0f;
        float w = std::abs(norm) * maxW;
        float x = (norm >= 0.0f) ? cx : cx - w;

        g.setColour(std::abs(cents) < 5.0f ? juce::Colour(0xFF00E676) : juce::Colour(0xFF00D8FF));
        g.fillRoundedRectangle(x, cy - 9.0f, std::max(2.0f, w), 18.0f, 4.0f);

        g.setColour(juce::Colour(0xFFE6ECF2).withAlpha(0.75f));
        g.setFont(12.0f);
        g.drawText("-50c", static_cast<int>(b.getX() + 10), static_cast<int>(b.getY() + 4), 40, 14, juce::Justification::left);
        g.drawText("0", static_cast<int>(cx - 10), static_cast<int>(b.getY() + 4), 20, 14, juce::Justification::centred);
        g.drawText("+50c", static_cast<int>(b.getRight() - 50), static_cast<int>(b.getY() + 4), 40, 14, juce::Justification::right);
        g.setColour(juce::Colour(0xFF00D8FF));
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(juce::String(cents, 1) + " ct", b.toNearestInt().reduced(0, 4), juce::Justification::centredBottom);
    }

private:
    float cents = 0.0f;
};

class AtmosRoomVisualizer : public juce::Component
{
public:
    void setParams(float spread, float elevation, float depth)
    {
        s = spread; e = elevation; d = depth;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(4.0f);
        g.setColour(juce::Colour(0xFF12161C));
        g.fillRoundedRectangle(b, 8.0f);
        g.setColour(juce::Colour(0xFF2B3440));
        g.drawRoundedRectangle(b, 8.0f, 1.0f);

        float cx = b.getCentreX();
        float cy = b.getCentreY() + 6.0f;
        float rx = b.getWidth() * 0.36f * (0.6f + 0.4f * d);
        float ry = b.getHeight() * 0.32f * (0.6f + 0.4f * d);

        g.setColour(juce::Colour(0xFF00D8FF).withAlpha(0.18f));
        g.fillEllipse(cx - rx, cy - ry, rx * 2.0f, ry * 2.0f);
        g.setColour(juce::Colour(0xFF00D8FF).withAlpha(0.6f));
        g.drawEllipse(cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, 1.5f);

        // Listener icon
        g.setColour(juce::Colour(0xFFE6ECF2).withAlpha(0.8f));
        g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);

        // Harmony nodes L & R
        float nodeX = rx * (0.25f + 0.7f * s);
        float nodeY = -(e / 90.0f) * ry * 0.6f;
        g.setColour(juce::Colour(0xFF00D8FF));
        g.fillEllipse(cx - nodeX - 5.0f, cy + nodeY - 5.0f, 10.0f, 10.0f);
        g.fillEllipse(cx + nodeX - 5.0f, cy + nodeY - 5.0f, 10.0f, 10.0f);

        g.setColour(juce::Colour(0xFFE6ECF2).withAlpha(0.6f));
        g.setFont(10.0f);
        g.drawText("7.1.4 ATMOS SPACE", b.toNearestInt().reduced(0, 6), juce::Justification::centredBottom);
    }

private:
    float s = 0.65f, e = 15.0f, d = 0.4f;
};

class OpenTuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit OpenTuneAudioProcessorEditor(OpenTuneAudioProcessor&);
    ~OpenTuneAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& title, const juce::String& suffix);
    void setupToggle(juce::ToggleButton& b, const juce::String& text);

    OpenTuneAudioProcessor& audioProcessor;

    PitchMeter pitchMeter;
    AtmosRoomVisualizer atmosViz;

    juce::ComboBox channelModeBox, keyBox, scaleBox, tuningModeBox, harmonyIntervalBox;
    juce::ToggleButton bypassButton, autoKeyButton;
    juce::ToggleButton retuneOnBtn, pitchShiftOnBtn, formantOnBtn, chorusOnBtn;
    juce::ToggleButton doublerOnBtn, harmonizerOnBtn, reverbOnBtn, atmosOnBtn;

    juce::Slider retuneSlider, humanizeSlider, flexTuneSlider;
    juce::Slider transposeSlider, formantSlider, chorusSlider;
    juce::Slider doublerSlider, doublerDetuneSlider, harmonySlider;
    juce::Slider atmosSpreadSlider, atmosElevSlider, atmosDepthSlider;
    juce::Slider reverbRoomSlider, reverbDecaySlider, reverbMixSlider;

    juce::Label retuneLabel, humanizeLabel, flexTuneLabel;
    juce::Label transposeLabel, formantLabel, chorusLabel;
    juce::Label doublerLabel, doublerDetuneLabel, harmonyLabel;
    juce::Label atmosSpreadLabel, atmosElevLabel, atmosDepthLabel;
    juce::Label reverbRoomLabel, reverbDecayLabel, reverbMixLabel;
    juce::Label keyLabel, scaleLabel, intervalLabel;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<CA> channelModeAtt, keyAtt, scaleAtt, tuningModeAtt, harmonyIntervalAtt;
    std::unique_ptr<BA> bypassAtt, autoKeyAtt;
    std::unique_ptr<BA> retuneOnAtt, pitchShiftOnAtt, formantOnAtt, chorusOnAtt;
    std::unique_ptr<BA> doublerOnAtt, harmonizerOnAtt, reverbOnAtt, atmosOnAtt;
    std::unique_ptr<SA> retuneAtt, humanizeAtt, flexTuneAtt;
    std::unique_ptr<SA> transposeAtt, formantAtt, chorusAtt;
    std::unique_ptr<SA> doublerAtt, doublerDetuneAtt, harmonyAtt;
    std::unique_ptr<SA> atmosSpreadAtt, atmosElevAtt, atmosDepthAtt;
    std::unique_ptr<SA> reverbRoomAtt, reverbDecayAtt, reverbMixAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenTuneAudioProcessorEditor)
};
