#pragma once
// tmbr core – shared STFT shell for all engines (mono).
//
// Everything that is the same for every concept lives here: input NaN guard,
// short-time Fourier analysis/synthesis (Hann, 75 % overlap), the
// latency-aligned dry path, MIX, BYPASS, listening taps, level match,
// safety limiter and output NaN guard. A concrete engine (concept A, C …)
// only says what happens to the spectrum of one frame.
//
// Real-time scheduling ("slices"): one frame costs around a dozen FFTs. Done
// in one go, that whole cost lands in a single audio callback once per hop.
// With small host buffers at high sample rates this one callback misses its
// deadline (measured: 331 % of the budget at 96 kHz / 32 samples, stereo),
// and the host plays a dropout every hop. So the work of a frame is cut into
// slices of about one FFT each, and the slices are spread evenly over the first
// half of the following hop. The price is one extra hop of latency
// (latencySamples() = N + hop). The schedule depends only on the sample
// position, never on the block size, so the output is bit-identical for any
// buffer size (tested).
//
// Rules: mono, no JUCE, no exceptions/RTTI, no allocation outside prepare(),
// float only in the audio path. Virtual calls happen once per slice, not per
// sample.

#include "tmbr/CepstralEnvelope.h"
#include "tmbr/Modulation.h"
#include "tmbr/ParamTypes.h"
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

class SpectralEngine
{
public:
    virtual ~SpectralEngine() = default;

    // Call before processing and whenever the sample rate changes. Allocates.
    // maxBlockSize is only validated (the engine works sample by sample, so
    // larger blocks than announced are still processed correctly). Returns
    // false if the arguments are unusable (the engine then outputs silence).
    bool prepare (float sampleRate, int maxBlockSize);

    // Clears all signal state (transport stop, offline export start) and
    // jumps smoothed parameters to their targets. Real-time safe. After
    // reset() the output is a deterministic function of the input.
    void reset() noexcept;

    // in and out may alias. Any block size.
    void process (const float* in, float* out, int numSamples) noexcept;

    // Latency in samples: one FFT frame plus one hop for the slice schedule.
    // Report to the host for PDC.
    int latencySamples() const noexcept { return fftSize_ + hopSize_; }
    int fftSize() const noexcept { return fftSize_; }
    int hopSize() const noexcept { return hopSize_; }
    bool isPrepared() const noexcept { return prepared_; }
    float sampleRate() const noexcept { return sampleRate_; }

    // FFT length used for a sample rate: ~43 ms at every rate, so the
    // behaviour (frequency resolution in Hz, time smearing in ms) is the same
    // at 44.1, 48, 88.2 and 96 kHz.
    static int fftSizeForSampleRate (float sampleRate) noexcept;

    // Diagnostics (read from the same thread as process()).
    std::uint32_t sanitizedSampleCount() const noexcept { return sanitized_; }
    std::uint32_t limiterEngagedSamples() const noexcept { return limiterEngaged_; }
    // Most frame slices (~2 FFTs each) ever run inside one process() call:
    // a measure of the worst-case cost of a single host callback.
    int maxSlicesPerCall() const noexcept { return maxSlicesPerCall_; }
    void clearDiagnostics() noexcept
    {
        sanitized_ = limiterEngaged_ = 0;
        maxSlicesPerCall_ = 0;
    }

#if TMBR_ENABLE_EXPLAIN
    // Latest analysis frame for the visualisation (N/2+1 values each,
    // natural log of magnitude). Valid after the first frame.
    const float* displayLogEnvelopeIn() const noexcept { return logEnv_.data(); }
    const float* displayLogEnvelopeOut() const noexcept { return displayOut_.data(); }
    int numBins() const noexcept { return fftSize_ / 2 + 1; }
    float binHz() const noexcept { return sampleRate_ / static_cast<float> (fftSize_); }
#endif

protected:
    SpectralEngine() = default;

    // Shared parameters, called from the derived setParams().
    void setShellParams (float mixPercent, bool bypass, bool limiter, Tap tap) noexcept;

