#include "Parameters.h"

#include <cmath>

namespace tmbr::plugin
{

juce::String formatValue (int index, float v)
{
    return flavor::formatValue (index, v);
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < flavor::kNumMain; ++i)
    {
        const auto& s = flavor::kSpecs[i];
        juce::NormalisableRange<float> range (s.minValue, s.maxValue);
        if (s.scale == core::Scale::Logarithmic)
        {
            // Equal knob travel = equal frequency ratio.
            const float lo = s.minValue, hi = s.maxValue;
            range = juce::NormalisableRange<float> (
                lo, hi,
                [] (float start, float end, float norm) { return start * std::pow (end / start, norm); },
                [] (float start, float end, float value) { return std::log (value / start) / std::log (end / start); });
        }
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { s.id, kParamVersion }, s.label, range, s.defaultValue,
            juce::AudioParameterFloatAttributes()
                .withLabel (s.unit)
                .withStringFromValueFunction ([i] (float v, int) { return formatValue (i, v); })));
    }

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { kBypassId, kParamVersion }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { kLimiterId, kParamVersion }, "Limiter", true));

    juce::StringArray taps;
    for (const char* t : core::kTapLabels)
        taps.add (t);
    // Listening taps are a diagnostic: not automatable, but saved with the set.
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { kTapId, kParamVersion }, "Listen", taps, 0,
                                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    return layout;
}

ParameterReader::ParameterReader (juce::AudioProcessorValueTreeState& state)
{
    for (int i = 0; i < flavor::kNumMain; ++i)
        main[static_cast<size_t> (i)] = state.getRawParameterValue (flavor::kSpecs[i].id);
    bypass = state.getRawParameterValue (kBypassId);
    limiter = state.getRawParameterValue (kLimiterId);
    tap = state.getRawParameterValue (kTapId);
}

flavor::CoreParams ParameterReader::read() const noexcept
{
    std::array<float, static_cast<size_t> (flavor::kNumMain)> v {};
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = main[i]->load (std::memory_order_relaxed);
    const int t = static_cast<int> (tap->load (std::memory_order_relaxed) + 0.5f);
    return flavor::makeParams (v, bypass->load (std::memory_order_relaxed) > 0.5f, limiter->load (std::memory_order_relaxed) > 0.5f,
                               static_cast<core::Tap> (juce::jlimit (0, static_cast<int> (core::Tap::Count) - 1, t)));
}

} // namespace tmbr::plugin
