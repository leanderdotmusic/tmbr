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

#include "tmbr/CepstralEnvelope.h"
#include "tmbr/FormantRing.h"
#include "tmbr/Modulation.h"
#include "tmbr/Parameters.h"
#include "tmbr/RealFft.h"

#include <cstdint>
#include <vector>

// Listening taps and display data. The Daisy build sets this to 0, which
// removes the tap code paths and the display buffers.
#ifndef TMBR_ENABLE_EXPLAIN
#define TMBR_ENABLE_EXPLAIN 1
#endif

namespace tmbr::core
{

class Engine
{
public:
    Engine() = default;

    // Call before processing and whenever sample rate or max block size
    // change. Allocates. Returns false if the arguments are unusable (the
    // engine then outputs silence).
    bool prepare (float sampleRate, int maxBlockSize);

    // Clears all signal state (transport stop, offline export start) and jumps
    // smoothed parameters to their targets. Real-time safe. After reset() the
    // output is a deterministic function of the input.
    void reset() noexcept;

    // New parameter targets. Real-time safe; changes are smoothed internally.
    void setParams (const Params& p) noexcept;

    // in and out may alias. Any block size from 0 to maxBlockSize.
    void process (const float* in, float* out, int numSamples) noexcept;

    // Analysis tuning (defaults are the documented choice; the hooks exist
    // for measurements with tools/render). trueEnvelopeIterations: see
    // CepstralEnvelope. envelopeSmoothingMs: one-pole smoothing of the log
    // envelope across frames (0 = off). Real-time safe.
    void setAnalysisOptions (int trueEnvelopeIterations, float envelopeSmoothingMs) noexcept;
    // Gain lifter as a fraction of DETAIL (0 = off). See kGainLifterRatio.
    void setGainLifterRatio (float r) noexcept { gainLifterRatio_ = r; }

    // Latency in samples (FFT length): report to the host for PDC.
    int latencySamples() const noexcept { return fftSize_; }
    int fftSize() const noexcept { return fftSize_; }
    int hopSize() const noexcept { return hopSize_; }
    bool isPrepared() const noexcept { return prepared_; }
    float sampleRate() const noexcept { return sampleRate_; }

    // FFT length used for a sample rate: ~43 ms at every rate, so the
    // behaviour (frequency resolution in Hz, time smearing in ms) is the same
    // at 44.1, 48, 88.2 and 96 kHz.
    static int fftSizeForSampleRate (float sampleRate) noexcept;

    // Diagnostics (read from the same thread as process(), or copied by the
    // plugin after process()).
    std::uint32_t sanitizedSampleCount() const noexcept { return sanitized_; }
    std::uint32_t limiterEngagedSamples() const noexcept { return limiterEngaged_; }
    void clearDiagnostics() noexcept { sanitized_ = limiterEngaged_ = 0; }

#if TMBR_ENABLE_EXPLAIN
    // Latest analysis frame for the visualisation (N/2+1 values each,
    // natural log of magnitude). Valid after the first hop.
    const float* displayLogEnvelopeIn() const noexcept { return logEnv_.data(); }
    const float* displayLogEnvelopeOut() const noexcept { return displayOut_.data(); }
    int numBins() const noexcept { return fftSize_ / 2 + 1; }
    float binHz() const noexcept { return sampleRate_ / static_cast<float> (fftSize_); }
    RingSettings currentRing() const noexcept { return ring_; }
#endif

private:
    float processSample (float x) noexcept;
    void processFrame() noexcept;
    void updateHopParameters() noexcept;

    // --- configuration ---
    float sampleRate_ = 0.0f;
    int maxBlockSize_ = 0;
    int fftSize_ = 0;
    int hopSize_ = 0;
    bool prepared_ = false;

    // --- modules ---
    RealFft fft_;
    CepstralEnvelope envelope_;
    FormantRing ringWarp_;
    LorenzDrift drift_;

    // --- buffers (all allocated in prepare) ---
    std::vector<float> window_;   // Hann, N
    std::vector<float> inBuf_;    // last N input samples (linear, shifted by hop)
    std::vector<float> frame_;    // windowed frame / IFFT output, N
    std::vector<float> spec_;     // packed spectrum, N
    std::vector<float> outAcc_;   // overlap-add accumulator, N
    std::vector<float> outFifo_;  // finished output samples, hop
    std::vector<float> dryDelay_; // dry path delay line, N
    std::vector<float> logMag_, logEnv_, logGain_; // N/2+1 each
#if TMBR_ENABLE_EXPLAIN
    std::vector<float> displayOut_; // N/2+1
    std::uint32_t noiseState_ = 0;
#endif
    int inFill_ = 0;
    int outPos_ = 0;
    int dryPos_ = 0;

    // --- parameters ---
    Params target_;
    OnePole smRotate_, smSpan_, smFold_, smDrift_, smDetail_, smLow_; // per hop
    OnePole smMix_, smBypass_;                                          // per sample
    RingSettings ring_;
    float logNorm_ = 0.0f; // level-match gain (natural log)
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

    // --- diagnostics ---
    std::uint32_t sanitized_ = 0;
    std::uint32_t limiterEngaged_ = 0;
    bool resetRequested_ = false;
};

} // namespace tmbr::core
