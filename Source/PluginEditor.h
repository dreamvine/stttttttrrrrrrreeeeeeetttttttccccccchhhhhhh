#pragma once

#include "PluginProcessor.h"
#include <juce_audio_processors/juce_audio_processors.h>

// Temporary generic editor so the Audio Unit has a view until the UI worker lands.
class StretchItEditor final : public juce::AudioProcessorEditor
{
public:
    explicit StretchItEditor (StretchItProcessor& processor);
    void resized() override;

private:
    juce::GenericAudioProcessorEditor generic;
};