    // --- hooks for the concrete engine ---
    // After the shell allocated its buffers (fftSize_, hopSize_, sampleRate_
    // are valid). Allocate own buffers here.
    virtual bool onPrepare() = 0;
    // Clear own state, snap own smoothers to their targets.
    virtual void onReset() noexcept = 0;
    // Start of a frame (once per hop, cheap): advance per-hop parameters.
    virtual void beginFrame() noexcept = 0;
    // Number of spectral slices for the current frame (>= 1), asked right
    // after beginFrame(). Each slice should cost at most ~1 FFT.
    virtual int numSpectralSlices() const noexcept = 0;
    // Work on spec_ (packed spectrum of the windowed frame). The last slice
    // must leave the final output spectrum in spec_.
    virtual void spectralSlice (int index) noexcept = 0;

    // --- helpers for the concrete engine ---
    // Hop length in seconds (for per-hop smoothing and modulation).
    float hopSeconds() const noexcept { return static_cast<float> (hopSize_) / sampleRate_; }
    Tap currentTap() const noexcept { return tap_; }
    // Envelope analysis (true envelope) in one-FFT slices: spec_ -> logMag_,
    // logEnv_. Slice count for a number of true-envelope iterations, and
    // the slice itself (index 0 .. count-1).
    static int envelopeSliceCount (int iterations) noexcept { return 2 + 2 * iterations; }
    void envelopeSlice (int index, int lifter) noexcept;
    // Level match: compares frame energy before/after logGain_ and moves
    // logNorm_ towards the ratio (smoothed, limited). Call once per frame.
    void updateLevelMatch() noexcept;
    // Applies logGain_ + logNorm_ to spec_ (phases untouched), or renders the
    // selected envelope/fine tap instead. Updates the display curve.
    void applyGainAndTaps() noexcept;

    // --- shared state, read/written by the concrete engine ---
    float sampleRate_ = 0.0f;
    int fftSize_ = 0;
    int hopSize_ = 0;
    RealFft fft_;
    CepstralEnvelope envelope_;
    std::vector<float> spec_;   // packed spectrum, N
    std::vector<float> logMag_; // N/2+1, ln|X|
    std::vector<float> logEnv_; // N/2+1, ln envelope
    std::vector<float> logGain_;// N/2+1, ln gain
    float logNorm_ = 0.0f;      // level-match gain (natural log)

private:
    float processSample (float x) noexcept;
    void startFrame() noexcept;
    void runDueSlices() noexcept;
    void runSlice (int index) noexcept;

    bool prepared_ = false;
    int maxBlockSize_ = 0;

    std::vector<float> window_;   // Hann, N
    std::vector<float> inBuf_;    // last N input samples (linear, shifted by hop)
    std::vector<float> frame_;    // windowed frame / IFFT output, N
    std::vector<float> outAcc_;   // overlap-add accumulator, N
    std::vector<float> outFifo_;  // finished output samples, hop
    std::vector<float> dryDelay_; // dry path delay line, N + hop
#if TMBR_ENABLE_EXPLAIN
    std::vector<float> displayOut_; // N/2+1
    std::uint32_t noiseState_ = 0;
#endif
    int inFill_ = 0;
    int outPos_ = 0;
    int dryPos_ = 0;

    // Slice schedule of the frame in flight.
    bool framePending_ = false;
    int nextSlice_ = 0;
    int totalSlices_ = 0;
    int samplesSinceFrame_ = 0;
    int spreadSamples_ = 0;

    // Shared parameters.
    float mixTarget_ = 1.0f;
    bool bypassTarget_ = false;
    bool limiter_ = true;
    Tap tap_ = Tap::Output;
    OnePole smMix_, smBypass_; // per sample

    std::uint32_t sanitized_ = 0;
    std::uint32_t limiterEngaged_ = 0;
    int slicesThisCall_ = 0;
    int maxSlicesPerCall_ = 0;
    bool resetRequested_ = false;
};

} // namespace tmbr::core
