// StretchEngine tests against the published contract.
// Links the engine implementation. On macOS that implementation uses Accelerate.

#include "TestHarness.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#if __has_include("StretchEngine.h")
#include "StretchEngine.h"
#elif __has_include("stretchit/StretchEngine.h")
#include "stretchit/StretchEngine.h"
#elif __has_include("dsp/StretchEngine.h")
#include "dsp/StretchEngine.h"
#elif __has_include("Source/StretchEngine.h")
#include "Source/StretchEngine.h"
#else
#error "StretchEngine.h was not found. Add the engine include directory."
#endif

using stretchit::EngineParams;
using stretchit::PeakParams;
using stretchit::StretchEngine;

namespace {

EngineParams baselineParams() {
    EngineParams p{};
    p.stretch = 16.0f;
    p.windowSize = StretchEngine::kDefaultWindow;
    p.freeze = false;
    p.pitch = 0.0f;
    p.shiftHz = 0.0f;
    p.tilt = 0.0f;
    p.harmonics = 0.0f;
    p.tonal = 0.0f;
    p.spread = 1.0f;
    p.mix = 1.0f;
    p.outputTrimDb = 0.0f;
    p.feedbackBypass = true;
    p.feedbackAmount = 0.0f;
    p.feedbackHighpass = 0.0f;
    p.gateBypass = true;
    p.gateThresholdDb = -48.0f;
    p.gateRatio = 1.0f;
    p.gateAttackMs = 8.0f;
    p.gateReleaseMs = 80.0f;
    p.peaksBypass = true;
    p.peakCount = 1;
    p.peaks[0] = PeakParams{220.0f, 4.0f, 0.0f, 0.0f};
    p.peaks[1] = PeakParams{660.0f, 4.0f, 0.0f, 0.0f};
    p.peaks[2] = PeakParams{1760.0f, 4.0f, 0.0f, 0.0f};
    p.peaksModRateHz = 0.15f;
    p.modBypass = true;
    p.modShape = 0;
    p.modDepth = 0.0f;
    p.modRateHz = 0.2f;
    p.modLowHz = 20.0f;
    p.modHighHz = 20000.0f;
    p.cloudBypass = true;
    p.cloudMix = 0.0f;
    return p;
}

EngineParams extremeBypassedModules() {
    EngineParams p = baselineParams();
    p.feedbackBypass = true;
    p.feedbackAmount = 0.98f;
    p.feedbackHighpass = 1.0f;
    p.gateBypass = true;
    p.gateThresholdDb = -6.0f;
    p.gateRatio = 20.0f;
    p.gateAttackMs = 0.5f;
    p.gateReleaseMs = 1.0f;
    p.peaksBypass = true;
    p.peakCount = 3;
    p.peaks[0] = PeakParams{440.0f, 8.0f, 18.0f, 1.0f};
    p.peaks[1] = PeakParams{880.0f, 8.0f, 18.0f, 1.0f};
    p.peaks[2] = PeakParams{1760.0f, 8.0f, 18.0f, 1.0f};
    p.peaksModRateHz = 4.0f;
    p.modBypass = true;
    p.modShape = 1;
    p.modDepth = 1.0f;
    p.modRateHz = 8.0f;
    p.modLowHz = 100.0f;
    p.modHighHz = 4000.0f;
    p.cloudBypass = true;
    p.cloudMix = 1.0f;
    return p;
}

struct Rendered {
    std::vector<float> left;
    std::vector<float> right;
};

Rendered render(StretchEngine& engine, const std::vector<float>& inL, const std::vector<float>& inR,
                int channels, const EngineParams& params, bool bypass, int block) {
    const int frames = static_cast<int>(inL.size());
    Rendered out;
    out.left.assign(static_cast<std::size_t>(frames), 0.0f);
    out.right.assign(static_cast<std::size_t>(frames), 0.0f);
    int offset = 0;
    while (offset < frames) {
        const int n = std::min(block, frames - offset);
        const float* inputs[2] = {inL.data() + offset, inR.data() + offset};
        float* outputs[2] = {out.left.data() + offset, out.right.data() + offset};
        engine.process(inputs, outputs, n, params, bypass);
        offset += n;
    }
    (void)channels;
    return out;
}

void prepareEngine(StretchEngine& engine, double sampleRate, int channels, int window, int block) {
    engine.prepare(sampleRate, channels, block);
    engine.reset();
    const int selected = engine.setWindowSize(window);
    CHECK(selected == window);
    CHECK(engine.windowSize() == window);
    CHECK(engine.latencySamples() == window);
}

void testBypassParity() {
    constexpr double kRate = 48000.0;
    constexpr int kWindow = 4096;
    constexpr int kFrames = 24000;
    std::vector<float> inL(kFrames), inR(kFrames);
    stretchit_test::fillNoise(inL.data(), kFrames, 3u, 0.2f);
    stretchit_test::fillNoise(inR.data(), kFrames, 9u, 0.2f);

    StretchEngine baseline;
    StretchEngine bypassed;
    prepareEngine(baseline, kRate, 2, kWindow, 256);
    prepareEngine(bypassed, kRate, 2, kWindow, 256);

    EngineParams matched = baselineParams();
    matched.windowSize = kWindow;
    EngineParams matchedBypassed = extremeBypassedModules();
    matchedBypassed.windowSize = kWindow;
    const Rendered a = render(baseline, inL, inR, 2, matched, false, 256);
    const Rendered b = render(bypassed, inL, inR, 2, matchedBypassed, false, 256);
    CHECK(stretchit_test::allFinite(a.left.data(), kFrames));
    CHECK(stretchit_test::allFinite(b.left.data(), kFrames));
    const int from = kWindow * 2;
    CHECK(stretchit_test::maxAbsDiff(a.left.data() + from, b.left.data() + from, kFrames - from) < 2.0e-3f);
    CHECK(stretchit_test::maxAbsDiff(a.right.data() + from, b.right.data() + from, kFrames - from) < 2.0e-3f);

    StretchEngine dry;
    prepareEngine(dry, kRate, 1, kWindow, 128);
    std::vector<float> mono(kFrames, 0.0f);
    stretchit_test::fillSine(mono.data(), kFrames, kRate, 220.0, 0.2f);
    std::vector<float> silentR(kFrames, 0.0f);
    EngineParams dryParams = baselineParams();
    dryParams.windowSize = kWindow;
    const Rendered delayed = render(dry, mono, silentR, 1, dryParams, true, 128);
    CHECK(dry.windowSize() == kWindow);
    CHECK(dry.latencySamples() == kWindow);
    int mismatches = 0;
    for (int i = kWindow + 2048; i < kFrames; ++i) {
        if (std::fabs(delayed.left[static_cast<std::size_t>(i)] - mono[static_cast<std::size_t>(i - kWindow)]) > 2.0e-3f) {
            ++mismatches;
        }
    }
    CHECK(mismatches == 0);
    CHECK(dry.latencySamples() == kWindow);
}

void testHighFeedbackStability() {
    constexpr double kRate = 48000.0;
    constexpr int kWindow = 4096;
    constexpr int kHop = kWindow / StretchEngine::kOverlap;
    constexpr int kHops = 520;
    const int frames = kWindow + kHops * kHop;
    std::vector<float> inL(static_cast<std::size_t>(frames));
    std::vector<float> inR(static_cast<std::size_t>(frames));
    stretchit_test::fillNoise(inL.data(), frames, 11u, 0.35f);
    stretchit_test::fillNoise(inR.data(), frames, 13u, 0.35f);

    EngineParams p = baselineParams();
    p.windowSize = kWindow;
    p.stretch = 8.0f;
    p.feedbackBypass = false;
    p.feedbackAmount = 0.98f;
    p.feedbackHighpass = 0.35f;

    StretchEngine engine;
    prepareEngine(engine, kRate, 2, kWindow, 512);
    const Rendered out = render(engine, inL, inR, 2, p, false, 512);

    CHECK(stretchit_test::allFinite(out.left.data(), frames));
    CHECK(stretchit_test::allFinite(out.right.data(), frames));
    CHECK(stretchit_test::peakAbs(out.left.data(), frames) < 8.0f);
    CHECK(stretchit_test::peakAbs(out.right.data(), frames) < 8.0f);

    const int earlyFrom = kWindow * 2;
    const int earlyTo = earlyFrom + kHop * 40;
    const int lateFrom = frames - kHop * 40;
    const double early = stretchit_test::rms(out.left.data(), earlyFrom, earlyTo);
    const double late = stretchit_test::rms(out.left.data(), lateFrom, frames);
    CHECK(early > 0.0);
    CHECK(late < early * 20.0 + 0.05);
    CHECK(late < 4.0);
}

float bandEnergy(const float* mag, int bins, float binHz, float lowHz, float highHz) {
    double sum = 0.0;
    for (int i = 1; i < bins - 1; ++i) {
        const float hz = static_cast<float>(i) * binHz;
        if (hz >= lowHz && hz <= highHz) sum += static_cast<double>(mag[i]);
    }
    return static_cast<float>(sum);
}

void captureSpectrum(StretchEngine& engine, const EngineParams& params, double sampleRate,
                     int window, int frames, std::vector<float>& mag) {
    std::vector<float> in(static_cast<std::size_t>(frames));
    std::vector<float> silent(static_cast<std::size_t>(frames), 0.0f);
    stretchit_test::fillNoise(in.data(), frames, 21u, 0.25f);
    prepareEngine(engine, sampleRate, 1, window, 256);
    render(engine, in, silent, 1, params, false, 256);
    mag.assign(static_cast<std::size_t>(window / 2), 0.0f);
    engine.copySpectrum(mag.data(), window / 2);
}

void testModuleBehavior() {
    constexpr double kRate = 48000.0;
    constexpr int kWindow = 4096;
    constexpr int kFrames = 20000;
    const float binHz = static_cast<float>(kRate / kWindow);

    EngineParams open = baselineParams();
    open.windowSize = kWindow;

    EngineParams gated = open;
    gated.gateBypass = false;
    gated.gateThresholdDb = -12.0f;
    gated.gateRatio = 12.0f;
    gated.gateAttackMs = 1.0f;
    gated.gateReleaseMs = 20.0f;

    StretchEngine openEngine;
    StretchEngine gatedEngine;
    std::vector<float> openMag, gatedMag;
    captureSpectrum(openEngine, open, kRate, kWindow, kFrames, openMag);
    captureSpectrum(gatedEngine, gated, kRate, kWindow, kFrames, gatedMag);
    CHECK(stretchit_test::allFinite(gatedMag.data(), static_cast<int>(gatedMag.size())));
    CHECK(bandEnergy(gatedMag.data(), static_cast<int>(gatedMag.size()), binHz, 80.0f, 8000.0f)
          < bandEnergy(openMag.data(), static_cast<int>(openMag.size()), binHz, 80.0f, 8000.0f));

    EngineParams peaked = open;
    peaked.peaksBypass = false;
    peaked.peakCount = 1;
    peaked.peaks[0] = PeakParams{1000.0f, 6.0f, 12.0f, 0.0f};
    StretchEngine peakEngine;
    std::vector<float> peakMag;
    captureSpectrum(peakEngine, peaked, kRate, kWindow, kFrames, peakMag);
    const float nearPeak = bandEnergy(peakMag.data(), static_cast<int>(peakMag.size()), binHz, 900.0f, 1100.0f);
    const float openNear = bandEnergy(openMag.data(), static_cast<int>(openMag.size()), binHz, 900.0f, 1100.0f);
    const float farPeak = bandEnergy(peakMag.data(), static_cast<int>(peakMag.size()), binHz, 5000.0f, 5600.0f);
    const float openFar = bandEnergy(openMag.data(), static_cast<int>(openMag.size()), binHz, 5000.0f, 5600.0f);
    CHECK(nearPeak > openNear);
    CHECK((nearPeak / std::max(openNear, 1.0e-6f)) > (farPeak / std::max(openFar, 1.0e-6f)));

    EngineParams modulated = peaked;
    modulated.peaks[0].mod = 1.0f;
    modulated.peaksModRateHz = 2.0f;
    StretchEngine modPeakEngine;
    prepareEngine(modPeakEngine, kRate, 1, kWindow, 256);
    std::vector<float> noise(static_cast<std::size_t>(kFrames));
    std::vector<float> silent(static_cast<std::size_t>(kFrames), 0.0f);
    stretchit_test::fillNoise(noise.data(), kFrames, 5u, 0.2f);
    float centers[3] = {0, 0, 0};
    render(modPeakEngine, noise, silent, 1, modulated, false, 256);
    modPeakEngine.copyPeakHz(centers, 3);
    const float firstCenter = centers[0];
    // Advance more hops so the slow sine moves the marker.
    std::vector<float> more(static_cast<std::size_t>(kWindow));
    std::vector<float> moreSilent(static_cast<std::size_t>(kWindow), 0.0f);
    stretchit_test::fillNoise(more.data(), kWindow, 6u, 0.2f);
    std::vector<float> outMore(static_cast<std::size_t>(kWindow));
    const float* inPtr[1] = {more.data()};
    float* outPtr[1] = {outMore.data()};
    for (int i = 0; i < 8; ++i) modPeakEngine.process(inPtr, outPtr, kWindow, modulated, false);
    modPeakEngine.copyPeakHz(centers, 3);
    CHECK(firstCenter > 0.0f);
    CHECK(std::fabs(centers[0] - firstCenter) > 1.0f);

    EngineParams specMod = open;
    specMod.modBypass = false;
    specMod.modDepth = 1.0f;
    specMod.modRateHz = 1.5f;
    specMod.modLowHz = 800.0f;
    specMod.modHighHz = 1600.0f;
    StretchEngine modEngine;
    std::vector<float> modMag;
    captureSpectrum(modEngine, specMod, kRate, kWindow, kFrames, modMag);
    CHECK(stretchit_test::maxAbsDiff(modMag.data(), openMag.data(), static_cast<int>(openMag.size())) > 1.0e-4f);
    CHECK(stretchit_test::allFinite(modMag.data(), static_cast<int>(modMag.size())));

    EngineParams cloud = open;
    cloud.cloudBypass = false;
    cloud.cloudMix = 1.0f;
    StretchEngine cloudEngine;
    std::vector<float> cloudMag;
    captureSpectrum(cloudEngine, cloud, kRate, kWindow, kFrames, cloudMag);
    CHECK(stretchit_test::maxAbsDiff(cloudMag.data(), openMag.data(), static_cast<int>(openMag.size())) > 1.0e-4f);
    CHECK(stretchit_test::allFinite(cloudMag.data(), static_cast<int>(cloudMag.size())));
}

void testWindowSwitch() {
    constexpr double kRate = 48000.0;
    StretchEngine engine;
    prepareEngine(engine, kRate, 1, 4096, 128);
    EngineParams p = baselineParams();
    p.windowSize = 4096;
    std::vector<float> in(20000), silent(20000, 0.0f), out(20000);
    stretchit_test::fillSine(in.data(), 20000, kRate, 330.0, 0.2f);
    const float* inputs[1] = {in.data()};
    float* outputs[1] = {out.data()};
    engine.process(inputs, outputs, 10000, p, false);
    p.windowSize = 16384;
    const int selected = engine.setWindowSize(16384);
    CHECK(selected == 16384);
    CHECK(engine.latencySamples() == 16384);
    inputs[0] = in.data() + 10000;
    outputs[0] = out.data() + 10000;
    engine.process(inputs, outputs, 10000, p, false);
    CHECK(stretchit_test::allFinite(out.data(), 20000));
    CHECK(engine.windowSize() == 16384);
}

void testSampleRates() {
    const double rates[] = {44100.0, 48000.0, 96000.0};
    for (double rate : rates) {
        StretchEngine engine;
        prepareEngine(engine, rate, 2, 4096, 64);
        EngineParams p = baselineParams();
        p.windowSize = 4096;
        constexpr int kFrames = 12000;
        std::vector<float> inL(kFrames), inR(kFrames);
        stretchit_test::fillNoise(inL.data(), kFrames, 4u, 0.2f);
        inR = inL;
        const Rendered out = render(engine, inL, inR, 2, p, false, 64);
        CHECK(stretchit_test::allFinite(out.left.data(), kFrames));
        CHECK(stretchit_test::allFinite(out.right.data(), kFrames));
        CHECK(engine.latencySamples() == 4096);
        CHECK(stretchit_test::rms(out.left.data(), 8192, kFrames) > 0.0);
    }
}

void testVariableBlocks() {
    constexpr double kRate = 48000.0;
    constexpr int kWindow = 4096;
    constexpr int kFrames = 16000;
    std::vector<float> in(kFrames), silent(kFrames, 0.0f);
    stretchit_test::fillNoise(in.data(), kFrames, 8u, 0.2f);
    EngineParams p = baselineParams();
    p.windowSize = kWindow;

    StretchEngine one;
    StretchEngine varied;
    prepareEngine(one, kRate, 1, kWindow, 1024);
    prepareEngine(varied, kRate, 1, kWindow, 1024);
    const Rendered whole = render(one, in, silent, 1, p, false, kFrames);

    Rendered chunks;
    chunks.left.assign(kFrames, 0.0f);
    chunks.right.assign(kFrames, 0.0f);
    const int blocks[] = {1, 7, 64, 128, 333, 512, 3, 1024};
    int offset = 0;
    int blockIndex = 0;
    while (offset < kFrames) {
        const int n = std::min(blocks[blockIndex % 8], kFrames - offset);
        const float* inputs[1] = {in.data() + offset};
        float* outputs[1] = {chunks.left.data() + offset};
        varied.process(inputs, outputs, n, p, false);
        offset += n;
        ++blockIndex;
    }
    CHECK(stretchit_test::allFinite(chunks.left.data(), kFrames));
    CHECK(stretchit_test::maxAbsDiff(whole.left.data(), chunks.left.data(), kFrames) < 1.0e-4f);
}

void testZeroAndSilent() {
    constexpr double kRate = 48000.0;
    StretchEngine engine;
    prepareEngine(engine, kRate, 2, 4096, 256);
    EngineParams p = baselineParams();
    p.windowSize = 4096;

    float dummyL = 0.0f;
    float dummyR = 0.0f;
    const float* inputs[2] = {&dummyL, &dummyR};
    float* outputs[2] = {&dummyL, &dummyR};
    engine.process(inputs, outputs, 0, p, false);
    engine.process(inputs, outputs, 0, p, true);

    constexpr int kFrames = 12000;
    std::vector<float> silent(kFrames, 0.0f);
    std::vector<float> outL(kFrames, 1.0f), outR(kFrames, 1.0f);
    const float* silentIn[2] = {silent.data(), silent.data()};
    float* silentOut[2] = {outL.data(), outR.data()};
    engine.process(silentIn, silentOut, kFrames, p, false);
    CHECK(stretchit_test::allFinite(outL.data(), kFrames));
    CHECK(stretchit_test::allFinite(outR.data(), kFrames));
    CHECK(stretchit_test::rms(outL.data(), 8192, kFrames) < 1.0e-3);

    std::vector<float> tone(kFrames);
    stretchit_test::fillSine(tone.data(), kFrames, kRate, 440.0, 0.15f);
    const float* toneIn[2] = {tone.data(), tone.data()};
    float* toneOut[2] = {outL.data(), outR.data()};
    engine.process(toneIn, toneOut, kFrames, p, false);
    CHECK(stretchit_test::allFinite(outL.data(), kFrames));
    CHECK(stretchit_test::peakAbs(outL.data(), kFrames) > 0.0f);
}

void testMessageThreadProcess() {
    // auval calls process from the message thread. This call is that path.
    StretchEngine engine;
    prepareEngine(engine, 48000.0, 1, 8192, 512);
    EngineParams p = baselineParams();
    std::vector<float> in(4096), out(4096);
    stretchit_test::fillSine(in.data(), 4096, 48000.0, 110.0, 0.1f);
    const float* inputs[1] = {in.data()};
    float* outputs[1] = {out.data()};
    engine.process(inputs, outputs, 4096, p, false);
    CHECK(stretchit_test::allFinite(out.data(), 4096));
    engine.process(inputs, outputs, 4096, p, true);
    CHECK(stretchit_test::allFinite(out.data(), 4096));
}

void testConstants() {
    CHECK(StretchEngine::kWindowSizes[0] == 4096);
    CHECK(StretchEngine::kWindowSizes[1] == 8192);
    CHECK(StretchEngine::kWindowSizes[2] == 16384);
    CHECK(StretchEngine::kWindowSizes[3] == 32768);
    CHECK(StretchEngine::kDefaultWindow == 8192);
    CHECK(StretchEngine::kOverlap == 8);
    CHECK(std::fabs(StretchEngine::kColaGain - 0.25f) < 1.0e-6f);
    CHECK(std::fabs(StretchEngine::kRandomTrim - 2.2906f) < 1.0e-4f);
}

} // namespace

int main() {
    testConstants();
    testBypassParity();
    testHighFeedbackStability();
    testModuleBehavior();
    testWindowSwitch();
    testSampleRates();
    testVariableBlocks();
    testZeroAndSilent();
    testMessageThreadProcess();
    return stretchit_test::report("engine_tests");
}
