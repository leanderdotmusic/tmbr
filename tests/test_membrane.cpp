// Tests for concept C: the formant membrane (lattice alone) and the
// MembraneEngine (full signal path).

#include "Analysis.h"
#include "TestSignals.h"

#include "tmbr/FormantMembrane.h"
#include "tmbr/MembraneEngine.h"
#include "tmbr/Safety.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

using namespace tmbr::core;
namespace ts = tmbr::test;

namespace
{
constexpr float kSr = 48000.0f;
constexpr float kDt = 512.0f / 48000.0f; // one hop at 48 kHz

using Bands = FormantMembrane::Bands;

Bands flat (float v)
{
    Bands b;
    b.fill (v);
    return b;
}

// Step response of band 0 region: all bands jump from 0 to 12 dB.
struct StepResult
{
    float overshootDb;
    int stepsTo50;
};

StepResult stepResponse (const MembraneSettings& s)
{
    FormantMembrane m;
    m.step (flat (0.0f), s, kDt); // initialise at rest on 0 dB
    const auto target = flat (12.0f);
    float maxE = 0.0f;
    int to50 = -1;
    for (int i = 0; i < 2000; ++i)
    {
        m.step (target, s, kDt);
        const float e = m.position()[32];
        maxE = std::max (maxE, e);
        if (to50 < 0 && e >= 6.0f)
            to50 = i + 1;
    }
    return { maxE - 12.0f, to50 };
}

ts::Signal run (MembraneEngine& e, const ts::Signal& in, int block = 64)
{
    ts::Signal out (in.size(), -999.0f);
    for (size_t pos = 0; pos < in.size(); pos += static_cast<size_t> (block))
    {
        const int n = static_cast<int> (std::min<size_t> (static_cast<size_t> (block), in.size() - pos));
        e.process (in.data() + pos, out.data() + pos, n);
    }
    return out;
}

ts::Signal processWith (const MembraneParams& p, const ts::Signal& in, float sr = kSr, int block = 64)
{
    MembraneEngine e;
    e.setParams (p);
    REQUIRE (e.prepare (sr, 512));
    return run (e, in, block);
}

MembraneParams extremeParams()
{
    MembraneParams p;
    p.mass = 0.0f;
    p.tension = 100.0f;
    p.damp = 0.0f;
    p.drive = 100.0f;
    p.depth = 200.0f;
    p.tilt = 1.0f;
    return p;
}

ts::Signal segment (const ts::Signal& x, size_t from, size_t len)
{
    return ts::Signal (x.begin() + static_cast<long> (from), x.begin() + static_cast<long> (from + len));
}
} // namespace

// --- the lattice alone --------------------------------------------------------

TEST_CASE ("membrane: at rest on a constant target it stays exactly there")
{
    FormantMembrane m;
    Bands target;
    for (int i = 0; i < FormantMembrane::kNumBands; ++i)
        target[static_cast<size_t> (i)] = 10.0f * std::sin (0.3f * static_cast<float> (i));
    MembraneSettings s;
    s.waveRadPerSec = 0.0f; // tension would smooth the contour: tested separately
    for (int i = 0; i < 500; ++i)
        m.step (target, s, kDt);
    for (int i = 0; i < FormantMembrane::kNumBands; ++i)
        CHECK (m.position()[static_cast<size_t> (i)] == doctest::Approx (target[static_cast<size_t> (i)]).epsilon (1e-4));
}

TEST_CASE ("membrane: low damping overshoots and rings, high damping only lags")
{
    MembraneSettings s;
    s.naturalHz = 3.0f;
    s.dampingRatio = 0.05f;
    const auto ringing = stepResponse (s);
    CHECK (ringing.overshootDb > 6.0f); // > 50 % overshoot of a 12 dB jump

    s.dampingRatio = 2.0f;
    const auto lagging = stepResponse (s);
    CHECK (lagging.overshootDb < 0.01f);
    CHECK (lagging.stepsTo50 > ringing.stepsTo50);
}

TEST_CASE ("membrane: more mass (lower natural frequency) follows more slowly")
{
    MembraneSettings light, heavy;
    light.naturalHz = 8.0f;
    heavy.naturalHz = 0.5f;
    light.dampingRatio = heavy.dampingRatio = 1.0f;
    const int fast = stepResponse (light).stepsTo50;
    const int slow = stepResponse (heavy).stepsTo50;
    REQUIRE (fast > 0);
    REQUIRE (slow > 0);
    // Critically damped: time scales with 1 / natural frequency (16x here).
    CHECK (static_cast<double> (slow) / fast > 8.0);
}

