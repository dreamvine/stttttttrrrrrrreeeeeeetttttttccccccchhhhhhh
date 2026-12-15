#include "FactoryPresets.h"
#include "ContractIds.h"

#include <cmath>
#include <cstring>

namespace stretchit
{
namespace
{
juce::NormalisableRange<float> logRange(float min, float max)
{
    juce::NormalisableRange<float> range(min, max);
    range.setSkewForCentre(std::sqrt(min * max));
    return range;
}

juce::ParameterID pid(const char* id)
{
    return { id, ids::parameterVersion };
}

void addFloat(juce::AudioProcessorValueTreeState::ParameterLayout& layout,
              const char* id, const char* name, juce::NormalisableRange<float> range,
              float def, const char* unit)
{
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        pid(id), name, range, def,
        juce::AudioParameterFloatAttributes().withLabel(unit)));
}

void addBool(juce::AudioProcessorValueTreeState::ParameterLayout& layout,
             const char* id, const char* name, bool def)
{
    layout.add(std::make_unique<juce::AudioParameterBool>(pid(id), name, def));
}

void addChoice(juce::AudioProcessorValueTreeState::ParameterLayout& layout,
               const char* id, const char* name, const juce::StringArray& choices, int def)
{
    layout.add(std::make_unique<juce::AudioParameterChoice>(pid(id), name, choices, def));
}

struct PresetValue
{
    const char* id;
    float value;
};

struct Preset
{
    const char* name;
    const PresetValue* values;
    int count;
};

// Full recall. Unlisted contract parameters are written at their published defaults
// by applyFactoryPreset, then these overrides replace them.
// Host bypass is left alone.

const PresetValue kDefaults[] = {
    { ids::stretch, 16.0f },
    { ids::windowSize, 1.0f },
    { ids::freeze, 0.0f },
    { ids::pitch, 0.0f },
    { ids::shift, 0.0f },
    { ids::tilt, 0.0f },
    { ids::harmonics, 0.0f },
    { ids::tonal, 0.0f },
    { ids::spread, 100.0f },
    { ids::mix, 100.0f },
    { ids::outputTrim, 0.0f },
    { ids::feedbackBypass, 1.0f },
    { ids::feedbackAmount, 0.0f },
    { ids::feedbackHighpass, 0.0f },
    { ids::gateBypass, 1.0f },
    { ids::gateThreshold, -48.0f },
    { ids::gateRatio, 1.0f },
    { ids::gateAttack, 8.0f },
    { ids::gateRelease, 80.0f },
    { ids::peaksBypass, 1.0f },
    { ids::peakCount, 0.0f },
    { ids::peak1Hz, 220.0f },
    { ids::peak1Q, 4.0f },
    { ids::peak1Gain, 0.0f },
    { ids::peak1Mod, 0.0f },
    { ids::peak2Hz, 660.0f },
    { ids::peak2Q, 4.0f },
    { ids::peak2Gain, 0.0f },
    { ids::peak2Mod, 0.0f },
    { ids::peak3Hz, 1760.0f },
    { ids::peak3Q, 4.0f },
    { ids::peak3Gain, 0.0f },
    { ids::peak3Mod, 0.0f },
    { ids::peaksModRate, 0.15f },
    { ids::modBypass, 1.0f },
    { ids::modShape, 0.0f },
    { ids::modDepth, 0.0f },
    { ids::modRate, 0.2f },
    { ids::modLowHz, 20.0f },
    { ids::modHighHz, 20000.0f },
    { ids::cloudBypass, 1.0f },
    { ids::cloudMix, 0.0f },
};

const PresetValue kEvolvingCloud[] = {
    { ids::stretch, 48.0f },
    { ids::windowSize, 2.0f },
    { ids::tilt, -1.5f },
    { ids::tonal, 18.0f },
    { ids::feedbackBypass, 0.0f },
    { ids::feedbackAmount, 46.0f },
    { ids::feedbackHighpass, 22.0f },
    { ids::modBypass, 0.0f },
    { ids::modShape, 1.0f },
    { ids::modDepth, 38.0f },
    { ids::modRate, 0.07f },
    { ids::modLowHz, 60.0f },
    { ids::modHighHz, 14000.0f },
    { ids::cloudBypass, 0.0f },
    { ids::cloudMix, 32.0f },
};

const PresetValue kResonantWash[] = {
    { ids::stretch, 28.0f },
    { ids::windowSize, 1.0f },
    { ids::tilt, 0.6f },
    { ids::harmonics, 22.0f },
    { ids::tonal, 8.0f },
    { ids::spread, 85.0f },
    { ids::outputTrim, -1.0f },
    { ids::feedbackBypass, 0.0f },
    { ids::feedbackAmount, 28.0f },
    { ids::feedbackHighpass, 10.0f },
    { ids::peaksBypass, 0.0f },
    { ids::peakCount, 2.0f },
    { ids::peak1Hz, 196.0f },
    { ids::peak1Q, 7.0f },
    { ids::peak1Gain, 9.0f },
    { ids::peak1Mod, 20.0f },
    { ids::peak2Hz, 784.0f },
    { ids::peak2Q, 9.0f },
    { ids::peak2Gain, 7.0f },
    { ids::peak2Mod, 45.0f },
    { ids::peak3Hz, 2350.0f },
    { ids::peak3Q, 5.5f },
    { ids::peak3Gain, 5.0f },
    { ids::peak3Mod, 18.0f },
    { ids::peaksModRate, 0.11f },
    { ids::cloudBypass, 0.0f },
    { ids::cloudMix, 16.0f },
};

