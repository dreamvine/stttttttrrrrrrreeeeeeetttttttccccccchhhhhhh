#pragma once

#include "PluginProcessor.h"
#include "UI/PluginEditor.h"
#include "UI/RecordingControls.h"
#include "UI/SpectrumFeed.h"

// Processor view. The utilitarian editor lives in Source/UI and binds only to contract IDs.
class StretchItEditor final : public stretchit::StretchItEditor,
                              private stretchit::SpectrumFeed,
                              private stretchit::RecordingControls
{
public:
    explicit StretchItEditor (StretchItProcessor& processor);

private:
    void copySpectrum (float* dest, int count) const noexcept override;
    void copyPeakHz (float* dest, int count) const noexcept override;
    int windowSize() const noexcept override;
    double sampleRate() const noexcept override;
    juce::String loadRecording (const juce::File& file) override;
    void useLiveInput() override;
    void setRecordingPlaying (bool shouldPlay) override;
    bool recordingPlaying() const override;
    bool hasRecording() const override;
    juce::String recordingStatus() const override;
    void saveProcessedRecording (const juce::File& dest, std::function<void (juce::String)> finished) override;

    StretchItProcessor& owner;
};
