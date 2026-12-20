// Unit tests for tmbr::core::Engine (Phase 1: passthrough skeleton).
#include <doctest/doctest.h>

#include "TestSignals.h"
#include "tmbr/Engine.h"
#include "tmbr/Safety.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using tmbr::core::Engine;
namespace ts = tmbr::test;

namespace
{
constexpr float kSr = 48000.0f;
constexpr int kMaxBlock = 512;

// Feeds the signal through the engine in blocks of varying size, the way a
// host with irregular buffer sizes would (Ableton does this with automation).
std::vector<float> runVariableBlocks (Engine& e, const std::vector<float>& in)
{
    std::vector<float> out (in.size(), -999.0f);
    const int pattern[] = { 1, 17, 64, 512, 3, 128, 255, 2 };
    size_t pos = 0, p = 0;
    while (pos < in.size())
    {
        const int n = std::min<int> (pattern[p++ % 8], static_cast<int> (in.size() - pos));
        e.process (in.data() + pos, out.data() + pos, n);
        pos += static_cast<size_t> (n);
    }
    return out;
}

bool allFinite (const std::vector<float>& v)
{
    return std::all_of (v.begin(), v.end(), [] (float x) { return tmbr::core::isFiniteFloat (x); });
}
} // namespace

TEST_CASE ("prepare accepts sensible and rejects broken configurations")
{
    Engine e;
    CHECK (e.prepare (44100.0f, 512));
    CHECK (e.prepare (96000.0f, 1));
    CHECK_FALSE (e.prepare (0.0f, 512));
    CHECK_FALSE (e.prepare (-48000.0f, 512));
    CHECK_FALSE (e.prepare (std::numeric_limits<float>::quiet_NaN(), 512));
    CHECK_FALSE (e.prepare (48000.0f, 0));
    CHECK_FALSE (e.isPrepared());
}

TEST_CASE ("neutral passthrough reproduces the input exactly")
{
    Engine e;
    REQUIRE (e.prepare (kSr, kMaxBlock));
    for (const auto& in : { ts::sine (9000, 220.0f, kSr), ts::whiteNoise (9000), ts::impulse (9000, 100),
                            ts::sweep (9000, 20.0f, 20000.0f, kSr) })
    {
        const auto out = runVariableBlocks (e, in);
        CHECK (out == in);
    }
    CHECK (e.latencySamples() == 0);
}

TEST_CASE ("silence in gives silence out")
{
    Engine e;
    REQUIRE (e.prepare (kSr, kMaxBlock));
    const auto out = runVariableBlocks (e, ts::silence (4800));
    CHECK (std::all_of (out.begin(), out.end(), [] (float x) { return x == 0.0f; }));
}

TEST_CASE ("in-place processing works")
{
    Engine e;
    REQUIRE (e.prepare (kSr, kMaxBlock));
    auto buf = ts::sine (512, 1000.0f, kSr);
    const auto ref = buf;
    e.process (buf.data(), buf.data(), 512);
    CHECK (buf == ref);
}

TEST_CASE ("NaN and Inf in the input never reach the output")
{
    Engine e;
    REQUIRE (e.prepare (kSr, kMaxBlock));
    auto in = ts::sine (1000, 440.0f, kSr);
    in[10] = std::numeric_limits<float>::quiet_NaN();
    in[20] = std::numeric_limits<float>::infinity();
    in[30] = -std::numeric_limits<float>::infinity();
    const auto out = runVariableBlocks (e, in);
    CHECK (allFinite (out));
    CHECK (out[10] == 0.0f);
    CHECK (e.sanitizedSampleCount() == 3);
    e.reset();
    CHECK (e.sanitizedSampleCount() == 0);
}

TEST_CASE ("unprepared engine and oversized blocks output silence, not garbage")
{
    Engine e;
    std::vector<float> in (64, 0.5f), out (64, 1.0f);
    e.process (in.data(), out.data(), 64);
    CHECK (std::all_of (out.begin(), out.end(), [] (float x) { return x == 0.0f; }));

    REQUIRE (e.prepare (kSr, 32));
    std::fill (out.begin(), out.end(), 1.0f);
    e.process (in.data(), out.data(), 64); // larger than prepared max block
    CHECK (std::all_of (out.begin(), out.end(), [] (float x) { return x == 0.0f; }));

    e.process (in.data(), out.data(), 0); // zero-length block is a no-op
    e.process (nullptr, out.data(), 16);  // missing input -> silence
    CHECK (out[0] == 0.0f);
}

TEST_CASE ("sample rate change is deterministic")
{
    Engine a, b;
    REQUIRE (a.prepare (44100.0f, kMaxBlock));
    REQUIRE (a.prepare (kSr, kMaxBlock)); // re-prepare at a new rate
    REQUIRE (b.prepare (kSr, kMaxBlock)); // fresh instance at that rate
    const auto in = ts::whiteNoise (4096);
    CHECK (runVariableBlocks (a, in) == runVariableBlocks (b, in));
}
