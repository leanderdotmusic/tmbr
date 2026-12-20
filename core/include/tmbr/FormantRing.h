#pragma once
// Formant rotation on a circular log-frequency axis ("Shepard envelope").
//
// The frequency range LOW .. LOW*2^SPAN is bent into a ring. Each output
// frequency on the ring reads the envelope from another place on the ring:
// rotation shifts all formants up (or down), and what leaves the top re-enters
// at the bottom. Fold additionally bends/folds the axis. The result is a gain
// per FFT bin: new envelope / old envelope. Phases are never touched, so the
// pitch stays where it is. Formulas: docs/DSP_NOTES.md.

#include <vector>

namespace tmbr::core
{

struct RingSettings
{
    float rotateTurns = 0.0f; // rotation incl. drift, in turns (1 = full circle)
    float spanOctaves = 6.0f; // ring circumference
    float fold = 0.0f;        // fold strength F (0 = none, >1 = folding)
    float lowHz = 100.0f;     // bottom of the ring
};

// Gain limits for one bin. Without them, rotating a loud region onto a nearly
// silent one would amplify noise by 60 dB or more. +24 dB still lets the
// "sibilance into the bass" effect be strong; -36 dB is deep enough to remove
// a formant convincingly.
inline constexpr float kMaxGainDb = 24.0f;
inline constexpr float kMinGainDb = -36.0f;

class FormantRing
{
public:
    // Precomputes log2 of every bin frequency. Not real-time safe.
    bool prepare (int fftSize, float sampleRate);

    // logEnv: N/2+1 values (natural log). logGain: N/2+1 outputs (natural log).
    // Bins outside the ring get gain 0 (= x1). Real-time safe.
    void computeLogGain (const float* logEnv, const RingSettings& s, float* logGain) const noexcept;

    // True if the settings cannot change anything (exact passthrough).
    static bool isNeutral (const RingSettings& s) noexcept;

private:
    // Linear interpolation of logEnv at a (fractional) frequency in Hz.
    float envelopeAt (const float* logEnv, float hz) const noexcept;

    int numBins_ = 0; // N/2 + 1
    float binHz_ = 0.0f;
    std::vector<float> log2BinHz_; // log2(k * binHz), k >= 1
};

} // namespace tmbr::core
