#include "StretchEngine.h"

#include <algorithm>

namespace stretchit
{
struct StretchEngine::Impl
{
    int window = kDefaultWindow;
};

StretchEngine::StretchEngine() : impl (new Impl()) {}

StretchEngine::~StretchEngine() { delete impl; }

void StretchEngine::prepare (double, int, int) {}

void StretchEngine::reset() noexcept {}

int StretchEngine::setWindowSize (int samples) noexcept
{
    impl->window = samples >= 4096 ? samples : kDefaultWindow;
    return impl->window;
}

int StretchEngine::windowSize() const noexcept { return impl->window; }

int StretchEngine::latencySamples() const noexcept { return impl->window; }

void StretchEngine::process (const float* const* input, float* const* output, int frames,
                             const EngineParams&, bool) noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        if (input[ch] == nullptr || output[ch] == nullptr)
            continue;
        std::copy (input[ch], input[ch] + frames, output[ch]);
    }
}

void StretchEngine::copySpectrum (float*, int) const noexcept {}
void StretchEngine::copyPeakHz (float*, int) const noexcept {}
} // namespace stretchit
