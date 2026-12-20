#include "PluginProcessor.h"

#include "BuildInfo.h"
#include "PluginEditor.h"

#include "tmbr/Engine.h"
#include "tmbr/MembraneEngine.h"

#include <type_traits>

namespace
{
// Root tag of the saved state. Bump kStateFormatVersion when the format
// changes so later versions can migrate old Ableton sets.
const juce::Identifier kStateId { tmbr::plugin::flavor::kStateTag };
constexpr int kStateFormatVersion = 2;

// Natural log of amplitude -> dB.
constexpr float kLnToDb = 8.68588963806504f;

// The band drawn behind the curves: the ring (concept A) or the membrane's
// frequency range (concept C). Overloads: only the flavor's one is used.
[[maybe_unused]] void publishBand (const tmbr::core::Engine& e, DisplayData& d)
{
    const auto ring = e.currentRing();
    d.ringLowHz.store (ring.lowHz, std::memory_order_relaxed);
    d.ringHighHz.store (ring.lowHz * std::exp2 (ring.spanOctaves), std::memory_order_relaxed);
    d.rotateTurns.store (ring.rotateTurns, std::memory_order_relaxed);
    d.fold.store (ring.fold, std::memory_order_relaxed);
}

[[maybe_unused]] void publishBand (const tmbr::core::MembraneEngine&, DisplayData& d)
{
    using M = tmbr::core::MembraneEngine;
    d.ringLowHz.store (M::bandHz (0), std::memory_order_relaxed);
    d.ringHighHz.store (M::bandHz (M::kNumBands - 1), std::memory_order_relaxed);
    d.rotateTurns.store (0.0f, std::memory_order_relaxed);
    d.fold.store (0.0f, std::memory_order_relaxed);
}
} // namespace

TmbrAudioProcessor::TmbrAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state_ (*this, nullptr, kStateId, tmbr::plugin::createParameterLayout()),
      reader_ (state_)
{
    // The membrane's band range is fixed: show it before audio runs.
    if constexpr (std::is_same_v<tmbr::plugin::flavor::Engine, tmbr::core::MembraneEngine>)
        publishBand (engines_[0], display_);
}

bool TmbrAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Mono->mono and stereo->stereo: one engine per channel, no up/down-mix.
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void TmbrAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRate_.store (sampleRate);
    blockSize_.store (samplesPerBlock);
    const auto params = reader_.read();
    for (auto& e : engines_)
    {
        e.setParams (params); // before prepare: starts at the current values, no fade from defaults
        e.prepare (static_cast<float> (sampleRate), samplesPerBlock);
    }

    // All engines share the same latency (FFT length + one hop, ~53 ms) -> PDC.
    setLatencySamples (engines_[0].latencySamples());
    fftSize_.store (engines_[0].fftSize());

    const float binHz = static_cast<float> (sampleRate) / static_cast<float> (engines_[0].fftSize());
    for (int i = 0; i < DisplayData::kPoints; ++i)
        displayBin_[static_cast<size_t> (i)] = DisplayData::pointHz (i) / binHz;
}

double TmbrAudioProcessor::getTailLengthSeconds() const
{
    // After the input stops, one FFT frame is still being emitted.
    const double sr = sampleRate_.load();
    return sr > 0.0 ? engines_[0].latencySamples() / sr : 0.0;
}

void TmbrAudioProcessor::reset()
{
    // Hosts call this on transport jumps and before offline renders:
    // clear all state so the output is reproducible.
    for (auto& e : engines_)
        e.reset();
}

void TmbrAudioProcessor::runEngines (juce::AudioBuffer<float>& buffer, bool forceBypass) noexcept
{
    // Denormals -> zero for this block (recursive smoothers would otherwise
    // hit the slow denormal path on some CPUs).
    juce::ScopedNoDenormals noDenormals;

    auto params = reader_.read();
    if (forceBypass)
        params.bypass = true;

    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();

    for (int ch = 0; ch < juce::jmin (numIn, kMaxChannels); ++ch)
    {
        auto& e = engines_[static_cast<size_t> (ch)];
        e.setParams (params);
        e.process (buffer.getReadPointer (ch), buffer.getWritePointer (ch), n);
    }
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, n);

    publishDisplay();
}

void TmbrAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    runEngines (buffer, false);
}

void TmbrAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Host bypass without our bypass parameter: still run the engines (with
    // bypass forced), so the dry signal keeps the reported latency and the
    // switch is a click-free crossfade.
    runEngines (buffer, true);
}

void TmbrAudioProcessor::publishDisplay() noexcept
{
    auto& e = engines_[0];
    if (! e.isPrepared())
        return;
    const float* in = e.displayLogEnvelopeIn();
    const float* out = e.displayLogEnvelopeOut();
    const int last = e.numBins() - 1;
    for (int i = 0; i < DisplayData::kPoints; ++i)
    {
        const float pos = juce::jlimit (0.0f, static_cast<float> (last), displayBin_[static_cast<size_t> (i)]);
        const int k = juce::jmin (static_cast<int> (pos), last - 1);
        const float f = pos - static_cast<float> (k);
        display_.inDb[static_cast<size_t> (i)].store ((in[k] + f * (in[k + 1] - in[k])) * kLnToDb, std::memory_order_relaxed);
        display_.outDb[static_cast<size_t> (i)].store ((out[k] + f * (out[k + 1] - out[k])) * kLnToDb, std::memory_order_relaxed);
    }
    publishBand (e, display_);

    std::uint32_t hits = 0;
    for (auto& eng : engines_)
    {
        hits += eng.limiterEngagedSamples();
        eng.clearDiagnostics();
    }
    if (hits > 0)
        display_.limiterHits.fetch_add (static_cast<int> (hits), std::memory_order_relaxed);
    display_.generation.fetch_add (1, std::memory_order_release);
}

juce::AudioProcessorEditor* TmbrAudioProcessor::createEditor()
{
    return new TmbrAudioProcessorEditor (*this);
}

juce::AudioProcessorParameter* TmbrAudioProcessor::getBypassParameter() const
{
    return state_.getParameter (tmbr::plugin::kBypassId);
}

int TmbrAudioProcessor::getNumPrograms()
{
    return static_cast<int> (tmbr::plugin::flavor::kPresets.size());
}

const juce::String TmbrAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return {};
    return tmbr::plugin::flavor::kPresets[static_cast<size_t> (index)].name;
}

void TmbrAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;
    currentProgram_ = index;
    const auto& p = tmbr::plugin::flavor::kPresets[static_cast<size_t> (index)];
    for (int i = 0; i < tmbr::plugin::flavor::kNumMain; ++i)
        if (auto* param = state_.getParameter (tmbr::plugin::flavor::kSpecs[i].id))
            param->setValueNotifyingHost (param->convertTo0to1 (p.values[static_cast<size_t> (i)]));
}

void TmbrAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state_.copyState();
    copy.setProperty ("formatVersion", kStateFormatVersion, nullptr);
    copy.setProperty ("pluginVersion", tmbr::build::kVersion, nullptr);
    copy.setProperty ("program", currentProgram_, nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void TmbrAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Unknown or corrupt state is ignored (defaults stay) instead of crashing
    // the host. Phase-1 states (format 1) had no parameters: also ignored.
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.hasType (kStateId) || static_cast<int> (tree.getProperty ("formatVersion", 0)) < 2)
        return;
    currentProgram_ = juce::jlimit (0, getNumPrograms() - 1, static_cast<int> (tree.getProperty ("program", 0)));
    state_.replaceState (tree);
}

// Entry point JUCE uses to create the plugin instance.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TmbrAudioProcessor();
}