TEST_CASE ("membrane: tension carries a disturbance to neighbouring bands")
{
    auto bumpAfter = [] (float wave) {
        FormantMembrane m;
        MembraneSettings s;
        s.naturalHz = 2.0f;
        s.dampingRatio = 0.2f;
        s.waveRadPerSec = wave;
        m.step (flat (0.0f), s, kDt);
        auto target = flat (0.0f);
        target[32] = 20.0f; // a formant appears at band 32
        float maxNeighbour = 0.0f;
        for (int i = 0; i < 100; ++i)
        {
            m.step (target, s, kDt);
            maxNeighbour = std::max (maxNeighbour, std::fabs (m.position()[40])); // 8 bands ~ 1.1 oct away
        }
        return maxNeighbour;
    };
    CHECK (bumpAfter (0.0f) < 1e-6f); // no coupling: neighbours don't move
    CHECK (bumpAfter (40.0f) > 0.5f); // coupled: the motion travels
}

TEST_CASE ("membrane: never explodes, whatever the settings")
{
    ts::Rng rng;
    for (float hz : { 0.0f, 1.0f, 50.0f, 1000.0f })
        for (float wave : { 0.0f, 60.0f, 1.0e6f })
            for (float zeta : { 0.0f, 0.03f, 50.0f })
            {
                FormantMembrane m;
                MembraneSettings s { hz, wave, zeta, 1.0f };
                float worst = 0.0f;
                for (int i = 0; i < 3000; ++i)
                {
                    Bands target;
                    for (auto& t : target)
                        t = 60.0f * rng.uniform(); // wild jumps, +-60 dB
                    m.step (target, s, kDt);
                    for (int b = 0; b < FormantMembrane::kNumBands; ++b)
                    {
                        const float e = m.position()[static_cast<size_t> (b)];
                        REQUIRE (isFiniteFloat (e));
                        worst = std::max (worst, std::fabs (e - target[static_cast<size_t> (b)]));
                    }
                }
                INFO ("hz " << hz << " wave " << wave << " zeta " << zeta);
                CHECK (worst <= 48.0f + 1e-3f);
            }
}

// --- the full engine ------------------------------------------------------------

TEST_CASE ("membrane engine: DEPTH 0 is neutral (delayed input)")
{
    const auto in = ts::voice (48000, kSr);
    MembraneParams p;
    p.depth = 0.0f;
    p.drive = 100.0f; // even with the membrane in motion
    MembraneEngine e;
    e.setParams (p);
    REQUIRE (e.prepare (kSr, 512));
    const auto out = run (e, in);
    const int d = e.latencySamples();
    double err = 0, ref = 0;
    for (size_t i = static_cast<size_t> (d); i < in.size(); ++i)
    {
        const double diff = out[i] - in[i - static_cast<size_t> (d)];
        err += diff * diff;
        ref += static_cast<double> (in[i - static_cast<size_t> (d)]) * in[i - static_cast<size_t> (d)];
    }
    CHECK (10.0 * std::log10 (err / ref + 1e-30) < -80.0);
}

TEST_CASE ("membrane engine: silence in gives silence out, also at extreme settings")
{
    const auto out = processWith (extremeParams(), ts::silence (48000));
    CHECK (ts::peak (out) == 0.0);
}

TEST_CASE ("membrane engine: hostile input never yields NaN or more than 0 dBFS")
{
    auto in = ts::drums (96000, kSr, 1.0f);
    in[1000] = std::numeric_limits<float>::quiet_NaN();
    in[2000] = std::numeric_limits<float>::infinity();
    in[3000] = 1e30f;
    const auto out = processWith (extremeParams(), in);
    CHECK (std::all_of (out.begin(), out.end(), [] (float x) { return isFiniteFloat (x) && std::fabs (x) <= 1.0f; }));
}

