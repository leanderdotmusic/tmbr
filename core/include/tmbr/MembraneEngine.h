#pragma once
// tmbr core – concept C, "formant medium" (mono).
//
// The spectral envelope does not shape the output directly; it pulls on a
// mass-spring membrane (FormantMembrane) laid along the log-frequency axis.
// The output timbre is the membrane: it follows the voice with inertia,
// overshoots, rings and sends waves along the frequency axis. Pitch is
// preserved because only magnitudes change (phases untouched).
//
// Per frame:
//   envelope (true envelope, 2.5 ms) -> 64 log bands in dB
//   -> remove the band mean (only the SHAPE gets inertia; loudness and
//      transients pass instantly, otherwise every attack would be swallowed)
//   -> target = shape shifted by TILT + chaotic ripple (DRIVE)
//   -> membrane step -> gain per band = DEPTH * (membrane - shape)
//   -> interpolated to the FFT bins, clamped -> level match -> apply.
//
// The STFT shell (latency, dry path, taps, limiter, slice schedule) is
// SpectralEngine.

#include "tmbr/FormantMembrane.h"
#include "tmbr/MembraneParameters.h"
#include "tmbr/Modulation.h"
#include "tmbr/SpectralEngine.h"

#include <array>
#include <vector>

namespace tmbr::core
{

class MembraneEngine final : public SpectralEngine
{
public:
    static constexpr int kNumBands = FormantMembrane::kNumBands;

    MembraneEngine() = default;

    // New parameter targets. Real-time safe; changes are smoothed internally.
    void setParams (const MembraneParams& p) noexcept;

    // Centre frequency of a membrane band.
    static float bandHz (int band) noexcept;

#if TMBR_ENABLE_EXPLAIN
    // The latest membrane state for the visualisation (dB, mean removed).
    const FormantMembrane::Bands& membraneDb() const noexcept { return membrane_.position(); }
    const FormantMembrane::Bands& targetDb() const noexcept { return target_; }
#endif

    // The settings the knobs currently map to (for tests and docs).
    MembraneSettings currentSettings() const noexcept { return settings_; }

private:
    bool onPrepare() override;
    void onReset() noexcept override;
    void beginFrame() noexcept override;
    int numSpectralSlices() const noexcept override { return envelopeSliceCount (kTrueEnvIterations) + 1; }
    void spectralSlice (int index) noexcept override;
    void finishFrame() noexcept;
    void sampleBands() noexcept;

    static constexpr int kTrueEnvIterations = 4; // same envelope as concept A

    FormantMembrane membrane_;
    LorenzDrift chaos_;
    MembraneSettings settings_;

    // Band <-> bin mapping, computed in prepare().
    std::array<int, kNumBands> bandLoBin_ {}, bandHiBin_ {};
    std::array<float, kNumBands> bandPosBin_ {}; // fractional bin of the band centre
    std::vector<float> binBandPos_;              // N/2+1: fractional band index per bin

    FormantMembrane::Bands shape_ {};  // envelope shape (dB, mean removed)
    FormantMembrane::Bands target_ {}; // membrane rest position
    FormantMembrane::Bands gainDb_ {};

    MembraneParams params_;
    OnePole smMass_, smTension_, smDamp_, smDrive_, smDepth_, smTilt_; // per hop
    float ripplePhase_ = 0.0f; // turns
    float depth_ = 1.0f;
    float tiltOct_ = 0.0f;
    float rippleDb_ = 0.0f;
    int lifter_ = 0;
};

} // namespace tmbr::core
