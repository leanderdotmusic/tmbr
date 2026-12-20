#include "tmbr/MembraneEngine.h"

#include "tmbr/Safety.h"

#include <cmath>

namespace tmbr::core
{

namespace
{
constexpr float kTwoPi = 6.28318530717959f;
constexpr float kLnToDb = 8.68588963806504f;     // 20 / ln(10)
constexpr float kDbToLn = 0.115129254649702f;    // ln(10) / 20

// Band layout: 64 bands, log-spaced from 40 Hz to 16 kHz (8.6 octaves, about
// 7.3 bands per octave). Covers voice fundamentals to air; a band is ~1/7 oct
// wide, finer than any formant, coarse enough to keep the lattice cheap.
constexpr float kLowestBandHz = 40.0f;
constexpr float kHighestBandHz = 16000.0f;

// The envelope resolution is fixed at 2.5 ms (concept A's default DETAIL):
// resolves formants, stays below the pitch period of most voices.
constexpr float kDetailSeconds = 0.0025f;

// MASS 0..100 % -> natural frequency 12 Hz (light, follows within ~80 ms)
// .. 0.3 Hz (heavy, seconds of lag), logarithmic so each knob step feels
// alike. 12 Hz is kept well below the hop rate (~94 Hz) for a smooth motion.
constexpr float kLightHz = 12.0f;
constexpr float kHeavyHz = 0.3f;

// TENSION 0..100 % -> coupling w_t = 0 .. 60 rad/s, squared mapping for fine
// control at low values. 60 rad/s ~ 60 bands/s ~ 8 octaves per second wave
// speed; the membrane additionally clamps it for stability.
constexpr float kMaxWaveRadPerSec = 60.0f;

// DAMP 0..100 % -> damping ratio 0.03 (rings for seconds) .. 2 (overdamped,
// pure lag), logarithmic.
constexpr float kMinZeta = 0.03f;
constexpr float kMaxZeta = 2.0f;

// DRIVE self-excitation: a slow spectral ripple (1.5 cycles across the band
// range) added to the membrane's target, amplitude up to +-6 dB, scaled by a
// Lorenz attractor so it swells and reverses irregularly. Gives static
// sounds something to react to.
constexpr float kSelfDriveDb = 6.0f;
constexpr float kRippleCycles = 1.5f;
constexpr float kRippleTurnsPerSecond = 0.1f;

// Same gain limits as concept A (FormantRing): +24 / -36 dB per bin.
constexpr float kMaxGainDb = 24.0f;
constexpr float kMinGainDb = -36.0f;

// Smoothing of the knobs per hop (50 ms, as in concept A).
constexpr float kHopParamTau = 0.05f;

float bandsPerOctave() noexcept
{
    return static_cast<float> (FormantMembrane::kNumBands - 1) / std::log2 (kHighestBandHz / kLowestBandHz);
}

template <typename Array>
float interpolate (const Array& a, float pos) noexcept
{
    const int last = static_cast<int> (a.size()) - 1;
    if (! (pos > 0.0f)) // also NaN
        return a[0];
    if (pos >= static_cast<float> (last))
        return a[static_cast<size_t> (last)];
    const int i = static_cast<int> (pos);
    const float f = pos - static_cast<float> (i);
    return a[static_cast<size_t> (i)] + f * (a[static_cast<size_t> (i + 1)] - a[static_cast<size_t> (i)]);
}

float logMap (float percent, float at0, float at100) noexcept
{
    return at0 * std::pow (at100 / at0, percent * 0.01f);
}
} // namespace

float MembraneEngine::bandHz (int band) noexcept
{
    return kLowestBandHz * std::pow (kHighestBandHz / kLowestBandHz, static_cast<float> (band) / static_cast<float> (kNumBands - 1));
}

bool MembraneEngine::onPrepare()
{
    const int m = fftSize_ / 2;
    const float binHz = sampleRate_ / static_cast<float> (fftSize_);
    const float ratio = std::pow (kHighestBandHz / kLowestBandHz, 0.5f / static_cast<float> (kNumBands - 1)); // half band step

    for (int b = 0; b < kNumBands; ++b)
    {
        const float hz = bandHz (b);
        // Band edges at the geometric midpoints to the neighbours.
        int lo = static_cast<int> (std::ceil (hz / ratio / binHz));
        int hi = static_cast<int> (std::floor (hz * ratio / binHz));
        lo = lo < 1 ? 1 : (lo > m ? m : lo);
        hi = hi < 1 ? 1 : (hi > m ? m : hi);
        bandLoBin_[static_cast<size_t> (b)] = lo;
        bandHiBin_[static_cast<size_t> (b)] = hi;
        bandPosBin_[static_cast<size_t> (b)] = hz / binHz;
    }

    binBandPos_.assign (static_cast<size_t> (m + 1), 0.0f);
    const float bpo = bandsPerOctave();
    for (int k = 1; k <= m; ++k)
        binBandPos_[static_cast<size_t> (k)] = (std::log2 (static_cast<float> (k) * binHz) - std::log2 (kLowestBandHz)) * bpo;
    binBandPos_[0] = binBandPos_[1];

    const float hopRate = sampleRate_ / static_cast<float> (hopSize_);
    for (OnePole* p : { &smMass_, &smTension_, &smDamp_, &smDrive_, &smDepth_, &smTilt_ })
        p->setTimeConstant (kHopParamTau, hopRate);
    lifter_ = static_cast<int> (kDetailSeconds * sampleRate_ + 0.5f);
    return true;
}

void MembraneEngine::onReset() noexcept
{
    membrane_.reset();
    chaos_.reset();
    ripplePhase_ = 0.0f;
    shape_.fill (0.0f);
    target_.fill (0.0f);
    gainDb_.fill (0.0f);
    smMass_.snap (params_.mass);
    smTension_.snap (params_.tension);
    smDamp_.snap (params_.damp);
    smDrive_.snap (params_.drive);
    smDepth_.snap (params_.depth);
    smTilt_.snap (params_.tilt);
}

void MembraneEngine::setParams (const MembraneParams& p) noexcept
{
    auto clampTo = [] (float v, MembraneParamId id) {
        const auto& s = spec (id);
        if (! isFiniteFloat (v))
            return s.defaultValue;
        return v < s.minValue ? s.minValue : (v > s.maxValue ? s.maxValue : v);
    };
    params_ = p;
    params_.mass = clampTo (p.mass, MembraneParamId::Mass);
    params_.tension = clampTo (p.tension, MembraneParamId::Tension);
    params_.damp = clampTo (p.damp, MembraneParamId::Damp);
    params_.drive = clampTo (p.drive, MembraneParamId::Drive);
    params_.depth = clampTo (p.depth, MembraneParamId::Depth);
    params_.tilt = clampTo (p.tilt, MembraneParamId::Tilt);
    params_.mix = clampTo (p.mix, MembraneParamId::Mix);
    setShellParams (params_.mix, params_.bypass, params_.limiter, params_.tap);

    smMass_.setTarget (params_.mass);
    smTension_.setTarget (params_.tension);
    smDamp_.setTarget (params_.damp);
    smDrive_.setTarget (params_.drive);
    smDepth_.setTarget (params_.depth);
    smTilt_.setTarget (params_.tilt);
}

void MembraneEngine::beginFrame() noexcept
{
    const float t = smTension_.next() * 0.01f;
    const float drive = smDrive_.next() * 0.01f;
    settings_.naturalHz = logMap (smMass_.next(), kLightHz, kHeavyHz);
    settings_.waveRadPerSec = kMaxWaveRadPerSec * t * t;
    settings_.dampingRatio = logMap (smDamp_.next(), kMinZeta, kMaxZeta);
    settings_.drive = drive;
    depth_ = smDepth_.next() * 0.01f;
    tiltOct_ = smTilt_.next();

    // The attractor always runs, so raising DRIVE joins an ongoing motion.
    chaos_.advance (hopSeconds(), drive);
    rippleDb_ = kSelfDriveDb * drive * chaos_.position();
    ripplePhase_ += kRippleTurnsPerSecond * hopSeconds();
    ripplePhase_ -= std::floor (ripplePhase_);
}

void MembraneEngine::spectralSlice (int index) noexcept
{
    // Envelope slices (one FFT each), then bands + membrane + gain + apply.
    if (index < envelopeSliceCount (kTrueEnvIterations))
        envelopeSlice (index, lifter_);
    else
        finishFrame();
}

void MembraneEngine::sampleBands() noexcept
{
    float mean = 0.0f;
    for (int b = 0; b < kNumBands; ++b)
    {
        const int lo = bandLoBin_[static_cast<size_t> (b)];
        const int hi = bandHiBin_[static_cast<size_t> (b)];
        float v;
        if (hi - lo >= 1)
        {
            // Several bins in this band: average, so narrow envelope wiggles
            // at high frequencies do not alias into the band value.
            v = 0.0f;
            for (int k = lo; k <= hi; ++k)
                v += logEnv_[static_cast<size_t> (k)];
            v /= static_cast<float> (hi - lo + 1);
        }
        else
        {
            // Narrower than a bin (low bands): interpolate at the centre.
            v = interpolate (logEnv_, bandPosBin_[static_cast<size_t> (b)]);
        }
        v *= kLnToDb;
        if (! isFiniteFloat (v))
            v = 0.0f;
        shape_[static_cast<size_t> (b)] = v;
        mean += v;
    }
    mean /= static_cast<float> (kNumBands);
    for (auto& v : shape_)
        v -= mean;
}

void MembraneEngine::finishFrame() noexcept
{
    sampleBands();

    // Rest position: the shape, shifted by TILT along the band axis, plus the
    // chaotic ripple of DRIVE.
    const float shiftBands = tiltOct_ * bandsPerOctave();
    for (int b = 0; b < kNumBands; ++b)
    {
        const float ripple = rippleDb_ * std::cos (kTwoPi * (kRippleCycles * static_cast<float> (b) / static_cast<float> (kNumBands - 1) + ripplePhase_));
        target_[static_cast<size_t> (b)] = interpolate (shape_, static_cast<float> (b) - shiftBands) + ripple;
    }

    membrane_.step (target_, settings_, hopSeconds());

    const auto& e = membrane_.position();
    for (int b = 0; b < kNumBands; ++b)
        gainDb_[static_cast<size_t> (b)] = depth_ * (e[static_cast<size_t> (b)] - shape_[static_cast<size_t> (b)]);

    const int m = fftSize_ / 2;
    for (int k = 0; k <= m; ++k)
    {
        float g = interpolate (gainDb_, binBandPos_[static_cast<size_t> (k)]);
        g = g > kMaxGainDb ? kMaxGainDb : (g < kMinGainDb ? kMinGainDb : g);
        logGain_[static_cast<size_t> (k)] = g * kDbToLn;
    }

    updateLevelMatch();
    applyGainAndTaps();
}

} // namespace tmbr::core
