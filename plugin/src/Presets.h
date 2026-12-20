#pragma once
// Factory presets. Each one demonstrates one aspect of the formant ring;
// docs/LISTENING_GUIDE.md says what to listen for in each.

#include <array>

namespace tmbr::plugin
{

struct Preset
{
    const char* name;
    float rotate, span, fold, drift, detail, low, mix;
};

inline constexpr std::array<Preset, 10> kPresets { {
    //  name                     rotate  span  fold  drift detail  low    mix
    { "Init (neutral)",          0.0f,   6.0f, 0.0f,  0.0f, 2.5f, 100.0f, 100.0f },
    // Small rotation: closest to a classic formant shift (honest reference).
    { "Small Turn",              0.08f,  6.0f, 0.0f,  0.0f, 2.5f, 100.0f, 100.0f },
    // Half a turn: the voice turned inside out.
    { "Inside Out",              0.5f,   6.0f, 0.0f,  0.0f, 2.5f, 100.0f, 100.0f },
    // The top of the ring (sibilance, air) wraps into the bass.
    { "Sibilant Bass",           0.12f,  7.0f, 0.0f,  0.0f, 2.5f,  60.0f, 100.0f },
    // Folded axis: some formants appear twice.
    { "Two Mouths",              0.05f,  6.0f, 55.0f, 0.0f, 3.0f, 100.0f, 100.0f },
    // Slow chaotic wandering of the rotation.
    { "Slow Drift",              0.1f,   6.0f, 0.0f, 35.0f, 2.5f, 100.0f, 100.0f },
    // Narrow ring in the nasal/presence region.
    { "Tight Ring",              0.3f,   2.0f, 0.0f,  0.0f, 3.0f, 300.0f, 100.0f },
    // For drums: cymbal energy becomes thump, kick gets a hiss attack.
    { "Cymbal Thump",            0.4f,   7.0f, 0.0f,  0.0f, 2.0f,  50.0f, 100.0f },
    // EXTREME: tiny ring, full fold, full drift. Deliberately unstable timbre.
    { "EXTREME Shattered Ring",  0.37f,  1.5f, 100.0f, 100.0f, 6.0f, 400.0f, 100.0f },
    // EXTREME: DETAIL far above the pitch period, so harmonics rotate too.
    // Metallic and pitchy on purpose.
    { "EXTREME Harmonic Spin",   0.25f,  5.0f, 0.0f, 20.0f, 8.0f, 150.0f, 100.0f },
} };

} // namespace tmbr::plugin
