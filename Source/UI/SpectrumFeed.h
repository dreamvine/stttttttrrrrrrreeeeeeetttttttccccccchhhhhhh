#pragma once

namespace stretchit
{
// Message-thread snapshot of the post-module channel-0 spectrum.
// The processor should forward StretchEngine::copySpectrum and copyPeakHz.
// bins requested by the view are window/2, matching the published contract.
class SpectrumFeed
{
public:
    virtual ~SpectrumFeed() = default;
    virtual void copySpectrum(float* dest, int count) const noexcept = 0;
    virtual void copyPeakHz(float* dest, int count) const noexcept = 0;
    virtual int windowSize() const noexcept = 0;
    virtual double sampleRate() const noexcept = 0;
};
} // namespace stretchit
