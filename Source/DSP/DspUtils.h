#pragma once

#include <algorithm>
#include <cmath>

namespace dsp
{
constexpr double kPi = 3.14159265358979323846;

// RBJ biquad, transposed direct form II, double precision state.
// All filters used here are minimum-phase (no look-ahead, no added delay beyond the filter's own group delay).
class Biquad
{
public:
    void reset() noexcept { z1 = z2 = 0.0; }

    void setIdentity() noexcept
    {
        b0 = 1.0; b1 = b2 = a1 = a2 = 0.0;
    }

    void setHighPass (double sampleRate, double freq, double q) noexcept
    {
        const auto c = prepare (sampleRate, freq, q);
        set ((1.0 + c.cosw) * 0.5, -(1.0 + c.cosw), (1.0 + c.cosw) * 0.5,
             1.0 + c.alpha, -2.0 * c.cosw, 1.0 - c.alpha);
    }

    void setLowPass (double sampleRate, double freq, double q) noexcept
    {
        const auto c = prepare (sampleRate, freq, q);
        set ((1.0 - c.cosw) * 0.5, 1.0 - c.cosw, (1.0 - c.cosw) * 0.5,
             1.0 + c.alpha, -2.0 * c.cosw, 1.0 - c.alpha);
    }

    void setPeak (double sampleRate, double freq, double q, double gainDb) noexcept
    {
        const auto c = prepare (sampleRate, freq, q);
        const double A = std::pow (10.0, gainDb / 40.0);
        set (1.0 + c.alpha * A, -2.0 * c.cosw, 1.0 - c.alpha * A,
             1.0 + c.alpha / A, -2.0 * c.cosw, 1.0 - c.alpha / A);
    }

    // High shelf with shelf slope S = 1
    void setHighShelf (double sampleRate, double freq, double gainDb) noexcept
    {
        const auto c = prepare (sampleRate, freq, 0.7071);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double alpha = c.sinw * 0.5 * std::sqrt ((A + 1.0 / A) * (1.0 / 1.0 - 1.0) + 2.0);
        const double tsa = 2.0 * std::sqrt (A) * alpha;
        set (A * ((A + 1.0) + (A - 1.0) * c.cosw + tsa),
             -2.0 * A * ((A - 1.0) + (A + 1.0) * c.cosw),
             A * ((A + 1.0) + (A - 1.0) * c.cosw - tsa),
             (A + 1.0) - (A - 1.0) * c.cosw + tsa,
             2.0 * ((A - 1.0) - (A + 1.0) * c.cosw),
             (A + 1.0) - (A - 1.0) * c.cosw - tsa);
    }

    float process (float x) noexcept
    {
        const double in = (double) x;
        const double out = b0 * in + z1;
        z1 = b1 * in - a1 * out + z2;
        z2 = b2 * in - a2 * out;
        return (float) out;
    }

private:
    struct Common { double cosw, sinw, alpha; };

    static Common prepare (double sampleRate, double freq, double q) noexcept
    {
        freq = std::clamp (freq, 10.0, sampleRate * 0.45);
        const double w0 = 2.0 * kPi * freq / sampleRate;
        Common c;
        c.cosw = std::cos (w0);
        c.sinw = std::sin (w0);
        c.alpha = c.sinw / (2.0 * q);
        return c;
    }

    void set (double nb0, double nb1, double nb2, double a0, double na1, double na2) noexcept
    {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0;
        a1 = na1 / a0; a2 = na2 / a0;
    }

    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;
};

inline float smoothstep01 (float t) noexcept
{
    t = std::clamp (t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
} // namespace dsp
