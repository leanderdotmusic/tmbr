#pragma once
// Spectral envelope estimation by cepstral smoothing.
//
// Idea in plain words: take the log magnitude spectrum and treat it like a
// signal. Its fast wiggles are the individual harmonics (pitch), its slow
// waves are the formants (timbre). Transform it once more (-> "cepstrum"),
// keep only the slow part (the "lifter"), transform back: what remains is the
// smooth envelope. See docs/DSP_NOTES.md.

#include "tmbr/IFft.h"

#include <vector>

namespace tmbr::core
{

class CepstralEnvelope
{
public:
    // Allocates buffers for fft.size(). The FFT object must outlive this one.
    bool prepare (IFft& fft);

    // spectrum: packed FFT output (see IFft.h), N floats.
    // lifterLength: number of cepstral coefficients kept (>= 2), i.e. the
    //   quefrency cutoff in samples. Larger = finer envelope.
    // Outputs (N/2 + 1 floats each, natural log of magnitude):
    //   logMag: log |X[k]|          logEnv: smoothed log envelope
    // Real-time safe.
    // iterations: 0 = plain cepstral smoothing (average of peaks AND valleys);
    //   >0 = "true envelope": the smoothed curve is pushed up to the spectral
    //   peaks iteratively (Roebel & Rodet 2005), which makes it follow the
    //   harmonics' tops and much more stable when the pitch moves.
    void analyse (const float* spectrum, int lifterLength, float* logMag, float* logEnv, int iterations = 0) noexcept;

    // analyse() in half-steps of one FFT each, so an engine can spread the
    // work over several audio callbacks. Same result as analyse():
    //   computeLogMagnitude, smoothBegin(logMag), smoothEnd(logEnv),
    //   then per true-envelope iteration: iterateBegin, smoothEnd(logEnv).
    // smoothBegin/iterateBegin and smoothEnd must be called in pairs (the
    // cepstrum in between is internal state).
    void computeLogMagnitude (const float* spectrum, float* logMag) const noexcept;
    void smoothBegin (const float* in, int lifter) noexcept; // inverse FFT + lifter
    void smoothEnd (float* out) noexcept;                    // forward FFT
    void iterateBegin (const float* logMag, const float* logEnv, int lifter) noexcept;

    // One cepstral smoothing pass on any curve over the bins (N/2+1 values):
    // removes all detail finer than ~1/lifter (in Hz terms: sampleRate/lifter).
    // in and out may alias. Real-time safe.
    void smooth (const float* in, int lifter, float* out) noexcept;

private:
    int clampLifter (int lifterLength) const noexcept;
    IFft* fft_ = nullptr;
    int n_ = 0;
    std::vector<float> packed_; // packed spectrum of the log magnitude
    std::vector<float> cep_;    // cepstrum (time domain of the log spectrum)
    std::vector<float> target_; // true-envelope working copy, N/2+1
};

// Power below which a bin counts as silent. Prevents log(0) = -inf. The value
// is ~150 dB below a full-scale sine in a 2048-point frame, so it never
// affects audible material.
inline constexpr float kPowerFloor = 1.0e-10f;

} // namespace tmbr::core