const PresetValue kGatedShimmer[] = {
    { ids::stretch, 9.0f },
    { ids::windowSize, 1.0f },
    { ids::tilt, 1.6f },
    { ids::harmonics, 62.0f },
    { ids::tonal, 40.0f },
    { ids::feedbackBypass, 0.0f },
    { ids::feedbackAmount, 16.0f },
    { ids::feedbackHighpass, 48.0f },
    { ids::gateBypass, 0.0f },
    { ids::gateThreshold, -34.0f },
    { ids::gateRatio, 7.0f },
    { ids::gateAttack, 5.0f },
    { ids::gateRelease, 70.0f },
    { ids::modBypass, 0.0f },
    { ids::modShape, 0.0f },
    { ids::modDepth, 26.0f },
    { ids::modRate, 0.4f },
    { ids::modLowHz, 180.0f },
    { ids::modHighHz, 16000.0f },
};

const Preset kPresets[] = {
    { "Evolving Cloud", kEvolvingCloud, static_cast<int>(sizeof(kEvolvingCloud) / sizeof(kEvolvingCloud[0])) },
    { "Resonant Wash", kResonantWash, static_cast<int>(sizeof(kResonantWash) / sizeof(kResonantWash[0])) },
    { "Gated Shimmer", kGatedShimmer, static_cast<int>(sizeof(kGatedShimmer) / sizeof(kGatedShimmer[0])) },
};

bool setPlain(juce::AudioProcessorValueTreeState& state, const char* id, float plain)
{
    auto* parameter = state.getParameter(id);
    if (parameter == nullptr)
        return false;

    const auto normalised = parameter->convertTo0to1(plain);
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(normalised);
    parameter->endChangeGesture();
    return true;
}

float plainValue(const juce::AudioProcessorValueTreeState& state, const char* id, bool& ok)
{
    if (auto* raw = state.getRawParameterValue(id))
        return raw->load();
    ok = false;
    return 0.0f;
}

bool nearlyEqual(float a, float b)
{
    return std::abs(a - b) <= 0.02f + 0.001f * std::abs(b);
}

float presetPlain(const Preset& preset, const char* id, float fallback)
{
    for (int i = 0; i < preset.count; ++i)
        if (std::strcmp(preset.values[i].id, id) == 0)
            return preset.values[i].value;
    return fallback;
}
} // namespace

int factoryPresetCount() noexcept
{
    return static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
}

const char* factoryPresetName(int index) noexcept
{
    if (index < 0 || index >= factoryPresetCount())
        return "";
    return kPresets[index].name;
}

bool applyFactoryPreset(juce::AudioProcessorValueTreeState& state, int index)
{
    if (index < 0 || index >= factoryPresetCount())
        return false;

    bool ok = true;
    const auto& preset = kPresets[index];
    const int defaultCount = static_cast<int>(sizeof(kDefaults) / sizeof(kDefaults[0]));

    for (int i = 0; i < defaultCount; ++i)
    {
        const float value = presetPlain(preset, kDefaults[i].id, kDefaults[i].value);
        ok = setPlain(state, kDefaults[i].id, value) && ok;
    }

    return ok;
}

bool parametersMatchPreset(const juce::AudioProcessorValueTreeState& state, int index)
{
    if (index < 0 || index >= factoryPresetCount())
        return false;

    const auto& preset = kPresets[index];
    const int defaultCount = static_cast<int>(sizeof(kDefaults) / sizeof(kDefaults[0]));
    bool ok = true;

    for (int i = 0; i < defaultCount; ++i)
    {
        const float expected = presetPlain(preset, kDefaults[i].id, kDefaults[i].value);
        const float actual = plainValue(state, kDefaults[i].id, ok);
        if (!ok || !nearlyEqual(actual, expected))
            return false;
    }

    return true;
}

