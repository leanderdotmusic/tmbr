#pragma once
// Deterministic test signals generated in code (no audio files needed).
// Shared by the unit tests and tools/render + tools/bench.

#include "tmbr/RealFft.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace tmbr::test
{

inline constexpr double kPiD = 3.14159265358979323846;
inline constexpr float kPi = 3.14159265358979323846f;
using Signal = std::vector<float>;

inline Signal silence (int n) { return Signal (static_cast<size_t> (n), 0.0f); }

inline Signal sine (int n, float freqHz, float sampleRate, float amplitude = 0.5f)
{
    Signal v (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
        v[static_cast<size_t> (i)] = amplitude * static_cast<float> (std::sin (2.0 * kPiD * freqHz * i / sampleRate));
    return v;
}

inline Signal impulse (int n, int position = 0, float amplitude = 1.0f)
{
    auto v = silence (n);
    if (position >= 0 && position < n)
        v[static_cast<size_t> (position)] = amplitude;
    return v;
}

// xorshift32: fixed seed -> every run sees the same samples.
struct Rng
{
    std::uint32_t s;
    explicit Rng (std::uint32_t seed = 0x1234567u) : s (seed) {}
    float uniform() // -1 .. 1
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return static_cast<float> (s) / 2147483648.0f - 1.0f;
    }
};

inline Signal whiteNoise (int n, float amplitude = 0.5f, std::uint32_t seed = 0x1234567u)
{
    Signal v (static_cast<size_t> (n));
    Rng r (seed);
    for (auto& x : v)
        x = amplitude * r.uniform();
    return v;
}

// Exponential sine sweep from f0 to f1 over n samples.
inline Signal sweep (int n, float f0, float f1, float sampleRate, float amplitude = 0.5f)
{
    Signal v (static_cast<size_t> (n));
    const double T = n / static_cast<double> (sampleRate);
    const double k = std::log (static_cast<double> (f1) / f0);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / static_cast<double> (sampleRate);
        v[static_cast<size_t> (i)] = amplitude * static_cast<float> (std::sin (2.0 * kPiD * f0 * T / k * (std::exp (t / T * k) - 1.0)));
    }
    return v;
}

// Two-pole resonator (Klatt formant synthesiser style), unity gain at DC.
struct Resonator
{
    double a = 1, b = 0, c = 0, y1 = 0, y2 = 0;
    void set (double freq, double bandwidth, double sr)
    {
        const double r = std::exp (-kPiD * bandwidth / sr);
        c = -r * r;
        b = 2.0 * r * std::cos (2.0 * kPiD * freq / sr);
        a = 1.0 - b - c;
    }
    double process (double x)
    {
        const double y = a * x + b * y1 + c * y2;
        y2 = y1;
        y1 = y;
        return y;
    }
};

// Applies one formant resonance to a signal (for "known envelope" tests).
inline Signal resonate (const Signal& in, float freq, float bandwidth, float sr)
{
    Resonator r;
    r.set (freq, bandwidth, sr);
    Signal out (in.size());
    for (size_t i = 0; i < in.size(); ++i)
        out[i] = static_cast<float> (r.process (in[i]));
    return out;
}

// White noise shaped in the frequency domain by an exactly known envelope:
// a bump of +peakDb, Gaussian on the log-frequency axis (sigma in octaves),
// centred at centreHz. Lets tests check envelope movement without the
// uncertainty of a filter's real shape.
inline Signal shapedNoise (int n, float centreHz, float sigmaOct, float peakDb, float sr, float level = 0.05f)
{
    int len = 1;
    while (len < n)
        len *= 2;
    auto x = whiteNoise (len, 1.0f, 0xc0ffeeu);
    core::RealFft fft;
    fft.prepare (len);
    Signal spec (static_cast<size_t> (len)), out (static_cast<size_t> (len));
    fft.forward (x.data(), spec.data());
    auto gainAt = [&] (int k) {
        const double f = std::max (1.0, k * static_cast<double> (sr) / len);
        const double o = std::log2 (f / centreHz);
        return std::pow (10.0, peakDb / 20.0 * std::exp (-o * o / (2.0 * sigmaOct * sigmaOct)));
    };
    spec[0] = 0.0f;
    spec[1] *= static_cast<float> (gainAt (len / 2));
    for (int k = 1; k < len / 2; ++k)
    {
        const auto g = static_cast<float> (gainAt (k));
        spec[static_cast<size_t> (2 * k)] *= g;
        spec[static_cast<size_t> (2 * k + 1)] *= g;
    }
    fft.inverse (spec.data(), out.data());
    out.resize (static_cast<size_t> (n));
    for (auto& v : out)
        v *= level;
    return out;
}

