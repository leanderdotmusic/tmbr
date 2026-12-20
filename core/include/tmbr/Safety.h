#pragma once
// Numeric safety helpers shared by all core modules.
// Header-only and branch-light so they cost almost nothing per sample.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace tmbr::core
{

// Sample rates outside this range are rejected by prepare(). 8 kHz is the
// lowest rate any sensible host uses; 384 kHz is the highest rate common
// audio interfaces offer. The algorithm is specified for 44.1..96 kHz, but
// rejecting other rates would make hosts misbehave, so we accept a wider band.
inline constexpr float kMinSampleRate = 8000.0f;
inline constexpr float kMaxSampleRate = 384000.0f;

// Upper bound for the block size we accept in prepare(). Hosts rarely exceed
// 8192; 65536 leaves headroom for offline rendering without being absurd.
inline constexpr int kMaxSupportedBlockSize = 65536;

// True if x is neither NaN nor +/-Inf. Uses the bit pattern instead of
// std::isfinite because -ffast-math may optimise std::isfinite away.
inline bool isFiniteFloat (float x) noexcept
{
    std::uint32_t bits;
    std::memcpy (&bits, &x, sizeof (bits));
    // Exponent all ones means Inf or NaN.
    return (bits & 0x7f800000u) != 0x7f800000u;
}

} // namespace tmbr::core
