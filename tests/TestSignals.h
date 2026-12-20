#pragma once
// Deterministic test signals generated in code (no audio files needed).
// Phase 1: basic signals. Phase 2 adds the synthetic voice (glottal pulse
// train with vibrato through vowel formant filters, fricative noise,
// consonant transients) and drum-like bursts.

#include <cmath>
#include <cstdint>
#include <vector>

namespace tmbr::test
{

inline constexpr float kPi = 3.14159265358979323846f;

inline std::vector<float> silence (int n) { return std::vector<float> (static_cast<size_t> (n), 0.0f); }

inline std::vector<float> sine (int n, float freqHz, float sampleRate, float amplitude = 0.5f)
{
    std::vector<float> v (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
        v[static_cast<size_t> (i)] = amplitude * std::sin (2.0f * kPi * freqHz * static_cast<float> (i) / sampleRate);
    return v;
}

inline std::vector<float> impulse (int n, int position = 0, float amplitude = 1.0f)
{
    auto v = silence (n);
    if (position >= 0 && position < n)
        v[static_cast<size_t> (position)] = amplitude;
    return v;
}

// White noise from a fixed-seed xorshift generator, so every test run sees
// exactly the same samples (reproducible failures).
inline std::vector<float> whiteNoise (int n, float amplitude = 0.5f, std::uint32_t seed = 0x1234567u)
{
    std::vector<float> v (static_cast<size_t> (n));
    std::uint32_t s = seed;
    for (int i = 0; i < n; ++i)
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        const float u = static_cast<float> (s) / 4294967295.0f; // 0..1
        v[static_cast<size_t> (i)] = amplitude * (2.0f * u - 1.0f);
    }
    return v;
}

// Exponential sine sweep from f0 to f1 over n samples.
inline std::vector<float> sweep (int n, float f0, float f1, float sampleRate, float amplitude = 0.5f)
{
    std::vector<float> v (static_cast<size_t> (n));
    const float T = static_cast<float> (n) / sampleRate;
    const float k = std::log (f1 / f0);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i) / sampleRate;
        const float phase = 2.0f * kPi * f0 * T / k * (std::exp (t / T * k) - 1.0f);
        v[static_cast<size_t> (i)] = amplitude * std::sin (phase);
    }
    return v;
}

} // namespace tmbr::test
