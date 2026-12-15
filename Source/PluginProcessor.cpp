#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "UI/ContractIds.h"
#include "UI/FactoryPresets.h"

#include <cmath>

namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

juce::NormalisableRange<float> logarithmic (float low, float high)
{
    return { low, high,
             [] (float from, float to, float t) { return from * std::pow (to / from, t); },
             [] (float from, float to, float x) {
                 return std::log (juce::jlimit (from, to, x) / from) / std::log (to / from);
             } };
}

std::unique_ptr<juce::AudioParameterFloat> floating (const char* id, const char* name,
                                                     juce::NormalisableRange<float> range,
                                                     float initial, const juce::String& unit)
{
    auto attributes = juce::AudioParameterFloatAttributes().withLabel (unit);
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, initial, attributes);
}

std::unique_ptr<juce::AudioParameterBool> boolean (const char* id, const char* name, bool initial)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, initial);
}

float raw (const juce::AudioProcessorValueTreeState& state, const char* id) noexcept
{
    if (auto* value = state.getRawParameterValue (id))
        return value->load();
    return 0.0f;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout StretchItProcessor::makeLayout()
{
    Layout layout;
    layout.add (floating ("stretch", "Stretch", logarithmic (1.0f, 1000.0f), 16.0f, "x"));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "windowSize", 1 }, "Window Size",
        juce::StringArray { "4096", "8192", "16384", "32768" }, 1));
    layout.add (boolean ("freeze", "Freeze", false));
    layout.add (floating ("pitch", "Pitch", { -24.0f, 24.0f, 0.01f }, 0.0f, "st"));
    layout.add (floating ("shift", "Shift", { -2000.0f, 2000.0f, 0.1f }, 0.0f, "Hz"));
    layout.add (floating ("tilt", "Tilt", { -6.0f, 6.0f, 0.01f }, 0.0f, "dB/oct"));
    layout.add (floating ("harmonics", "Harmonics", { -100.0f, 100.0f, 0.1f }, 0.0f, "%"));
    layout.add (floating ("tonal", "Tonal", { -100.0f, 100.0f, 0.1f }, 0.0f, "%"));
    layout.add (floating ("spread", "Stereo Spread", { 0.0f, 100.0f, 0.1f }, 100.0f, "%"));
    layout.add (floating ("mix", "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, "%"));
    layout.add (floating ("outputTrim", "Output Trim", { -24.0f, 12.0f, 0.01f }, 0.0f, "dB"));
    layout.add (boolean ("bypass", "Bypass", false));

    layout.add (boolean ("feedbackBypass", "Feedback Bypass", true));
    layout.add (floating ("feedbackAmount", "Feedback", { 0.0f, 98.0f, 0.1f }, 0.0f, "%"));
    layout.add (floating ("feedbackHighpass", "Feedback Highpass", { 0.0f, 100.0f, 0.1f }, 0.0f, "%"));

    layout.add (boolean ("gateBypass", "Gate Bypass", true));
    layout.add (floating ("gateThreshold", "Gate Threshold", { -80.0f, 0.0f, 0.1f }, -48.0f, "dB"));
    layout.add (floating ("gateRatio", "Gate Ratio", { 1.0f, 20.0f, 0.01f }, 1.0f, ""));
    layout.add (floating ("gateAttack", "Gate Attack", logarithmic (0.5f, 200.0f), 8.0f, "ms"));
    layout.add (floating ("gateRelease", "Gate Release", logarithmic (1.0f, 1000.0f), 80.0f, "ms"));

    layout.add (boolean ("peaksBypass", "Peaks Bypass", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "peakCount", 1 }, "Peak Count",
        juce::StringArray { "1", "2", "3" }, 0));
    const float peakHz[3] { 220.0f, 660.0f, 1760.0f };
    const char* hzIds[3] { "peak1Hz", "peak2Hz", "peak3Hz" };
    const char* qIds[3] { "peak1Q", "peak2Q", "peak3Q" };
    const char* gIds[3] { "peak1Gain", "peak2Gain", "peak3Gain" };
    const char* mIds[3] { "peak1Mod", "peak2Mod", "peak3Mod" };
    const char* hzNames[3] { "Peak 1 Freq", "Peak 2 Freq", "Peak 3 Freq" };
    const char* qNames[3] { "Peak 1 Q", "Peak 2 Q", "Peak 3 Q" };
    const char* gNames[3] { "Peak 1 Gain", "Peak 2 Gain", "Peak 3 Gain" };
    const char* mNames[3] { "Peak 1 Mod", "Peak 2 Mod", "Peak 3 Mod" };
    for (int i = 0; i < 3; ++i)
    {
        layout.add (floating (hzIds[i], hzNames[i], logarithmic (40.0f, 12000.0f), peakHz[i], "Hz"));
        layout.add (floating (qIds[i], qNames[i], logarithmic (0.5f, 24.0f), 4.0f, ""));
        layout.add (floating (gIds[i], gNames[i], { -24.0f, 18.0f, 0.01f }, 0.0f, "dB"));
        layout.add (floating (mIds[i], mNames[i], { 0.0f, 100.0f, 0.1f }, 0.0f, "%"));
    }
    layout.add (floating ("peaksModRate", "Peaks Mod Rate", logarithmic (0.01f, 4.0f), 0.15f, "Hz"));

    layout.add (boolean ("modBypass", "Mod Bypass", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "modShape", 1 }, "Mod Shape",
        juce::StringArray { "LFO", "Noise" }, 0));
    layout.add (floating ("modDepth", "Mod Depth", { 0.0f, 100.0f, 0.1f }, 0.0f, "%"));
    layout.add (floating ("modRate", "Mod Rate", logarithmic (0.01f, 8.0f), 0.2f, "Hz"));
    layout.add (floating ("modLowHz", "Mod Low", logarithmic (20.0f, 20000.0f), 20.0f, "Hz"));
    layout.add (floating ("modHighHz", "Mod High", logarithmic (20.0f, 20000.0f), 20000.0f, "Hz"));

    layout.add (boolean ("cloudBypass", "Cloud Bypass", true));
    layout.add (floating ("cloudMix", "Cloud Mix", { 0.0f, 100.0f, 0.1f }, 0.0f, "%"));
    return layout;
}

