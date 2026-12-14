#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace stretchit
{
// Factory presets. Values stay inside the shared contract ranges.
// Applying a preset writes every contract parameter except host bypass.
int factoryPresetCount() noexcept;
const char* factoryPresetName(int index) noexcept;
bool applyFactoryPreset(juce::AudioProcessorValueTreeState& state, int index);
bool parametersMatchPreset(const juce::AudioProcessorValueTreeState& state, int index);

// Preview and tests only. The processor owns the real layout.
// IDs, defaults, ranges, and skew match docs/shared-contract.md.
juce::AudioProcessorValueTreeState::ParameterLayout createContractParameterLayout();
} // namespace stretchit
