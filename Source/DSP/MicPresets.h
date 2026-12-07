#pragma once

#include <array>

// One entry per mic preset. EDIT THESE NUMBERS to retune a preset.
struct MicPreset
{
    const char* name;
    float highPassHz;       // 4th-order Butterworth (minimum phase) high-pass on the detection sidechain
    float shelfFreqHz;      // high-shelf corner (de-air / de-harsh) on the detection sidechain
    float shelfGainDb;      // negative = damping above the corner
    float presenceFreqHz;   // presence peak centre on the detection sidechain
    float presenceGainDb;   // positive = presence lift
    float gateDb;           // default gate threshold
    float retuneMs;         // default retune speed
    float humanizePct;      // default humanize
    float yinThreshold;     // YIN absolute threshold (lower = tighter / stricter tracking)
};

inline constexpr std::array<MicPreset, 5> kMicPresets {{
    // name                                   HP     shelf@    dB    pres@   dB    gate  retune hum  yin
    { "Aston Origin + Focusrite",              85.0f, 8000.0f, -4.0f, 3000.0f, 0.0f, -42.0f, 12.0f, 15.0f, 0.15f },
    { "Default / Flat",                        50.0f, 8000.0f,  0.0f, 3000.0f, 0.0f, -48.0f, 20.0f, 20.0f, 0.15f },
    { "Bright Condenser (NT1/AT2020/C414)",    90.0f, 6000.0f, -8.0f, 3000.0f, 0.0f, -38.0f,  8.0f, 10.0f, 0.10f },
    { "Warm Dynamic (SM7B/SM58)",             100.0f, 8000.0f,  0.0f, 2800.0f, 4.0f, -45.0f, 15.0f, 20.0f, 0.15f },
    { "USB / Untreated Room",                 120.0f, 7000.0f, -3.0f, 3000.0f, 0.0f, -35.0f, 15.0f, 15.0f, 0.15f }
}};
