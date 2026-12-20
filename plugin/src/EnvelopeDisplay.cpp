#include "EnvelopeDisplay.h"

#include "Flavor.h"
#include "TmbrLookAndFeel.h"

namespace
{
using namespace tmbr::ui;

// Refresh rate of the display. 30 Hz looks fluid and costs little.
constexpr int kRefreshHz = 30;
// Visible level range below the (auto-following) ceiling.
constexpr float kRangeDb = 60.0f;
// The ceiling follows the loudest point: quickly up, slowly down (~2 s),
// so the curves do not jump with every syllable.
constexpr float kCeilingRelease = 0.985f;
constexpr float kHeadroomDb = 6.0f;
// Per-frame smoothing of the curves (one-pole at 30 Hz, ~70 ms).
constexpr float kCurveSmoothing = 0.4f;

const float kGridHz[] = { 100.0f, 1000.0f, 10000.0f };
const char* const kGridLabels[] = { "100", "1K", "10K" };
} // namespace

EnvelopeDisplay::EnvelopeDisplay (const DisplayData& data) : data_ (data)
{
    in_.fill (-120.0f);
    out_.fill (-120.0f);
    setOpaque (true);
    startTimerHz (kRefreshHz);
}

EnvelopeDisplay::~EnvelopeDisplay() { stopTimer(); }

float EnvelopeDisplay::xForHz (float hz) const
{
    const float t = std::log (hz / DisplayData::kMinHz) / std::log (DisplayData::kMaxHz / DisplayData::kMinHz);
    return static_cast<float> (getWidth()) * juce::jlimit (0.0f, 1.0f, t);
}

void EnvelopeDisplay::timerCallback()
{
    const int gen = data_.generation.load (std::memory_order_acquire);
    if (gen == lastGeneration_)
        return; // audio not running: keep the last picture
    lastGeneration_ = gen;

    float maxDb = -200.0f;
    for (int i = 0; i < DisplayData::kPoints; ++i)
    {
        const float a = data_.inDb[static_cast<size_t> (i)].load (std::memory_order_relaxed);
        const float b = data_.outDb[static_cast<size_t> (i)].load (std::memory_order_relaxed);
        in_[static_cast<size_t> (i)] += kCurveSmoothing * (a - in_[static_cast<size_t> (i)]);
        out_[static_cast<size_t> (i)] += kCurveSmoothing * (b - out_[static_cast<size_t> (i)]);
        maxDb = juce::jmax (maxDb, in_[static_cast<size_t> (i)], out_[static_cast<size_t> (i)]);
    }
    const float target = maxDb + kHeadroomDb;
    topDb_ = target > topDb_ ? target : topDb_ * kCeilingRelease + target * (1.0f - kCeilingRelease);
    ringLow_ = data_.ringLowHz.load (std::memory_order_relaxed);
    ringHigh_ = data_.ringHighHz.load (std::memory_order_relaxed);
    rotate_ = data_.rotateTurns.load (std::memory_order_relaxed);
    fold_ = data_.fold.load (std::memory_order_relaxed);
    repaint();
}

void EnvelopeDisplay::paint (juce::Graphics& g)
{
    g.fillAll (colour::background);
    const auto area = getLocalBounds().toFloat();
    const float h = area.getHeight() - 14.0f; // bottom strip for axis labels

    // Ring band.
    const float x0 = xForHz (ringLow_), x1 = xForHz (juce::jmin (ringHigh_, DisplayData::kMaxHz));
    g.setColour (colour::face);
    g.fillRect (juce::Rectangle<float> (x0, 0.0f, juce::jmax (0.0f, x1 - x0), h));
    g.setColour (colour::midGrey);
    g.setFont (TmbrLookAndFeel::labelFont (9.0f));
    g.drawText (tmbr::plugin::flavor::kBandLabel, juce::Rectangle<float> (x0 + 4.0f, 2.0f, 80.0f, 12.0f), juce::Justification::left, false);

    // Grid and axis labels.
    for (int i = 0; i < 3; ++i)
    {
        const float x = xForHz (kGridHz[i]);
        g.setColour (colour::hairline);
        g.drawVerticalLine (static_cast<int> (x), 0.0f, h);
        g.setColour (colour::midGrey);
        g.drawText (kGridLabels[i], juce::Rectangle<float> (x - 20.0f, h + 2.0f, 40.0f, 11.0f), juce::Justification::centred, false);
    }
    g.setColour (colour::hairline);
    g.drawHorizontalLine (static_cast<int> (h), 0.0f, area.getWidth());

    auto yForDb = [&] (float db) { return juce::jlimit (0.0f, h, (topDb_ - db) / kRangeDb * h); };
    auto curve = [&] (const std::array<float, DisplayData::kPoints>& v) {
        juce::Path p;
        for (int i = 0; i < DisplayData::kPoints; ++i)
        {
            const juce::Point<float> pt (xForHz (DisplayData::pointHz (i)), yForDb (v[static_cast<size_t> (i)]));
            if (i == 0)
                p.startNewSubPath (pt);
            else
                p.lineTo (pt);
        }
        return p;
    };
    g.setColour (colour::midGrey);
    g.strokePath (curve (in_), juce::PathStrokeType (1.0f));
    g.setColour (colour::ink);
    g.strokePath (curve (out_), juce::PathStrokeType (1.6f));

    // Seam marker: output position where the ring's top re-enters at the
    // bottom. Without fold this is at ring position frac(rotation).
    if (tmbr::plugin::flavor::kShowsSeam && fold_ < 0.01f && ringHigh_ > ringLow_)
    {
        const float u = rotate_ - std::floor (rotate_);
        if (u > 0.001f && u < 0.999f)
        {
            const float hz = ringLow_ * std::pow (ringHigh_ / ringLow_, u);
            const float x = xForHz (hz);
            juce::Path tri;
            tri.addTriangle (x - 4.0f, h, x + 4.0f, h, x, h - 7.0f);
            g.setColour (colour::accent);
            g.fillPath (tri);
        }
    }

    g.setColour (colour::midGrey);
    g.drawText ("IN", juce::Rectangle<float> (area.getWidth() - 70.0f, 2.0f, 30.0f, 12.0f), juce::Justification::right, false);
    g.setColour (colour::ink);
    g.drawText ("OUT", juce::Rectangle<float> (area.getWidth() - 34.0f, 2.0f, 34.0f, 12.0f), juce::Justification::right, false);
}
