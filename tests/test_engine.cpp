// Unit tests for tmbr::core::Engine (formant rotation, Phase 2).
#include <doctest/doctest.h>

#include "Analysis.h"
#include "TestSignals.h"
#include "tmbr/Engine.h"
#include "tmbr/Safety.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using namespace tmbr::core;
namespace ts = tmbr::test;

namespace
{
constexpr float kSr = 48000.0f;
constexpr int kMaxBlock = 512;

// Feeds the signal in blocks of varying size, like a host with irregular
// buffers (Ableton does this around automation and loop points).
ts::Signal run (Engine& e, const ts::Signal& in, bool variableBlocks = true)
{
    ts::Signal out (in.size(), -999.0f);
    const int pattern[] = { 1, 17, 64, 512, 3, 128, 255, 2 };
    size_t pos = 0, p = 0;
    while (pos < in.size())
    {
        const int want = variableBlocks ? pattern[p++ % 8] : kMaxBlock;
        const int n = std::min<int> (want, static_cast<int> (in.size() - pos));
        e.process (in.data() + pos, out.data() + pos, n);
        pos += static_cast<size_t> (n);
    }
    return out;
}

ts::Signal processWith (const Params& p, const ts::Signal& in, float sr = kSr)
{
    Engine e;
    e.setParams (p);
    REQUIRE (e.prepare (sr, kMaxBlock));
    return run (e, in);
}

bool allFinite (const ts::Signal& v)
{
    return std::all_of (v.begin(), v.end(), [] (float x) { return isFiniteFloat (x); });
}

// Relative error (dB) between out (delayed by `delay`) and in.
double nullDepthDb (const ts::Signal& in, const ts::Signal& out, int delay)
{
    double err = 0, ref = 0;
    for (size_t i = static_cast<size_t> (delay); i < out.size(); ++i)
    {
        const double d = out[i] - in[i - static_cast<size_t> (delay)];
        err += d * d;
        ref += static_cast<double> (in[i - static_cast<size_t> (delay)]) * in[i - static_cast<size_t> (delay)];
    }
    return 10.0 * std::log10 (err / (ref + 1e-30) + 1e-30);
}

Params extremeParams()
{
    Params p;
    p.rotate = 0.43f;
    p.span = 1.0f;
    p.fold = 100.0f;
    p.drift = 100.0f;
    p.detail = 8.0f;
    p.low = 1000.0f;
    return p;
}
} // namespace

TEST_CASE ("FFT size keeps the window at ~43 ms for every sample rate")
{
    CHECK (Engine::fftSizeForSampleRate (44100.0f) == 2048);
    CHECK (Engine::fftSizeForSampleRate (48000.0f) == 2048);
    CHECK (Engine::fftSizeForSampleRate (88200.0f) == 4096);
    CHECK (Engine::fftSizeForSampleRate (96000.0f) == 4096);
    CHECK (Engine::fftSizeForSampleRate (192000.0f) == 8192);
}

TEST_CASE ("prepare accepts sensible and rejects broken configurations")
{
    Engine e;
    CHECK (e.prepare (44100.0f, 512));
    CHECK (e.prepare (96000.0f, 1));
    CHECK_FALSE (e.prepare (0.0f, 512));
    CHECK_FALSE (e.prepare (std::numeric_limits<float>::quiet_NaN(), 512));
    CHECK_FALSE (e.prepare (48000.0f, 0));
    CHECK_FALSE (e.isPrepared());
}

TEST_CASE ("reported latency is exact: an impulse comes out after latencySamples()")
{
    for (float sr : { 44100.0f, 48000.0f, 96000.0f })
    {
        Engine e;
        REQUIRE (e.prepare (sr, kMaxBlock));
        const auto out = run (e, ts::impulse (20000, 100));
        const auto peakIdx = static_cast<int> (std::max_element (out.begin(), out.end(), [] (float a, float b) { return std::fabs (a) < std::fabs (b); }) - out.begin());
        INFO ("sr = " << sr);
        CHECK (peakIdx == 100 + e.latencySamples());
    }
}

TEST_CASE ("neutral settings reproduce the input (delayed by the latency)")
{
    Engine e;
    REQUIRE (e.prepare (kSr, kMaxBlock));
    const int lat = e.latencySamples();
    for (const auto& in : { ts::voice (48000, kSr), ts::whiteNoise (48000), ts::sweep (48000, 20.0f, 20000.0f, kSr),
                            ts::drums (48000, kSr) })
    {
        e.reset();
        const auto out = run (e, in);
        // STFT reconstruction is exact up to float rounding: better than -80 dB.
        CHECK (nullDepthDb (in, out, lat) < -80.0);
    }
}

TEST_CASE ("silence in gives silence out, even with extreme settings")
{
    for (int tap = 0; tap < static_cast<int> (Tap::Count); ++tap)
    {
        auto p = extremeParams();
        p.tap = static_cast<Tap> (tap);
        const auto out = processWith (p, ts::silence (48000));
        INFO ("tap " << tap);
        CHECK (ts::peak (out) == 0.0);
    }
}

