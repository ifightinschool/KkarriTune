#pragma once

#include "DspUtils.h"
#include "MicPresets.h"

#include <cmath>

namespace dsp
{
// Time-domain YIN pitch detector with input conditioning and noise gate.
//
// Signal flow (sidechain only, the audio path is never filtered):
//   mono in -> 4th-order HPF (min-phase) -> high-shelf damping -> presence peak
//           -> gate level meter (RMS, hysteresis + hold)
//           -> 4th-order low-pass -> decimate to ~12 kHz -> 512-sample ring buffer -> YIN
//
// Decimating to ~12 kHz lets a 512-sample ring buffer (~42 ms) hold several periods of low male
// voices while keeping the YIN cost tiny. No look-ahead: only past samples are used.
class PitchDetector
{
public:
    static constexpr int kRingSize = 512;   // ring buffer length (decimated samples)
    static constexpr int kWindow   = 256;   // YIN integration window
    static constexpr int kHopTicks = 24;    // new estimate every 24 decimated samples (~2 ms)

    struct Result
    {
        bool  voiced = false;
        float frequency = 0.0f;
        float confidence = 0.0f;
    };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        decimation = std::max (1, (int) std::lround (sr / 12000.0));
        srDecimated = sr / (double) decimation;

        tauMin = std::max (2, (int) std::floor (srDecimated / 1000.0));
        tauMax = std::min (kRingSize - kWindow - 2, (int) std::floor (srDecimated / 60.0));

        const double lpFreq = std::min (2500.0, 0.4 * srDecimated);
        lp1.setLowPass (sr, lpFreq, 0.5412);
        lp2.setLowPass (sr, lpFreq, 1.3065);

        attackCoef  = 1.0 - std::exp (-1.0 / (0.003 * sr));
        releaseCoef = 1.0 - std::exp (-1.0 / (0.060 * sr));
        holdTicksMax = std::max (1, (int) std::lround (0.050 * srDecimated));

        hopSeconds = (double) kHopTicks / srDecimated;
        reset();
    }

    void reset()
    {
        hp1.reset(); hp2.reset(); shelf.reset(); presence.reset(); lp1.reset(); lp2.reset();
        for (auto& v : ring) v = 0.0f;
        writePos = 0;
        decimCount = 0;
        ticksSinceHop = 0;
        ticksFilled = 0;
        env = 0.0;
        gateOpen = false;
        holdCounter = 0;
        levelDb = -120.0f;
        result = {};
    }

    void setPreset (const MicPreset& p)
    {
        hp1.setHighPass (sr, p.highPassHz, 0.5412);
        hp2.setHighPass (sr, p.highPassHz, 1.3065);
        shelf.setHighShelf (sr, p.shelfFreqHz, p.shelfGainDb);
        presence.setPeak (sr, p.presenceFreqHz, 0.9, p.presenceGainDb);
        yinThreshold = p.yinThreshold;
    }

    void setGateThresholdDb (float db) noexcept { gateThresholdDb = db; }

    double getHopSeconds() const noexcept { return hopSeconds; }
    bool   isGateOpen() const noexcept { return gateOpen; }
    float  getLevelDb() const noexcept { return levelDb; }
    const Result& getResult() const noexcept { return result; }

    // Push one mono input sample. Returns true when a fresh pitch estimate is available via getResult().
    bool pushSample (float x) noexcept
    {
        float c = hp2.process (hp1.process (x));
        c = presence.process (shelf.process (c));

        const double e2 = (double) c * (double) c;
        env += (e2 > env ? attackCoef : releaseCoef) * (e2 - env);

        const float lp = lp2.process (lp1.process (c));

        if (++decimCount < decimation)
            return false;
        decimCount = 0;

        ring[(size_t) writePos] = lp;
        writePos = (writePos + 1) & (kRingSize - 1);
        ticksFilled = std::min (ticksFilled + 1, kRingSize);

        updateGate();

        if (++ticksSinceHop < kHopTicks)
            return false;
        ticksSinceHop = 0;

        if (ticksFilled < kRingSize || ! gateOpen)
        {
            result = {};
            return true;
        }

        runYin();
        return true;
    }

private:
    void updateGate() noexcept
    {
        levelDb = 10.0f * std::log10 ((float) env + 1.0e-12f);

        if (gateOpen)
        {
            if (levelDb < gateThresholdDb - 3.0f)
            {
                if (--holdCounter <= 0)
                    gateOpen = false;
            }
            else
            {
                holdCounter = holdTicksMax;
            }
        }
        else if (levelDb > gateThresholdDb)
        {
            gateOpen = true;
            holdCounter = holdTicksMax;
        }
    }

    void runYin() noexcept
    {
        for (int i = 0; i < kRingSize; ++i)
            lin[i] = ring[(size_t) ((writePos + i) & (kRingSize - 1))];

        // Difference function
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float s = 0.0f;
            const float* a = lin;
            const float* b = lin + tau;
            for (int j = 0; j < kWindow; ++j)
            {
                const float d = a[j] - b[j];
                s += d * d;
            }
            diff[tau] = s;
        }

        // Cumulative mean normalised difference
        cmnd[0] = 1.0f;
        float running = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            running += diff[tau];
            cmnd[tau] = running > 1.0e-12f ? diff[tau] * (float) tau / running : 1.0f;
        }

        // Absolute threshold: first dip below threshold, walk down to its local minimum
        int best = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (cmnd[tau] < yinThreshold)
            {
                while (tau + 1 < tauMax && cmnd[tau + 1] < cmnd[tau])
                    ++tau;
                best = tau;
                break;
            }
        }

        // Fallback: global minimum if reasonably periodic
        if (best < 0)
        {
            int minTau = tauMin;
            for (int tau = tauMin + 1; tau < tauMax; ++tau)
                if (cmnd[tau] < cmnd[minTau])
                    minTau = tau;
            if (cmnd[minTau] < yinThreshold + 0.10f)
                best = minTau;
        }

        if (best < 0)
        {
            result = {};
            return;
        }

        // Parabolic interpolation
        float tauF = (float) best;
        if (best > tauMin && best < tauMax)
        {
            const float a = cmnd[best - 1], b = cmnd[best], c = cmnd[best + 1];
            const float denom = a - 2.0f * b + c;
            if (std::abs (denom) > 1.0e-9f)
                tauF += std::clamp (0.5f * (a - c) / denom, -1.0f, 1.0f);
        }

        const float freq = (float) (srDecimated / (double) tauF);
        if (freq < 55.0f || freq > 1100.0f)
        {
            result = {};
            return;
        }

        result.voiced = true;
        result.frequency = freq;
        result.confidence = std::clamp (1.0f - cmnd[best], 0.0f, 1.0f);
    }

    double sr = 48000.0, srDecimated = 12000.0, hopSeconds = 0.002;
    int decimation = 4, tauMin = 12, tauMax = 200;

    Biquad hp1, hp2, shelf, presence, lp1, lp2;

    float ring[kRingSize] {};
    float lin[kRingSize] {};
    float diff[kRingSize] {};
    float cmnd[kRingSize] {};
    int writePos = 0, decimCount = 0, ticksSinceHop = 0, ticksFilled = 0;

    double env = 0.0, attackCoef = 0.01, releaseCoef = 0.001;
    float levelDb = -120.0f, gateThresholdDb = -42.0f;
    bool gateOpen = false;
    int holdCounter = 0, holdTicksMax = 600;

    float yinThreshold = 0.15f;
    Result result;
};
} // namespace dsp
