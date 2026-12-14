#pragma once

#include "PluginProcessor.h"
#include "UI/PluginEditor.h"
#include "UI/SpectrumFeed.h"

// Processor view. The utilitarian editor lives in Source/UI and binds only to contract IDs.
class StretchItEditor final : public stretchit::StretchItEditor, private stretchit::SpectrumFeed
{
public:
    explicit StretchItEditor (StretchItProcessor& processor);

private:
    void copySpectrum (float* dest, int count) const noexcept override;
    void copyPeakHz (float* dest, int count) const noexcept override;
    int windowSize() const noexcept override;
    double sampleRate() const noexcept override;

    StretchItProcessor& owner;
};
