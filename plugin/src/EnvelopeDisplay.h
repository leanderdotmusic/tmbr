#pragma once
// The one visualisation: input envelope (grey) and rotated envelope (ink)
// over a log-frequency axis, the ring range as a band, and the seam (where
// the top of the ring re-enters at the bottom) as an orange tick.
// It explains what the knobs do; it does not decorate.

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

class EnvelopeDisplay final : public juce::Component, private juce::Timer
{
public:
    explicit EnvelopeDisplay (const DisplayData& data);
    ~EnvelopeDisplay() override;
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    float xForHz (float hz) const;

    const DisplayData& data_;
    std::array<float, DisplayData::kPoints> in_ {}, out_ {};
    float ringLow_ = 100.0f, ringHigh_ = 6400.0f, rotate_ = 0.0f, fold_ = 0.0f;
    float topDb_ = 0.0f; // slowly following display ceiling
    int lastGeneration_ = -1;
};
