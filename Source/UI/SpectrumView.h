#pragma once

#include "SpectrumFeed.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace stretchit
{
class SpectrumView : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumView(const SpectrumFeed& feed);
    ~SpectrumView() override;

    void startUpdates();
    void setShowPeakMarkers(bool shouldShow);
    bool showsPeakMarkers() const noexcept { return showPeakMarkers; }
    int paintedFrames() const noexcept { return frames; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    float frequencyToX(float hz, juce::Rectangle<float> plot) const;

    const SpectrumFeed& feed;
    static constexpr int kMaxBins = 32768 / 2;
    float magnitudes[kMaxBins] {};
    float peakHz[3] {};
    int binCount = 0;
    int frames = 0;
    bool showPeakMarkers = true;
};
} // namespace stretchit
