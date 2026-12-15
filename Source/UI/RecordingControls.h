#pragma once

#include <juce_core/juce_core.h>
#include <functional>

namespace stretchit
{
// UI-facing recording actions. Implementations decode and write files off the audio thread.
class RecordingControls
{
public:
    virtual ~RecordingControls() = default;
    virtual juce::String loadRecording (const juce::File& file) = 0;
    virtual void useLiveInput() = 0;
    virtual void setRecordingPlaying (bool shouldPlay) = 0;
    virtual bool recordingPlaying() const = 0;
    virtual bool hasRecording() const = 0;
    virtual juce::String recordingStatus() const = 0;
    virtual void saveProcessedRecording (const juce::File& dest,
                                         std::function<void (juce::String)> finished) = 0;
};
} // namespace stretchit
