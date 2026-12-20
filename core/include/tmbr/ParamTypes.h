#pragma once
// Types shared by all engines: parameter specification, listening taps and
// the parameters every engine has (mix, bypass, limiter, tap).

namespace tmbr::core
{

// How a normalised control position (0..1, e.g. a knob or pot) maps to the value.
enum class Scale
{
    Linear,
    Logarithmic // equal knob travel = equal ratio (used for frequencies)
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

// Listening taps ("Explain"). Compiled out on the Daisy (TMBR_ENABLE_EXPLAIN=0).
enum class Tap
{
    Output = 0, // normal output (dry/wet mixed)
    Wet,        // 100 % processed signal, ignores MIX
    Delta,      // processed minus dry: only what the effect changes
    EnvelopeIn, // input envelope, played on noise (what the analysis "sees")
    EnvelopeOut,// processed envelope, played on noise (the new timbre alone)
    Fine,       // fine structure only: input with its envelope removed
    Count
};

inline constexpr const char* kTapLabels[static_cast<int> (Tap::Count)] = { "OUT", "WET", "DELTA", "ENV IN", "ENV OUT", "FINE" };

} // namespace tmbr::core
