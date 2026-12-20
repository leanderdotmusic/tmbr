// RealFft against a naive DFT, and round-trip accuracy.
#include <doctest/doctest.h>

#include "TestSignals.h"
#include "tmbr/RealFft.h"

#include <algorithm>
#include <cmath>
#include <vector>

using tmbr::core::RealFft;

TEST_CASE ("RealFft rejects invalid sizes")
{
    RealFft f;
    CHECK_FALSE (f.prepare (0));
    CHECK_FALSE (f.prepare (2));
    CHECK_FALSE (f.prepare (1000));
    CHECK (f.prepare (4));
    CHECK (f.prepare (8192));
}

TEST_CASE ("RealFft forward matches a naive DFT (packed CMSIS layout)")
{
    for (int n : { 8, 64, 512 })
    {
        RealFft f;
        REQUIRE (f.prepare (n));
        const auto x = tmbr::test::whiteNoise (n, 1.0f, 777u + static_cast<unsigned> (n));
        std::vector<float> spec (static_cast<size_t> (n));
        f.forward (x.data(), spec.data());

        double maxErr = 0;
        for (int k = 0; k <= n / 2; ++k)
        {
            double re = 0, im = 0;
            for (int i = 0; i < n; ++i)
            {
                re += x[static_cast<size_t> (i)] * std::cos (2 * tmbr::test::kPiD * k * i / n);
                im -= x[static_cast<size_t> (i)] * std::sin (2 * tmbr::test::kPiD * k * i / n);
            }
            double gotRe, gotIm;
            if (k == 0)
                gotRe = spec[0], gotIm = 0;
            else if (k == n / 2)
                gotRe = spec[1], gotIm = 0;
            else
                gotRe = spec[static_cast<size_t> (2 * k)], gotIm = spec[static_cast<size_t> (2 * k + 1)];
            maxErr = std::max ({ maxErr, std::fabs (gotRe - re), std::fabs (gotIm - im) });
        }
        INFO ("n = " << n);
        CHECK (maxErr < 1e-3 * n); // float accuracy, relative to the spectrum scale
    }
}

TEST_CASE ("RealFft inverse(forward(x)) == x")
{
    for (int n : { 16, 2048, 8192 })
    {
        RealFft f;
        REQUIRE (f.prepare (n));
        const auto x = tmbr::test::whiteNoise (n, 1.0f);
        std::vector<float> spec (static_cast<size_t> (n)), back (static_cast<size_t> (n));
        f.forward (x.data(), spec.data());
        f.inverse (spec.data(), back.data());
        double maxErr = 0;
        for (size_t i = 0; i < x.size(); ++i)
            maxErr = std::max (maxErr, static_cast<double> (std::fabs (back[i] - x[i])));
        INFO ("n = " << n);
        CHECK (maxErr < 1e-5);
    }
}
