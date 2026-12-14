#pragma once

#include <cstdint>

namespace stretchit
{

struct PeakParams
{
    float hz = 1000.0f;
    float q = 4.0f;
    float gainDb = 0.0f;
    float mod = 0.0f;
};

struct EngineParams
{
    float stretch = 16.0f;
    int windowSize = 8192;
    bool freeze = false;
    float pitch = 0.0f;
    float shiftHz = 0.0f;
    float tilt = 0.0f;
    float harmonics = 0.0f;
    float tonal = 0.0f;
    float spread = 1.0f;
    float mix = 1.0f;
    float outputTrimDb = 0.0f;

    bool feedbackBypass = true;
    float feedbackAmount = 0.0f;
    float feedbackHighpass = 0.0f;

    bool gateBypass = true;
    float gateThresholdDb = -48.0f;
    float gateRatio = 1.0f;
    float gateAttackMs = 8.0f;
    float gateReleaseMs = 80.0f;

    bool peaksBypass = true;
    int peakCount = 1;
    PeakParams peaks[3] {};
    float peaksModRateHz = 0.15f;

    bool modBypass = true;
    int modShape = 0;
    float modDepth = 0.0f;
    float modRateHz = 0.2f;
    float modLowHz = 20.0f;
    float modHighHz = 20000.0f;

    bool cloudBypass = true;
    float cloudMix = 0.0f;
};

void applySpectralFeedback (float* mag, int bins, float amount, float highpass,
                            float* memory, float* lowState) noexcept;

void applySpectralGate (float* mag, int bins, float binHz, float thresholdDb,
                        float ratio, float attackMs, float releaseMs,
                        float hopSeconds, float* envelope) noexcept;

void applyResonantPeaks (float* mag, int bins, float binHz, int peakCount,
                         const PeakParams* peaks, float modPhase) noexcept;

void applySpectralModulation (float* mag, int bins, float binHz, int shape,
                              float depth, float phase, float lowHz, float highHz,
                              std::uint32_t* noiseState) noexcept;

void applyGranularCloud (float* mag, int bins, float mix, const float* history,
                         int historyFrames, int writeIndex,
                         std::uint32_t* rngState) noexcept;

class StretchEngine
{
public:
    static constexpr int kWindowSizes[4] = { 4096, 8192, 16384, 32768 };
    static constexpr int kDefaultWindow = 8192;
    static constexpr int kOverlap = 8;
    static constexpr int kMaxWindow = 32768;
    static constexpr int kMaxBins = kMaxWindow / 2 + 1;
    static constexpr float kColaGain = 2.0f / 8.0f;
    static constexpr float kRandomTrim = 2.2906f;
    static constexpr int kCloudFrames = 8;

    StretchEngine();
    ~StretchEngine();

    StretchEngine (const StretchEngine&) = delete;
    StretchEngine& operator= (const StretchEngine&) = delete;

    void prepare (double sampleRate, int channels, int maxBlockSize);
    void reset() noexcept;
    int setWindowSize (int samples) noexcept;
    int windowSize() const noexcept;
    int latencySamples() const noexcept;
    void process (const float* const* input, float* const* output, int frames,
                  const EngineParams& params, bool bypass) noexcept;
    void copySpectrum (float* dest, int count) const noexcept;
    void copyPeakHz (float* dest, int count) const noexcept;

private:
    struct Impl;
    Impl* impl = nullptr;
};

} // namespace stretchit
