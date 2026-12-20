// tmbr_bench: CPU benchmark of the core engine (mono, one instance).
//
// Prints, per sample rate: time per hop (one full spectral frame), time per
// sample, and real-time load (% of one CPU core). These are DESKTOP numbers.
// Daisy Seed numbers are measured on the hardware in Phase 4; the doc gives
// a rough extrapolation only.

#include "../tests/TestSignals.h"
#include "tmbr/Engine.h"

#include <chrono>
#include <cstdio>
#include <vector>

int main()
{
    namespace ts = tmbr::test;
    constexpr float kSeconds = 20.0f;
    constexpr int kBlock = 64; // small blocks = realistic worst case for overhead

    std::printf ("%-8s %-6s %-14s %-14s %-12s\n", "rate", "fft", "us per hop", "ns per sample", "load %");
    for (float sr : { 44100.0f, 48000.0f, 96000.0f })
    {
        const int n = static_cast<int> (kSeconds * sr);
        const auto in = ts::voice (n, sr);
        std::vector<float> out (in.size());

        tmbr::core::Params p;
        p.rotate = 0.3f;
        p.fold = 50.0f;
        p.drift = 50.0f; // all features active
        tmbr::core::Engine e;
        e.setParams (p);
        e.prepare (sr, kBlock);

        // Warm-up (caches, branch predictors), then measure.
        for (int pos = 0; pos + kBlock <= n / 10; pos += kBlock)
            e.process (in.data() + pos, out.data() + pos, kBlock);
        e.reset();

        const auto t0 = std::chrono::steady_clock::now();
        for (int pos = 0; pos + kBlock <= n; pos += kBlock)
            e.process (in.data() + pos, out.data() + pos, kBlock);
        const auto t1 = std::chrono::steady_clock::now();

        const double secs = std::chrono::duration<double> (t1 - t0).count();
        const double hops = static_cast<double> (n) / e.hopSize();
        std::printf ("%-8.0f %-6d %-14.1f %-14.1f %-12.2f\n", sr, e.fftSize(), secs / hops * 1e6, secs / n * 1e9,
                     secs / kSeconds * 100.0);
    }
    return 0;
}