TEST_CASE ("membrane engine: level stays bounded without the limiter")
{
    auto p = extremeParams();
    p.limiter = false;
    for (const auto& in : { ts::voice (96000, kSr), ts::drums (96000, kSr), ts::whiteNoise (96000, 0.3f) })
    {
        const auto out = processWith (p, in);
        const double gainDb = ts::toDb (ts::rms (out, 8192)) - ts::toDb (ts::rms (in));
        CHECK (gainDb < 12.0);
        CHECK (gainDb > -24.0);
    }
}

TEST_CASE ("membrane engine: pitch is preserved")
{
    ts::VoiceOptions vo;
    vo.vibratoHz = 0.0f;
    vo.consonants = false;
    const auto in = ts::voice (96000, kSr, vo);
    for (auto p : { MembraneParams {}, extremeParams() })
    {
        p.drive = std::min (p.drive, 50.0f);
        const auto out = processWith (p, in);
        const double f = ts::pitchAutocorr (out, 24000, 16384, kSr);
        CHECK (f == doctest::Approx (140.0).epsilon (0.02));
    }
}

TEST_CASE ("membrane engine: TILT shifts the envelope (+1 octave)")
{
    const auto in = ts::shapedNoise (192000, 500.0f, 0.5f, 20.0f, kSr);
    MembraneParams p;
    p.tension = 0.0f; // no blur of the contour
    p.tilt = 1.0f;
    const double peakIn = ts::longTermSpectrum (in, kSr).peakHz (150, 6000);
    const double peakOut = ts::longTermSpectrum (processWith (p, in), kSr, 4096, 16384).peakHz (150, 6000);
    CHECK (peakOut / peakIn == doctest::Approx (2.0).epsilon (0.1));
}

TEST_CASE ("membrane engine: the timbre remembers the previous sound (inertia)")
{
    // 1 s of a 500 Hz formant, then 1 s of a 2.5 kHz formant. Right after
    // the switch, a heavy membrane still holds the 500 Hz shape; a light,
    // damped one has (mostly) moved on.
    const int half = 48000;
    auto in = ts::shapedNoise (half, 500.0f, 0.4f, 20.0f, kSr);
    const auto b = ts::shapedNoise (half, 2500.0f, 0.4f, 20.0f, kSr, 0.05f);
    in.insert (in.end(), b.begin(), b.end());

    auto memoryDb = [&] (float mass, float damp) {
        MembraneParams p;
        p.mass = mass;
        p.damp = damp;
        p.tension = 0.0f;
        MembraneEngine e;
        e.setParams (p);
        REQUIRE (e.prepare (kSr, 512));
        const auto out = run (e, in);
        // 50..250 ms after the switch (output aligned by the latency).
        const size_t from = static_cast<size_t> (half + static_cast<int> (0.05f * kSr));
        const size_t len = static_cast<size_t> (0.2f * kSr);
        const auto sIn = ts::longTermSpectrum (segment (in, from, len), kSr, 2048);
        const auto sOut = ts::longTermSpectrum (segment (out, from + static_cast<size_t> (e.latencySamples()), len), kSr, 2048);
        // How much more 500 Hz (relative to 2.5 kHz) the output has than the input.
        return (sOut.bandDb (400, 630) - sOut.bandDb (2000, 3150)) - (sIn.bandDb (400, 630) - sIn.bandDb (2000, 3150));
    };
    const double heavy = memoryDb (85.0f, 60.0f);
    const double light = memoryDb (0.0f, 100.0f);
    INFO ("heavy " << heavy << " dB, light " << light << " dB");
    CHECK (heavy > 10.0);
    CHECK (light < heavy - 6.0);
}

TEST_CASE ("membrane engine: deterministic and independent of the block size")
{
    const auto in = ts::drums (48000, kSr);
    const auto p = extremeParams();
    const auto a = processWith (p, in, kSr, 1);
    const auto b = processWith (p, in, kSr, 37);
    const auto c = processWith (p, in, kSr, 4096); // larger than announced
    CHECK (a == b);
    CHECK (a == c);
}

TEST_CASE ("membrane engine: a small host buffer never carries a whole frame")
{
    for (float sr : { 44100.0f, 96000.0f })
    {
        MembraneEngine e;
        e.setParams (extremeParams());
        REQUIRE (e.prepare (sr, 32));
        const auto in = ts::voice (static_cast<int> (sr), sr);
        run (e, in, 32);
        CHECK (e.maxSlicesPerCall() <= 2); // ~1 FFT per slice, 15 per frame
    }
}
