#include "tmbr/Engine.h"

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
// short enough that consonants are not smeared too much. Costs 43 ms latency,
// which Ableton compensates (PDC). See docs/DECISIONS.md.
constexpr float kTargetWindowSeconds = 2048.0f / 48000.0f;

// Smoothing time constants. 50 ms for the ring parameters: fast enough to
// follow automation, slow enough that knob moves don't produce zipper noise.
// 20 ms for MIX and BYPASS (per sample): a click-free crossfade.
constexpr float kHopParamTau = 0.05f;
constexpr float kMixTau = 0.02f;

// FOLD knob 0..100 % maps to fold strength F = 0..3. F = 1 is where the axis
// starts folding back on itself (derivative of the warp reaches zero), so
// that point sits at 33 % of the knob.
constexpr float kMaxFold = 3.0f;

// Level match: the rotated spectrum is scaled so its energy equals the
// input's, smoothed over ~100 ms, limited to +-12 dB. Keeps loudness roughly
// constant while rotating (fair A/B, no level jumps). Below the energy gate
// (silence, tails) the gain is held instead of chasing noise.
constexpr float kLevelMatchTau = 0.1f;
constexpr float kLevelMatchMaxDb = 12.0f;
constexpr float kLevelMatchGate = 1.0e-6f; // frame energy (sum of |X|^2)

constexpr float kLn10Over20 = 0.115129254649702f;
} // namespace

int Engine::fftSizeForSampleRate (float sampleRate) noexcept
{
    // Smallest power of two whose duration is at least ~70 % of the target.
    // 44.1 / 48 kHz -> 2048, 88.2 / 96 kHz -> 4096, 192 kHz -> 8192.
    const float wanted = kTargetWindowSeconds * sampleRate;
    int n = 256;
    while (static_cast<float> (n) < 0.7f * wanted && n < 16384)
        n *= 2;
    return n;
}

bool Engine::prepare (float sampleRate, int maxBlockSize)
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
    const auto n = static_cast<size_t> (fftSize_);
    const auto bins = n / 2 + 1;

    if (! fft_.prepare (fftSize_) || ! envelope_.prepare (fft_) || ! ringWarp_.prepare (fftSize_, sampleRate))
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
    dryDelay_.assign (n, 0.0f);
    logMag_.assign (bins, 0.0f);
    logEnv_.assign (bins, 0.0f);
    logGain_.assign (bins, 0.0f);
    logEnvSmoothed_.assign (bins, 0.0f);
#if TMBR_ENABLE_EXPLAIN
    displayOut_.assign (bins, 0.0f);
#endif

    const float hopRate = sampleRate / static_cast<float> (hopSize_);
    for (OnePole* p : { &smRotate_, &smSpan_, &smFold_, &smDrift_, &smDetail_, &smLow_ })
        p->setTimeConstant (kHopParamTau, hopRate);
    smMix_.setTimeConstant (kMixTau, sampleRate);
    smBypass_.setTimeConstant (kMixTau, sampleRate);

    prepared_ = true;
    setAnalysisOptions (trueEnvIterations_, envSmoothingMs_); // recompute coefficient for this rate
    reset();
    firstFrame_ = true;
    return true;
}

void Engine::reset() noexcept
{
    if (! prepared_)
        return;
    for (auto* v : { &inBuf_, &frame_, &spec_, &outAcc_, &outFifo_, &dryDelay_, &logMag_, &logEnv_, &logGain_, &logEnvSmoothed_ })
        for (auto& x : *v)
            x = 0.0f;
#if TMBR_ENABLE_EXPLAIN
    for (auto& x : displayOut_)
        x = 0.0f;
    noiseState_ = 0x9e3779b9u;
#endif
    // The first frame is processed after one hop: the buffer starts filled
    // with N - hop zeros (this defines the latency of exactly N samples).
    inFill_ = fftSize_ - hopSize_;
    outPos_ = 0;
    dryPos_ = 0;
    logNorm_ = 0.0f;
    firstFrame_ = true;
    drift_.reset();

    smRotate_.snap (target_.rotate);
    smSpan_.snap (target_.span);
    smFold_.snap (target_.fold);
    smDrift_.snap (target_.drift);
    smDetail_.snap (target_.detail);
    smLow_.snap (target_.low);
    smMix_.snap (target_.mix * 0.01f);
    smBypass_.snap (target_.bypass ? 1.0f : 0.0f);
    ring_ = RingSettings {};
    resetRequested_ = false;
}

