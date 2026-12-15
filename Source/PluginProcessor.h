#pragma once

#include "RecordingSession.h"
#include "StretchEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

class StretchItProcessor final : public juce::AudioProcessor,
                                 private juce::AudioProcessorValueTreeState::Listener
{
public:
    StretchItProcessor();
    ~StretchItProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;
    stretchit::StretchEngine& engine() noexcept { return dsp; }

    juce::String loadRecording (const juce::File& file);
    void useLiveInput();
    void setRecordingPlaying (bool shouldPlay);
    bool recordingPlaying() const noexcept;
    bool hasRecording() const noexcept;
    juce::String recordingStatus() const;
    void saveProcessedRecording (const juce::File& dest, std::function<void (juce::String)> finished);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void publishLatency (int windowSamples);
    void render (juce::AudioBuffer<float>& buffer, bool bypass) noexcept;
    stretchit::EngineParams readParams() const noexcept;
    static int windowFromChoice (float choice) noexcept;

    stretchit::StretchEngine dsp;
    RecordingSession recording;
    std::atomic<int> publishedWindow { stretchit::StretchEngine::kDefaultWindow };
    int currentProgram = 0;
    int preparedChannels = 2;
    double preparedRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StretchItProcessor)
};
