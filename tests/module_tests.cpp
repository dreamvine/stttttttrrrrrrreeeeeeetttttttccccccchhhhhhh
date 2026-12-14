// Magnitude-module tests against the Stretch It shared contract.
// These functions allocate nothing and do not need Apple Accelerate, so they
// can run on any host that can compile the engine's module sources.

#include "TestHarness.h"
#include "StretchEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

constexpr int kBins = 4097; // 8192-sample window, bins = window/2 + 1
constexpr float kBinHz = 48000.0f / 8192.0f;

void seedSpectrum(float* mag, int bins) {
    mag[0] = 0.0f;
    mag[bins - 1] = 0.0f;
    for (int i = 1; i < bins - 1; ++i) {
        mag[i] = 0.05f + 0.01f * static_cast<float>((i * 17) % 9);
    }
}

bool edgesZero(const float* mag, int bins) {
    return mag[0] == 0.0f && mag[bins - 1] == 0.0f;
}

bool allFiniteMag(const float* mag, int bins) {
    return stretchit_test::allFinite(mag, bins);
}

void testFeedback() {
    std::vector<float> mag(kBins), original(kBins), memory(kBins, 0.0f), low(kBins, 0.0f);
    seedSpectrum(mag.data(), kBins);
    original = mag;

    stretchit::applySpectralFeedback(mag.data(), kBins, 0.0f, 0.0f, memory.data(), low.data());
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) < 1.0e-6f);
    CHECK(stretchit_test::maxAbsDiff(memory.data(), original.data(), kBins) < 1.0e-6f);

    seedSpectrum(mag.data(), kBins);
    std::fill(memory.begin(), memory.end(), 0.0f);
    stretchit::applySpectralFeedback(mag.data(), kBins, 0.5f, 0.0f, memory.data(), low.data());
    CHECK(std::fabs(mag[20] - original[20] * 0.5f) < 1.0e-5f);
    const float first = mag[20];
    seedSpectrum(mag.data(), kBins);
    stretchit::applySpectralFeedback(mag.data(), kBins, 0.5f, 0.0f, memory.data(), low.data());
    CHECK(std::fabs(mag[20] - (original[20] * 0.5f + first * 0.5f)) < 1.0e-4f);

    seedSpectrum(mag.data(), kBins);
    std::fill(memory.begin(), memory.end(), 0.4f);
    std::fill(low.begin(), low.end(), 0.0f);
    std::vector<float> dryHp = mag;
    stretchit::applySpectralFeedback(mag.data(), kBins, 0.8f, 0.0f, memory.data(), low.data());
    std::vector<float> noHp = mag;

    seedSpectrum(mag.data(), kBins);
    std::fill(memory.begin(), memory.end(), 0.4f);
    std::fill(low.begin(), low.end(), 0.0f);
    stretchit::applySpectralFeedback(mag.data(), kBins, 0.8f, 1.0f, memory.data(), low.data());
    CHECK(stretchit_test::maxAbsDiff(mag.data(), noHp.data(), kBins) > 1.0e-4f);

    seedSpectrum(mag.data(), kBins);
    std::fill(memory.begin(), memory.end(), 0.0f);
    std::fill(low.begin(), low.end(), 0.0f);
    for (int hop = 0; hop < 64; ++hop) {
        stretchit::applySpectralFeedback(mag.data(), kBins, 0.98f, 0.5f, memory.data(), low.data());
        CHECK(allFiniteMag(mag.data(), kBins));
        CHECK(stretchit_test::peakAbs(mag.data(), kBins) < 8.0f);
    }
    CHECK(edgesZero(mag.data(), kBins));
}

void testGate() {
    std::vector<float> mag(kBins), original(kBins), envelope(kBins, 0.0f);
    seedSpectrum(mag.data(), kBins);
    mag[40] = 1.0f;
    mag[80] = 1.0e-5f;
    original = mag;

    stretchit::applySpectralGate(mag.data(), kBins, kBinHz, -48.0f, 1.0f, 8.0f, 80.0f,
                                 512.0f / 48000.0f, envelope.data());
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) < 1.0e-5f);
    CHECK(edgesZero(mag.data(), kBins));

    mag = original;
    std::fill(envelope.begin(), envelope.end(), 0.0f);
    const float hop = (8192.0f / 8.0f) / 48000.0f;
    float quietAfterOne = 0.0f;
    for (int hopIndex = 0; hopIndex < 24; ++hopIndex) {
        mag = original;
        mag[0] = 0.0f;
        mag[kBins - 1] = 0.0f;
        stretchit::applySpectralGate(mag.data(), kBins, kBinHz, -20.0f, 8.0f, 8.0f, 80.0f,
                                     hop, envelope.data());
        if (hopIndex == 0) quietAfterOne = mag[80];
        CHECK(allFiniteMag(mag.data(), kBins));
    }
    CHECK(mag[40] > mag[80] * 4.0f);
    CHECK(mag[80] < original[80]);
    CHECK(quietAfterOne <= original[80] + 1.0e-6f);
    CHECK(edgesZero(mag.data(), kBins));
}

