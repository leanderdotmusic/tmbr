#include "tmbr/CepstralEnvelope.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
// The lifter is not a hard cut: the last quarter of the kept coefficients is
// faded out with a half cosine. A hard cut would add ripple ("ringing") to
// the envelope across frequency.
constexpr float kLifterTaperFraction = 0.25f;
constexpr float kPi = 3.14159265358979f;
} // namespace

bool CepstralEnvelope::prepare (IFft& fft)
{
    fft_ = &fft;
    n_ = fft.size();
    if (n_ < 4)
        return false;
    packed_.assign (static_cast<size_t> (n_), 0.0f);
    cep_.assign (static_cast<size_t> (n_), 0.0f);
    target_.assign (static_cast<size_t> (n_ / 2 + 1), 0.0f);
    return true;
}

void CepstralEnvelope::analyse (const float* spectrum, int lifterLength, float* logMag, float* logEnv, int iterations) noexcept
{
    computeLogMagnitude (spectrum, logMag);
    smoothBegin (logMag, lifterLength);
    smoothEnd (logEnv);
    for (int it = 0; it < iterations; ++it)
    {
        iterateBegin (logMag, logEnv, lifterLength);
        smoothEnd (logEnv);
    }
}

int CepstralEnvelope::clampLifter (int lifterLength) const noexcept
{
    const int m = n_ / 2;
    int lifter = lifterLength;
    if (lifter < 2)
        lifter = 2;
    if (lifter > m - 1)
        lifter = m - 1;
    return lifter;
}

void CepstralEnvelope::computeLogMagnitude (const float* spectrum, float* logMag) const noexcept
{
    const int m = n_ / 2;
    // Log magnitude, 0.5 * ln(power) = ln(|X|).
    logMag[0] = 0.5f * std::log (spectrum[0] * spectrum[0] + kPowerFloor);
    logMag[m] = 0.5f * std::log (spectrum[1] * spectrum[1] + kPowerFloor);
    for (int k = 1; k < m; ++k)
    {
        const float re = spectrum[2 * k], im = spectrum[2 * k + 1];
        logMag[k] = 0.5f * std::log (re * re + im * im + kPowerFloor);
    }
}

void CepstralEnvelope::iterateBegin (const float* logMag, const float* logEnv, int lifterLength) noexcept
{
    // True envelope: wherever the spectrum pokes above the current envelope,
    // raise the target to the spectrum and smooth again. Valleys between
    // harmonics no longer drag the envelope down.
    const int m = n_ / 2;
    for (int k = 0; k <= m; ++k)
        target_[static_cast<size_t> (k)] = logMag[k] > logEnv[k] ? logMag[k] : logEnv[k];
    smoothBegin (target_.data(), clampLifter (lifterLength));
}

void CepstralEnvelope::smooth (const float* in, int lifter, float* out) noexcept
{
    smoothBegin (in, lifter);
    smoothEnd (out);
}

void CepstralEnvelope::smoothBegin (const float* in, int lifter) noexcept
{
    const int m = n_ / 2;
    lifter = clampLifter (lifter);

    // 1. The log spectrum as a real, even spectrum (imaginary parts zero):
    //    its inverse FFT is the real cepstrum.
    packed_[0] = in[0];
    packed_[1] = in[m];
    for (int k = 1; k < m; ++k)
    {
        packed_[static_cast<size_t> (2 * k)] = in[k];
        packed_[static_cast<size_t> (2 * k + 1)] = 0.0f;
    }

    // 2. Cepstrum.
    fft_->inverse (packed_.data(), cep_.data());

    // 3. Lifter: keep the first L coefficients (and their mirror images at the
    //    end, because the cepstrum of a real spectrum is symmetric).
    const int taperLen = static_cast<int> (static_cast<float> (lifter) * kLifterTaperFraction) + 1;
    const int taperStart = lifter - taperLen;
    for (int q = 1; q < m; ++q)
    {
        float w = 0.0f;
        if (q < taperStart)
            w = 1.0f;
        else if (q < lifter)
            w = 0.5f + 0.5f * std::cos (kPi * static_cast<float> (q - taperStart) / static_cast<float> (taperLen));
        cep_[static_cast<size_t> (q)] *= w;
        cep_[static_cast<size_t> (n_ - q)] *= w;
    }
    cep_[static_cast<size_t> (m)] = 0.0f;
}

void CepstralEnvelope::smoothEnd (float* out) noexcept
{
    const int m = n_ / 2;
    // 4. Back to the frequency domain: the real parts are the smooth curve.
    fft_->forward (cep_.data(), packed_.data());
    out[0] = packed_[0];
    out[m] = packed_[1];
    for (int k = 1; k < m; ++k)
        out[k] = packed_[static_cast<size_t> (2 * k)];
}

} // namespace tmbr::core
