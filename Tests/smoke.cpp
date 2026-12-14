#include "StretchEngine.h"

#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    stretchit::StretchEngine engine;
    engine.prepare (48000.0, 2, 512);
    if (engine.latencySamples() != 8192)
    {
        std::fprintf (stderr, "default latency %d\n", engine.latencySamples());
        return 1;
    }

    stretchit::EngineParams params;
    params.windowSize = 4096;
    engine.setWindowSize (4096);
    if (engine.latencySamples() != 4096)
        return 2;

    const int frames = 4096 * 4;
    std::vector<float> inL (static_cast<size_t> (frames), 0.0f);
    std::vector<float> inR (static_cast<size_t> (frames), 0.0f);
    std::vector<float> outL (static_cast<size_t> (frames), 0.0f);
    std::vector<float> outR (static_cast<size_t> (frames), 0.0f);
    for (int i = 0; i < frames; ++i)
    {
        inL[static_cast<size_t> (i)] = 0.2f * std::sin (2.0f * 3.14159265f * 220.0f * static_cast<float> (i) / 48000.0f);
        inR[static_cast<size_t> (i)] = inL[static_cast<size_t> (i)];
    }

    const float* inputs[2] { inL.data(), inR.data() };
    float* outputs[2] { outL.data(), outR.data() };
    engine.process (inputs, outputs, 0, params, false);
    engine.process (inputs, outputs, frames, params, false);

    double energy = 0.0;
    for (int i = 4096; i < frames; ++i)
    {
        if (! std::isfinite (outL[static_cast<size_t> (i)]) || ! std::isfinite (outR[static_cast<size_t> (i)]))
        {
            std::fprintf (stderr, "non-finite output\n");
            return 3;
        }
        energy += static_cast<double> (outL[static_cast<size_t> (i)]) * outL[static_cast<size_t> (i)];
    }
    if (energy < 1.0e-6)
    {
        std::fprintf (stderr, "silent wet output, energy %g\n", energy);
        return 4;
    }

    params.feedbackBypass = false;
    params.feedbackAmount = 0.9f;
    for (int hop = 0; hop < 600; ++hop)
        engine.process (inputs, outputs, 64, params, false);
    for (float sample : outL)
    {
        if (! std::isfinite (sample) || std::abs (sample) > 8.0f)
        {
            std::fprintf (stderr, "feedback unstable\n");
            return 5;
        }
    }

    engine.process (inputs, outputs, frames, params, true);
    std::printf ("smoke ok energy=%g latency=%d\n", energy, engine.latencySamples());
    return 0;
}