void testPeaks() {
    std::vector<float> mag(kBins), original(kBins);
    seedSpectrum(mag.data(), kBins);
    original = mag;

    stretchit::PeakParams peaks[3] = {
        {1000.0f, 4.0f, 0.0f, 0.0f},
        {2000.0f, 4.0f, 0.0f, 0.0f},
        {4000.0f, 4.0f, 0.0f, 0.0f},
    };
    stretchit::applyResonantPeaks(mag.data(), kBins, kBinHz, 1, peaks, 0.0f);
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) < 1.0e-5f);

    mag = original;
    peaks[0].gainDb = 12.0f;
    stretchit::applyResonantPeaks(mag.data(), kBins, kBinHz, 1, peaks, 0.0f);
    const int nearBin = static_cast<int>(std::lround(1000.0f / kBinHz));
    const int farBin = static_cast<int>(std::lround(4000.0f / kBinHz));
    CHECK(nearBin > 1 && nearBin < kBins - 2);
    CHECK(farBin > 1 && farBin < kBins - 2);
    CHECK(mag[nearBin] > original[nearBin] * 1.5f);
    CHECK(mag[nearBin] / original[nearBin] > mag[farBin] / original[farBin]);
    CHECK(edgesZero(mag.data(), kBins));
    CHECK(allFiniteMag(mag.data(), kBins));

    std::vector<float> unmod = original;
    peaks[0].mod = 1.0f;
    stretchit::applyResonantPeaks(unmod.data(), kBins, kBinHz, 1, peaks, 0.0f);
    mag = original;
    stretchit::applyResonantPeaks(mag.data(), kBins, kBinHz, 1, peaks, 1.5707963f);
    CHECK(stretchit_test::maxAbsDiff(mag.data(), unmod.data(), kBins) > 1.0e-4f);
}

void testModulation() {
    std::vector<float> mag(kBins), original(kBins);
    seedSpectrum(mag.data(), kBins);
    original = mag;
    std::uint32_t noise = 0xC0FFEEu;

    stretchit::applySpectralModulation(mag.data(), kBins, kBinHz, 0, 0.0f, 1.5707963f,
                                       1000.0f, 2000.0f, &noise);
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) < 1.0e-5f);

    mag = original;
    stretchit::applySpectralModulation(mag.data(), kBins, kBinHz, 0, 1.0f, 1.5707963f,
                                       1000.0f, 2000.0f, &noise);
    const int lowBin = static_cast<int>(std::lround(200.0f / kBinHz));
    const int midBin = static_cast<int>(std::lround(1500.0f / kBinHz));
    const int highBin = static_cast<int>(std::lround(6000.0f / kBinHz));
    CHECK(std::fabs(mag[lowBin] - original[lowBin]) < 1.0e-5f);
    CHECK(std::fabs(mag[highBin] - original[highBin]) < 1.0e-5f);
    CHECK(std::fabs(mag[midBin] - original[midBin]) > 1.0e-4f);
    CHECK(edgesZero(mag.data(), kBins));

    mag = original;
    const std::uint32_t before = noise;
    stretchit::applySpectralModulation(mag.data(), kBins, kBinHz, 1, 1.0f, 0.0f,
                                       20.0f, 20000.0f, &noise);
    CHECK(noise != before);
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) > 1.0e-4f);
    CHECK(allFiniteMag(mag.data(), kBins));
    CHECK(edgesZero(mag.data(), kBins));

    mag = original;
    stretchit::applySpectralModulation(mag.data(), kBins, kBinHz, 0, 0.8f, 0.7f,
                                       4000.0f, 500.0f, &noise);
    const int swappedMid = static_cast<int>(std::lround(1500.0f / kBinHz));
    CHECK(std::fabs(mag[swappedMid] - original[swappedMid]) > 1.0e-4f);
}

void testCloud() {
    constexpr int kHistoryFrames = 4;
    std::vector<float> mag(kBins), original(kBins);
    std::vector<float> history(static_cast<std::size_t>(kHistoryFrames * kBins), 0.0f);
    seedSpectrum(mag.data(), kBins);
    original = mag;
    for (int frame = 0; frame < kHistoryFrames; ++frame) {
        for (int bin = 0; bin < kBins; ++bin) {
            history[static_cast<std::size_t>(frame * kBins + bin)] =
                original[static_cast<std::size_t>(bin)] * (0.2f + 0.2f * static_cast<float>(frame));
        }
        history[static_cast<std::size_t>(frame * kBins)] = 0.0f;
        history[static_cast<std::size_t>(frame * kBins + kBins - 1)] = 0.0f;
    }
    std::uint32_t rng = 0x51C0FFEEu;

    stretchit::applyGranularCloud(mag.data(), kBins, 0.0f, history.data(), kHistoryFrames, 0, &rng);
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) < 1.0e-5f);

    mag = original;
    const std::uint32_t rngBefore = rng;
    stretchit::applyGranularCloud(mag.data(), kBins, 1.0f, history.data(), kHistoryFrames, 2, &rng);
    CHECK(rng != rngBefore || stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) > 1.0e-4f);
    CHECK(stretchit_test::maxAbsDiff(mag.data(), original.data(), kBins) > 1.0e-4f);
    CHECK(edgesZero(mag.data(), kBins));
    CHECK(allFiniteMag(mag.data(), kBins));

    std::vector<float> again = original;
    std::uint32_t rng2 = 0x51C0FFEEu;
    stretchit::applyGranularCloud(again.data(), kBins, 1.0f, history.data(), kHistoryFrames, 2, &rng2);
    // First mix-0 call advanced rng on the identity path only if the implementation
    // always advances. Compare two fresh calls with the same starting state instead.
    std::vector<float> a = original;
    std::vector<float> b = original;
    std::uint32_t ra = 7u;
    std::uint32_t rb = 7u;
    stretchit::applyGranularCloud(a.data(), kBins, 0.7f, history.data(), kHistoryFrames, 1, &ra);
    stretchit::applyGranularCloud(b.data(), kBins, 0.7f, history.data(), kHistoryFrames, 1, &rb);
    CHECK(stretchit_test::maxAbsDiff(a.data(), b.data(), kBins) < 1.0e-6f);
    CHECK(ra == rb);
}

} // namespace

int main() {
    testFeedback();
    testGate();
    testPeaks();
    testModulation();
    testCloud();
    return stretchit_test::report("module_tests");
}
