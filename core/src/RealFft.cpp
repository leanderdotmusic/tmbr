#include "tmbr/RealFft.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
constexpr double kTwoPi = 6.283185307179586476925286766559;

bool isPowerOfTwo (int n) { return n > 0 && (n & (n - 1)) == 0; }
} // namespace

bool RealFft::prepare (int n)
{
    // n >= 4 so that the half-length complex FFT has at least 2 points.
    if (n < 4 || ! isPowerOfTwo (n))
        return false;

    n_ = n;
    m_ = n / 2;

    // Twiddle tables computed in double, stored as float: keeps the table
    // error at float rounding level even for large n.
    cosTable_.assign (static_cast<size_t> (m_ + 1), 0.0f);
    sinTable_.assign (static_cast<size_t> (m_ + 1), 0.0f);
    for (int k = 0; k <= m_; ++k)
    {
        cosTable_[static_cast<size_t> (k)] = static_cast<float> (std::cos (kTwoPi * k / n_));
        sinTable_[static_cast<size_t> (k)] = static_cast<float> (std::sin (kTwoPi * k / n_));
    }

    bitRev_.assign (static_cast<size_t> (m_), 0);
    int bits = 0;
    while ((1 << bits) < m_)
        ++bits;
    for (int i = 0; i < m_; ++i)
    {
        int r = 0;
        for (int b = 0; b < bits; ++b)
            if (i & (1 << b))
                r |= 1 << (bits - 1 - b);
        bitRev_[static_cast<size_t> (i)] = r;
    }

    work_.assign (static_cast<size_t> (2 * m_), 0.0f);
    return true;
}

void RealFft::complexFft (float* data, float sign) noexcept
{
    // Bit-reversal reordering.
    for (int i = 0; i < m_; ++i)
    {
        const int j = bitRev_[static_cast<size_t> (i)];
        if (j > i)
        {
            const float tr = data[2 * i], ti = data[2 * i + 1];
            data[2 * i] = data[2 * j];
            data[2 * i + 1] = data[2 * j + 1];
            data[2 * j] = tr;
            data[2 * j + 1] = ti;
        }
    }

    // Iterative radix-2 butterflies. Twiddle for stage length len at index k
    // is exp(sign * i * 2*pi * k / len) = table entry k * (n_ / len).
    for (int len = 2; len <= m_; len <<= 1)
    {
        const int half = len / 2;
        const int step = n_ / len;
        for (int start = 0; start < m_; start += len)
        {
            for (int k = 0; k < half; ++k)
            {
                const float wr = cosTable_[static_cast<size_t> (k * step)];
                const float wi = sign * sinTable_[static_cast<size_t> (k * step)];
                const int a = 2 * (start + k);
                const int b = 2 * (start + k + half);
                const float br = data[b] * wr - data[b + 1] * wi;
                const float bi = data[b] * wi + data[b + 1] * wr;
                data[b] = data[a] - br;
                data[b + 1] = data[a + 1] - bi;
                data[a] += br;
                data[a + 1] += bi;
            }
        }
    }
}

void RealFft::forward (const float* time, float* spectrum) noexcept
{
    // z[n] = x[2n] + i x[2n+1]: the real input viewed as m_ complex values.
    float* z = work_.data();
    for (int i = 0; i < 2 * m_; ++i)
        z[i] = time[i];
    complexFft (z, -1.0f);

    // Untangle: X[k] = E[k] + W^k O[k], with E/O the spectra of the even/odd
    // samples, recovered from Z[k] and conj(Z[m-k]).
    spectrum[0] = z[0] + z[1]; // X[0]   = E[0] + O[0]
    spectrum[1] = z[0] - z[1]; // X[m]   = E[0] - O[0]
    for (int k = 1; k < m_; ++k)
    {
        const float zr = z[2 * k], zi = z[2 * k + 1];
        const float cr = z[2 * (m_ - k)], ci = -z[2 * (m_ - k) + 1]; // conj(Z[m-k])
        const float er = 0.5f * (zr + cr), ei = 0.5f * (zi + ci);    // E[k]
        // O[k] = (Z[k] - conj(Z[m-k])) / (2i)
        const float dr = 0.5f * (zr - cr), di = 0.5f * (zi - ci);
        const float orr = di, oi = -dr;
        // W^k = exp(-i 2 pi k / n)
        const float wr = cosTable_[static_cast<size_t> (k)], wi = -sinTable_[static_cast<size_t> (k)];
        spectrum[2 * k] = er + (orr * wr - oi * wi);
        spectrum[2 * k + 1] = ei + (orr * wi + oi * wr);
    }
}

void RealFft::inverse (const float* spectrum, float* time) noexcept
{
    // Rebuild Z[k] = E[k] + i O[k] from X, then one inverse complex FFT.
    float* z = work_.data();
    const float x0 = spectrum[0], xm = spectrum[1];
    z[0] = 0.5f * (x0 + xm); // E[0]
    z[1] = 0.5f * (x0 - xm); // O[0]
    for (int k = 1; k < m_; ++k)
    {
        const float xr = spectrum[2 * k], xi = spectrum[2 * k + 1];
        const float cr = spectrum[2 * (m_ - k)], ci = -spectrum[2 * (m_ - k) + 1]; // conj(X[m-k])
        const float er = 0.5f * (xr + cr), ei = 0.5f * (xi + ci);                   // E[k]
        const float dr = 0.5f * (xr - cr), di = 0.5f * (xi - ci);
        // O[k] = (X[k] - conj(X[m-k])) / 2 * W^-k, W^-k = exp(+i 2 pi k / n)
        const float wr = cosTable_[static_cast<size_t> (k)], wi = sinTable_[static_cast<size_t> (k)];
        const float orr = dr * wr - di * wi, oi = dr * wi + di * wr;
        // Z[k] = E[k] + i O[k]
        z[2 * k] = er - oi;
        z[2 * k + 1] = ei + orr;
    }
    complexFft (z, +1.0f);

    // Complex IFFT of length m gives m*(even + i odd); total scale 1/n means
    // dividing by m here (the factor 2 is already in E/O above).
    const float scale = 1.0f / static_cast<float> (m_);
    for (int i = 0; i < 2 * m_; ++i)
        time[i] = z[i] * scale;
}

} // namespace tmbr::core