void Engine::setAnalysisOptions (int trueEnvelopeIterations, float envelopeSmoothingMs) noexcept
{
    trueEnvIterations_ = trueEnvelopeIterations < 0 ? 0 : (trueEnvelopeIterations > 32 ? 32 : trueEnvelopeIterations);
    envSmoothingMs_ = envelopeSmoothingMs > 0.0f ? envelopeSmoothingMs : 0.0f;
    if (prepared_ && envSmoothingMs_ > 0.0f)
    {
        const float hopSeconds = static_cast<float> (hopSize_) / sampleRate_;
        envSmoothCoeff_ = 1.0f - std::exp (-hopSeconds / (envSmoothingMs_ * 0.001f));
    }
    else
        envSmoothCoeff_ = 1.0f;
}

void Engine::setParams (const Params& p) noexcept
{
    // Clamp to the specified ranges: the core never trusts its caller.
    auto clampTo = [] (float v, ParamId id) {
        const auto& s = spec (id);
        if (! isFiniteFloat (v))
            return s.defaultValue;
        return v < s.minValue ? s.minValue : (v > s.maxValue ? s.maxValue : v);
    };
    target_ = p;
    target_.rotate = clampTo (p.rotate, ParamId::Rotate);
    target_.span = clampTo (p.span, ParamId::Span);
    target_.fold = clampTo (p.fold, ParamId::Fold);
    target_.drift = clampTo (p.drift, ParamId::Drift);
    target_.detail = clampTo (p.detail, ParamId::Detail);
    target_.low = clampTo (p.low, ParamId::Low);
    target_.mix = clampTo (p.mix, ParamId::Mix);
#if ! TMBR_ENABLE_EXPLAIN
    target_.tap = Tap::Output;
#endif

    smRotate_.setTarget (target_.rotate);
    smSpan_.setTarget (target_.span);
    smFold_.setTarget (target_.fold);
    smDrift_.setTarget (target_.drift);
    smDetail_.setTarget (target_.detail);
    smLow_.setTarget (target_.low);
    smMix_.setTarget (target_.mix * 0.01f);
    smBypass_.setTarget (target_.bypass ? 1.0f : 0.0f);
}

void Engine::process (const float* in, float* out, int numSamples) noexcept
{
    if (out == nullptr || numSamples <= 0)
        return;

    // Unprepared engine, missing input or oversized block: silence, not garbage.
    if (! prepared_ || in == nullptr || numSamples > maxBlockSize_)
    {
        for (int i = 0; i < numSamples; ++i)
            out[i] = 0.0f;
        return;
    }

    // A non-finite value appeared in the output during the last block: start
    // from a clean state rather than let it live on in the buffers.
    if (resetRequested_)
        reset();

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
}

