#include "tmbr/FormantMembrane.h"

#include "tmbr/Safety.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
constexpr float kTwoPi = 6.28318530717959f;

// Symplectic Euler is stable for an undamped oscillator while omega * dt < 2.
// 1.8 keeps a margin for the nonlinear spring changing within a step.
constexpr float kStabilityLimit = 1.8f;

// The free spring alone may use at most half of the stable omega^2, so some
// room is always left for tension (and for drive to stiffen the spring).
constexpr float kSpringShareOfLimit = 0.5f;

// Nonlinear spring: at a deviation of 12 dB and DRIVE 100 % the spring is
// twice as stiff. 12 dB is a typical formant jump between vowels.
constexpr float kDriveReferenceDb = 12.0f;

// Last line of defence: no band may stray more than 48 dB from its target
// (far beyond the +24/-36 dB gain clamp applied later anyway).
constexpr float kMaxDeviationDb = 48.0f;
} // namespace

float FormantMembrane::maxStableOmega (float dt) noexcept
{
    return dt > 0.0f ? kStabilityLimit / dt : 0.0f;
}

void FormantMembrane::step (const Bands& target, const MembraneSettings& s, float dt) noexcept
{
    if (! initialised_)
    {
        e_ = target; // start at rest: no jolt after reset
        v_.fill (0.0f);
        initialised_ = true;
    }
    if (! (dt > 0.0f))
        return;

    // --- stability clamp of the settings ---
    const float wMax = maxStableOmega (dt);
    const float wMax2 = wMax * wMax;
    float w0 = kTwoPi * (s.naturalHz > 0.0f ? s.naturalHz : 0.0f);
    const float w0Cap = std::sqrt (kSpringShareOfLimit) * wMax;
    w0 = w0 < w0Cap ? w0 : w0Cap;
    const float k0 = w0 * w0;
    float wt2 = s.waveRadPerSec > 0.0f ? s.waveRadPerSec * s.waveRadPerSec : 0.0f;
    const float wt2Cap = 0.25f * (wMax2 - k0); // dt^2 (k0 + 4 wt^2) <= limit^2
    wt2 = wt2 < wt2Cap ? wt2 : wt2Cap;
    const float kEffCap = wMax2 - 4.0f * wt2;  // drive may stiffen up to here
    const float zeta = s.dampingRatio > 0.0f ? s.dampingRatio : 0.0f;
    const float damping = 2.0f * zeta * w0;
    const float drive = s.drive < 0.0f ? 0.0f : (s.drive > 1.0f ? 1.0f : s.drive);
    const float vMax = kMaxDeviationDb * wMax;

    // --- one symplectic Euler step: velocities from the old positions ... ---
    for (int i = 0; i < kNumBands; ++i)
    {
        const float d = target[static_cast<size_t> (i)] - e_[static_cast<size_t> (i)];
        const float r = d / kDriveReferenceDb;
        float kEff = k0 * (1.0f + drive * r * r);
        kEff = kEff < kEffCap ? kEff : kEffCap;
        // Free ends: a missing neighbour counts as equal to the band itself.
        const float left = e_[static_cast<size_t> (i > 0 ? i - 1 : i)];
        const float right = e_[static_cast<size_t> (i < kNumBands - 1 ? i + 1 : i)];
        const float force = kEff * d + wt2 * (left - 2.0f * e_[static_cast<size_t> (i)] + right);
        // Implicit damping: v' = (v + dt*F) / (1 + dt*c). Never overshoots
        // into instability, however strong the damping.
        float v = (v_[static_cast<size_t> (i)] + dt * force) / (1.0f + dt * damping);
        v = v > vMax ? vMax : (v < -vMax ? -vMax : v);
        v_[static_cast<size_t> (i)] = v;
    }
    // --- ... then positions from the new velocities ---
    bool broken = false;
    for (int i = 0; i < kNumBands; ++i)
    {
        float e = e_[static_cast<size_t> (i)] + dt * v_[static_cast<size_t> (i)];
        const float x = target[static_cast<size_t> (i)];
        e = e > x + kMaxDeviationDb ? x + kMaxDeviationDb : (e < x - kMaxDeviationDb ? x - kMaxDeviationDb : e);
        if (! isFiniteFloat (e) || ! isFiniteFloat (v_[static_cast<size_t> (i)]))
            broken = true;
        e_[static_cast<size_t> (i)] = e;
    }
    if (broken)
    {
        // Cannot happen with the clamps above (NaN target is filtered by the
        // engine); if it does, restart at rest instead of spreading NaN.
        e_ = target;
        v_.fill (0.0f);
    }
}

} // namespace tmbr::core
