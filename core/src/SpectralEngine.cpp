#include "tmbr/SpectralEngine.h"

#include "tmbr/Safety.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
constexpr float kTwoPi = 6.28318530717959f;

// 75 % overlap (hop = N/4). With a Hann window on analysis AND synthesis the
// overlapping squared windows sum to a constant 1.5, so the output is scaled
// by 1/1.5 for unity gain. 75 % (not 50 %) is needed because the windowing is
// applied twice; it also keeps gain changes between frames smooth.
constexpr int kOverlapFactor = 4;
constexpr float kOlaScale = 1.0f / 1.5f;

// FFT length ~43 ms (2048 at 48 kHz). Long enough to resolve the harmonics of
// a low male voice (~80 Hz), so the envelope does not wobble with pitch;
// short enough that consonants are not smeared too much. See
// docs/DECISIONS.md.
constexpr float kTargetWindowSeconds = 2048.0f / 48000.0f;

// The slices of a frame are spread over the first half of the next hop. The
// second half is slack: if the host's callbacks are irregular, the frame is
// still complete long before its output is due.
constexpr float kSliceSpreadFraction = 0.5f;

// MIX and BYPASS are smoothed per sample (20 ms): a click-free crossfade.
constexpr float kMixTau = 0.02f;

// Level match: the processed spectrum is scaled so its energy equals the
// input's, smoothed over ~100 ms, limited to +-12 dB. Keeps loudness roughly
// constant (fair A/B, no level jumps). Below the energy gate (silence, tails)
// the gain is held instead of chasing noise.
constexpr float kLevelMatchTau = 0.1f;
constexpr float kLevelMatchMaxDb = 12.0f;
constexpr float kLevelMatchGate = 1.0e-6f; // frame energy (sum of |X|^2)

constexpr float kLn10Over20 = 0.115129254649702f;

float binPower (const std::vector<float>& spec, int k, int m) noexcept
{
    const float re = k == 0 ? spec[0] : (k == m ? spec[1] : spec[static_cast<size_t> (2 * k)]);
    const float im = (k == 0 || k == m) ? 0.0f : spec[static_cast<size_t> (2 * k + 1)];
    return re * re + im * im;
}
} // namespace

int SpectralEngine::fftSizeForSampleRate (float sampleRate) noexcept
{
    // Smallest power of two whose duration is at least ~70 % of the target.
    // 44.1 / 48 kHz -> 2048, 88.2 / 96 kHz -> 4096, 192 kHz -> 8192.
    const float wanted = kTargetWindowSeconds * sampleRate;
    int n = 256;
    while (static_cast<float> (n) < 0.7f * wanted && n < 16384)
        n *= 2;
    return n;
}

bool SpectralEngine::prepare (float sampleRate, int maxBlockSize)
{
    prepared_ = false;
    if (! isFiniteFloat (sampleRate) || sampleRate < kMinSampleRate || sampleRate > kMaxSampleRate)
        return false;
    if (maxBlockSize < 1 || maxBlockSize > kMaxSupportedBlockSize)
        return false;

    sampleRate_ = sampleRate;
    maxBlockSize_ = maxBlockSize;
    fftSize_ = fftSizeForSampleRate (sampleRate);
    hopSize_ = fftSize_ / kOverlapFactor;
    spreadSamples_ = static_cast<int> (kSliceSpreadFraction * static_cast<float> (hopSize_));
    const auto n = static_cast<size_t> (fftSize_);
    const auto bins = n / 2 + 1;

    if (! fft_.prepare (fftSize_) || ! envelope_.prepare (fft_))
        return false;

    window_.assign (n, 0.0f);
    for (size_t i = 0; i < n; ++i)
        // Periodic Hann (not symmetric): sums exactly at 75 % overlap.
        window_[i] = static_cast<float> (0.5 - 0.5 * std::cos (6.283185307179586 * static_cast<double> (i) / static_cast<double> (n)));

    inBuf_.assign (n, 0.0f);
    frame_.assign (n, 0.0f);
    spec_.assign (n, 0.0f);
    outAcc_.assign (n, 0.0f);
    outFifo_.assign (static_cast<size_t> (hopSize_), 0.0f);
    dryDelay_.assign (n + static_cast<size_t> (hopSize_), 0.0f);
    logMag_.assign (bins, 0.0f);
    logEnv_.assign (bins, 0.0f);
    logGain_.assign (bins, 0.0f);
#if TMBR_ENABLE_EXPLAIN
    displayOut_.assign (bins, 0.0f);
#endif

    smMix_.setTimeConstant (kMixTau, sampleRate);
    smBypass_.setTimeConstant (kMixTau, sampleRate);

    if (! onPrepare())
        return false;

    prepared_ = true;
    reset();
    return true;
}

