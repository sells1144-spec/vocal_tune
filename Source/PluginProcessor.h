#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>
#include "PitchEngine.h"

class OpenTuneAudioProcessor : public juce::AudioProcessor
{
public:
    OpenTuneAudioProcessor();
    ~OpenTuneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "OpenTune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> currentCorrectionCents { 0.0f };
    std::atomic<int> detectedKeyIndex { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();
    int detectBestKey(int scaleChoice) const;

    PitchEngine engineL, engineR;
    PitchEngine harmonyEngineL, harmonyEngineR;

    float pitchHistogram[12] = { 0.0f };

    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;

    std::vector<float> doublerBufL, doublerBufR;
    int doublerWritePos = 0;
    int doublerBufSize = 2048;
    float doublerPhase = 0.0f;
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenTuneAudioProcessor)
};
