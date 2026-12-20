#pragma once
// Portable real-input FFT (radix-2), implementing IFft.
//
// HOW it works, briefly: a real signal of length N is packed into a complex
// signal of length N/2 (even samples -> real part, odd samples -> imaginary
// part). One complex FFT of half the length plus a cheap "untangling" step
// gives the spectrum of the real signal. This halves the work compared with
// a complex FFT of length N.
//
// WHY our own instead of pffft/JUCE: the core must build without JUCE, and
// for the tests we want zero external dependencies. Performance on desktop is
// far below 1 % CPU at our sizes (see tools/bench). On the Daisy, CMSIS-DSP
// replaces this class.

#include "tmbr/IFft.h"

#include <vector>

namespace tmbr::core
{

class RealFft final : public IFft
{
public:
    // Allocates tables for length n (power of two, >= 4). Not real-time safe.
    // Returns false for invalid n.
    bool prepare (int n);

    int size() const noexcept override { return n_; }
    void forward (const float* time, float* spectrum) noexcept override;
    void inverse (const float* spectrum, float* time) noexcept override;

private:
    // In-place complex FFT of length m_ on interleaved (re, im) data.
    // sign = -1 forward, +1 inverse (unscaled).
    void complexFft (float* data, float sign) noexcept;

    int n_ = 0;
    int m_ = 0;                       // n_ / 2, length of the complex FFT
    std::vector<int> bitRev_;         // bit-reversal permutation for m_
    std::vector<float> cosTable_;     // cos(2*pi*k/n_), k = 0 .. n_/2
    std::vector<float> sinTable_;     // sin(2*pi*k/n_), k = 0 .. n_/2
    std::vector<float> work_;         // 2*m_ floats scratch
};

} // namespace tmbr::core
