#pragma once

#include "DspUtils.h"

#include <array>
#include <cmath>

namespace dsp
{
// Turns detected frequencies into a smoothed pitch-shift amount (in semitones):
//   scale/key quantisation -> humanize (keeps vibrato / drift) -> retune-speed exponential smoothing.
class PitchCorrector
{
public:
    enum Scale { Chromatic = 0, Major, Minor, HarmonicMinor, Pentatonic, NumScales };

    void prepare (double sampleRate, double hopSeconds)
    {
        sr = sampleRate;
        centreCoef = (float) (1.0 - std::exp (-hopSeconds / 0.120));
        holdHops = std::max (1, (int) std::lround (0.060 / hopSeconds));
        retuneMs = -1.0f;
        reset();
        updateSmoothing (0.0f);
    }

    void reset() noexcept
    {
        shift = 0.0f;
        target = 0.0f;
        hasPitch = false;
        unvoicedHops = 0;
        histCount = 0;
        lastNote = -1;
        centre = 0.0f;
        detectedMidi = -1.0f;
        targetMidi = -1.0f;
    }

    void setParameters (int keyIndex, int scaleIndex, float retuneMilliseconds, float humanizePercent) noexcept
    {
        key = std::clamp (keyIndex, 0, 11);
        scale = std::clamp (scaleIndex, 0, (int) NumScales - 1);
        humanize = std::clamp (humanizePercent * 0.01f, 0.0f, 1.0f);
        if (retuneMilliseconds != retuneMs)
            updateSmoothing (retuneMilliseconds);
    }

    // Called once per detector hop (~2 ms).
    void onDetection (bool voiced, float frequency) noexcept
    {
        if (voiced)
        {
            const float midi = 69.0f + 12.0f * std::log2 (frequency / 440.0f);
            pushHistory (midi);
            const float m = median3();

            if (! hasPitch || std::abs (m - centre) > 1.5f)
                centre = m;
            else
                centre += centreCoef * (m - centre);

            hasPitch = true;
            unvoicedHops = 0;

            const float qIn = m + humanize * (centre - m);
            const int q = quantise (qIn);
            const float out = (float) q + humanize * (m - centre);

            target = std::clamp (out - m, -12.0f, 12.0f);
            detectedMidi = m;
            targetMidi = (float) q;
        }
        else if (++unvoicedHops > holdHops && hasPitch)
        {
            hasPitch = false;
            target = 0.0f;
            lastNote = -1;
            histCount = 0;
            detectedMidi = -1.0f;
            targetMidi = -1.0f;
        }
    }

    // Per-sample smoothed correction in semitones.
    float nextShift() noexcept
    {
        shift = smoothCoef * shift + (1.0f - smoothCoef) * target;
        return shift;
    }

    float getDetectedMidi() const noexcept { return detectedMidi; }
    float getTargetMidi() const noexcept { return targetMidi; }

private:
    void updateSmoothing (float ms) noexcept
    {
        retuneMs = ms;
        smoothCoef = ms <= 0.05f ? 0.0f : (float) std::exp (-1.0 / ((double) ms * 0.001 * sr));
    }

    void pushHistory (float v) noexcept
    {
        hist[2] = hist[1];
        hist[1] = hist[0];
        hist[0] = v;
        histCount = std::min (histCount + 1, 3);
    }

    float median3() const noexcept
    {
        if (histCount < 3)
            return hist[0];
        const float a = hist[0], b = hist[1], c = hist[2];
        return std::max (std::min (a, b), std::min (std::max (a, b), c));
    }

    bool isAllowed (int note) const noexcept
    {
        static constexpr bool masks[NumScales][12] = {
            { true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true  }, // Chromatic
            { true,  false, true,  false, true,  true,  false, true,  false, true,  false, true  }, // Major
            { true,  false, true,  true,  false, true,  false, true,  true,  false, true,  false }, // Natural minor
            { true,  false, true,  true,  false, true,  false, true,  true,  false, false, true  }, // Harmonic minor
            { true,  false, true,  false, true,  false, false, true,  false, true,  false, false }  // Major pentatonic
        };
        const int pc = (((note - key) % 12) + 12) % 12;
        return masks[scale][pc];
    }

    int quantise (float m) noexcept
    {
        const int base = (int) std::floor (m);
        int best = base;
        float bestDist = 1.0e9f;

        for (int n = base - 6; n <= base + 7; ++n)
        {
            if (! isAllowed (n))
                continue;
            const float d = std::abs ((float) n - m);
            if (d < bestDist)
            {
                bestDist = d;
                best = n;
            }
        }

        // Hysteresis: stay on the previous note until another one is clearly closer (stops boundary flicker)
        if (lastNote >= 0 && isAllowed (lastNote) && std::abs (m - (float) lastNote) <= bestDist + 0.12f)
            best = lastNote;

        lastNote = best;
        return best;
    }

    double sr = 48000.0;
    float centreCoef = 0.0165f;
    int holdHops = 30;

    int key = 0, scale = 0;
    float humanize = 0.15f;
    float retuneMs = 12.0f;
    float smoothCoef = 0.0f;

    float shift = 0.0f, target = 0.0f, centre = 0.0f;
    bool hasPitch = false;
    int unvoicedHops = 0;
    int lastNote = -1;

    float hist[3] { 0.0f, 0.0f, 0.0f };
    int histCount = 0;

    float detectedMidi = -1.0f, targetMidi = -1.0f;
};
} // namespace dsp
