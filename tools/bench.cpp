// tmbr_bench: CPU benchmark of the core engine.
//
// Part 1 (average load): per sample rate, time per hop (one spectral frame),
// time per sample and real-time load (% of one CPU core), mono.
// Part 2 (worst callback): a host calls the plugin once per buffer and the
// plugin must finish before the buffer is due. What matters there is the
// SLOWEST callback, not the average. Simulates a stereo plugin (two engines
// per callback) and prints the slowest callback against its deadline.
// These are DESKTOP numbers of the machine the tool runs on.

#include "../tests/TestSignals.h"
#include "tmbr/Engine.h"
#include "tmbr/MembraneEngine.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace
{
namespace ts = tmbr::test;
using Clock = std::chrono::steady_clock;

// All features active, per concept.
void configure (tmbr::core::Engine& e)
{
    tmbr::core::Params p;
    p.rotate = 0.3f;
    p.fold = 50.0f;
    p.drift = 50.0f;
    e.setParams (p);
}

void configure (tmbr::core::MembraneEngine& e)
{
    tmbr::core::MembraneParams p;
    p.tension = 60.0f;
    p.drive = 50.0f;
    p.tilt = 0.3f;
    e.setParams (p);
}

template <typename EngineType>
void averageLoad (const char* name)
{
    constexpr float kSeconds = 20.0f;
    constexpr int kBlock = 64;
    std::printf ("%s: average load (mono, block %d)\n", name, kBlock);
    std::printf ("%-8s %-6s %-14s %-14s %-12s\n", "rate", "fft", "us per hop", "ns per sample", "load %");
    for (float sr : { 44100.0f, 48000.0f, 88200.0f, 96000.0f })
    {
        const int n = static_cast<int> (kSeconds * sr);
        const auto in = ts::voice (n, sr);
        std::vector<float> out (in.size());
        EngineType e;
        configure (e);
        e.prepare (sr, kBlock);
        for (int pos = 0; pos + kBlock <= n / 10; pos += kBlock) // warm-up
            e.process (in.data() + pos, out.data() + pos, kBlock);
        e.reset();
        const auto t0 = Clock::now();
        for (int pos = 0; pos + kBlock <= n; pos += kBlock)
            e.process (in.data() + pos, out.data() + pos, kBlock);
        const double secs = std::chrono::duration<double> (Clock::now() - t0).count();
        const double hops = static_cast<double> (n) / e.hopSize();
        std::printf ("%-8.0f %-6d %-14.1f %-14.1f %-12.2f\n", sr, e.fftSize(), secs / hops * 1e6, secs / n * 1e9,
                     secs / kSeconds * 100.0);
    }
}

template <typename EngineType>
void worstCallback (const char* name)
{
    constexpr float kSeconds = 5.0f;
    std::printf ("\n%s: worst callback (stereo = 2 engines per callback)\n", name);
    std::printf ("%-8s %-7s %-12s %-12s %-12s %-10s\n", "rate", "buffer", "deadline us", "p99.9 us", "slowest us", "p99.9/budget");
    for (float sr : { 48000.0f, 96000.0f })
        for (int block : { 16, 32, 64, 128 })
        {
            const int n = static_cast<int> (kSeconds * sr);
            const auto in = ts::voice (n, sr);
            std::vector<float> outL (in.size()), outR (in.size());
            EngineType l, r;
            for (auto* e : { &l, &r })
            {
                configure (*e);
                e->prepare (sr, block);
            }
            std::vector<double> times;
            times.reserve (static_cast<size_t> (n / block));
            for (int pos = 0; pos + block <= n; pos += block)
            {
                const auto t0 = Clock::now();
                l.process (in.data() + pos, outL.data() + pos, block);
                r.process (in.data() + pos, outR.data() + pos, block);
                const double us = std::chrono::duration<double, std::micro> (Clock::now() - t0).count();
                if (pos > n / 10) // skip warm-up
                    times.push_back (us);
            }
            // The single slowest call is often an OS interruption of the
            // benchmark process itself; the 99.9th percentile shows what the
            // code does. Both are printed.
            std::sort (times.begin(), times.end());
            const double worst = times.back();
            const double p999 = times[static_cast<size_t> (0.999 * static_cast<double> (times.size() - 1))];
            const double deadline = block / static_cast<double> (sr) * 1e6;
            std::printf ("%-8.0f %-7d %-12.0f %-12.0f %-12.0f %-9.0f%%\n", sr, block, deadline, p999, worst, p999 / deadline * 100.0);
        }
}
} // namespace

int main()
{
    averageLoad<tmbr::core::Engine> ("Concept A (rotation)");
    worstCallback<tmbr::core::Engine> ("Concept A (rotation)");
    std::printf ("\n");
    averageLoad<tmbr::core::MembraneEngine> ("Concept C (membrane)");
    worstCallback<tmbr::core::MembraneEngine> ("Concept C (membrane)");
    return 0;
}
