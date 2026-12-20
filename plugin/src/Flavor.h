#pragma once
// The plugin is built twice from the same sources: tmbr (concept A, formant
// rotation) and tmbr C (concept C, formant membrane). Everything that differs
// between the two lives behind this header: engine type, parameter table,
// value texts, tooltips and presets. The CMake target sets
// TMBR_FLAVOR_MEMBRANE=1 for tmbr C. UI, stereo handling, state and the
// visualisation are shared.

#include "tmbr/ParamTypes.h"

#include <juce_core/juce_core.h>

#include <array>

namespace tmbr::plugin
{
// Common shape of a factory preset: name + one value per main parameter.
template <int N>
struct PresetT
{
    const char* name;
    std::array<float, static_cast<size_t> (N)> values;
};
} // namespace tmbr::plugin

#if TMBR_FLAVOR_MEMBRANE
#include "FlavorC.h"
#else
#include "FlavorA.h"
#endif
