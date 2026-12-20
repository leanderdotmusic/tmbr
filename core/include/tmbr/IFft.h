#pragma once
// FFT interface. Every core module talks to the FFT only through this, so the
// implementation can be swapped per platform:
//   - desktop / tests: tmbr::core::RealFft (portable radix-2, this repo)
//   - Daisy Seed: CMSIS-DSP arm_rfft_fast_f32 (Phase 4)
//
// Data layout deliberately matches CMSIS arm_rfft_fast_f32 ("packed" format),
// so the Daisy port is a thin wrapper:
//   spectrum[0] = Re X[0]      (DC, imaginary part is always 0)
//   spectrum[1] = Re X[N/2]    (Nyquist, imaginary part is always 0)
//   spectrum[2k] = Re X[k], spectrum[2k+1] = Im X[k]   for k = 1 .. N/2-1
// Scaling (also as CMSIS): forward unscaled, inverse scaled by 1/N, so
// inverse(forward(x)) == x.

namespace tmbr::core
{

class IFft
{
public:
    virtual ~IFft() = default;

    // Transform length N (power of two).
    virtual int size() const noexcept = 0;

    // time[N] -> spectrum[N] (packed). time and spectrum must not alias.
    virtual void forward (const float* time, float* spectrum) noexcept = 0;

    // spectrum[N] (packed) -> time[N], scaled by 1/N. Must not alias.
    virtual void inverse (const float* spectrum, float* time) noexcept = 0;
};

} // namespace tmbr::core