juce::AudioProcessorValueTreeState::ParameterLayout createContractParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    addFloat(layout, ids::stretch, "Stretch", logRange(1.0f, 1000.0f), 16.0f, "x");
    addChoice(layout, ids::windowSize, "Window Size", { "4096", "8192", "16384", "32768" }, 1);
    addBool(layout, ids::freeze, "Freeze", false);
    addFloat(layout, ids::pitch, "Pitch", { -24.0f, 24.0f, 0.01f }, 0.0f, "st");
    addFloat(layout, ids::shift, "Shift", { -2000.0f, 2000.0f, 0.1f }, 0.0f, "Hz");
    addFloat(layout, ids::tilt, "Tilt", { -6.0f, 6.0f, 0.01f }, 0.0f, "dB/oct");
    addFloat(layout, ids::harmonics, "Harmonics", { -100.0f, 100.0f, 0.1f }, 0.0f, "%");
    addFloat(layout, ids::tonal, "Tonal", { -100.0f, 100.0f, 0.1f }, 0.0f, "%");
    addFloat(layout, ids::spread, "Stereo Spread", { 0.0f, 100.0f, 0.1f }, 100.0f, "%");
    addFloat(layout, ids::mix, "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, "%");
    addFloat(layout, ids::outputTrim, "Output Trim", { -24.0f, 12.0f, 0.01f }, 0.0f, "dB");
    addBool(layout, ids::bypass, "Bypass", false);

    addBool(layout, ids::feedbackBypass, "Feedback Bypass", true);
    addFloat(layout, ids::feedbackAmount, "Feedback", { 0.0f, 98.0f, 0.01f }, 0.0f, "%");
    addFloat(layout, ids::feedbackHighpass, "Feedback Highpass", { 0.0f, 100.0f, 0.01f }, 0.0f, "%");

    addBool(layout, ids::gateBypass, "Gate Bypass", true);
    addFloat(layout, ids::gateThreshold, "Gate Threshold", { -80.0f, 0.0f, 0.01f }, -48.0f, "dB");
    addFloat(layout, ids::gateRatio, "Gate Ratio", { 1.0f, 20.0f, 0.01f }, 1.0f, "");
    addFloat(layout, ids::gateAttack, "Gate Attack", { 0.5f, 200.0f, 0.01f }, 8.0f, "ms");
    addFloat(layout, ids::gateRelease, "Gate Release", { 1.0f, 1000.0f, 0.01f }, 80.0f, "ms");

    addBool(layout, ids::peaksBypass, "Peaks Bypass", true);
    addChoice(layout, ids::peakCount, "Peak Count", { "1", "2", "3" }, 0);
    addFloat(layout, ids::peak1Hz, "Peak 1 Freq", logRange(40.0f, 12000.0f), 220.0f, "Hz");
    addFloat(layout, ids::peak1Q, "Peak 1 Q", logRange(0.5f, 24.0f), 4.0f, "");
    addFloat(layout, ids::peak1Gain, "Peak 1 Gain", { -24.0f, 18.0f, 0.01f }, 0.0f, "dB");
    addFloat(layout, ids::peak1Mod, "Peak 1 Mod", { 0.0f, 100.0f, 0.01f }, 0.0f, "%");
    addFloat(layout, ids::peak2Hz, "Peak 2 Freq", logRange(40.0f, 12000.0f), 660.0f, "Hz");
    addFloat(layout, ids::peak2Q, "Peak 2 Q", logRange(0.5f, 24.0f), 4.0f, "");
    addFloat(layout, ids::peak2Gain, "Peak 2 Gain", { -24.0f, 18.0f, 0.01f }, 0.0f, "dB");
    addFloat(layout, ids::peak2Mod, "Peak 2 Mod", { 0.0f, 100.0f, 0.01f }, 0.0f, "%");
    addFloat(layout, ids::peak3Hz, "Peak 3 Freq", logRange(40.0f, 12000.0f), 1760.0f, "Hz");
    addFloat(layout, ids::peak3Q, "Peak 3 Q", logRange(0.5f, 24.0f), 4.0f, "");
    addFloat(layout, ids::peak3Gain, "Peak 3 Gain", { -24.0f, 18.0f, 0.01f }, 0.0f, "dB");
    addFloat(layout, ids::peak3Mod, "Peak 3 Mod", { 0.0f, 100.0f, 0.01f }, 0.0f, "%");
    addFloat(layout, ids::peaksModRate, "Peaks Mod Rate", logRange(0.01f, 4.0f), 0.15f, "Hz");

    addBool(layout, ids::modBypass, "Mod Bypass", true);
    addChoice(layout, ids::modShape, "Mod Shape", { "LFO", "Noise" }, 0);
    addFloat(layout, ids::modDepth, "Mod Depth", { 0.0f, 100.0f, 0.01f }, 0.0f, "%");
    addFloat(layout, ids::modRate, "Mod Rate", logRange(0.01f, 8.0f), 0.2f, "Hz");
    addFloat(layout, ids::modLowHz, "Mod Low", logRange(20.0f, 20000.0f), 20.0f, "Hz");
    addFloat(layout, ids::modHighHz, "Mod High", logRange(20.0f, 20000.0f), 20000.0f, "Hz");

    addBool(layout, ids::cloudBypass, "Cloud Bypass", true);
    addFloat(layout, ids::cloudMix, "Cloud Mix", { 0.0f, 100.0f, 0.01f }, 0.0f, "%");

    return layout;
}
} // namespace stretchit
