#pragma once
// Host parameters (automation in Ableton) mapped 1:1 onto the core's
// parameter table of the flavor (tmbr/Parameters.h or MembraneParameters.h). The plugin adds no DSP meaning here:
// ranges, units and defaults come from the core.

#include "Flavor.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

namespace tmbr::plugin
{

// IDs of the parameters that are not in the core table.
inline constexpr const char* kBypassId = "bypass";
inline constexpr const char* kLimiterId = "limiter";
inline constexpr const char* kTapId = "tap";

// Version hint for all parameter IDs (VST3/AU need it to keep automation
// stable across plugin versions). Increment only for NEW parameters.
inline constexpr int kParamVersion = 1;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Text shown for a value (also in Ableton's automation lane).
juce::String formatValue (int index, float value);

// Cached raw-value pointers for lock-free reading on the audio thread.
struct ParameterReader
{
    explicit ParameterReader (juce::AudioProcessorValueTreeState& state);
    flavor::CoreParams read() const noexcept;

    std::array<std::atomic<float>*, static_cast<size_t> (flavor::kNumMain)> main {};
    std::atomic<float>* bypass = nullptr;
    std::atomic<float>* limiter = nullptr;
    std::atomic<float>* tap = nullptr;
};

} // namespace tmbr::plugin
