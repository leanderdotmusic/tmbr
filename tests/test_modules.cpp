// Unit tests for the individual DSP modules: envelope, ring warp, limiter, drift.
#include <doctest/doctest.h>

#include "TestSignals.h"
#include "tmbr/CepstralEnvelope.h"
#include "tmbr/FormantRing.h"
#include "tmbr/Modulation.h"
#include "tmbr/RealFft.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace tmbr::core;
namespace ts = tmbr::test;

namespace
{
constexpr float kSr = 48000.0f;
constexpr int kN = 2048;

// Envelope of one Hann-windowed frame of x starting at `start`.
std::vector<float> envelopeOf (const ts::Signal& x, size_t start, float detailMs, std::vector<float>* logMagOut = nullptr)
{
    RealFft fft;
    fft.prepare (kN);
    CepstralEnvelope env;
    env.prepare (fft);
    std::vector<float> frame (kN), spec (kN), logMag (kN / 2 + 1), logEnv (kN / 2 + 1);
    for (int i = 0; i < kN; ++i)
        frame[static_cast<size_t> (i)] = x[start + static_cast<size_t> (i)] * static_cast<float> (0.5 - 0.5 * std::cos (2 * ts::kPiD * i / kN));
    fft.forward (frame.data(), spec.data());
    env.analyse (spec.data(), static_cast<int> (detailMs * 0.001f * kSr), logMag.data(), logEnv.data());
    if (logMagOut)
        *logMagOut = logMag;
    return logEnv;
}

int argmaxInRange (const std::vector<float>& v, double loHz, double hiHz)
{
    const double binHz = kSr / kN;
    int best = static_cast<int> (loHz / binHz);
    for (int k = best; k <= static_cast<int> (hiHz / binHz); ++k)
        if (v[static_cast<size_t> (k)] > v[static_cast<size_t> (best)])
            best = k;
    return best;
}
} // namespace

TEST_CASE ("cepstral envelope finds a formant and ignores the harmonics")
{
    // Harmonic source (150 Hz) through one formant at 1200 Hz.
    ts::VoiceOptions o;
    o.vibratoHz = 0;
    o.consonants = false;
    auto src = ts::sine (kN * 4, 150.0f, kSr, 0.1f);
    for (int h = 2; h < 100; ++h)
    {
        const auto partial = ts::sine (kN * 4, 150.0f * static_cast<float> (h), kSr, 0.1f / static_cast<float> (h));
        for (size_t i = 0; i < src.size(); ++i)
            src[i] += partial[i];
    }
    const auto x = ts::resonate (src, 1200.0f, 150.0f, kSr);
    std::vector<float> logMag;
    const auto env = envelopeOf (x, kN * 2, 1.2f, &logMag);

    // Peak of the envelope near the formant.
    const double peakHz = argmaxInRange (env, 400, 4000) * kSr / kN;
    CHECK (peakHz == doctest::Approx (1200.0).epsilon (0.15));

    // Smoothness: between harmonics the raw spectrum dips deeply, the
    // envelope must not (its bin-to-bin variation is far smaller).
    double rawVar = 0, envVar = 0;
    for (int k = 20; k < 400; ++k)
    {
        rawVar += std::fabs (logMag[static_cast<size_t> (k + 1)] - logMag[static_cast<size_t> (k)]);
        envVar += std::fabs (env[static_cast<size_t> (k + 1)] - env[static_cast<size_t> (k)]);
    }
    CHECK (envVar < 0.1 * rawVar);
}

TEST_CASE ("formant ring: neutral settings give exactly unity gain")
{
    FormantRing ring;
    REQUIRE (ring.prepare (kN, kSr));
    std::vector<float> env (kN / 2 + 1), gain (kN / 2 + 1, 99.0f);
    for (size_t k = 0; k < env.size(); ++k)
        env[k] = std::sin (static_cast<float> (k) * 0.05f);

    for (float rot : { 0.0f, 1.0f, -1.0f })
    {
        RingSettings s;
        s.rotateTurns = rot;
        ring.computeLogGain (env.data(), s, gain.data());
        CHECK (std::all_of (gain.begin(), gain.end(), [] (float g) { return g == 0.0f; }));
    }
}

