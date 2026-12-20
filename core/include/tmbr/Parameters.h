#pragma once
// Parameter definitions of the core: one table with range, unit, default and
// scaling. The plugin maps its host parameters onto this table; the Daisy
// build maps pots onto it. docs/PARAMETERS.md documents each entry.

namespace tmbr::core
{

// How a normalised control position (0..1, e.g. a knob or pot) maps to the value.
enum class Scale
{
    Linear,
    Logarithmic // equal knob travel = equal ratio (used for frequencies)
};

enum class ParamId
{
    Rotate = 0,
    Span,
    Fold,
    Drift,
    Detail,
    Low,
    Mix,
    Count
};

struct ParamSpec
{
    const char* id;    // stable identifier, used for saved state and automation
    const char* label; // short UI label (small capitals)
    const char* unit;
    float minValue;
    float maxValue;
    float defaultValue;
    Scale scale;
};

// The six main parameters plus MIX. Order matches ParamId.
// Ranges are explained in docs/PARAMETERS.md.
inline constexpr ParamSpec kParamSpecs[static_cast<int> (ParamId::Count)] = {
    // Rotation of the envelope around the frequency ring, in turns.
    // +-1 turn = back to the original timbre (the ring is periodic).
    { "rotate", "ROTATE", "turn", -1.0f, 1.0f, 0.0f, Scale::Linear },
    // Circumference of the ring in octaves. 1 octave = tight, chaotic wrap;
    // 8 octaves = almost the whole audible range.
    { "span", "SPAN", "oct", 1.0f, 8.0f, 6.0f, Scale::Linear },
    // Fold: 0 = rigid rotation; up to ~33 % the axis is bent (stretched in
    // one region, squeezed in another); above ~33 % it folds back on itself,
    // so some formants appear twice and others vanish.
    { "fold", "FOLD", "%", 0.0f, 100.0f, 0.0f, Scale::Linear },
    // Drift: chaotic self-motion of the rotation (Lorenz attractor).
    // 0 = static; higher = wider and faster wandering.
    { "drift", "DRIFT", "%", 0.0f, 100.0f, 0.0f, Scale::Linear },
    // Detail: cepstral lifter length in milliseconds = how fine the envelope
    // is. The envelope resolves features about 1/DETAIL wide (2.5 ms -> 400 Hz).
    // Whatever is narrower stays in the fine structure and does NOT rotate
    // (a "ghost" of the original formant remains). Small = broad, smooth
    // colour; large = sharp formants that rotate cleanly. Once DETAIL exceeds
    // the pitch period (1/f0: 2.5 ms at 400 Hz, 10 ms at 100 Hz) the harmonics
    // themselves count as "envelope" and get rotated too -> pitchy, metallic
    // artefacts (allowed as an extreme). Default 2.5 ms: safe up to ~400 Hz.
    { "detail", "DETAIL", "ms", 0.5f, 8.0f, 2.5f, Scale::Linear },
    // Lowest frequency of the ring. The ring spans LOW .. LOW * 2^SPAN.
    { "low", "LOW", "Hz", 40.0f, 1000.0f, 100.0f, Scale::Logarithmic },
    // Dry/wet balance (dry path is latency-compensated inside the core).
    { "mix", "MIX", "%", 0.0f, 100.0f, 100.0f, Scale::Linear },
};

inline constexpr const ParamSpec& spec (ParamId id) { return kParamSpecs[static_cast<int> (id)]; }

// Listening taps ("Explain"). Compiled out on the Daisy (TMBR_ENABLE_EXPLAIN=0).
enum class Tap
{
    Output = 0, // normal output (dry/wet mixed)
    Wet,        // 100 % processed signal, ignores MIX
    Delta,      // processed minus dry: only what the effect changes
    EnvelopeIn, // input envelope, played on noise (what the analysis "sees")
    EnvelopeOut,// rotated envelope, played on noise (the new timbre alone)
    Fine,       // fine structure only: input with its envelope removed
    Count
};

inline constexpr const char* kTapLabels[static_cast<int> (Tap::Count)] = { "OUT", "WET", "DELTA", "ENV IN", "ENV OUT", "FINE" };

struct Params
{
    float rotate = spec (ParamId::Rotate).defaultValue;
    float span = spec (ParamId::Span).defaultValue;
    float fold = spec (ParamId::Fold).defaultValue;     // percent
    float drift = spec (ParamId::Drift).defaultValue;   // percent
    float detail = spec (ParamId::Detail).defaultValue; // ms
    float low = spec (ParamId::Low).defaultValue;       // Hz
    float mix = spec (ParamId::Mix).defaultValue;       // percent
    bool bypass = false;
    bool limiter = true;
    Tap tap = Tap::Output;
};

} // namespace tmbr::core
