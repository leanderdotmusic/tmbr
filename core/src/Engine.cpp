#include "tmbr/Engine.h"

#include "tmbr/Safety.h"

namespace tmbr::core
{

bool Engine::prepare (float sampleRate, int maxBlockSize) noexcept
{
    prepared_ = false;
    if (! isFiniteFloat (sampleRate) || sampleRate < kMinSampleRate || sampleRate > kMaxSampleRate)
        return false;
    if (maxBlockSize < 1 || maxBlockSize > kMaxSupportedBlockSize)
        return false;

    sampleRate_ = sampleRate;
    maxBlockSize_ = maxBlockSize;
    reset();
    prepared_ = true;
    return true;
}

void Engine::reset() noexcept
{
    sanitized_ = 0;
}

void Engine::process (const float* in, float* out, int numSamples) noexcept
{
    if (out == nullptr || numSamples <= 0)
        return;

    // Unprepared engine or missing input: output silence rather than garbage.
    // Hosts may call process before prepare in edge cases (e.g. plugin scan).
    if (! prepared_ || in == nullptr || numSamples > maxBlockSize_)
    {
        for (int i = 0; i < numSamples; ++i)
            out[i] = 0.0f;
        return;
    }

    // Phase 1: neutral passthrough. Non-finite input is replaced by 0 so a
    // broken upstream plugin cannot poison later stages (Phase 2+ keeps state
    // across blocks, where one NaN would otherwise persist forever).
    for (int i = 0; i < numSamples; ++i)
    {
        const float x = in[i];
        if (isFiniteFloat (x))
        {
            out[i] = x;
        }
        else
        {
            out[i] = 0.0f;
            ++sanitized_;
        }
    }
}

} // namespace tmbr::core