TEST_CASE ("formant ring: rotation moves a peak by rotate * span octaves")
{
    FormantRing ring;
    REQUIRE (ring.prepare (kN, kSr));
    const double binHz = kSr / kN;
    // Envelope with a single bump at 500 Hz (log-frequency Gaussian).
    std::vector<float> env (kN / 2 + 1), gain (kN / 2 + 1), out (kN / 2 + 1);
    for (size_t k = 1; k < env.size(); ++k)
    {
        const double oct = std::log2 (k * binHz / 500.0);
        env[k] = static_cast<float> (3.0 * std::exp (-oct * oct / (2 * 0.15 * 0.15)));
    }
    env[0] = env[1];

    RingSettings s;
    s.spanOctaves = 6.0f;
    s.lowHz = 100.0f;
    s.rotateTurns = 1.0f / 6.0f; // = +1 octave
    ring.computeLogGain (env.data(), s, gain.data());
    for (size_t k = 0; k < env.size(); ++k)
        out[k] = env[k] + gain[k];
    const double peakHz = argmaxInRange (out, 200, 8000) * binHz;
    CHECK (peakHz == doctest::Approx (1000.0).epsilon (0.05));

    s.rotateTurns = -1.0f / 6.0f; // = -1 octave
    ring.computeLogGain (env.data(), s, gain.data());
    for (size_t k = 0; k < env.size(); ++k)
        out[k] = env[k] + gain[k];
    CHECK (argmaxInRange (out, 150, 8000) * binHz == doctest::Approx (250.0).epsilon (0.08));
}

TEST_CASE ("formant ring: a peak near the top wraps around to the bottom")
{
    FormantRing ring;
    REQUIRE (ring.prepare (kN, kSr));
    const double binHz = kSr / kN;
    std::vector<float> env (kN / 2 + 1), gain (kN / 2 + 1), out (kN / 2 + 1);
    // Bump at 4000 Hz: ring 100..6400 Hz, u = log2(40)/6 = 0.887.
    for (size_t k = 1; k < env.size(); ++k)
    {
        const double oct = std::log2 (k * binHz / 4000.0);
        env[k] = static_cast<float> (3.0 * std::exp (-oct * oct / (2 * 0.15 * 0.15)));
    }
    RingSettings s;
    s.spanOctaves = 6.0f;
    s.lowHz = 100.0f;
    s.rotateTurns = 0.25f; // u -> 1.137 -> 0.137 -> 100 * 2^(0.82) = 177 Hz
    ring.computeLogGain (env.data(), s, gain.data());
    for (size_t k = 0; k < env.size(); ++k)
        out[k] = env[k] + gain[k];
    CHECK (argmaxInRange (out, 110, 1000) * binHz == doctest::Approx (177.0).epsilon (0.12));
    // ... and the original place is no longer a peak.
    CHECK (out[static_cast<size_t> (4000 / binHz)] < env[static_cast<size_t> (4000 / binHz)] - 1.0f);
}

TEST_CASE ("formant ring: gains stay inside the documented limits")
{
    FormantRing ring;
    REQUIRE (ring.prepare (kN, kSr));
    std::vector<float> env (kN / 2 + 1), gain (kN / 2 + 1);
    ts::Rng r;
    for (auto& e : env)
        e = 20.0f * r.uniform(); // absurdly jagged envelope (+-170 dB)
    RingSettings s;
    s.rotateTurns = 0.37f;
    s.fold = 3.0f;
    s.spanOctaves = 1.0f;
    s.lowHz = 300.0f;
    ring.computeLogGain (env.data(), s, gain.data());
    const float maxLn = kMaxGainDb * 0.1151293f + 1e-4f, minLn = kMinGainDb * 0.1151293f - 1e-4f;
    CHECK (std::all_of (gain.begin(), gain.end(), [&] (float g) { return g <= maxLn && g >= minLn && std::isfinite (g); }));
}

TEST_CASE ("safety limiter: transparent below the knee, never above the ceiling")
{
    CHECK (SafetyLimiter::process (0.5f) == 0.5f);
    CHECK (SafetyLimiter::process (-0.79f) == -0.79f);
    for (float x : { 0.9f, 1.0f, 2.0f, 100.0f, 1e30f })
    {
        CHECK (SafetyLimiter::process (x) <= 1.0f);
        CHECK (SafetyLimiter::process (-x) >= -1.0f);
        CHECK (SafetyLimiter::process (x) > 0.8f);
    }
    // Monotonic: louder in -> louder (or equal) out.
    float prev = 0.0f;
    for (float x = 0.0f; x < 3.0f; x += 0.01f)
    {
        CHECK (SafetyLimiter::process (x) >= prev);
        prev = SafetyLimiter::process (x);
    }
}

TEST_CASE ("Lorenz drift is deterministic, bounded and zero at amount 0")
{
    LorenzDrift a, b;
    a.reset();
    b.reset();
    float maxAbs = 0;
    for (int i = 0; i < 20000; ++i)
    {
        const float da = a.advance (0.01f, 1.0f);
        CHECK (da == b.advance (0.01f, 1.0f));
        maxAbs = std::max (maxAbs, std::fabs (da));
    }
    CHECK (maxAbs < 0.5f);
    CHECK (maxAbs > 0.1f); // it really moves
    CHECK (a.advance (0.01f, 0.0f) == 0.0f);
}
