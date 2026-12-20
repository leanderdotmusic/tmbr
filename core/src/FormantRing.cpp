#include "tmbr/FormantRing.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
constexpr float kTwoPi = 6.28318530717959f;
constexpr float kLn10Over20 = 0.115129254649702f; // dB -> natural log of amplitude

// Width of the crossfade at the ring's seam (where the top joins the bottom),
// in octaves. Without it the borrowed envelope would jump from "bright top"
// to "dark bottom" at one frequency – an audible edge. Half an octave is wide
// enough to hide the joint and narrow enough to keep the wrap distinct.
constexpr float kSeamWidthOct = 0.5f;

// Width of the fade at the ring's two ends, in octaves. Outside the ring the
// gain is 1; the fade avoids a gain step at LOW and at LOW*2^SPAN, which would
// smear in time like a very steep filter. Half an octave: first renders with
// 1/3 octave showed ~30 dB cliffs at the ring top (see docs/DSP_NOTES.md).
constexpr float kEdgeFadeOct = 0.5f;

// Settings closer to identity than this are treated as exactly neutral.
constexpr float kNeutralEpsilon = 1.0e-6f;

inline float smoothstep (float x)
{
    if (x <= 0.0f)
        return 0.0f;
    if (x >= 1.0f)
        return 1.0f;
    return x * x * (3.0f - 2.0f * x);
}
} // namespace

bool FormantRing::prepare (int fftSize, float sampleRate)
{
    if (fftSize < 4 || sampleRate <= 0.0f)
        return false;
    numBins_ = fftSize / 2 + 1;
    binHz_ = sampleRate / static_cast<float> (fftSize);
    log2BinHz_.assign (static_cast<size_t> (numBins_), 0.0f);
    for (int k = 1; k < numBins_; ++k)
        log2BinHz_[static_cast<size_t> (k)] = std::log2 (static_cast<float> (k) * binHz_);
    return true;
}

bool FormantRing::isNeutral (const RingSettings& s) noexcept
{
    // A whole number of turns maps every point onto itself.
    const float r = s.rotateTurns - std::round (s.rotateTurns);
    return std::fabs (r) < kNeutralEpsilon && std::fabs (s.fold) < kNeutralEpsilon;
}

float FormantRing::envelopeAt (const float* logEnv, float hz) const noexcept
{
    float pos = hz / binHz_;
    const float last = static_cast<float> (numBins_ - 1);
    if (! (pos > 0.0f)) // also catches NaN
        pos = 0.0f;
    if (pos > last)
        pos = last;
    const int i = static_cast<int> (pos);
    if (i >= numBins_ - 1)
        return logEnv[numBins_ - 1];
    const float frac = pos - static_cast<float> (i);
    return logEnv[i] + frac * (logEnv[i + 1] - logEnv[i]);
}

void FormantRing::computeLogGain (const float* logEnv, const RingSettings& s, float* logGain) const noexcept
{
    for (int k = 0; k < numBins_; ++k)
        logGain[k] = 0.0f;
    if (isNeutral (s) || s.spanOctaves <= 0.0f || s.lowHz <= 0.0f)
        return;

    const float span = s.spanOctaves;
    const float log2Low = std::log2 (s.lowHz);
    const float invSpan = 1.0f / span;
    const float seam = kSeamWidthOct * invSpan < 0.25f ? kSeamWidthOct * invSpan : 0.25f; // in ring units
    const float edge = kEdgeFadeOct * invSpan < 0.25f ? kEdgeFadeOct * invSpan : 0.25f;
    const float foldScale = s.fold / kTwoPi;
    const float maxLog = kMaxGainDb * kLn10Over20;
    const float minLog = kMinGainDb * kLn10Over20;

    for (int k = 1; k < numBins_; ++k)
    {
        // Position of this output bin on the ring, 0..1.
        const float u = (log2BinHz_[static_cast<size_t> (k)] - log2Low) * invSpan;
        if (u <= 0.0f || u >= 1.0f)
            continue; // outside the ring: untouched

        // Where on the ring this bin borrows its envelope from:
        // rotation shifts, the sine term bends (fold < 1) or folds (fold > 1).
        const float sourceRaw = u - s.rotateTurns + foldScale * std::sin (kTwoPi * u);
        const float source = sourceRaw - std::floor (sourceRaw);

        float lnE = envelopeAt (logEnv, std::exp2 (log2Low + span * source));

        // Seam: near the top of the ring, blend towards the envelope just
        // below the ring's bottom, so the ring is continuous where top meets
        // bottom. The blend is scaled by how far this bin is displaced
        // (circular distance): bins that read from (almost) their own position
        // need no seam handling, which keeps tiny rotations clean.
        if (source > 1.0f - seam)
        {
            float disp = std::fabs (sourceRaw - u);
            disp -= std::floor (disp);
            disp = disp < 0.5f ? disp : 1.0f - disp;
            const float a = smoothstep ((source - (1.0f - seam)) / seam) * smoothstep (disp / seam);
            const float below = envelopeAt (logEnv, std::exp2 (log2Low + span * (source - 1.0f)));
            lnE += a * (below - lnE);
        }

        float g = lnE - logEnv[k];
        g = g > maxLog ? maxLog : (g < minLog ? minLog : g);

        // Fade to unity gain at both ends of the ring.
        const float distToEnd = u < 1.0f - u ? u : 1.0f - u;
        logGain[k] = g * smoothstep (distToEnd / edge);
    }
}

} // namespace tmbr::core
