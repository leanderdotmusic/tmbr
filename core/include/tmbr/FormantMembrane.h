#pragma once
// Concept C core model: a 1-D mass-spring lattice that lives on the
// frequency axis of the spectral envelope.
//
// Each band i is a mass at position e_i (in dB). A spring pulls it towards
// the target x_i (the real envelope), elastic bands couple it to its
// neighbours, friction slows it down:
//
//   a_i = kEff_i * (x_i - e_i)                    spring to the real envelope
//       + w_t^2 * (e_{i-1} - 2 e_i + e_{i+1})     tension (neighbour coupling)
//       - 2 * zeta * w_0 * v_i                     damping
//   kEff_i = w_0^2 * (1 + drive * ((x_i - e_i) / 12 dB)^2)   nonlinear spring
//
// Integrated once per STFT hop with semi-implicit (symplectic) Euler; the
// damping term is treated implicitly, which makes it unconditionally stable.
// Spring and tension are limited so that dt * sqrt(kEff + 4 w_t^2) stays
// below 1.8 (explicit Euler would explode above 2). The state is clamped and
// NaN-checked as a last line of defence. docs/DSP_NOTES.md, "Formant-Membran".
//
// Mono, no allocation (fixed-size arrays), float only.

#include <array>

namespace tmbr::core
{

struct MembraneSettings
{
    float naturalHz = 2.0f;    // w_0 / 2 pi: how fast a band swings back (MASS)
    float waveRadPerSec = 0.0f;// w_t: neighbour coupling, ~ wave speed in bands/s (TENSION)
    float dampingRatio = 0.1f; // zeta: 1 = critically damped (DAMP)
    float drive = 0.0f;        // 0..1: nonlinear spring strength (DRIVE)
};

class FormantMembrane
{
public:
    static constexpr int kNumBands = 64;
    using Bands = std::array<float, kNumBands>;

    // Forget the state; the next step() starts at rest on its target.
    void reset() noexcept { initialised_ = false; }

    // One time step of dt seconds towards target (dB per band).
    void step (const Bands& target, const MembraneSettings& s, float dt) noexcept;

    const Bands& position() const noexcept { return e_; }
    const Bands& velocity() const noexcept { return v_; }

    // The effective limits after the stability clamp (for tests and docs).
    static float maxStableOmega (float dt) noexcept;

private:
    Bands e_ {};
    Bands v_ {};
    bool initialised_ = false;
};

} // namespace tmbr::core
