#pragma once
// Measurement helpers for the tests: pitch tracker, long-term spectrum,
// levels. Deliberately simple and readable; double precision (test code).

#include "TestSignals.h"
#include "tmbr/RealFft.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace tmbr::test
{

inline double rms (const std::vector<float>& v, size_t begin = 0, size_t end = 0)
{
    if (end == 0 || end > v.size())
        end = v.size();
    double s = 0;
    for (size_t i = begin; i < end; ++i)
        s += static_cast<double> (v[i]) * v[i];
    return end > begin ? std::sqrt (s / static_cast<double> (end - begin)) : 0.0;
}

inline double peak (const std::vector<float>& v)
{
    double p = 0;
    for (float x : v)
        p = std::max (p, static_cast<double> (std::fabs (x)));
    return p;
}

inline double toDb (double x) { return 20.0 * std::log10 (std::max (x, 1e-30)); }

// Autocorrelation pitch tracker on a segment: returns f0 in Hz (0 if none).
// Searches 60..600 Hz, normalised autocorrelation, parabolic refinement.
inline double pitchAutocorr (const std::vector<float>& x, size_t start, size_t len, double sr)
{
    const int minLag = static_cast<int> (sr / 600.0), maxLag = static_cast<int> (sr / 60.0);
    double best = 0;
    int bestLag = 0;
    std::vector<double> r (static_cast<size_t> (maxLag + 2), 0.0);
    for (int lag = minLag - 1; lag <= maxLag + 1; ++lag)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (size_t i = start; i + static_cast<size_t> (lag) < start + len && i + static_cast<size_t> (lag) < x.size(); ++i)
        {
            s += static_cast<double> (x[i]) * x[i + static_cast<size_t> (lag)];
            e1 += static_cast<double> (x[i]) * x[i];
            e2 += static_cast<double> (x[i + static_cast<size_t> (lag)]) * x[i + static_cast<size_t> (lag)];
        }
        r[static_cast<size_t> (lag)] = s / std::sqrt (e1 * e2 + 1e-30);
    }
    for (int lag = minLag; lag <= maxLag; ++lag)
        if (r[static_cast<size_t> (lag)] > best && r[static_cast<size_t> (lag)] >= r[static_cast<size_t> (lag - 1)]
            && r[static_cast<size_t> (lag)] >= r[static_cast<size_t> (lag + 1)])
        {
            best = r[static_cast<size_t> (lag)];
            bestLag = lag;
        }
    if (bestLag == 0)
        return 0.0;
    const double a = r[static_cast<size_t> (bestLag - 1)], b = r[static_cast<size_t> (bestLag)], c = r[static_cast<size_t> (bestLag + 1)];
    const double denom = a - 2 * b + c;
    const double shift = std::fabs (denom) > 1e-12 ? 0.5 * (a - c) / denom : 0.0;
    return sr / (bestLag + shift);
}

// Long-term average power spectrum (Hann, 50 % overlap), in dB per bin.
struct Spectrum
{
    std::vector<double> db; // size n/2+1
    double binHz = 0;

    // Mean dB over a band.
    double bandDb (double loHz, double hiHz) const
    {
        double s = 0;
        int cnt = 0;
        for (size_t k = 0; k < db.size(); ++k)
        {
            const double f = static_cast<double> (k) * binHz;
            if (f >= loHz && f <= hiHz)
            {
                s += std::pow (10.0, db[k] / 10.0);
                ++cnt;
            }
        }
        return cnt ? 10.0 * std::log10 (s / cnt + 1e-30) : -300.0;
    }

    // Frequency of the maximum after 1/6-octave smoothing, within a range.
    double peakHz (double loHz, double hiHz) const
    {
        double bestF = 0, best = -1e9;
        for (double f = loHz; f <= hiHz; f *= std::pow (2.0, 1.0 / 48.0))
        {
            const double v = bandDb (f * std::pow (2.0, -1.0 / 12.0), f * std::pow (2.0, 1.0 / 12.0));
            if (v > best)
            {
                best = v;
                bestF = f;
            }
        }
        return bestF;
    }
};

inline Spectrum longTermSpectrum (const std::vector<float>& x, double sr, int n = 4096, size_t skip = 0)
{
    core::RealFft fft;
    fft.prepare (n);
    std::vector<float> frame (static_cast<size_t> (n)), spec (static_cast<size_t> (n));
    std::vector<double> acc (static_cast<size_t> (n / 2 + 1), 0.0);
    int frames = 0;
    for (size_t start = skip; start + static_cast<size_t> (n) <= x.size(); start += static_cast<size_t> (n / 2))
    {
        for (int i = 0; i < n; ++i)
            frame[static_cast<size_t> (i)] = x[start + static_cast<size_t> (i)] * static_cast<float> (0.5 - 0.5 * std::cos (2 * kPiD * i / n));
        fft.forward (frame.data(), spec.data());
        acc[0] += spec[0] * spec[0];
        acc[static_cast<size_t> (n / 2)] += spec[1] * spec[1];
        for (int k = 1; k < n / 2; ++k)
            acc[static_cast<size_t> (k)] += spec[static_cast<size_t> (2 * k)] * spec[static_cast<size_t> (2 * k)]
                                         + spec[static_cast<size_t> (2 * k + 1)] * spec[static_cast<size_t> (2 * k + 1)];
        ++frames;
    }
    Spectrum s;
    s.binHz = sr / n;
    s.db.resize (acc.size());
    for (size_t k = 0; k < acc.size(); ++k)
        s.db[k] = 10.0 * std::log10 (acc[k] / std::max (frames, 1) + 1e-30);
    return s;
}

} // namespace tmbr::test
