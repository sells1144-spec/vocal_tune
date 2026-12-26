#include "PitchEngine.h"

void PitchEngine::prepare(double sampleRate, int /*maxBlockSize*/)
{
    fs = std::max(8000.0, sampleRate);
    bufferSize = std::max(1024, static_cast<int>(fs * 0.05)); // 50ms ring buffer
    ringBuffer.assign(static_cast<size_t>(bufferSize), 0.0f);

    const int windowSize = std::min(512, bufferSize / 2);
    windowBuffer.assign(static_cast<size_t>(windowSize), 0.0f);

    writePos = 0;
    phase = 0.0f;
    currentPitchRatio = 1.0f;
    targetPitchRatio = 1.0f;
    lastCorrectionCents = 0.0f;
    lastDetectedPitchClass = -1;
    samplesSinceDetect = 0;
    detectInterval = std::max(32, static_cast<int>(fs * 0.005)); // Detect every 5ms
}

float PitchEngine::processSample(float input, float retuneSpeedMs, int scaleMask,
                                 float transposeSt, float formantSt)
{
    if (ringBuffer.empty())
        return input;

    ringBuffer[static_cast<size_t>(writePos)] = input;

    // Periodic pitch detection (zero heap allocations)
    if (++samplesSinceDetect >= detectInterval)
    {
        samplesSinceDetect = 0;
        const int windowSize = static_cast<int>(windowBuffer.size());
        for (int i = 0; i < windowSize; ++i)
        {
            int idx = (writePos - windowSize + i + bufferSize) % bufferSize;
            windowBuffer[static_cast<size_t>(i)] = ringBuffer[static_cast<size_t>(idx)];
        }

        float detectedFreq = detectPitch(windowBuffer.data(), windowSize);
        if (detectedFreq > 60.0f && detectedFreq < 1200.0f)
        {
            int pitchClass = -1;
            float targetFreq = quantizeFrequency(detectedFreq, scaleMask, pitchClass);
            lastDetectedPitchClass = pitchClass;
            targetPitchRatio = targetFreq / detectedFreq;
        }
        else
        {
            lastDetectedPitchClass = -1;
            targetPitchRatio = 1.0f;
        }
    }

    // Smooth pitch ratio according to Retune Speed (0ms = hard tune)
    float coeff = (retuneSpeedMs <= 0.5f)
        ? 1.0f
        : (1.0f - std::exp(-1.0f / (static_cast<float>(fs) * retuneSpeedMs * 0.001f)));
    currentPitchRatio += coeff * (targetPitchRatio - currentPitchRatio);

    lastCorrectionCents = (currentPitchRatio > 0.001f)
        ? 1200.0f * std::log2(currentPitchRatio)
        : 0.0f;

    // Apply transpose (pitch shift in semitones)
    float transposeRatio = std::pow(2.0f, transposeSt / 12.0f);
    float finalPitchRatio = currentPitchRatio * transposeRatio;

    // Formant approximation via grain size scaling
    float formantRatio = std::clamp(std::pow(2.0f, formantSt / 12.0f), 0.5f, 2.0f);
    float grainSize = static_cast<float>(fs * 0.025) / formantRatio;
    grainSize = std::clamp(grainSize, 64.0f, static_cast<float>(bufferSize - 32));

    float phaseIncrement = (1.0f - finalPitchRatio) / grainSize;
    phase += phaseIncrement;
    while (phase >= 1.0f) phase -= 1.0f;
    while (phase < 0.0f)  phase += 1.0f;

    float phase2 = phase + 0.5f;
    if (phase2 >= 1.0f) phase2 -= 1.0f;

    float d1 = phase * grainSize + 16.0f;
    float d2 = phase2 * grainSize + 16.0f;

    float w1 = 0.5f * (1.0f - std::cos(2.0f * 3.14159265f * phase));
    float w2 = 1.0f - w1;

    float out = readDelayInterpolated(d1) * w1 + readDelayInterpolated(d2) * w2;

    writePos = (writePos + 1) % bufferSize;
    return out;
}

float PitchEngine::detectPitch(const float* buf, int size) const
{
    int minLag = std::max(2, static_cast<int>(fs / 1000.0));
    int maxLag = std::min(size / 2, static_cast<int>(fs / 70.0));
    if (maxLag <= minLag)
        return 0.0f;

    float bestCorr = -1.0f;
    int bestLag = 0;

    for (int lag = minLag; lag < maxLag; ++lag)
    {
        float corr = 0.0f;
        for (int i = 0; i < size - lag; ++i)
            corr += buf[i] * buf[i + lag];

        if (corr > bestCorr)
        {
            bestCorr = corr;
            bestLag = lag;
        }
    }

    return (bestLag > 0 && bestCorr > 0.01f) ? static_cast<float>(fs) / static_cast<float>(bestLag) : 0.0f;
}

float PitchEngine::quantizeFrequency(float freq, int scaleMask, int& outPitchClass) const
{
    float midiNote = 69.0f + 12.0f * std::log2(freq / 440.0f);
    int nearestNote = static_cast<int>(std::round(midiNote));
    outPitchClass = (nearestNote % 12 + 12) % 12;

    int bestNote = nearestNote;
    int minDistance = 12;
    for (int offset = -6; offset <= 6; ++offset)
    {
        int candidate = nearestNote + offset;
        int pitchClass = (candidate % 12 + 12) % 12;
        if ((scaleMask & (1 << pitchClass)) != 0)
        {
            if (std::abs(offset) < minDistance)
            {
                minDistance = std::abs(offset);
                bestNote = candidate;
            }
        }
    }
    return 440.0f * std::pow(2.0f, static_cast<float>(bestNote - 69) / 12.0f);
}

float PitchEngine::readDelayInterpolated(float delaySamples) const
{
    float readPos = static_cast<float>(writePos) - delaySamples;
    while (readPos < 0.0f) readPos += static_cast<float>(bufferSize);

    int idx0 = static_cast<int>(readPos) % bufferSize;
    int idx1 = (idx0 + 1) % bufferSize;
    float frac = readPos - std::floor(readPos);

    return ringBuffer[static_cast<size_t>(idx0)] * (1.0f - frac)
         + ringBuffer[static_cast<size_t>(idx1)] * frac;
}
