#pragma once
// tmbr core – mono processing engine.
//
// WHY this file looks the way it does:
// - The core is MONO: one Engine processes one channel. Stereo logic lives in
//   plugin/. That makes the Daisy port (mono) trivial and keeps stereo
//   decisions explicit and switchable (see docs/ARCHITECTURE.md).
// - No JUCE, no exceptions, no RTTI, no heap allocation in process().
//   Everything that needs memory is allocated in prepare().
// - float only in the audio path (Cortex-M7 has a single-precision FPU).
//
// Phase 1: the engine is a neutral passthrough with a NaN/Inf guard.
// The real timbre algorithm arrives in Phase 2.

#include <cstdint>

namespace tmbr::core
{

class Engine
{
public:
    Engine() = default;

    // Call before processing and whenever sample rate or max block size change.
    // Not real-time safe (may allocate in later phases). Returns false if the
    // arguments are unusable (the engine then outputs silence).
    bool prepare (float sampleRate, int maxBlockSize) noexcept;

    // Clears all internal state (transport stop, offline export start).
    // Real-time safe. After reset() the output is deterministic again.
    void reset() noexcept;

    // Processes numSamples samples. in and out may point to the same buffer.
    // Real-time safe: no allocation, no locks, no I/O. Any block size from 0
    // up to the value given to prepare() is allowed.
    void process (const float* in, float* out, int numSamples) noexcept;

    // Processing latency in samples, to be reported to the host (PDC).
    int latencySamples() const noexcept { return 0; }

    bool isPrepared() const noexcept { return prepared_; }
    float sampleRate() const noexcept { return sampleRate_; }

    // Number of non-finite input samples replaced since the last reset().
    // Diagnostic only; lets tests and the UI see that the guard triggered.
    std::uint32_t sanitizedSampleCount() const noexcept { return sanitized_; }

private:
    float sampleRate_ = 0.0f;
    int maxBlockSize_ = 0;
    bool prepared_ = false;
    std::uint32_t sanitized_ = 0;
};

} // namespace tmbr::core
