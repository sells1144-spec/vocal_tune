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
        auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(juce::Colour(0xFF14171D));
        g.fillRoundedRectangle(bounds, 8.0f);
        g.setColour(juce::Colour(0xFF343C48));
        g.drawRoundedRectangle(bounds, 8.0f, 1.2f);

        float centerX = bounds.getCentreX();
        float centerY = bounds.getCentreY();

        g.setColour(juce::Colour(0xFF00D8FF).withAlpha(0.6f));
        g.drawLine(centerX, bounds.getY() + 10.0f, centerX, bounds.getBottom() - 10.0f, 2.0f);

        float normalized = cents / 50.0f;
        float maxBarWidth = (bounds.getWidth() * 0.5f) - 12.0f;
        float barWidth = std::abs(normalized) * maxBarWidth;
        float barX = (normalized >= 0.0f) ? centerX : centerX - barWidth;

        juce::Colour barColor = (std::abs(cents) < 5.0f)
            ? juce::Colour(0xFF00E676)
            : juce::Colour(0xFF00D8FF);

        g.setColour(barColor);
        g.fillRoundedRectangle(barX, centerY - 10.0f, std::max(2.0f, barWidth), 20.0f, 4.0f);

        g.setColour(juce::Colour(0xFFE6ECF2).withAlpha(0.8f));
        g.setFont(12.0f);
        g.drawText("-50c", static_cast<int>(bounds.getX() + 10), static_cast<int>(bounds.getY() + 6), 40, 16, juce::Justification::left);
        g.drawText("+50c", static_cast<int>(bounds.getRight() - 50), static_cast<int>(bounds.getY() + 6), 40, 16, juce::Justification::right);
        g.drawText(juce::String(cents, 1) + " ct", bounds.toNearestInt().reduced(0, 6), juce::Justification::centredBottom);
    }

private:
    float cents = 0.0f;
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
    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& title, const juce::String& suffix);

    OpenTuneAudioProcessor& audioProcessor;

    PitchMeter pitchMeter;

    juce::ComboBox channelModeBox, keyBox, scaleBox, harmonyIntervalBox;
    juce::ToggleButton autoKeyButton, bypassButton;

    juce::Slider retuneSlider, transposeSlider, formantSlider, chorusSlider;
    juce::Label retuneLabel, transposeLabel, formantLabel, chorusLabel;

    juce::Slider doublerSlider, doublerDetuneSlider, harmonySlider;
    juce::Label doublerLabel, doublerDetuneLabel, harmonyLabel;

    juce::Slider reverbDecaySlider, reverbMixSlider;
    juce::Label reverbDecayLabel, reverbMixLabel;

    juce::Label keyLabel, scaleLabel, intervalLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> retuneAttachment, transposeAttachment, formantAttachment, chorusAttachment;
    std::unique_ptr<SliderAttachment> doublerAttachment, doublerDetuneAttachment, harmonyAttachment;
    std::unique_ptr<SliderAttachment> reverbDecayAttachment, reverbMixAttachment;
    std::unique_ptr<ComboAttachment>  channelModeAttachment, keyAttachment, scaleAttachment, harmonyIntervalAttachment;
    std::unique_ptr<ButtonAttachment> autoKeyAttachment, bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenTuneAudioProcessorEditor)
};
