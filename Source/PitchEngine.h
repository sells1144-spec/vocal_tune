#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

class PitchEngine
{
public:
    void prepare(double sampleRate, int maxBlockSize);
    float processSample(float input, float retuneSpeedMs, int scaleMask,
                        float transposeSt = 0.0f, float formantSt = 0.0f,
                        float humanize = 0.0f, float flexTune = 0.0f,
                        bool pitchCorrectionOn = true, bool transposeOn = true, bool formantOn = true);

    float getLastCorrectionCents() const noexcept { return lastCorrectionCents; }
    int getLastDetectedPitchClass() const noexcept { return lastDetectedPitchClass; }

private:
    float detectPitch(const float* buffer, int size) const;
    float quantizeFrequency(float freq, int scaleMask, int& outPitchClass) const;
    float readDelayInterpolated(float delaySamples) const;

    double fs = 44100.0;
    std::vector<float> ringBuffer;
    std::vector<float> windowBuffer;
    int writePos = 0;
    int bufferSize = 2048;

    float currentPitchRatio = 1.0f;
    float targetPitchRatio = 1.0f;
    float lastCorrectionCents = 0.0f;
    int lastDetectedPitchClass = -1;
    float phase = 0.0f;
    int samplesSinceDetect = 0;
    int detectInterval = 256;
};
