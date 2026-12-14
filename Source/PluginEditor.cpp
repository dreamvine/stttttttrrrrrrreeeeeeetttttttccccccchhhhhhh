#include "PluginEditor.h"

StretchItEditor::StretchItEditor (StretchItProcessor& processor)
    : stretchit::StretchItEditor (processor, processor.state, static_cast<stretchit::SpectrumFeed&> (*this)),
      owner (processor)
{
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
