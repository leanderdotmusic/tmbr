#pragma once
// Flavor of the plugin "tmbr": concept A, formant rotation.
// Included only via Flavor.h.

#include "tmbr/Engine.h"
#include "tmbr/Parameters.h"

namespace tmbr::plugin::flavor
{
using Engine = core::Engine;
using CoreParams = core::Params;
using ParamId = core::ParamId;
inline constexpr const core::ParamSpec* kSpecs = core::kParamSpecs;
inline constexpr int kNumMain = static_cast<int> (ParamId::Count);
inline constexpr const char* kStateTag = "tmbrState";
inline constexpr const char* kBandLabel = "RING"; // band shown in the display
inline constexpr bool kShowsSeam = true;

inline CoreParams makeParams (const std::array<float, kNumMain>& v, bool bypass, bool limiter, core::Tap tap)
{
    CoreParams p;
    p.rotate = v[static_cast<size_t> (ParamId::Rotate)];
    p.span = v[static_cast<size_t> (ParamId::Span)];
    p.fold = v[static_cast<size_t> (ParamId::Fold)];
    p.drift = v[static_cast<size_t> (ParamId::Drift)];
    p.detail = v[static_cast<size_t> (ParamId::Detail)];
    p.low = v[static_cast<size_t> (ParamId::Low)];
    p.mix = v[static_cast<size_t> (ParamId::Mix)];
    p.bypass = bypass;
    p.limiter = limiter;
    p.tap = tap;
    return p;
}

inline juce::String formatValue (int index, float v)
{
    switch (static_cast<ParamId> (index))
    {
        case ParamId::Rotate: return (v > 0.0005f ? "+" : "") + juce::String (v, 3) + " turn";
        case ParamId::Span: return juce::String (v, 1) + " oct";
        case ParamId::Fold:
        case ParamId::Drift:
        case ParamId::Mix: return juce::String (juce::roundToInt (v)) + " %";
        case ParamId::Detail: return juce::String (v, 1) + " ms";
        case ParamId::Low: return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        case ParamId::Count:
        default: return juce::String (v);
    }
}

// Tooltips are explanations, so they are in German like the docs.
inline juce::String tooltip (int index)
{
    switch (static_cast<ParamId> (index))
    {
        case ParamId::Rotate: return juce::String::fromUTF8 ("Dreht die Klangfarbe um den Frequenz-Ring. Was oben hinausläuft, kommt unten wieder herein. ±1 Umdrehung = Original.");
        case ParamId::Span: return juce::String::fromUTF8 ("Umfang des Rings in Oktaven. Klein = enger Ring, schnelles Umlaufen.");
        case ParamId::Fold: return juce::String::fromUTF8 ("Biegt die Frequenzachse. Über ~33 % faltet sie sich: Formanten erscheinen doppelt.");
        case ParamId::Drift: return juce::String::fromUTF8 ("Chaotische Eigenbewegung der Rotation (Lorenz-Attraktor).");
        case ParamId::Detail: return juce::String::fromUTF8 ("Feinheit der Hüllkurve. Groß = scharfe Formanten, aber mehr Vorechos; über der Periodendauer der Stimme wird es metallisch.");
        case ParamId::Low: return juce::String::fromUTF8 ("Unterste Frequenz des Rings. Der Ring reicht bis LOW × 2^SPAN.");
        case ParamId::Mix: return juce::String::fromUTF8 ("Trocken/Effekt. Der trockene Weg ist latenzkompensiert.");
        case ParamId::Count:
        default: return {};
    }
}

inline bool isBipolar (int index) { return static_cast<ParamId> (index) == ParamId::Rotate; }

// Factory presets. Each one demonstrates one aspect of the formant ring;
// docs/LISTENING_GUIDE.md says what to listen for in each.
using Preset = PresetT<kNumMain>;
inline constexpr std::array<Preset, 10> kPresets { {
    //  name                       rotate  span   fold    drift   detail low     mix
    { "Init (neutral)",          { 0.0f,   6.0f,  0.0f,   0.0f,   2.5f,  100.0f, 100.0f } },
    // Small rotation: closest to a classic formant shift (honest reference).
    { "Small Turn",              { 0.08f,  6.0f,  0.0f,   0.0f,   2.5f,  100.0f, 100.0f } },
    // Half a turn: the voice turned inside out.
    { "Inside Out",              { 0.5f,   6.0f,  0.0f,   0.0f,   2.5f,  100.0f, 100.0f } },
    // The top of the ring (sibilance, air) wraps into the bass.
    { "Sibilant Bass",           { 0.12f,  7.0f,  0.0f,   0.0f,   2.5f,  60.0f,  100.0f } },
    // Folded axis: some formants appear twice.
    { "Two Mouths",              { 0.05f,  6.0f,  55.0f,  0.0f,   3.0f,  100.0f, 100.0f } },
    // Slow chaotic wandering of the rotation.
    { "Slow Drift",              { 0.1f,   6.0f,  0.0f,   35.0f,  2.5f,  100.0f, 100.0f } },
    // Narrow ring in the nasal/presence region.
    { "Tight Ring",              { 0.3f,   2.0f,  0.0f,   0.0f,   3.0f,  300.0f, 100.0f } },
    // For drums: cymbal energy becomes thump, kick gets a hiss attack.
    { "Cymbal Thump",            { 0.4f,   7.0f,  0.0f,   0.0f,   2.0f,  50.0f,  100.0f } },
    // EXTREME: tiny ring, full fold, full drift. Deliberately unstable timbre.
    { "EXTREME Shattered Ring",  { 0.37f,  1.5f,  100.0f, 100.0f, 6.0f,  400.0f, 100.0f } },
    // EXTREME: DETAIL far above the pitch period, so harmonics rotate too.
    // Metallic and pitchy on purpose.
    { "EXTREME Harmonic Spin",   { 0.25f,  5.0f,  0.0f,   20.0f,  8.0f,  150.0f, 100.0f } },
} };
} // namespace tmbr::plugin::flavor