float Engine::processSample (float x) noexcept
{
    // Dry path, delayed by N samples to line up with the processed path.
    const float dry = dryDelay_[static_cast<size_t> (dryPos_)];
    dryDelay_[static_cast<size_t> (dryPos_)] = x;
    if (++dryPos_ == fftSize_)
        dryPos_ = 0;

    // Wet path: collect input, emit finished samples, process a frame per hop.
    inBuf_[static_cast<size_t> (inFill_++)] = x;
    const float wet = outFifo_[static_cast<size_t> (outPos_++)];
    if (inFill_ == fftSize_)
        processFrame();

    const float mix = smMix_.next();
    const float bypass = smBypass_.next();

    float y;
    switch (target_.tap)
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

    if (target_.limiter)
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

void Engine::updateHopParameters() noexcept
{
    const float hopSeconds = static_cast<float> (hopSize_) / sampleRate_;
    const float driftAmount = smDrift_.next() * 0.01f;
    // The attractor always runs (at amount 0 it returns 0), so raising DRIFT
    // continues an ongoing motion instead of starting from a fixed point.
    const float driftTurns = drift_.advance (hopSeconds, driftAmount);

    ring_.rotateTurns = smRotate_.next() + driftTurns;
    ring_.spanOctaves = smSpan_.next();
    ring_.fold = smFold_.next() * 0.01f * kMaxFold;
    ring_.lowHz = smLow_.next();
    smDetail_.next();
}

void Engine::processFrame() noexcept
{
    const int n = fftSize_;
    const int m = n / 2;

    updateHopParameters();

    // Analysis.
    for (int i = 0; i < n; ++i)
        frame_[static_cast<size_t> (i)] = inBuf_[static_cast<size_t> (i)] * window_[static_cast<size_t> (i)];
    fft_.forward (frame_.data(), spec_.data());

    const int lifter = static_cast<int> (smDetail_.value() * 0.001f * sampleRate_ + 0.5f);
    envelope_.analyse (spec_.data(), lifter, logMag_.data(), logEnv_.data(), trueEnvIterations_);
    if (envSmoothCoeff_ < 1.0f)
    {
        // Smooth across frames. The very first frame after reset is taken as
        // is, so the smoother does not fade in from -inf.
        for (int k = 0; k <= m; ++k)
        {
            float& sm = logEnvSmoothed_[static_cast<size_t> (k)];
            sm = firstFrame_ ? logEnv_[static_cast<size_t> (k)] : sm + envSmoothCoeff_ * (logEnv_[static_cast<size_t> (k)] - sm);
            logEnv_[static_cast<size_t> (k)] = sm;
        }
    }
    firstFrame_ = false;
    ringWarp_.computeLogGain (logEnv_.data(), ring_, logGain_.data());
    if (gainLifterRatio_ > 0.0f)
        envelope_.smooth (logGain_.data(), static_cast<int> (gainLifterRatio_ * static_cast<float> (lifter) + 0.5f), logGain_.data());

    // Level match: energy before vs. after the gains.
    float eIn = 0.0f, eOut = 0.0f;
    for (int k = 0; k <= m; ++k)
    {
        const float re = k == 0 ? spec_[0] : (k == m ? spec_[1] : spec_[static_cast<size_t> (2 * k)]);
        const float im = (k == 0 || k == m) ? 0.0f : spec_[static_cast<size_t> (2 * k + 1)];
        const float p = re * re + im * im;
        eIn += p;
        eOut += p * std::exp (2.0f * logGain_[static_cast<size_t> (k)]);
    }
    if (eIn > kLevelMatchGate && eOut > kLevelMatchGate)
    {
        const float maxLog = kLevelMatchMaxDb * kLn10Over20;
        float targetLog = 0.5f * std::log (eIn / eOut);
        targetLog = targetLog > maxLog ? maxLog : (targetLog < -maxLog ? -maxLog : targetLog);
        const float hopSeconds = static_cast<float> (hopSize_) / sampleRate_;
        const float a = 1.0f - std::exp (-hopSeconds / kLevelMatchTau);
        logNorm_ += a * (targetLog - logNorm_);
    }

    // Apply. Normal path: multiply magnitude, keep phase.
    const Tap tap = target_.tap;
#if TMBR_ENABLE_EXPLAIN
    if (tap == Tap::EnvelopeIn || tap == Tap::EnvelopeOut)
    {
        // The envelope alone, made audible: its magnitude with random phases
        // (= shaped noise). Gated in silence so silence stays silence.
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
        spec_[0] *= std::exp (logGain_[0] + logNorm_);
        spec_[1] *= std::exp (logGain_[static_cast<size_t> (m)] + logNorm_);
        for (int k = 1; k < m; ++k)
        {
            const float g = std::exp (logGain_[static_cast<size_t> (k)] + logNorm_);
            spec_[static_cast<size_t> (2 * k)] *= g;
            spec_[static_cast<size_t> (2 * k + 1)] *= g;
        }
    }
    (void) tap;

#if TMBR_ENABLE_EXPLAIN
    for (int k = 0; k <= m; ++k)
        displayOut_[static_cast<size_t> (k)] = logEnv_[static_cast<size_t> (k)] + logGain_[static_cast<size_t> (k)] + logNorm_;
#endif

    // Synthesis and overlap-add.
    fft_.inverse (spec_.data(), frame_.data());
    for (int i = 0; i < n; ++i)
        outAcc_[static_cast<size_t> (i)] += frame_[static_cast<size_t> (i)] * window_[static_cast<size_t> (i)] * kOlaScale;

    // The first hop samples are now complete: hand them to the output FIFO,
    // then shift accumulator and input buffer by one hop.
    const int h = hopSize_;
    for (int i = 0; i < h; ++i)
        outFifo_[static_cast<size_t> (i)] = outAcc_[static_cast<size_t> (i)];
    for (int i = 0; i < n - h; ++i)
    {
        outAcc_[static_cast<size_t> (i)] = outAcc_[static_cast<size_t> (i + h)];
        inBuf_[static_cast<size_t> (i)] = inBuf_[static_cast<size_t> (i + h)];
    }
    for (int i = n - h; i < n; ++i)
        outAcc_[static_cast<size_t> (i)] = 0.0f;

    inFill_ = n - h;
    outPos_ = 0;
}

} // namespace tmbr::core