struct Vowel
{
    double f1, f2, f3;
};
// Formant frequencies of an adult male voice (Peterson & Barney 1952, rounded).
inline constexpr Vowel kVowelA { 730, 1090, 2440 };
inline constexpr Vowel kVowelE { 530, 1840, 2480 };
inline constexpr Vowel kVowelI { 270, 2290, 3010 };
inline constexpr Vowel kVowelO { 570, 840, 2410 };
inline constexpr Vowel kVowelU { 300, 870, 2240 };

struct VoiceOptions
{
    float f0 = 140.0f;          // fundamental, Hz
    float vibratoHz = 5.5f;     // 0 disables vibrato
    float vibratoDepth = 0.02f; // +-2 % pitch
    bool consonants = true;     // fricatives ("s") and plosive clicks ("t") between vowels
    float level = 0.3f;
};

// Synthetic voice substitute: glottal pulse train (additive, -6 dB/oct,
// band-limited) with vibrato, through a cascade of three formant resonators
// gliding through the vowels a-e-i-o-u, plus fricative noise and plosive
// transients between the vowels. Not a real voice, but it has the structure
// that matters for this effect: harmonics + formant envelope + noise + clicks.
inline Signal voice (int n, float sr, const VoiceOptions& o = {})
{
    const Vowel vowels[] = { kVowelA, kVowelE, kVowelI, kVowelO, kVowelU };
    const int vowelLen = static_cast<int> (0.45 * sr);
    const int glide = static_cast<int> (0.06 * sr);
    const int fricLen = static_cast<int> (0.12 * sr);
    Signal out (static_cast<size_t> (n));
    Resonator r1, r2, r3, sib;
    sib.set (6500, 2500, sr); // "s" band
    Rng rng (0xabcdefu);
    double phase = 0.0;
    double clickEnv = 0.0;

    for (int i = 0; i < n; ++i)
    {
        const int seg = (i / vowelLen) % 5;
        const int posInSeg = i % vowelLen;
        const Vowel& cur = vowels[seg];
        const Vowel& prev = vowels[(seg + 4) % 5];
        const double g = posInSeg < glide ? posInSeg / static_cast<double> (glide) : 1.0;
        if (i % 64 == 0) // update filters every 64 samples (cheap, smooth enough)
        {
            r1.set (prev.f1 + g * (cur.f1 - prev.f1), 80, sr);
            r2.set (prev.f2 + g * (cur.f2 - prev.f2), 90, sr);
            r3.set (prev.f3 + g * (cur.f3 - prev.f3), 120, sr);
        }

        const double t = i / static_cast<double> (sr);
        const double f = o.f0 * (1.0 + (o.vibratoHz > 0 ? o.vibratoDepth * std::sin (2.0 * kPiD * o.vibratoHz * t) : 0.0));
        phase += f / sr;
        phase -= std::floor (phase);
        double src = 0.0;
        const int harmonics = static_cast<int> (0.45 * sr / f);
        for (int h = 1; h <= harmonics; ++h)
            src += std::sin (2.0 * kPiD * h * phase) / h;

        // Voicing pauses for the consonant at the start of each segment.
        const bool fricative = o.consonants && posInSeg < fricLen && (seg % 2 == 0);
        const double voicing = fricative ? 0.0 : 1.0;
        double y = r3.process (r2.process (r1.process (src * voicing * 0.2)));

        if (fricative)
            y += 0.6 * sib.process (rng.uniform()) * std::sin (kPiD * posInSeg / fricLen);
        if (o.consonants && posInSeg == fricLen && (seg % 2 == 1))
            clickEnv = 1.0; // plosive "t"
        y += clickEnv * 0.8 * rng.uniform();
        clickEnv *= 0.995;

        out[static_cast<size_t> (i)] = static_cast<float> (o.level * y);
    }
    return out;
}

// Drum-like bursts: kick (falling sine), snare (noise + tone), hi-hat (bright noise).
inline Signal drums (int n, float sr, float level = 0.5f)
{
    Signal out (static_cast<size_t> (n), 0.0f);
    Rng rng (0x5eedu);
    const int beat = static_cast<int> (0.25 * sr);
    double kickPhase = 0;
    Resonator hat;
    hat.set (9000, 4000, sr);
    for (int i = 0; i < n; ++i)
    {
        const int b = i / beat, p = i % beat;
        const double t = p / static_cast<double> (sr);
        double y = 0.0;
        if (b % 4 == 0)
        {
            kickPhase += (45.0 + 80.0 * std::exp (-t * 30.0)) / sr;
            y += std::sin (2.0 * kPiD * kickPhase) * std::exp (-t * 8.0);
        }
        if (b % 4 == 2)
            y += (0.7 * rng.uniform() + 0.4 * std::sin (2.0 * kPiD * 190.0 * t)) * std::exp (-t * 18.0);
        y += 0.5 * hat.process (rng.uniform()) * std::exp (-t * 60.0);
        out[static_cast<size_t> (i)] = static_cast<float> (level * y);
    }
    return out;
}

} // namespace tmbr::test
