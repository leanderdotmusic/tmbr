#pragma once
// Parameter table of concept C ("formant medium"): the spectral envelope
// drives a mass-spring membrane. docs/PARAMETERS.md documents each entry,
// docs/DSP_NOTES.md the physics.

#include "tmbr/ParamTypes.h"

namespace tmbr::core
{

enum class MembraneParamId
{
    Mass = 0,
    Tension,
    Damp,
    Drive,
    Depth,
    Tilt,
    Mix,
    Count
};

// The six main parameters plus MIX. Order matches MembraneParamId.
inline constexpr ParamSpec kMembraneParamSpecs[static_cast<int> (MembraneParamId::Count)] = {
    // Inertia: how slowly the timbre follows. Mapped to the natural frequency
    // of each band's spring (12 Hz light .. 0.3 Hz heavy, logarithmic).
    { "mass", "MASS", "%", 0.0f, 100.0f, 45.0f, Scale::Linear },
    // Coupling between neighbouring bands: formant motion travels along the
    // frequency axis as a wave; high tension also blurs the contour.
    { "tension", "TENSION", "%", 0.0f, 100.0f, 30.0f, Scale::Linear },
    // Friction: low = ringing and overshoot, high = pure lag.
    { "damp", "DAMP", "%", 0.0f, 100.0f, 30.0f, Scale::Linear },
    // Nonlinear spring (big jumps react harder) plus chaotic self-excitation,
    // so static sounds move too.
    { "drive", "DRIVE", "%", 0.0f, 100.0f, 0.0f, Scale::Linear },
    // How much of the membrane replaces the real envelope. 0 = neutral,
    // 100 % = membrane only, > 100 % exaggerates, < 0 inverts the lag.
    { "depth", "DEPTH", "%", -100.0f, 200.0f, 100.0f, Scale::Linear },
    // Shifts the membrane's rest position along the log-frequency axis.
    { "tilt", "TILT", "oct", -1.0f, 1.0f, 0.0f, Scale::Linear },
    // Dry/wet balance (dry path is latency-compensated inside the core).
    { "mix", "MIX", "%", 0.0f, 100.0f, 100.0f, Scale::Linear },
};

inline constexpr const ParamSpec& spec (MembraneParamId id) { return kMembraneParamSpecs[static_cast<int> (id)]; }

struct MembraneParams
{
    float mass = spec (MembraneParamId::Mass).defaultValue;       // percent
    float tension = spec (MembraneParamId::Tension).defaultValue; // percent
    float damp = spec (MembraneParamId::Damp).defaultValue;       // percent
    float drive = spec (MembraneParamId::Drive).defaultValue;     // percent
    float depth = spec (MembraneParamId::Depth).defaultValue;     // percent
    float tilt = spec (MembraneParamId::Tilt).defaultValue;       // octaves
    float mix = spec (MembraneParamId::Mix).defaultValue;         // percent
    bool bypass = false;
    bool limiter = true;
    Tap tap = Tap::Output;
};

} // namespace tmbr::core
