#pragma once
// Flavor of the plugin "tmbr C": concept C, formant membrane.
// Included only via Flavor.h.

#include "tmbr/MembraneEngine.h"
#include "tmbr/MembraneParameters.h"

namespace tmbr::plugin::flavor
{
using Engine = core::MembraneEngine;
using CoreParams = core::MembraneParams;
using ParamId = core::MembraneParamId;
inline constexpr const core::ParamSpec* kSpecs = core::kMembraneParamSpecs;
inline constexpr int kNumMain = static_cast<int> (ParamId::Count);
inline constexpr const char* kStateTag = "tmbrCState";
inline constexpr const char* kBandLabel = "MEMBRANE"; // band shown in the display
inline constexpr bool kShowsSeam = false;

inline CoreParams makeParams (const std::array<float, kNumMain>& v, bool bypass, bool limiter, core::Tap tap)
{
    CoreParams p;
    p.mass = v[static_cast<size_t> (ParamId::Mass)];
    p.tension = v[static_cast<size_t> (ParamId::Tension)];
    p.damp = v[static_cast<size_t> (ParamId::Damp)];
    p.drive = v[static_cast<size_t> (ParamId::Drive)];
    p.depth = v[static_cast<size_t> (ParamId::Depth)];
    p.tilt = v[static_cast<size_t> (ParamId::Tilt)];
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
        case ParamId::Mass:
        case ParamId::Tension:
        case ParamId::Damp:
        case ParamId::Drive:
        case ParamId::Mix: return juce::String (juce::roundToInt (v)) + " %";
        case ParamId::Depth: return (v > 0.5f ? "+" : "") + juce::String (juce::roundToInt (v)) + " %";
        case ParamId::Tilt: return (v > 0.005f ? "+" : "") + juce::String (v, 2) + " oct";
        case ParamId::Count:
        default: return juce::String (v);
    }
}

// Tooltips are explanations, so they are in German like the docs.
inline juce::String tooltip (int index)
{
    switch (static_cast<ParamId> (index))
    {
        case ParamId::Mass: return juce::String::fromUTF8 ("Trägheit der Membran: wie langsam die Klangfarbe der Stimme folgt. Viel Masse = Vokale gleiten verspätet ineinander.");
        case ParamId::Tension: return juce::String::fromUTF8 ("Kopplung benachbarter Frequenzbänder. Hoch = Formantbewegungen laufen als Welle die Frequenzachse entlang und verwischen die Kontur.");
        case ParamId::Damp: return juce::String::fromUTF8 ("Reibung. Wenig = die Klangfarbe schießt über und schwingt nach (Wabern). Viel = reines Verschleppen.");
        case ParamId::Drive: return juce::String::fromUTF8 ("Nichtlineare Feder (große Sprünge reagieren heftiger) und chaotischer Eigenantrieb: Auch gehaltene Klänge bewegen sich.");
        case ParamId::Depth: return juce::String::fromUTF8 ("Wie stark die Membran die echte Klangfarbe ersetzt. 0 = neutral, 100 % = nur Membran, darüber übertrieben, negativ = Änderungen werden vorweggenommen und betont.");
        case ParamId::Tilt: return juce::String::fromUTF8 ("Verschiebt die Ruhelage der Membran entlang der Frequenzachse (in Oktaven): ein Formant-Versatz mit Trägheit.");
        case ParamId::Mix: return juce::String::fromUTF8 ("Trocken/Effekt. Der trockene Weg ist latenzkompensiert.");
        case ParamId::Count:
        default: return {};
    }
}

inline bool isBipolar (int index)
{
    const auto id = static_cast<ParamId> (index);
    return id == ParamId::Tilt;
}

// Factory presets. docs/LISTENING_GUIDE.md says what to listen for in each.
using Preset = PresetT<kNumMain>;
inline constexpr std::array<Preset, 12> kPresets { {
    //  name                     mass    tension damp    drive   depth    tilt    mix
    { "Init",                  { 45.0f,  30.0f,  30.0f,  0.0f,   100.0f,  0.0f,   100.0f } },
    // DEPTH 0: membrane computed but not applied. Null-test reference.
    { "Neutral (Depth 0)",     { 45.0f,  30.0f,  30.0f,  0.0f,   0.0f,    0.0f,   100.0f } },
    // Heavy, well damped: vowels glide late into each other, no wobble.
    { "Heavy Vowels",          { 75.0f,  10.0f,  70.0f,  0.0f,   100.0f,  0.0f,   100.0f } },
    // Little friction: every vowel change overshoots and rings out.
    { "Wobble",                { 45.0f,  0.0f,   0.0f,   0.0f,   100.0f,  0.0f,   100.0f } },
    // High tension: formant moves travel up and down the spectrum.
    { "Formant Waves",         { 35.0f,  85.0f,  15.0f,  0.0f,   100.0f,  0.0f,   100.0f } },
    // For drums: each hit sets the timbre ringing into the next one.
    { "Timbre Reverb",         { 60.0f,  20.0f,  10.0f,  0.0f,   120.0f,  0.0f,   100.0f } },
    // Negative depth: changes are anticipated and exaggerated.
    { "Anticipation",          { 50.0f,  20.0f,  40.0f,  0.0f,   -100.0f, 0.0f,   100.0f } },
    // Maximum tension, overdamped: a static blur of the formant contour.
    { "Blur",                  { 20.0f,  100.0f, 100.0f, 0.0f,   100.0f,  0.0f,   100.0f } },
    // Self-excitation: sustained pads and drones start to breathe.
    { "Breathing Pad",         { 55.0f,  40.0f,  20.0f,  60.0f,  100.0f,  0.0f,   100.0f } },
    // Formants lifted by 0.6 octaves, reached with inertia.
    { "Tilted Up",             { 30.0f,  20.0f,  60.0f,  0.0f,   100.0f,  0.6f,   100.0f } },
    // EXTREME: light, fully coupled, undamped, full drive and depth.
    { "EXTREME Rubber",        { 30.0f,  100.0f, 0.0f,   100.0f, 200.0f,  0.0f,   100.0f } },
    // EXTREME: very heavy, undamped, driven, shifted down.
    { "EXTREME Seasick",       { 90.0f,  60.0f,  0.0f,   100.0f, 200.0f,  -0.5f,  100.0f } },
} };
} // namespace tmbr::plugin::flavor
