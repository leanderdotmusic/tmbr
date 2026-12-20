#include "tmbr/Engine.h"

#include "tmbr/Safety.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
// Smoothing of the ring parameters per hop: 50 ms is fast enough to follow
// automation, slow enough that knob moves don't produce zipper noise.
constexpr float kHopParamTau = 0.05f;

// FOLD knob 0..100 % maps to fold strength F = 0..3. F = 1 is where the axis
// starts folding back on itself (derivative of the warp reaches zero), so
// that point sits at 33 % of the knob.
constexpr float kMaxFold = 3.0f;

// Upper limit for true-envelope iterations (measurement hook only).
constexpr int kMaxTrueEnvIterations = 32;
} // namespace

bool Engine::onPrepare()
{
    if (! ringWarp_.prepare (fftSize_, sampleRate_))
        return false;
    logEnvSmoothed_.assign (static_cast<size_t> (fftSize_ / 2 + 1), 0.0f);

    const float hopRate = sampleRate_ / static_cast<float> (hopSize_);
    for (OnePole* p : { &smRotate_, &smSpan_, &smFold_, &smDrift_, &smDetail_, &smLow_ })
        p->setTimeConstant (kHopParamTau, hopRate);
    setAnalysisOptions (trueEnvIterations_, envSmoothingMs_); // coefficient for this rate
    return true;
}

void Engine::onReset() noexcept
{
    for (auto& x : logEnvSmoothed_)
        x = 0.0f;
    firstFrame_ = true;
    drift_.reset();
    smRotate_.snap (target_.rotate);
    smSpan_.snap (target_.span);
    smFold_.snap (target_.fold);
    smDrift_.snap (target_.drift);
    smDetail_.snap (target_.detail);
    smLow_.snap (target_.low);
    ring_ = RingSettings {};
    frameLifter_ = 0;
    frameIterations_ = 0;
}

void Engine::setAnalysisOptions (int trueEnvelopeIterations, float envelopeSmoothingMs) noexcept
{
    trueEnvIterations_ = trueEnvelopeIterations < 0 ? 0 : (trueEnvelopeIterations > kMaxTrueEnvIterations ? kMaxTrueEnvIterations : trueEnvelopeIterations);
    envSmoothingMs_ = envelopeSmoothingMs > 0.0f ? envelopeSmoothingMs : 0.0f;
    // Before prepare() the hop is unknown; onPrepare() calls this again.
    if (envSmoothingMs_ > 0.0f && sampleRate_ > 0.0f && hopSize_ > 0)
        envSmoothCoeff_ = 1.0f - std::exp (-hopSeconds() / (envSmoothingMs_ * 0.001f));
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
    setShellParams (target_.mix, target_.bypass, target_.limiter, target_.tap);

    smRotate_.setTarget (target_.rotate);
    smSpan_.setTarget (target_.span);
    smFold_.setTarget (target_.fold);
    smDrift_.setTarget (target_.drift);
    smDetail_.setTarget (target_.detail);
    smLow_.setTarget (target_.low);
}

void Engine::beginFrame() noexcept
{
    const float driftAmount = smDrift_.next() * 0.01f;
    // The attractor always runs (at amount 0 it returns 0), so raising DRIFT
    // continues an ongoing motion instead of starting from a fixed point.
    const float driftTurns = drift_.advance (hopSeconds(), driftAmount);

    ring_.rotateTurns = smRotate_.next() + driftTurns;
    ring_.spanOctaves = smSpan_.next();
    ring_.fold = smFold_.next() * 0.01f * kMaxFold;
    ring_.lowHz = smLow_.next();
    frameLifter_ = static_cast<int> (smDetail_.next() * 0.001f * sampleRate_ + 0.5f);
    frameIterations_ = trueEnvIterations_;
    frameGainLifter_ = gainLifterRatio_ > 0.0f ? static_cast<int> (gainLifterRatio_ * static_cast<float> (frameLifter_) + 0.5f) : 0;
}

void Engine::spectralSlice (int index) noexcept
{
    // Envelope slices (log magnitude, smoothing, true-envelope iterations),
    // then: ring warp + start of the gain lifter, then end of the gain
    // lifter + level match + apply. About one FFT per slice.
    const int env = envelopeSliceCount (frameIterations_);
    if (index < env)
    {
        envelopeSlice (index, frameLifter_);
        return;
    }

    const int m = fftSize_ / 2;
    if (index == env)
    {
        if (envSmoothCoeff_ < 1.0f)
        {
            // Smooth across frames. The very first frame after reset is taken
            // as is, so the smoother does not fade in from -inf.
            for (int k = 0; k <= m; ++k)
            {
                float& sm = logEnvSmoothed_[static_cast<size_t> (k)];
                sm = firstFrame_ ? logEnv_[static_cast<size_t> (k)] : sm + envSmoothCoeff_ * (logEnv_[static_cast<size_t> (k)] - sm);
                logEnv_[static_cast<size_t> (k)] = sm;
            }
        }
        firstFrame_ = false;
        ringWarp_.computeLogGain (logEnv_.data(), ring_, logGain_.data());
        if (frameGainLifter_ > 0)
            envelope_.smoothBegin (logGain_.data(), frameGainLifter_);
        return;
    }

    if (frameGainLifter_ > 0)
        envelope_.smoothEnd (logGain_.data());
    updateLevelMatch();
    applyGainAndTaps();
}

} // namespace tmbr::core
