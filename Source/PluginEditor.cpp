#include "PluginEditor.h"

StretchItEditor::StretchItEditor (StretchItProcessor& processor)
    : stretchit::StretchItEditor (processor, processor.state, static_cast<stretchit::SpectrumFeed&> (*this),
                                  static_cast<stretchit::RecordingControls*> (this)),
      owner (processor)
{
    startUiTimer();
}

juce::String StretchItEditor::loadRecording (const juce::File& file)
{
    return owner.loadRecording (file);
}

void StretchItEditor::useLiveInput()
{
    owner.useLiveInput();
}

void StretchItEditor::setRecordingPlaying (bool shouldPlay)
{
    owner.setRecordingPlaying (shouldPlay);
}

bool StretchItEditor::recordingPlaying() const
{
    return owner.recordingPlaying();
}

bool StretchItEditor::hasRecording() const
{
    return owner.hasRecording();
}

juce::String StretchItEditor::recordingStatus() const
{
    return owner.recordingStatus();
}

void StretchItEditor::saveProcessedRecording (const juce::File& dest, std::function<void (juce::String)> finished)
{
    owner.saveProcessedRecording (dest, std::move (finished));
}

void StretchItEditor::copySpectrum (float* dest, int count) const noexcept
{
    owner.engine().copySpectrum (dest, count);
}

void StretchItEditor::copyPeakHz (float* dest, int count) const noexcept
{
    owner.engine().copyPeakHz (dest, count);
}

int StretchItEditor::windowSize() const noexcept
{
    return owner.engine().windowSize();
}

double StretchItEditor::sampleRate() const noexcept
{
    const double rate = owner.getSampleRate();
    return rate > 0.0 ? rate : 48000.0;
}