StretchItProcessor::StretchItProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "StretchIt", makeLayout())
{
    state.addParameterListener ("windowSize", this);
    setLatencySamples (stretchit::StretchEngine::kDefaultWindow);
}

StretchItProcessor::~StretchItProcessor()
{
    state.removeParameterListener ("windowSize", this);
}

int StretchItProcessor::windowFromChoice (float choice) noexcept
{
    const int index = juce::jlimit (0, 3, static_cast<int> (std::lround (choice)));
    return stretchit::StretchEngine::kWindowSizes[index];
}

void StretchItProcessor::publishLatency (int windowSamples)
{
    const int window = windowFromChoice (static_cast<float> (windowSamples <= 3 ? windowSamples : 1));
    // windowSamples is already a sample count when called from prepare/process.
    const int samples = windowSamples >= 4096 ? windowSamples : window;
    if (publishedWindow.load() == samples && getLatencySamples() == samples)
        return;
    publishedWindow.store (samples);
    setLatencySamples (samples);
}

void StretchItProcessor::parameterChanged (const juce::String& parameterID, float newValue)
{
    if (parameterID == "windowSize")
        publishLatency (windowFromChoice (newValue));
}

void StretchItProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    preparedChannels = juce::jlimit (1, 2, getTotalNumOutputChannels());
    preparedRate = (std::isfinite (sampleRate) && sampleRate >= 8000.0) ? sampleRate : 48000.0;
    dsp.prepare (preparedRate, preparedChannels, samplesPerBlock);
    const int window = windowFromChoice (raw (state, "windowSize"));
    dsp.setWindowSize (window);
    publishLatency (window);
}

void StretchItProcessor::reset()
{
    dsp.reset();
}

bool StretchItProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

stretchit::EngineParams StretchItProcessor::readParams() const noexcept
{
    stretchit::EngineParams p;
    p.stretch = raw (state, "stretch");
    p.windowSize = windowFromChoice (raw (state, "windowSize"));
    p.freeze = raw (state, "freeze") >= 0.5f;
    p.pitch = raw (state, "pitch");
    p.shiftHz = raw (state, "shift");
    p.tilt = raw (state, "tilt");
    p.harmonics = raw (state, "harmonics") * 0.01f;
    p.tonal = raw (state, "tonal") * 0.01f;
    p.spread = raw (state, "spread") * 0.01f;
    p.mix = raw (state, "mix") * 0.01f;
    p.outputTrimDb = raw (state, "outputTrim");
    p.feedbackBypass = raw (state, "feedbackBypass") >= 0.5f;
    p.feedbackAmount = raw (state, "feedbackAmount") * 0.01f;
    p.feedbackHighpass = raw (state, "feedbackHighpass") * 0.01f;
    p.gateBypass = raw (state, "gateBypass") >= 0.5f;
    p.gateThresholdDb = raw (state, "gateThreshold");
    p.gateRatio = raw (state, "gateRatio");
    p.gateAttackMs = raw (state, "gateAttack");
    p.gateReleaseMs = raw (state, "gateRelease");
    p.peaksBypass = raw (state, "peaksBypass") >= 0.5f;
    p.peakCount = juce::jlimit (1, 3, static_cast<int> (std::lround (raw (state, "peakCount"))) + 1);
    const char* hzIds[3] { "peak1Hz", "peak2Hz", "peak3Hz" };
    const char* qIds[3] { "peak1Q", "peak2Q", "peak3Q" };
    const char* gIds[3] { "peak1Gain", "peak2Gain", "peak3Gain" };
    const char* mIds[3] { "peak1Mod", "peak2Mod", "peak3Mod" };
    for (int i = 0; i < 3; ++i)
    {
        p.peaks[i].hz = raw (state, hzIds[i]);
        p.peaks[i].q = raw (state, qIds[i]);
        p.peaks[i].gainDb = raw (state, gIds[i]);
        p.peaks[i].mod = raw (state, mIds[i]) * 0.01f;
    }
    p.peaksModRateHz = raw (state, "peaksModRate");
    p.modBypass = raw (state, "modBypass") >= 0.5f;
    p.modShape = raw (state, "modShape") >= 0.5f ? 1 : 0;
    p.modDepth = raw (state, "modDepth") * 0.01f;
    p.modRateHz = raw (state, "modRate");
    p.modLowHz = raw (state, "modLowHz");
    p.modHighHz = raw (state, "modHighHz");
    p.cloudBypass = raw (state, "cloudBypass") >= 0.5f;
    p.cloudMix = raw (state, "cloudMix") * 0.01f;
    return p;
}