TEST_CASE ("never NaN/Inf, never above 0 dBFS with the limiter, for hostile input")
{
    auto in = ts::whiteNoise (48000, 4.0f); // +12 dB over full scale
    in[1000] = std::numeric_limits<float>::quiet_NaN();
    in[2000] = std::numeric_limits<float>::infinity();
    in[3000] = 1e30f;
    in[4000] = 1e-40f; // denormal
    for (int tap = 0; tap < static_cast<int> (Tap::Count); ++tap)
    {
        auto p = extremeParams();
        p.tap = static_cast<Tap> (tap);
        const auto out = processWith (p, in);
        INFO ("tap " << tap);
        CHECK (allFinite (out));
        CHECK (ts::peak (out) <= 1.0);
    }
}

TEST_CASE ("level stays bounded without the limiter (no level explosion)")
{
    const ts::Signal inputs[] = { ts::voice (96000, kSr), ts::drums (96000, kSr), ts::whiteNoise (96000, 0.2f),
                                  ts::sweep (96000, 30.0f, 18000.0f, kSr, 0.3f) };
    for (const auto& in : inputs)
    {
        auto p = extremeParams();
        p.limiter = false;
        const auto out = processWith (p, in);
        const double gainDb = ts::toDb (ts::rms (out, 4096)) - ts::toDb (ts::rms (in));
        CHECK (allFinite (out));
        CHECK (gainDb < 12.0);
        CHECK (gainDb > -24.0);
    }
}

TEST_CASE ("pitch is preserved while the timbre is rotated")
{
    ts::VoiceOptions o;
    o.f0 = 150.0f;
    o.vibratoHz = 0.0f;
    o.consonants = false;
    const auto in = ts::voice (96000, kSr, o);
    for (float rot : { 0.15f, 0.5f, -0.3f })
    {
        Params p;
        p.rotate = rot;
        const auto out = processWith (p, in);
        const double f0 = ts::pitchAutocorr (out, 30000, 8192, kSr);
        INFO ("rotate " << rot);
        CHECK (f0 == doctest::Approx (150.0).epsilon (0.02));
    }
}

TEST_CASE ("the envelope shifts measurably as claimed: +1/6 turn on a 6-octave ring = +1 octave")
{
    // Noise with an exactly known envelope bump (+20 dB at 500 Hz, sigma 0.5
    // octave). Broad on purpose: features narrower than the envelope
    // resolution (~1/DETAIL = 500 Hz) count as fine structure and stay put.
    const auto in = ts::shapedNoise (192000, 500.0f, 0.5f, 20.0f, kSr);
    const double peakIn = ts::longTermSpectrum (in, kSr).peakHz (150, 6000);
    REQUIRE (peakIn == doctest::Approx (500.0).epsilon (0.06));

    // DETAIL 4 ms (~250 Hz resolution) so the envelope captures the bump
    // well; at coarser settings part of the bump stays in place (documented).
    Params p;
    p.detail = 4.0f;
    p.span = 6.0f;
    p.low = 100.0f;
    p.rotate = 1.0f / 6.0f;
    const double up = ts::longTermSpectrum (processWith (p, in), kSr, 4096, 8192).peakHz (150, 6000);
    CHECK (up / peakIn == doctest::Approx (2.0).epsilon (0.08));

    p.rotate = -1.0f / 6.0f;
    const double down = ts::longTermSpectrum (processWith (p, in), kSr, 4096, 8192).peakHz (150, 6000);
    CHECK (down / peakIn == doctest::Approx (0.5).epsilon (0.08));

    p.rotate = 0.5f / 6.0f; // half an octave
    const double half = ts::longTermSpectrum (processWith (p, in), kSr, 4096, 8192).peakHz (150, 6000);
    CHECK (half / peakIn == doctest::Approx (1.4142).epsilon (0.1));
}

TEST_CASE ("high energy wraps around the ring into the low range")
{
    // Resonance at 4 kHz, ring 100..6400 Hz: rotating by 0.25 turns moves it
    // over the top of the ring to ~177 Hz.
    const auto in = ts::resonate (ts::whiteNoise (192000, 0.3f), 4000.0f, 300.0f, kSr);
    Params p;
    p.rotate = 0.25f;
    const auto out = processWith (p, in);
    const auto sIn = ts::longTermSpectrum (in, kSr);
    const auto sOut = ts::longTermSpectrum (out, kSr, 4096, 8192);
    // Relative to the overall level, the 150-210 Hz band gains a lot ...
    const double relIn = sIn.bandDb (150, 210) - sIn.bandDb (100, 8000);
    const double relOut = sOut.bandDb (150, 210) - sOut.bandDb (100, 8000);
    // (> 10 dB: the gain lifter limits the gain resolution to ~500 Hz, so a
    // 60 Hz wide target band cannot receive the full boost; measured 13.7 dB.)
    CHECK (relOut - relIn > 10.0);
    // ... and the original 4 kHz peak loses.
    CHECK (sOut.bandDb (3500, 4500) - sOut.bandDb (100, 8000) < sIn.bandDb (3500, 4500) - sIn.bandDb (100, 8000) - 6.0);
}

