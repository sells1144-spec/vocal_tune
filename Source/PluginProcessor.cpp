#include "PluginProcessor.h"
#include "PluginEditor.h"

OpenTuneAudioProcessor::OpenTuneAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParams())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout OpenTuneAudioProcessor::createParams()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "retuneSpeed", "Retune Speed (ms)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f, 0.5f), 10.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "key", "Key",
        juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "scale", "Scale",
        juce::StringArray{"Chromatic", "Major", "Minor"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "autoKey", "Auto Key Detect", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "transpose", "Pitch Shift (st)",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 1.0f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "formant", "Formant (st)",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "chorusMix", "Chorus Mix (%)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "doublerMix", "Doubler Mix (%)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "doublerDetune", "Doubler Detune (ct)",
        juce::NormalisableRange<float>(0.0f, 30.0f, 0.5f), 12.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "harmonyMix", "Harmony Mix (%)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "harmonyInterval", "Harmony Interval",
        juce::StringArray{"+3rd", "-3rd", "+5th", "-5th", "+Oct", "-Oct"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "reverbDecay", "Reverb Decay",
        juce::NormalisableRange<float>(0.1f, 6.0f, 0.1f), 2.8f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "reverbMix", "Reverb Mix (%)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "channelMode", "Channel Mode",
        juce::StringArray{"Stereo", "Dual Mono", "Mid/Side"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "bypass", "Bypass", false));

    return { params.begin(), params.end() };
}

bool OpenTuneAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void OpenTuneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    engineL.prepare(currentSampleRate, samplesPerBlock);
    engineR.prepare(currentSampleRate, samplesPerBlock);
    harmonyEngineL.prepare(currentSampleRate, samplesPerBlock);
    harmonyEngineR.prepare(currentSampleRate, samplesPerBlock);

    for (auto& v : pitchHistogram) v = 0.0f;

    juce::dsp::ProcessSpec spec { currentSampleRate,
                                  static_cast<juce::uint32>(std::max(1, samplesPerBlock)),
                                  static_cast<juce::uint32>(std::max(1, getTotalNumOutputChannels())) };
    chorus.prepare(spec);
    chorus.setRate(1.2f);
    chorus.setDepth(0.25f);
    chorus.setCentreDelay(7.0f);
    chorus.setFeedback(0.15f);

    reverb.prepare(spec);
    reverbParams.damping = 0.45f;
    reverbParams.width = 1.0f;
    reverbParams.freezeMode = 0.0f;

    doublerBufSize = std::max(512, static_cast<int>(currentSampleRate * 0.06));
    doublerBufL.assign(static_cast<size_t>(doublerBufSize), 0.0f);
    doublerBufR.assign(static_cast<size_t>(doublerBufSize), 0.0f);
    doublerWritePos = 0;
    doublerPhase = 0.0f;
}

int OpenTuneAudioProcessor::detectBestKey(int scaleChoice) const
{
    int baseMask = (scaleChoice == 2) ? 0b101011010101 : 0b101010110101;
    int bestKey = 0;
    float bestScore = -1.0f;

    for (int k = 0; k < 12; ++k)
    {
        int mask = ((baseMask << k) | (baseMask >> (12 - k))) & 0xFFF;
        float score = 0.0f;
        for (int pc = 0; pc < 12; ++pc)
            if (mask & (1 << pc)) score += pitchHistogram[pc];

        if (score > bestScore)
        {
            bestScore = score;
            bestKey = k;
        }
    }
    return bestKey;
}

void OpenTuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (*apvts.getRawParameterValue("bypass") > 0.5f)
        return;

    float retuneMs      = *apvts.getRawParameterValue("retuneSpeed");
    int key             = static_cast<int>(*apvts.getRawParameterValue("key"));
    int scaleChoice     = static_cast<int>(*apvts.getRawParameterValue("scale"));
    bool autoKey        = (*apvts.getRawParameterValue("autoKey") > 0.5f);
    float transposeSt   = *apvts.getRawParameterValue("transpose");
    float formantSt     = *apvts.getRawParameterValue("formant");
    float chorusMix     = *apvts.getRawParameterValue("chorusMix") / 100.0f;
    float doublerMix    = *apvts.getRawParameterValue("doublerMix") / 100.0f;
    float doublerDetune = *apvts.getRawParameterValue("doublerDetune");
    float harmonyMix    = *apvts.getRawParameterValue("harmonyMix") / 100.0f;
    int intervalIdx     = static_cast<int>(*apvts.getRawParameterValue("harmonyInterval"));
    float reverbDecay   = *apvts.getRawParameterValue("reverbDecay");
    float reverbMix     = *apvts.getRawParameterValue("reverbMix") / 100.0f;
    int channelMode     = static_cast<int>(*apvts.getRawParameterValue("channelMode"));

    if (autoKey)
    {
        key = detectBestKey(scaleChoice);
        detectedKeyIndex.store(key, std::memory_order_relaxed);
    }

    int baseMask = 0b111111111111;
    if (scaleChoice == 1)      baseMask = 0b101010110101;
    else if (scaleChoice == 2) baseMask = 0b101011010101;
    int scaleMask = ((baseMask << key) | (baseMask >> (12 - key))) & 0xFFF;

    float harmonySemitones = 0.0f;
    bool isMinor = (scaleChoice == 2);
    switch (intervalIdx)
    {
        case 0: harmonySemitones = isMinor ? 3.0f : 4.0f; break;
        case 1: harmonySemitones = isMinor ? -4.0f : -3.0f; break;
        case 2: harmonySemitones = 7.0f; break;
        case 3: harmonySemitones = -7.0f; break;
        case 4: harmonySemitones = 12.0f; break;
        case 5: harmonySemitones = -12.0f; break;
        default: break;
    }

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    auto* left  = buffer.getWritePointer(0);
    auto* right = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;
    float lfoInc = 0.8f / static_cast<float>(currentSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = left[i];
        float inR = right ? right[i] : inL;
        float outL = inL, outR = inR;

        if (channelMode == 2 && right != nullptr) // Mid/Side
        {
            float mid  = 0.5f * (inL + inR);
            float side = 0.5f * (inL - inR);

            float procMid  = engineL.processSample(mid,  retuneMs, scaleMask, transposeSt, formantSt);
            float procSide = engineR.processSample(side, retuneMs, scaleMask, transposeSt, formantSt);

            outL = procMid + procSide;
            outR = procMid - procSide;
        }
        else if (channelMode == 1 && right != nullptr) // Dual Mono
        {
            outL = engineL.processSample(inL, retuneMs, scaleMask, transposeSt, formantSt);
            outR = engineR.processSample(inR, retuneMs, scaleMask, transposeSt, formantSt);
        }
        else // Stereo
        {
            outL = engineL.processSample(inL, retuneMs, scaleMask, transposeSt, formantSt);
            outR = right ? engineR.processSample(inR, retuneMs, scaleMask, transposeSt, formantSt) : outL;
        }

        int pc = engineL.getLastDetectedPitchClass();
        if (pc >= 0 && pc < 12)
            pitchHistogram[pc] = pitchHistogram[pc] * 0.9995f + 1.0f;

        if (harmonyMix > 0.001f)
        {
            float harmL = harmonyEngineL.processSample(inL, retuneMs, scaleMask,
                                                       transposeSt + harmonySemitones, formantSt);
            float harmR = right ? harmonyEngineR.processSample(inR, retuneMs, scaleMask,
                                                               transposeSt + harmonySemitones, formantSt) : harmL;
            outL += harmL * harmonyMix * 0.7f;
            outR += harmR * harmonyMix * 0.7f;
        }

        doublerBufL[static_cast<size_t>(doublerWritePos)] = outL;
        doublerBufR[static_cast<size_t>(doublerWritePos)] = outR;

        if (doublerMix > 0.001f)
        {
            doublerPhase += lfoInc;
            if (doublerPhase >= 1.0f) doublerPhase -= 1.0f;

            float mod = std::sin(2.0f * 3.14159265f * doublerPhase) * (doublerDetune * 0.08f);
            float delayL = std::clamp(static_cast<float>((18.0f + mod) * 0.001 * currentSampleRate),
                                      1.0f, static_cast<float>(doublerBufSize - 2));
            float delayR = std::clamp(static_cast<float>((26.0f - mod) * 0.001 * currentSampleRate),
                                      1.0f, static_cast<float>(doublerBufSize - 2));

            int rL = (doublerWritePos - static_cast<int>(delayL) + doublerBufSize) % doublerBufSize;
            int rR = (doublerWritePos - static_cast<int>(delayR) + doublerBufSize) % doublerBufSize;

            outL = outL * (1.0f - doublerMix * 0.35f) + doublerBufL[static_cast<size_t>(rL)] * doublerMix * 0.65f;
            outR = outR * (1.0f - doublerMix * 0.35f) + doublerBufR[static_cast<size_t>(rR)] * doublerMix * 0.65f;
        }

        doublerWritePos = (doublerWritePos + 1) % doublerBufSize;
        left[i] = outL;
        if (right) right[i] = outR;
    }

    if (chorusMix > 0.001f)
    {
        chorus.setMix(chorusMix);
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        chorus.process(context);
    }

    if (reverbMix > 0.001f)
    {
        reverbParams.roomSize = std::clamp(reverbDecay / 6.0f, 0.1f, 0.96f);
        reverbParams.wetLevel = reverbMix;
        reverbParams.dryLevel = 1.0f - reverbMix;
        reverb.setParameters(reverbParams);

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        reverb.process(context);
    }

    currentCorrectionCents.store(engineL.getLastCorrectionCents(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* OpenTuneAudioProcessor::createEditor()
{
    return new OpenTuneAudioProcessorEditor(*this);
}

void OpenTuneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml)
        copyXmlToBinary(*xml, destData);
}

void OpenTuneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OpenTuneAudioProcessor();
}