void SpectralEngine::reset() noexcept
{
    if (! prepared_)
        return;
    for (auto* v : { &inBuf_, &frame_, &spec_, &outAcc_, &outFifo_, &dryDelay_, &logMag_, &logEnv_, &logGain_ })
        for (auto& x : *v)
            x = 0.0f;
#if TMBR_ENABLE_EXPLAIN
    for (auto& x : displayOut_)
        x = 0.0f;
    noiseState_ = 0x9e3779b9u;
#endif
    // The first frame starts after one hop: the buffer starts filled with
    // N - hop zeros. Together with the one-hop slice schedule this gives a
    // latency of exactly N + hop samples.
    inFill_ = fftSize_ - hopSize_;
    outPos_ = 0;
    dryPos_ = 0;
    logNorm_ = 0.0f;
    framePending_ = false;
    nextSlice_ = 0;
    totalSlices_ = 0;
    samplesSinceFrame_ = 0;

    smMix_.snap (mixTarget_);
    smBypass_.snap (bypassTarget_ ? 1.0f : 0.0f);
    resetRequested_ = false;
    onReset();
}

void SpectralEngine::setShellParams (float mixPercent, bool bypass, bool limiter, Tap tap) noexcept
{
    float mix = isFiniteFloat (mixPercent) ? mixPercent * 0.01f : 1.0f;
    mix = mix < 0.0f ? 0.0f : (mix > 1.0f ? 1.0f : mix);
    mixTarget_ = mix;
    bypassTarget_ = bypass;
    limiter_ = limiter;
#if TMBR_ENABLE_EXPLAIN
    tap_ = (static_cast<int> (tap) >= 0 && tap < Tap::Count) ? tap : Tap::Output;
#else
    (void) tap;
    tap_ = Tap::Output;
#endif
    smMix_.setTarget (mixTarget_);
    smBypass_.setTarget (bypassTarget_ ? 1.0f : 0.0f);
}

void SpectralEngine::process (const float* in, float* out, int numSamples) noexcept
{
    if (out == nullptr || numSamples <= 0)
        return;

    // Unprepared engine or missing input: silence, not garbage. Block size is
    // NOT checked against maxBlockSize: processing is per sample, so a host
    // that sends a bigger block than announced still gets correct audio
    // (instead of a silent block, which would be a dropout).
    if (! prepared_ || in == nullptr)
    {
        for (int i = 0; i < numSamples; ++i)
            out[i] = 0.0f;
        return;
    }

    // A non-finite value appeared in the output during the last block: start
    // from a clean state rather than let it live on in the buffers.
    if (resetRequested_)
        reset();

    slicesThisCall_ = 0;
    for (int i = 0; i < numSamples; ++i)
    {
        float x = in[i];
        if (! isFiniteFloat (x))
        {
            x = 0.0f;
            ++sanitized_;
        }
        out[i] = processSample (x);
    }
    if (slicesThisCall_ > maxSlicesPerCall_)
        maxSlicesPerCall_ = slicesThisCall_;
}