TEST_CASE ("MIX 0 and BYPASS give the exact, latency-aligned dry signal")
{
    const auto in = ts::voice (48000, kSr);
    Params p = extremeParams();
    p.mix = 0.0f;
    {
        Engine e;
        e.setParams (p);
        REQUIRE (e.prepare (kSr, kMaxBlock));
        CHECK (nullDepthDb (in, run (e, in), e.latencySamples()) < -200.0); // bit exact
    }
    p.mix = 100.0f;
    p.bypass = true;
    {
        Engine e;
        e.setParams (p);
        REQUIRE (e.prepare (kSr, kMaxBlock));
        CHECK (nullDepthDb (in, run (e, in), e.latencySamples()) < -200.0);
    }
}

TEST_CASE ("DELTA tap is silent at neutral settings")
{
    Params p;
    p.tap = Tap::Delta;
    const auto in = ts::voice (48000, kSr);
    const auto out = processWith (p, in);
    CHECK (ts::toDb (ts::rms (out, 4096)) - ts::toDb (ts::rms (in)) < -80.0);
}

TEST_CASE ("output is deterministic: block sizes, reset and re-prepare do not matter")
{
    const auto in = ts::drums (48000, kSr);
    auto p = extremeParams();
    p.limiter = false;

    Engine a;
    a.setParams (p);
    REQUIRE (a.prepare (kSr, kMaxBlock));
    const auto ref = run (a, in, false);
    CHECK (run (a, in, true) != ref); // state continues: not identical without reset ...
    a.reset();
    CHECK (run (a, in, true) == ref); // ... identical after reset, other block sizes

    Engine b;
    b.setParams (p);
    REQUIRE (b.prepare (44100.0f, kMaxBlock));
    REQUIRE (b.prepare (kSr, kMaxBlock)); // sample-rate change
    CHECK (run (b, in) == ref);
}

TEST_CASE ("blocks larger than announced in prepare() are processed, not silenced")
{
    // Some hosts send bigger blocks than announced. Silence there would be an
    // audible dropout; the engine works per sample, so it must not matter.
    const auto in = ts::voice (24000, kSr);
    auto p = extremeParams();
    Engine small, big;
    for (Engine* e : { &small, &big })
        e->setParams (p);
    REQUIRE (small.prepare (kSr, 32));
    REQUIRE (big.prepare (kSr, kMaxBlock));
    ts::Signal a (in.size()), b (in.size());
    small.process (in.data(), a.data(), static_cast<int> (in.size())); // 750 x the announced size
    for (size_t pos = 0; pos < in.size(); pos += 32)
        big.process (in.data() + pos, b.data() + pos, static_cast<int> (std::min<size_t> (32, in.size() - pos)));
    CHECK (a == b);
    CHECK (ts::rms (a) > 0.01);
}

TEST_CASE ("frame work is spread: a small host buffer never carries a whole frame")
{
    // The dropout bug of v0.2.0: all FFTs of a frame ran in one callback,
    // which at 96 kHz with 32-sample buffers exceeded the callback deadline.
    // Now a frame is cut into slices (~2 FFTs each) spread over half a hop.
    for (float sr : { 44100.0f, 48000.0f, 88200.0f, 96000.0f })
    {
        const auto in = ts::voice (static_cast<int> (sr), sr);
        Engine e;
        e.setParams (extremeParams());
        REQUIRE (e.prepare (sr, 32));
        ts::Signal out (in.size());
        for (size_t pos = 0; pos + 32 <= in.size(); pos += 32)
            e.process (in.data() + pos, out.data() + pos, 32);
        INFO ("sample rate " << sr);
        CHECK (e.maxSlicesPerCall() <= 1);
        // Whole-frame cost in the old design was 1 + 1 + 4 + 1 + 1 = 8 slices.
        CHECK (e.latencySamples() == e.fftSize() + e.hopSize());
    }
}

TEST_CASE ("parameter changes are smoothed (no hard steps in the output)")
{
    const auto in = ts::sine (48000, 220.0f, kSr, 0.3f);
    Engine e;
    REQUIRE (e.prepare (kSr, kMaxBlock));
    ts::Signal out (in.size());
    Params p;
    size_t processed = 0;
    for (size_t pos = 0; pos + 256 <= in.size(); pos += 256)
    {
        processed = pos + 256;
        // Jump MIX between 0 and 100 % every block: worst case.
        p.mix = ((pos / 256) % 2) ? 0.0f : 100.0f;
        p.rotate = ((pos / 256) % 2) ? 0.0f : 0.5f;
        e.setParams (p);
        e.process (in.data() + pos, out.data() + pos, 256);
    }
    double maxStep = 0;
    // Only the processed part: the tail beyond the last full block is zero.
    for (size_t i = 1; i < processed; ++i)
        maxStep = std::max (maxStep, static_cast<double> (std::fabs (out[i] - out[i - 1])));
    // A 220 Hz sine at 0.3 changes by at most 2*pi*220/48000*0.3 = 0.0086 per
    // sample; allow generous headroom for the rotated signal.
    CHECK (maxStep < 0.05);
}
