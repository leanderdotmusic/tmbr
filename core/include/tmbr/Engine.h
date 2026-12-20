#pragma once
// tmbr core – mono processing engine (formant rotation, concept A).
//
// Signal flow (details: docs/ARCHITECTURE.md, docs/DSP_NOTES.md):
//   input -> NaN guard -> STFT (Hann, 75 % overlap)
//         -> cepstral envelope E(k)
//         -> formant ring: gain G(k) = E_rotated(k) / E(k)
//         -> level match -> Y(k) = X(k) * G(k)   (phases untouched)
//         -> inverse STFT -> mix with latency-aligned dry -> bypass
//         -> safety limiter -> NaN guard -> output
//
// Rules: mono, no JUCE, no exceptions/RTTI, no allocation outside prepare(),
// float only in the audio path.

#include "tmbr/FormantRing.h"
#include "tmbr/Modulation.h"
#include "tmbr/Parameters.h"
#include "tmbr/SpectralEngine.h"

namespace tmbr::core
{

// Concept A. The STFT shell (buffering, dry path, mix, bypass, taps, level
// match, limiter, latency, slice schedule) is SpectralEngine.
class Engine final : public SpectralEngine
{
public:
    Engine() = default;

    // New parameter targets. Real-time safe; changes are smoothed internally.
    void setParams (const Params& p) noexcept;

    // Analysis tuning (defaults are the documented choice; the hooks exist
    // for measurements with tools/render). trueEnvelopeIterations: see
    // CepstralEnvelope. envelopeSmoothingMs: one-pole smoothing of the log
    // envelope across frames (0 = off). Real-time safe; a changed iteration
    // count takes effect at the next frame.
    void setAnalysisOptions (int trueEnvelopeIterations, float envelopeSmoothingMs) noexcept;
    // Gain lifter as a fraction of DETAIL (0 = off). See gainLifterRatio_.
    void setGainLifterRatio (float r) noexcept { gainLifterRatio_ = r; }

#if TMBR_ENABLE_EXPLAIN
    RingSettings currentRing() const noexcept { return ring_; }
#endif

private:
    bool onPrepare() override;
    void onReset() noexcept override;
    void beginFrame() noexcept override;
    int numSpectralSlices() const noexcept override { return envelopeSliceCount (frameIterations_) + 2; }
    void spectralSlice (int index) noexcept override;

    // --- modules ---
    FormantRing ringWarp_;
    LorenzDrift drift_;

    // --- parameters ---
    Params target_;
    OnePole smRotate_, smSpan_, smFold_, smDrift_, smDetail_, smLow_; // per hop
    RingSettings ring_;
    int frameLifter_ = 0;     // DETAIL in samples, fixed for the frame in flight
    int frameIterations_ = 0; // true-envelope iterations of the frame in flight
    int frameGainLifter_ = 0; // gain lifter length of the frame in flight (0 = off)
    // 4 true-envelope iterations: measured to halve the envelope flutter that
    // vibrato causes in boosted regions (3.7 -> 1.8 dB, docs/DSP_NOTES.md);
    // more iterations gained little. Time smoothing off: it reduced flutter
    // further but smeared consonants (mid-band modulation rose again).
    int trueEnvIterations_ = 4;
    float envSmoothCoeff_ = 1.0f; // 1 = no smoothing
    float envSmoothingMs_ = 0.0f;
    std::vector<float> logEnvSmoothed_; // N/2+1
    bool firstFrame_ = true;
    // The gain curve itself is cepstrally smoothed with 0.8 x DETAIL. A gain
    // that changes steeply across frequency acts like a long filter and
    // smears energy BEFORE transients (pre-echo). Measured on drums: pre-echo
    // -18..-35 dB -> -27..-57 dB; it also removes most remaining vibrato
    // flutter (1.8 -> 0.7 dB). docs/DSP_NOTES.md, section "Gain lifter".
    float gainLifterRatio_ = 0.8f;
};

} // namespace tmbr::core
