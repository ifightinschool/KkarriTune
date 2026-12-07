#pragma once

#include "DspUtils.h"

#include <cmath>
#include <vector>

namespace dsp
{
// Time-domain dual-head crossfaded variable delay-line pitch shifter (no FFT, no look-ahead).
//
// Two read heads sweep through a short delay window. Their delays change by (1 - ratio) samples per
// sample, which resamples the signal by `ratio`. The heads are half a window apart and are
// crossfaded with complementary sin^2 gains (sum = 1), so the jump when a head wraps is inaudible.
// Reads use 4-point cubic Hermite interpolation.
//
// The shifter never reads from the future, so it adds no look-ahead latency. Note the wet path's
// delay swings between kMinDelay and the window length (average = window / 2) while shifting.
class DelayLinePitchShifter
{
public:
    static constexpr float kWindowMs = 6.0f;     // sweep window; average wet-path delay = half of this
    static constexpr float kMinDelay = 2.0f;     // keeps the cubic kernel causal

    void prepare (double sampleRate)
    {
        windowSamples = std::max (64.0f, (float) (kWindowMs * 0.001 * sampleRate));
        int size = 1024;
        while ((float) size < windowSamples + 16.0f)
            size <<= 1;
        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        reset();
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
        phase = 0.0f;
    }

    float getAverageDelaySamples() const noexcept { return kMinDelay + 0.5f * windowSamples; }

    float process (float in, float ratio) noexcept
    {
        buffer[(size_t) writePos] = in;

        float phase2 = phase + 0.5f;
        if (phase2 >= 1.0f)
            phase2 -= 1.0f;

        const float s1 = std::sin ((float) kPi * phase);
        const float w1 = s1 * s1;
        const float w2 = 1.0f - w1;

        const float d1 = kMinDelay + phase * windowSamples;
        const float d2 = kMinDelay + phase2 * windowSamples;

        const float out = w1 * readCubic (d1) + w2 * readCubic (d2);

        ratio = std::clamp (ratio, 0.5f, 2.0f);
        phase += (1.0f - ratio) / windowSamples;
        phase -= std::floor (phase);

        writePos = (writePos + 1) & mask;
        return out;
    }

private:
    float readCubic (float delay) const noexcept
    {
        const int di = (int) delay;
        const float frac = delay - (float) di;

        const int i = writePos - di - 1;           // older neighbour
        const float y0 = buffer[(size_t) ((i - 1) & mask)];
        const float y1 = buffer[(size_t) (i & mask)];
        const float y2 = buffer[(size_t) ((i + 1) & mask)];
        const float y3 = buffer[(size_t) ((i + 2) & mask)];
        const float f = 1.0f - frac;

        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    std::vector<float> buffer;
    int mask = 1023;
    int writePos = 0;
    float windowSamples = 288.0f;
    float phase = 0.0f;
};
} // namespace dsp
