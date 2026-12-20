#include "Parameters.h"

#include <cmath>

namespace tmbr::plugin
{

using core::ParamId;

juce::String formatValue (ParamId id, float v)
{
    switch (id)
    {
        case ParamId::Rotate:
            return (v > 0.0005f ? "+" : "") + juce::String (v, 3) + " turn";
        case ParamId::Span:
            return juce::String (v, 1) + " oct";
        case ParamId::Fold:
        case ParamId::Drift:
        case ParamId::Mix:
            return juce::String (juce::roundToInt (v)) + " %";
        case ParamId::Detail:
            return juce::String (v, 1) + " ms";
        case ParamId::Low:
            return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        case ParamId::Count:
        default:
            return juce::String (v);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < static_cast<int> (ParamId::Count); ++i)
    {
        const auto id = static_cast<ParamId> (i);
        const auto& s = core::spec (id);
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
                .withStringFromValueFunction ([id] (float v, int) { return formatValue (id, v); })));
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
    for (int i = 0; i < static_cast<int> (ParamId::Count); ++i)
        main[static_cast<size_t> (i)] = state.getRawParameterValue (core::kParamSpecs[i].id);
    bypass = state.getRawParameterValue (kBypassId);
    limiter = state.getRawParameterValue (kLimiterId);
    tap = state.getRawParameterValue (kTapId);
}

core::Params ParameterReader::read() const noexcept
{
    core::Params p;
    auto get = [this] (ParamId id) { return main[static_cast<size_t> (id)]->load (std::memory_order_relaxed); };
    p.rotate = get (ParamId::Rotate);
    p.span = get (ParamId::Span);
    p.fold = get (ParamId::Fold);
    p.drift = get (ParamId::Drift);
    p.detail = get (ParamId::Detail);
    p.low = get (ParamId::Low);
    p.mix = get (ParamId::Mix);
    p.bypass = bypass->load (std::memory_order_relaxed) > 0.5f;
    p.limiter = limiter->load (std::memory_order_relaxed) > 0.5f;
    const int t = static_cast<int> (tap->load (std::memory_order_relaxed) + 0.5f);
    p.tap = static_cast<core::Tap> (juce::jlimit (0, static_cast<int> (core::Tap::Count) - 1, t));
    return p;
}

} // namespace tmbr::plugin