float SpectralEngine::processSample (float x) noexcept
{
    // Dry path, delayed by N + hop samples to line up with the processed path.
    const float dry = dryDelay_[static_cast<size_t> (dryPos_)];
    dryDelay_[static_cast<size_t> (dryPos_)] = x;
    if (++dryPos_ == fftSize_ + hopSize_)
        dryPos_ = 0;

    // Wet path: collect input, emit finished samples, start a frame per hop,
    // and do the frame's work in slices.
    inBuf_[static_cast<size_t> (inFill_++)] = x;
    const float wet = outFifo_[static_cast<size_t> (outPos_++)];
    if (inFill_ == fftSize_)
        startFrame();
    if (framePending_)
        runDueSlices();

    const float mix = smMix_.next();
    const float bypass = smBypass_.next();

    float y;
    switch (tap_)
    {
        case Tap::Wet:
        case Tap::EnvelopeIn:
        case Tap::EnvelopeOut:
        case Tap::Fine:
            y = wet;
            break;
        case Tap::Delta:
            y = wet - dry;
            break;
        case Tap::Output:
        case Tap::Count:
        default:
            y = dry + mix * (wet - dry);
            break;
    }
    // Written as a crossfade so BYPASS = 1 yields the dry signal bit-exactly.
    y = y * (1.0f - bypass) + dry * bypass;

    if (limiter_)
    {
        if (std::fabs (y) > SafetyLimiter::kKnee)
            ++limiterEngaged_;
        y = SafetyLimiter::process (y);
    }

    if (! isFiniteFloat (y))
    {
        resetRequested_ = true;
        return 0.0f;
    }
    return y;
}

void SpectralEngine::startFrame() noexcept
{
    const int n = fftSize_;
    const int h = hopSize_;

    // Normally the previous frame finished long ago (half a hop of slack).
    // If not (pathological schedule), finish it now: correctness first.
    while (framePending_ && nextSlice_ < totalSlices_)
        runSlice (nextSlice_++);

    // The first hop of the accumulator is complete: hand it to the output
    // FIFO and shift the accumulator by one hop.
    for (int i = 0; i < h; ++i)
        outFifo_[static_cast<size_t> (i)] = outAcc_[static_cast<size_t> (i)];
    for (int i = 0; i < n - h; ++i)
        outAcc_[static_cast<size_t> (i)] = outAcc_[static_cast<size_t> (i + h)];
    for (int i = n - h; i < n; ++i)
        outAcc_[static_cast<size_t> (i)] = 0.0f;
    outPos_ = 0;

    // Capture the new frame (windowed), then shift the input by one hop.
    for (int i = 0; i < n; ++i)
        frame_[static_cast<size_t> (i)] = inBuf_[static_cast<size_t> (i)] * window_[static_cast<size_t> (i)];
    for (int i = 0; i < n - h; ++i)
        inBuf_[static_cast<size_t> (i)] = inBuf_[static_cast<size_t> (i + h)];
    inFill_ = n - h;

    beginFrame();
    int spectral = numSpectralSlices();
    if (spectral < 1)
        spectral = 1;
    // Slice 0 = forward FFT, then the engine's slices, then IFFT + overlap-add.
    totalSlices_ = spectral + 2;
    nextSlice_ = 0;
    samplesSinceFrame_ = 0;
    framePending_ = true;
}

void SpectralEngine::runDueSlices() noexcept
{
    // Slice j is due once samplesSinceFrame >= j * spread / total, i.e. the
    // slices are evenly spaced over the spread window. Integer comparison
    // keeps it exact and independent of the block size.
    while (nextSlice_ < totalSlices_ && nextSlice_ * spreadSamples_ <= samplesSinceFrame_ * totalSlices_)
        runSlice (nextSlice_++);
    ++samplesSinceFrame_;
    if (nextSlice_ >= totalSlices_)
        framePending_ = false;
}

void SpectralEngine::runSlice (int index) noexcept
{
    ++slicesThisCall_;
    if (index == 0)
    {
        fft_.forward (frame_.data(), spec_.data());
        return;
    }
    if (index < totalSlices_ - 1)
    {
        spectralSlice (index - 1);
        return;
    }

    // Last slice: synthesis and overlap-add. The accumulator's first hop is
    // emitted at the next frame start, so this frame is in time.
    const int n = fftSize_;
    fft_.inverse (spec_.data(), frame_.data());
    for (int i = 0; i < n; ++i)
        outAcc_[static_cast<size_t> (i)] += frame_[static_cast<size_t> (i)] * window_[static_cast<size_t> (i)] * kOlaScale;
}

void SpectralEngine::envelopeSlice (int index, int lifter) noexcept
{
    // Even slices start a cepstral smoothing (inverse FFT), odd slices finish
    // it (forward FFT) into logEnv_. Slice 0 smooths the log magnitude, later
    // even slices are true-envelope iterations.
    if (index == 0)
    {
        envelope_.computeLogMagnitude (spec_.data(), logMag_.data());
        envelope_.smoothBegin (logMag_.data(), lifter);
    }
    else if (index % 2 == 0)
        envelope_.iterateBegin (logMag_.data(), logEnv_.data(), lifter);
    else
        envelope_.smoothEnd (logEnv_.data());
}