juce::String StretchItProcessor::loadRecording (const juce::File& file)
{
    return recording.loadFile (file, preparedRate);
}

void StretchItProcessor::useLiveInput()
{
    recording.clear();
}

void StretchItProcessor::setRecordingPlaying (bool shouldPlay)
{
    recording.setPlaying (shouldPlay);
}

bool StretchItProcessor::recordingPlaying() const noexcept
{
    return recording.isPlaying();
}

bool StretchItProcessor::hasRecording() const noexcept
{
    return recording.hasFile();
}

juce::String StretchItProcessor::recordingStatus() const
{
    return recording.status();
}

void StretchItProcessor::saveProcessedRecording (const juce::File& dest, std::function<void (juce::String)> finished)
{
    const bool bypassed = raw (state, "bypass") >= 0.5f;
    recording.startSave (dest, preparedRate, readParams(), bypassed, std::move (finished));
}

void StretchItProcessor::render (juce::AudioBuffer<float>& buffer, bool bypass) noexcept
{
    juce::ScopedNoDenormals noDenormals;
    // Playback replaces live input only while a loaded file is playing.
    recording.fillIfPlaying (buffer);
    const int frames = buffer.getNumSamples();
    const int channels = juce::jmin (2, buffer.getNumChannels());
    if (frames <= 0 || channels <= 0)
        return;

    auto params = readParams();
    if (params.windowSize != publishedWindow.load())
        publishLatency (params.windowSize);

    const float* inputs[2] {
        buffer.getReadPointer (0),
        channels > 1 ? buffer.getReadPointer (1) : buffer.getReadPointer (0)
    };
    float* outputs[2] {
        buffer.getWritePointer (0),
        channels > 1 ? buffer.getWritePointer (1) : buffer.getWritePointer (0)
    };

    const bool hostBypass = bypass || raw (state, "bypass") >= 0.5f;
    dsp.process (inputs, outputs, frames, params, hostBypass);

    for (int ch = channels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, frames);
}

void StretchItProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    render (buffer, false);
}

void StretchItProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    render (buffer, true);
}

juce::AudioProcessorParameter* StretchItProcessor::getBypassParameter() const
{
    return state.getParameter ("bypass");
}

int StretchItProcessor::getNumPrograms()
{
    return 1 + stretchit::factoryPresetCount();
}

int StretchItProcessor::getCurrentProgram()
{
    return currentProgram;
}

void StretchItProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;

    currentProgram = index;
    if (index == 0)
    {
        for (int i = 0; i < stretchit::ids::allParameterIdCount; ++i)
        {
            if (auto* parameter = state.getParameter (stretchit::ids::allParameterIds[i]))
                parameter->setValueNotifyingHost (parameter->getDefaultValue());
        }
        if (auto* bypass = state.getParameter (stretchit::ids::bypass))
            bypass->setValueNotifyingHost (bypass->getDefaultValue());
        return;
    }

    stretchit::applyFactoryPreset (state, index - 1);
}

const juce::String StretchItProcessor::getProgramName (int index)
{
    if (index == 0)
        return "Default";
    if (index > 0 && index <= stretchit::factoryPresetCount())
        return stretchit::factoryPresetName (index - 1);
    return {};
}

juce::AudioProcessorEditor* StretchItProcessor::createEditor()
{
    return new StretchItEditor (*this);
}

void StretchItProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    tree.setProperty ("bypass", raw (state, "bypass") >= 0.5f, nullptr);
    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void StretchItProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            state.replaceState (tree);
            if (tree.hasProperty ("bypass"))
            {
                if (auto* bypass = state.getParameter ("bypass"))
                    bypass->setValueNotifyingHost (static_cast<bool> (tree.getProperty ("bypass")) ? 1.0f : 0.0f);
            }
            publishLatency (windowFromChoice (raw (state, "windowSize")));
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StretchItProcessor();
}
