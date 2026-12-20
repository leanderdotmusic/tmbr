#pragma once
// Small time-domain helpers: parameter smoother, Lorenz drift, safety limiter.
// Header-only because each is a few lines and is inlined in the hot loop.

#include "tmbr/Safety.h"

#include <cmath>

namespace tmbr::core
{

// One-pole smoother: value moves towards target with time constant tau.
// "Time constant" = time to cover ~63 % of the distance.
class OnePole
{
public:
    void setTimeConstant (float tauSeconds, float updateRateHz) noexcept
    {
        coeff_ = 1.0f - std::exp (-1.0f / (tauSeconds * updateRateHz));
    }
    void snap (float v) noexcept { value_ = target_ = v; }
    void setTarget (float t) noexcept { target_ = t; }
    float next() noexcept
    {
        value_ += coeff_ * (target_ - value_);
        // Snap when practically there, so neutral settings become exactly
        // neutral (and no denormals accumulate in the difference).
        if (std::fabs (target_ - value_) < kSnapEpsilon)
            value_ = target_;
        return value_;
    }
    float value() const noexcept { return value_; }
    float target() const noexcept { return target_; }

private:
    static constexpr float kSnapEpsilon = 1.0e-6f;
    float coeff_ = 1.0f;
    float value_ = 0.0f;
    float target_ = 0.0f;
};

// Chaotic slow motion from the Lorenz attractor (x component).
// WHY Lorenz instead of an LFO: it never repeats and switches irregularly
// between two "lobes", so the rotation wanders, dwells and jumps like a
// hand on a knob, not like a sine. Fully deterministic from reset(), so
// exports and freezes are reproducible.
class LorenzDrift
{
public:
    void reset() noexcept
    {
        x_ = 1.0f;
        y_ = 1.0f;
        z_ = 1.0f;
        // Run into the attractor first, so drift starts on a typical orbit
        // instead of a slow transient from the starting point.
        for (int i = 0; i < kWarmupSteps; ++i)
            step (kMaxStep);
    }

    // Advances by `seconds` of real time. amount: 0..1 (DRIFT knob).
    // Returns the rotation offset in turns.
    float advance (float seconds, float amount) noexcept
    {
        const float speed = kMinSpeed + (kMaxSpeed - kMinSpeed) * amount; // attractor time units / s
        float t = seconds * speed;
        while (t > 0.0f)
        {
            const float dt = t < kMaxStep ? t : kMaxStep;
            step (dt);
            t -= dt;
        }
        if (! isFiniteFloat (x_) || std::fabs (x_) > kStateLimit)
            reset(); // cannot happen with these constants; guard anyway
        return amount * kMaxDepthTurns * (x_ / kXRange);
    }

    // Current attractor position, normalised to about -1..+1 (x component).
    float position() const noexcept { return x_ / kXRange; }

private:
    void step (float dt) noexcept
    {
        const float dx = kSigma * (y_ - x_);
        const float dy = x_ * (kRho - z_) - y_;
        const float dz = x_ * y_ - kBeta * z_;
        x_ += dt * dx;
        y_ += dt * dy;
        z_ += dt * dz;
    }

    // Classic Lorenz parameters (chaotic regime).
    static constexpr float kSigma = 10.0f;
    static constexpr float kRho = 28.0f;
    static constexpr float kBeta = 8.0f / 3.0f;
    // Euler step limit; 0.005 keeps the integration stable and on the attractor.
    static constexpr float kMaxStep = 0.005f;
    static constexpr int kWarmupSteps = 2000;
    // x stays within about +-20 on the attractor.
    static constexpr float kXRange = 20.0f;
    static constexpr float kStateLimit = 1000.0f;
    // At DRIFT = 100 % the rotation wanders by up to ~+-0.35 turns
    // (about +-2 octaves on a 6-octave ring).
    static constexpr float kMaxDepthTurns = 0.35f;
    // Speed range: ~20 s per lobe change at minimum, ~1-2 s at maximum.
    static constexpr float kMinSpeed = 0.05f;
    static constexpr float kMaxSpeed = 0.65f;

    float x_ = 1.0f, y_ = 1.0f, z_ = 1.0f;
};

// Safety limiter: soft clipper. Transparent below the knee (about -1.9 dBFS),
// above it the signal is bent smoothly towards 0 dBFS and never exceeds it.
// Stateless: no pumping, no latency, fully deterministic.
struct SafetyLimiter
{
    static constexpr float kKnee = 0.8f;    // linear amplitude where bending starts
    static constexpr float kCeiling = 1.0f; // never exceeded

    static float process (float x) noexcept
    {
        const float a = std::fabs (x);
        if (a <= kKnee)
            return x;
        const float range = kCeiling - kKnee;
        const float y = kKnee + range * std::tanh ((a - kKnee) / range);
        return x < 0.0f ? -y : y;
    }
};

} // namespace tmbr::core