void SpectralEngine::updateLevelMatch() noexcept
{
    const int m = fftSize_ / 2;
    float eIn = 0.0f, eOut = 0.0f;
    for (int k = 0; k <= m; ++k)
    {
        const float p = binPower (spec_, k, m);
        eIn += p;
        eOut += p * std::exp (2.0f * logGain_[static_cast<size_t> (k)]);
    }
    if (eIn > kLevelMatchGate && eOut > kLevelMatchGate)
    {
        const float maxLog = kLevelMatchMaxDb * kLn10Over20;
        float targetLog = 0.5f * std::log (eIn / eOut);
        targetLog = targetLog > maxLog ? maxLog : (targetLog < -maxLog ? -maxLog : targetLog);
        const float a = 1.0f - std::exp (-hopSeconds() / kLevelMatchTau);
        logNorm_ += a * (targetLog - logNorm_);
    }
}

void SpectralEngine::applyGainAndTaps() noexcept
{
    const int m = fftSize_ / 2;
#if TMBR_ENABLE_EXPLAIN
    const Tap tap = tap_;
    if (tap == Tap::EnvelopeIn || tap == Tap::EnvelopeOut)
    {
        // The envelope alone, made audible: its magnitude with random phases
        // (= shaped noise). Gated in silence so silence stays silence.
        float eIn = 0.0f;
        for (int k = 0; k <= m; ++k)
            eIn += binPower (spec_, k, m);
        const bool gate = eIn > kLevelMatchGate;
        for (int k = 0; k <= m; ++k)
        {
            float lnMag = logEnv_[static_cast<size_t> (k)];
            if (tap == Tap::EnvelopeOut)
                lnMag += logGain_[static_cast<size_t> (k)] + logNorm_;
            const float mag = gate ? std::exp (lnMag) : 0.0f;
            noiseState_ ^= noiseState_ << 13;
            noiseState_ ^= noiseState_ >> 17;
            noiseState_ ^= noiseState_ << 5;
            const float phase = kTwoPi * static_cast<float> (noiseState_) * (1.0f / 4294967296.0f);
            if (k == 0)
                spec_[0] = mag;
            else if (k == m)
                spec_[1] = mag;
            else
            {
                spec_[static_cast<size_t> (2 * k)] = mag * std::cos (phase);
                spec_[static_cast<size_t> (2 * k + 1)] = mag * std::sin (phase);
            }
        }
    }
    else if (tap == Tap::Fine)
    {
        // Fine structure: divide out the envelope ("whitening"). Scaled by the
        // mean envelope level so the loudness stays comparable.
        float mean = 0.0f;
        for (int k = 0; k <= m; ++k)
            mean += logEnv_[static_cast<size_t> (k)];
        mean /= static_cast<float> (m + 1);
        spec_[0] *= std::exp (mean - logEnv_[0]);
        spec_[1] *= std::exp (mean - logEnv_[static_cast<size_t> (m)]);
        for (int k = 1; k < m; ++k)
        {
            const float g = std::exp (mean - logEnv_[static_cast<size_t> (k)]);
            spec_[static_cast<size_t> (2 * k)] *= g;
            spec_[static_cast<size_t> (2 * k + 1)] *= g;
        }
    }
    else
#endif
    {
        // Normal path: multiply magnitude, keep phase.
        spec_[0] *= std::exp (logGain_[0] + logNorm_);
        spec_[1] *= std::exp (logGain_[static_cast<size_t> (m)] + logNorm_);
        for (int k = 1; k < m; ++k)
        {
            const float g = std::exp (logGain_[static_cast<size_t> (k)] + logNorm_);
            spec_[static_cast<size_t> (2 * k)] *= g;
            spec_[static_cast<size_t> (2 * k + 1)] *= g;
        }
    }

#if TMBR_ENABLE_EXPLAIN
    for (int k = 0; k <= m; ++k)
        displayOut_[static_cast<size_t> (k)] = logEnv_[static_cast<size_t> (k)] + logGain_[static_cast<size_t> (k)] + logNorm_;
#endif
}

} // namespace tmbr::core
