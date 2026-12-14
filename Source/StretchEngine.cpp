#include "StretchEngine.h"

#include <Accelerate/Accelerate.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace stretchit
{
namespace
{

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr std::uint32_t kSeed = 0x7157c4a6u;

float clampf (float v, float lo, float hi) noexcept
{
    if (! std::isfinite (v))
        return lo;
    return v < lo ? lo : (v > hi ? hi : v);
}

float finiteOrZero (float v) noexcept
{
    return std::isfinite (v) ? v : 0.0f;
}

int nearestWindow (int size) noexcept
{
    int best = StretchEngine::kWindowSizes[0];
    int bestDist = std::abs (size - best);
    for (int candidate : StretchEngine::kWindowSizes)
    {
        const int dist = std::abs (size - candidate);
        if (dist < bestDist)
        {
            best = candidate;
            bestDist = dist;
        }
    }
    return best;
}

int log2Exact (int n) noexcept
{
    int bits = 0;
    while ((1 << bits) < n)
        ++bits;
    return bits;
}

float nextRand (std::uint32_t& state) noexcept
{
    std::uint32_t x = state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state = x == 0 ? kSeed : x;
    return static_cast<float> (state) / 4294967296.0f;
}

float softKnee (float x) noexcept
{
    const float sign = x < 0.0f ? -1.0f : 1.0f;
    return sign * (0.98f + std::tanh (std::abs (x) - 0.98f) * 0.02f);
}

void protectEnds (float* mag, int bins) noexcept
{
    mag[0] = 0.0f;
    if (bins > 1)
        mag[bins - 1] = 0.0f;
}

void resampleMag (float* mag, int bins, float ratio, float* scratch) noexcept
{
    std::fill (scratch, scratch + bins, 0.0f);
    const int last = bins - 1;
    for (int k = 1; k < last; ++k)
    {
        const float src = static_cast<float> (k) / ratio;
        if (src <= 0.0f || src >= static_cast<float> (last))
            continue;
        const int i0 = static_cast<int> (src);
        const float frac = src - static_cast<float> (i0);
        scratch[k] = mag[i0] * (1.0f - frac) + mag[i0 + 1] * frac;
    }
    std::copy (scratch, scratch + bins, mag);
}

void shiftMag (float* mag, int bins, int hops, float* scratch) noexcept
{
    std::fill (scratch, scratch + bins, 0.0f);
    const int last = bins - 1;
    for (int k = 1; k < last; ++k)
    {
        const int src = k - hops;
        if (src > 0 && src < last)
            scratch[k] = mag[src];
    }
    std::copy (scratch, scratch + bins, mag);
}

void applyTilt (float* mag, int bins, float binHz, float tilt) noexcept
{
    const int last = bins - 1;
    for (int k = 1; k < last; ++k)
    {
        const float db = clampf (tilt * std::log2 ((static_cast<float> (k) * binHz) / 1000.0f), -18.0f, 18.0f);
        mag[k] *= std::pow (10.0f, db / 20.0f);
    }
}

float estimateF0 (const float* mag, int bins, float binHz) noexcept
{
    const int minBin = std::max (1, static_cast<int> (std::lround (40.0f / binHz)));
    const int maxBin = std::min (bins - 1, static_cast<int> (std::lround (1000.0f / binHz)));
    int bestBin = 0;
    float bestScore = 0.0f;
    for (int bin = minBin; bin <= maxBin; ++bin)
    {
        float score = 0.0f;
        for (int harmonic = 1; harmonic <= 6; ++harmonic)
        {
            const int k = bin * harmonic;
            if (k >= bins)
                break;
            score += mag[k];
        }
        if (score > bestScore)
        {
            bestScore = score;
            bestBin = bin;
        }
    }
    return bestBin > 0 ? static_cast<float> (bestBin) * binHz : 0.0f;
}

void applyHarmonics (float* mag, int bins, float binHz, float fundamental, float amount) noexcept
{
    const float tolerance = std::pow (2.0f, 42.0f / 1200.0f) - 1.0f;
    const int last = bins - 1;
    for (int k = 1; k < last; ++k)
    {
        const float freq = static_cast<float> (k) * binHz;
        const float harmonic = std::max (1.0f, std::round (freq / fundamental));
        const float target = harmonic * fundamental;
        const float error = std::abs (freq - target) / target;
        if (error < tolerance)
        {
            const float weight = 1.0f - error / tolerance;
            const float gain = amount >= 0.0f ? 1.0f + 1.5f * amount * weight
                                              : 1.0f + 0.85f * amount * weight;
            mag[k] *= std::max (0.0f, gain);
        }
        else if (amount > 0.0f)
        {
            mag[k] *= 1.0f - 0.35f * amount;
        }
    }
}

void applyTonal (float* mag, int bins, float binHz, float amount, float* floor, float* prefix) noexcept
{
    const int radius = std::max (1, static_cast<int> (std::lround (75.0f / binHz)));
    prefix[0] = 0.0f;
    for (int i = 0; i < bins; ++i)
        prefix[i + 1] = prefix[i] + mag[i];
    for (int i = 0; i < bins; ++i)
    {
        const int a = std::max (0, i - radius);
        const int b = std::min (bins - 1, i + radius);
        floor[i] = (prefix[b + 1] - prefix[a]) / static_cast<float> (b - a + 1);
    }
    if (amount < 0.0f)
    {
        const float t = -amount;
        for (int i = 0; i < bins; ++i)
            mag[i] = mag[i] * (1.0f - t) + floor[i] * t;
    }
    else
    {
        for (int i = 0; i < bins; ++i)
        {
            const float peak = std::max (0.0f, mag[i] - floor[i]);
            mag[i] = mag[i] * (1.0f - amount) + peak * amount;
        }
    }
}

void shapeSpectrum (float* mag, int bins, float binHz, const EngineParams& p,
                    float* scratch, float* floor, float* prefix) noexcept
{
    if (std::abs (p.pitch) > 1.0e-4f)
        resampleMag (mag, bins, std::pow (2.0f, p.pitch / 12.0f), scratch);
    if (std::abs (p.shiftHz) > 1.0e-3f)
    {
        const int hops = static_cast<int> (std::lround (p.shiftHz / binHz));
        if (hops != 0)
            shiftMag (mag, bins, hops, scratch);
    }
    const float fundamental = std::abs (p.harmonics) > 1.0e-4f ? estimateF0 (mag, bins, binHz) : 0.0f;
    if (std::abs (p.tilt) > 1.0e-4f)
        applyTilt (mag, bins, binHz, p.tilt);
    if (fundamental > 0.0f)
        applyHarmonics (mag, bins, binHz, fundamental, p.harmonics);
    if (std::abs (p.tonal) > 1.0e-4f)
        applyTonal (mag, bins, binHz, p.tonal, floor, prefix);
    protectEnds (mag, bins);
}

float hopCoeff (float ms, float hopSeconds) noexcept
{
    const float tau = std::max (0.0005f, ms * 0.001f);
    return 1.0f - std::exp (-hopSeconds / tau);
}

} // namespace

void applySpectralFeedback (float* mag, int bins, float amount, float highpass,
                            float* memory, float* lowState) noexcept
{
    const float feedback = clampf (amount, 0.0f, 0.98f);
    const float hp = clampf (highpass, 0.0f, 1.0f);
    if (feedback <= 1.0e-8f)
    {
        for (int i = 0; i < bins; ++i)
        {
            memory[i] = mag[i];
            lowState[i] = mag[i];
        }
        protectEnds (mag, bins);
        return;
    }

    const float keep = 1.0f - feedback;
    const float lowCoeff = 0.08f + 0.42f * hp;
    for (int i = 0; i < bins; ++i)
    {
        lowState[i] += lowCoeff * (memory[i] - lowState[i]);
        const float fed = memory[i] - hp * lowState[i];
        const float mixed = mag[i] * keep + std::max (0.0f, fed) * feedback;
        mag[i] = mixed;
        memory[i] = mixed;
    }
    protectEnds (mag, bins);
}

void applySpectralGate (float* mag, int bins, float, float thresholdDb,
                        float ratio, float attackMs, float releaseMs,
                        float hopSeconds, float* envelope) noexcept
{
    const float thresh = std::pow (10.0f, clampf (thresholdDb, -80.0f, 0.0f) / 20.0f);
    const float r = std::max (1.0f, ratio);
    const float attack = hopCoeff (attackMs, hopSeconds);
    const float release = hopCoeff (releaseMs, hopSeconds);
    for (int i = 0; i < bins; ++i)
    {
        const float level = mag[i];
        const float coeff = level > envelope[i] ? attack : release;
        envelope[i] += coeff * (level - envelope[i]);
        if (r <= 1.0001f || envelope[i] >= thresh)
            continue;
        const float under = envelope[i] / std::max (thresh, 1.0e-12f);
        mag[i] *= std::pow (std::max (under, 1.0e-6f), r - 1.0f);
    }
    protectEnds (mag, bins);
}

void applyResonantPeaks (float* mag, int bins, float binHz, int peakCount,
                         const PeakParams* peaks, float modPhase) noexcept
{
    const int count = std::clamp (peakCount, 1, 3);
    const int last = bins - 1;
    for (int p = 0; p < count; ++p)
    {
        const float mod = clampf (peaks[p].mod, 0.0f, 1.0f);
        const float center = clampf (peaks[p].hz, 40.0f, 12000.0f)
                           * std::pow (2.0f, 0.5f * mod * std::sin (modPhase + static_cast<float> (p) * 1.7f));
        const float q = clampf (peaks[p].q, 0.5f, 24.0f);
        const float gain = std::pow (10.0f, clampf (peaks[p].gainDb, -24.0f, 18.0f) / 20.0f);
        if (std::abs (gain - 1.0f) < 1.0e-5f)
            continue;
        const float bw = std::max (binHz, center / q);
        for (int k = 1; k < last; ++k)
        {
            const float freq = static_cast<float> (k) * binHz;
            const float dist = (freq - center) / bw;
            const float shape = 1.0f / (1.0f + dist * dist);
            mag[k] *= 1.0f + (gain - 1.0f) * shape;
        }
    }
    protectEnds (mag, bins);
}

void applySpectralModulation (float* mag, int bins, float binHz, int shape,
                              float depth, float phase, float lowHz, float highHz,
                              std::uint32_t* noiseState) noexcept
{
    const float d = clampf (depth, 0.0f, 1.0f);
    if (d <= 1.0e-6f)
        return;
    float lo = clampf (lowHz, 20.0f, 20000.0f);
    float hi = clampf (highHz, 20.0f, 20000.0f);
    if (lo > hi)
        std::swap (lo, hi);

    float mod = std::sin (phase);
    if (shape == 1)
    {
        const float n = nextRand (*noiseState) * 2.0f - 1.0f;
        mod = 0.85f * std::sin (phase) + 0.15f * n;
    }
    const float scale = 1.0f + d * mod;
    const int last = bins - 1;
    for (int k = 1; k < last; ++k)
    {
        const float freq = static_cast<float> (k) * binHz;
        if (freq >= lo && freq <= hi)
            mag[k] *= std::max (0.0f, scale);
    }
    protectEnds (mag, bins);
}

void applyGranularCloud (float* mag, int bins, float mix, const float* history,
                         int historyFrames, int writeIndex,
                         std::uint32_t* rngState) noexcept
{
    const float amount = clampf (mix, 0.0f, 1.0f);
    if (amount <= 1.0e-6f || historyFrames <= 0)
        return;
    const int frame = static_cast<int> (nextRand (*rngState) * static_cast<float> (historyFrames)) % historyFrames;
    const int shift = 1 + static_cast<int> (nextRand (*rngState) * 7.0f);
    const float* src = history + frame * bins;
    const int last = bins - 1;
    (void) writeIndex;
    for (int k = 1; k < last; ++k)
    {
        int srcBin = k + shift;
        if (srcBin >= last)
            srcBin = last - 1 - (srcBin - last);
        if (srcBin < 1)
            srcBin = 1;
        mag[k] = mag[k] * (1.0f - amount) + src[srcBin] * amount;
    }
    protectEnds (mag, bins);
}

struct StretchEngine::Impl
{
    double sampleRate = 48000.0;
    int channels = 2;
    int fftSize = kDefaultWindow;
    int hop = kDefaultWindow / kOverlap;
    int latency = kDefaultWindow;
    int untilHop = kDefaultWindow / kOverlap;
    int historySamples = 1;
    int written = 0;
    double cursor = 0.0;
    bool cursorPrimed = false;
    bool haveHeld = false;
    int olaRead = 0;
    int dryWrite = 0;
    int dryCount = 0;
    std::uint32_t rng = kSeed;
    std::uint32_t cloudRng = kSeed ^ 0x85ebca6bu;
    std::uint32_t modRng = kSeed ^ 0x9e3779b9u;
    float modPhase = 0.0f;
    float peakPhase = 0.0f;
    float freezeBlend = 0.0f;
    float bypassBlend = 0.0f;
    float windowFade = 1.0f;
    float moduleBlend[5] { 0, 0, 0, 0, 0 };
    int cloudWrite = 0;
    int published = 0;

    FFTSetup setups[4] {};
    std::vector<float> hann[4];
    std::vector<float> real;
    std::vector<float> imag;
    std::vector<float> hist[2];
    std::vector<float> dry[2];
    std::vector<float> ola[2];
    std::vector<float> time[2];
    std::vector<float> grain[2];
    std::vector<float> mag[2];
    std::vector<float> held[2];
    std::vector<float> live[2];
    std::vector<float> scratch;
    std::vector<float> floor;
    std::vector<float> prefix;
    std::vector<float> memory[2];
    std::vector<float> lowState[2];
    std::vector<float> envelope[2];
    std::vector<float> moduleScratch;
    std::vector<float> cloudHist[2];
    std::vector<float> spectrum[2];
    std::vector<float> peakHz;

    void allocate()
    {
        const int half = kMaxWindow / 2;
        real.assign (static_cast<size_t> (half), 0.0f);
        imag.assign (static_cast<size_t> (half), 0.0f);
        scratch.assign (static_cast<size_t> (kMaxBins), 0.0f);
        floor.assign (static_cast<size_t> (kMaxBins), 0.0f);
        prefix.assign (static_cast<size_t> (kMaxBins + 1), 0.0f);
        moduleScratch.assign (static_cast<size_t> (kMaxBins), 0.0f);
        peakHz.assign (3, 0.0f);
        for (int i = 0; i < 4; ++i)
        {
            const int n = kWindowSizes[i];
            hann[i].assign (static_cast<size_t> (n), 0.0f);
            for (int s = 0; s < n; ++s)
                hann[i][static_cast<size_t> (s)] = 0.5f - 0.5f * std::cos (kTwoPi * static_cast<float> (s) / static_cast<float> (n));
            if (setups[i] == nullptr)
                setups[i] = vDSP_create_fftsetup (static_cast<vDSP_Length> (log2Exact (n)), kFFTRadix2);
        }
        for (int ch = 0; ch < 2; ++ch)
        {
            hist[ch].assign (static_cast<size_t> (historySamples), 0.0f);
            dry[ch].assign (static_cast<size_t> (kMaxWindow), 0.0f);
            ola[ch].assign (static_cast<size_t> (kMaxWindow), 0.0f);
            time[ch].assign (static_cast<size_t> (kMaxWindow), 0.0f);
            grain[ch].assign (static_cast<size_t> (kMaxWindow), 0.0f);
            mag[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
            held[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
            live[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
            memory[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
            lowState[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
            envelope[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
            cloudHist[ch].assign (static_cast<size_t> (kCloudFrames * kMaxBins), 0.0f);
            spectrum[ch].assign (static_cast<size_t> (kMaxBins), 0.0f);
        }
    }

    void clearState() noexcept
    {
        written = 0;
        cursor = 0.0;
        cursorPrimed = false;
        haveHeld = false;
        olaRead = 0;
        dryWrite = 0;
        dryCount = 0;
        untilHop = hop;
        rng = kSeed;
        cloudRng = kSeed ^ 0x85ebca6bu;
        modRng = kSeed ^ 0x9e3779b9u;
        modPhase = 0.0f;
        peakPhase = 0.0f;
        freezeBlend = 0.0f;
        bypassBlend = 0.0f;
        windowFade = 1.0f;
        cloudWrite = 0;
        for (float& b : moduleBlend)
            b = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            std::fill (hist[ch].begin(), hist[ch].end(), 0.0f);
            std::fill (dry[ch].begin(), dry[ch].end(), 0.0f);
            std::fill (ola[ch].begin(), ola[ch].end(), 0.0f);
            std::fill (memory[ch].begin(), memory[ch].end(), 0.0f);
            std::fill (lowState[ch].begin(), lowState[ch].end(), 0.0f);
            std::fill (envelope[ch].begin(), envelope[ch].end(), 0.0f);
            std::fill (held[ch].begin(), held[ch].end(), 0.0f);
            std::fill (cloudHist[ch].begin(), cloudHist[ch].end(), 0.0f);
            std::fill (spectrum[ch].begin(), spectrum[ch].end(), 0.0f);
        }
        std::fill (peakHz.begin(), peakHz.end(), 0.0f);
    }

    int windowIndex() const noexcept
    {
        for (int i = 0; i < 4; ++i)
            if (kWindowSizes[i] == fftSize)
                return i;
        return 1;
    }

    void forward (const float* input, int n, float* magOut) noexcept
    {
        const int half = n / 2;
        const int log2n = log2Exact (n);
        DSPSplitComplex split { real.data(), imag.data() };
        std::vector<float>& window = hann[windowIndex()];
        // Pack even/odd samples after the Hann window. real/imag are reused as a staging buffer via split.
        // vDSP_ctoz expects interleaved complex. Build that in time[] of channel staging? Use grain as interleaved scratch.
        float* interleaved = grain[0].data();
        for (int i = 0; i < n; ++i)
            interleaved[i] = input[i] * window[static_cast<size_t> (i)];
        vDSP_ctoz (reinterpret_cast<const DSPComplex*> (interleaved), 2, &split, 1, static_cast<vDSP_Length> (half));
        vDSP_fft_zrip (setups[windowIndex()], &split, 1, static_cast<vDSP_Length> (log2n), FFT_FORWARD);

        magOut[0] = std::abs (split.realp[0]) * 0.5f;
        magOut[half] = std::abs (split.imagp[0]) * 0.5f;
        for (int k = 1; k < half; ++k)
            magOut[k] = 0.5f * std::hypot (split.realp[k], split.imagp[k]);
        magOut[0] = 0.0f;
        magOut[half] = 0.0f;
    }

    void inverse (const float* magIn, int n, float* out, bool sharePhase, const float* shared) noexcept
    {
        const int half = n / 2;
        const int log2n = log2Exact (n);
        DSPSplitComplex split { real.data(), imag.data() };
        split.realp[0] = 0.0f;
        split.imagp[0] = 0.0f;
        for (int k = 1; k < half; ++k)
        {
            const float angle = sharePhase ? shared[k] : nextRand (rng) * kTwoPi;
            // Forward zrip magnitudes were divided by 2. Put the 2x scale back for the inverse.
            const float m = magIn[k] * 2.0f;
            split.realp[k] = m * std::cos (angle);
            split.imagp[k] = m * std::sin (angle);
        }
        vDSP_fft_zrip (setups[windowIndex()], &split, 1, static_cast<vDSP_Length> (log2n), FFT_INVERSE);
        float* interleaved = grain[0].data();
        vDSP_ztoc (&split, 1, reinterpret_cast<DSPComplex*> (interleaved), 2, static_cast<vDSP_Length> (half));
        const float scale = 1.0f / (2.0f * static_cast<float> (n));
        const float outScale = scale * kColaGain * kRandomTrim;
        for (int i = 0; i < n; ++i)
            out[i] = interleaved[i] * outScale;
    }

    float readHistory (int ch, double pos) const noexcept
    {
        const int histN = historySamples;
        double wrapped = std::fmod (pos, static_cast<double> (histN));
        if (wrapped < 0.0)
            wrapped += histN;
        const int i0 = static_cast<int> (wrapped);
        const float frac = static_cast<float> (wrapped - static_cast<double> (i0));
        const int i1 = i0 + 1 == histN ? 0 : i0 + 1;
        const float a = hist[ch][static_cast<size_t> (i0)];
        const float b = hist[ch][static_cast<size_t> (i1)];
        return a + (b - a) * frac;
    }

    float readDry (int ch) const noexcept
    {
        if (dryCount < latency)
            return 0.0f;
        int index = dryWrite - latency;
        if (index < 0)
            index += kMaxWindow;
        return dry[ch][static_cast<size_t> (index)];
    }

    void blendModule (float* spectrum, int bins, float amount) noexcept
    {
        if (amount >= 0.999f)
            return;
        const float wet = clampf (amount, 0.0f, 1.0f);
        for (int i = 0; i < bins; ++i)
            spectrum[i] = moduleScratch[static_cast<size_t> (i)]
                        + wet * (spectrum[i] - moduleScratch[static_cast<size_t> (i)]);
    }

    void runModules (int ch, int bins, float binHz, float hopSeconds, const EngineParams& p) noexcept
    {
        float* m = mag[ch].data();
        auto snapshot = [&] {
            std::copy (m, m + bins, moduleScratch.begin());
        };

        snapshot();
        applySpectralFeedback (m, bins, p.feedbackAmount, p.feedbackHighpass,
                               memory[ch].data(), lowState[ch].data());
        blendModule (m, bins, moduleBlend[0]);

        snapshot();
        applySpectralGate (m, bins, binHz, p.gateThresholdDb, p.gateRatio,
                           p.gateAttackMs, p.gateReleaseMs, hopSeconds, envelope[ch].data());
        blendModule (m, bins, moduleBlend[1]);

        snapshot();
        applyResonantPeaks (m, bins, binHz, p.peakCount, p.peaks, peakPhase);
        blendModule (m, bins, moduleBlend[2]);

        snapshot();
        applySpectralModulation (m, bins, binHz, p.modShape, p.modDepth, modPhase,
                                 p.modLowHz, p.modHighHz, &modRng);
        blendModule (m, bins, moduleBlend[3]);

        snapshot();
        // Cloud has its own generator so a bypassed cloud cannot change synthesis phases.
        applyGranularCloud (m, bins, p.cloudMix, cloudHist[ch].data(), kCloudFrames, cloudWrite, &cloudRng);
        blendModule (m, bins, moduleBlend[4]);

        float* slot = cloudHist[ch].data() + cloudWrite * kMaxBins;
        std::copy (m, m + bins, slot);
    }

    void hopFrame (const EngineParams& p) noexcept
    {
        const int n = fftSize;
        const int bins = n / 2 + 1;
        const float binHz = static_cast<float> (sampleRate) / static_cast<float> (n);
        const float hopSeconds = static_cast<float> (hop) / static_cast<float> (sampleRate);
        const bool capture = ! (p.freeze && haveHeld && freezeBlend > 0.999f);

        if (capture)
        {
            double start = cursorPrimed ? cursor : static_cast<double> (written - n);
            const double newest = std::max (0.0, static_cast<double> (written - n));
            const double oldest = static_cast<double> (written - historySamples);
            if (start < oldest)
                start = newest;
            if (start > newest)
                start = newest;
            if (start < 0.0)
                start = 0.0;

            for (int ch = 0; ch < channels; ++ch)
            {
                for (int i = 0; i < n; ++i)
                    time[ch][static_cast<size_t> (i)] = readHistory (ch, start + static_cast<double> (i));
                forward (time[ch].data(), n, mag[ch].data());
                shapeSpectrum (mag[ch].data(), bins, binHz, p, scratch.data(), floor.data(), prefix.data());
            }

            if (channels > 1)
            {
                const float amount = clampf (p.spread, 0.0f, 1.0f);
                for (int k = 0; k < bins; ++k)
                {
                    const float mid = 0.5f * (mag[0][static_cast<size_t> (k)] + mag[1][static_cast<size_t> (k)]);
                    const float side = 0.5f * (mag[0][static_cast<size_t> (k)] - mag[1][static_cast<size_t> (k)]);
                    mag[0][static_cast<size_t> (k)] = std::max (0.0f, mid + side * amount);
                    mag[1][static_cast<size_t> (k)] = std::max (0.0f, mid - side * amount);
                }
            }

            cursor = start;
            cursorPrimed = true;
            if (! p.freeze)
                cursor += static_cast<double> (hop) / static_cast<double> (std::max (1.0f, p.stretch));
        }

        const float freezeTarget = p.freeze ? 1.0f : 0.0f;
        // Hop-rate freeze blend toward the target. Per-sample smoothing of freeze is approximated
        // by a hop coefficient matching the 15 ms contract time.
        const float freezeCoeff = hopCoeff (15.0f, hopSeconds);
        freezeBlend += freezeCoeff * (freezeTarget - freezeBlend);

        for (int ch = 0; ch < channels; ++ch)
        {
            if (haveHeld)
            {
                for (int k = 0; k < bins; ++k)
                {
                    const float liveMag = capture ? mag[ch][static_cast<size_t> (k)] : held[ch][static_cast<size_t> (k)];
                    mag[ch][static_cast<size_t> (k)] = liveMag * (1.0f - freezeBlend)
                                                     + held[ch][static_cast<size_t> (k)] * freezeBlend;
                }
            }
            runModules (ch, bins, binHz, hopSeconds, p);
            std::copy (mag[ch].begin(), mag[ch].begin() + bins, held[ch].begin());
        }
        haveHeld = true;
        cloudWrite = (cloudWrite + 1) % kCloudFrames;

        modPhase += kTwoPi * p.modRateHz * hopSeconds;
        if (modPhase > kTwoPi)
            modPhase -= kTwoPi;
        peakPhase += kTwoPi * p.peaksModRateHz * hopSeconds;
        if (peakPhase > kTwoPi)
            peakPhase -= kTwoPi;

        const float* shared = scratch.data();
        const bool share = channels == 1 || p.spread <= 1.0e-3f;
        if (share)
        {
            for (int k = 1; k < n / 2; ++k)
                scratch[static_cast<size_t> (k)] = nextRand (rng) * kTwoPi;
        }

        for (int ch = 0; ch < channels; ++ch)
        {
            inverse (mag[ch].data(), n, grain[ch].data(), share, shared);
            float* buf = ola[ch].data();
            int base = olaRead;
            for (int i = 0; i < n; ++i)
            {
                buf[base] += grain[ch][static_cast<size_t> (i)];
                if (++base == n)
                    base = 0;
            }
        }

        const int next = 1 - published;
        const int copyBins = n / 2;
        std::copy (mag[0].begin(), mag[0].begin() + copyBins, spectrum[next].begin());
        published = next;

        if (! p.peaksBypass)
        {
            const int count = std::clamp (p.peakCount, 1, 3);
            for (int i = 0; i < 3; ++i)
            {
                if (i < count)
                {
                    const float mod = clampf (p.peaks[i].mod, 0.0f, 1.0f);
                    peakHz[static_cast<size_t> (i)] = clampf (p.peaks[i].hz, 40.0f, 12000.0f)
                        * std::pow (2.0f, 0.5f * mod * std::sin (peakPhase + static_cast<float> (i) * 1.7f));
                }
                else
                {
                    peakHz[static_cast<size_t> (i)] = 0.0f;
                }
            }
        }
        else
        {
            std::fill (peakHz.begin(), peakHz.end(), 0.0f);
        }
    }
};

StretchEngine::StretchEngine()
    : impl (new Impl())
{
}

StretchEngine::~StretchEngine()
{
    if (impl != nullptr)
    {
        for (FFTSetup setup : impl->setups)
            if (setup != nullptr)
                vDSP_destroy_fftsetup (setup);
        delete impl;
    }
}

void StretchEngine::prepare (double sampleRate, int channels, int)
{
    impl->sampleRate = (std::isfinite (sampleRate) && sampleRate >= 8000.0 && sampleRate <= 192000.0)
                     ? sampleRate : 48000.0;
    impl->channels = channels >= 2 ? 2 : 1;
    impl->historySamples = std::max (static_cast<int> (std::ceil (impl->sampleRate * 12.0)), kMaxWindow * 2);
    impl->allocate();
    impl->fftSize = kDefaultWindow;
    impl->hop = kDefaultWindow / kOverlap;
    impl->latency = kDefaultWindow;
    reset();
}

void StretchEngine::reset() noexcept
{
    impl->clearState();
}

int StretchEngine::setWindowSize (int samples) noexcept
{
    const int next = nearestWindow (samples);
    if (next == impl->fftSize)
        return next;
    impl->fftSize = next;
    impl->hop = next / kOverlap;
    impl->latency = next;
    impl->untilHop = impl->hop;
    impl->olaRead = 0;
    impl->haveHeld = false;
    impl->cursorPrimed = false;
    impl->windowFade = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        std::fill (impl->ola[ch].begin(), impl->ola[ch].end(), 0.0f);
        std::fill (impl->memory[ch].begin(), impl->memory[ch].end(), 0.0f);
        std::fill (impl->held[ch].begin(), impl->held[ch].end(), 0.0f);
        std::fill (impl->envelope[ch].begin(), impl->envelope[ch].end(), 0.0f);
    }
    return next;
}

int StretchEngine::windowSize() const noexcept
{
    return impl->fftSize;
}

int StretchEngine::latencySamples() const noexcept
{
    return impl->latency;
}

void StretchEngine::process (const float* const* input, float* const* output, int frames,
                             const EngineParams& params, bool bypass) noexcept
{
    if (frames <= 0 || output == nullptr)
        return;

    EngineParams p = params;
    p.stretch = clampf (p.stretch, 1.0f, 1000.0f);
    p.pitch = clampf (p.pitch, -24.0f, 24.0f);
    p.shiftHz = clampf (p.shiftHz, -2000.0f, 2000.0f);
    p.tilt = clampf (p.tilt, -6.0f, 6.0f);
    p.harmonics = clampf (p.harmonics, -1.0f, 1.0f);
    p.tonal = clampf (p.tonal, -1.0f, 1.0f);
    p.spread = clampf (p.spread, 0.0f, 1.0f);
    p.mix = clampf (p.mix, 0.0f, 1.0f);
    p.outputTrimDb = clampf (p.outputTrimDb, -24.0f, 12.0f);
    p.feedbackAmount = clampf (p.feedbackAmount, 0.0f, 0.98f);
    p.feedbackHighpass = clampf (p.feedbackHighpass, 0.0f, 1.0f);
    p.gateRatio = std::max (1.0f, p.gateRatio);
    p.cloudMix = clampf (p.cloudMix, 0.0f, 1.0f);
    p.modDepth = clampf (p.modDepth, 0.0f, 1.0f);

    if (p.windowSize != impl->fftSize)
        setWindowSize (p.windowSize);

    const float sr = static_cast<float> (impl->sampleRate);
    const float bypassCoeff = 1.0f - std::exp (-1.0f / (0.015f * sr));
    const float fadeCoeff = 1.0f - std::exp (-1.0f / (0.008f * sr));
    const float moduleCoeff = bypassCoeff;
    const float bypassTarget = bypass ? 1.0f : 0.0f;
    const float moduleTarget[5] {
        p.feedbackBypass ? 0.0f : 1.0f,
        p.gateBypass ? 0.0f : 1.0f,
        p.peaksBypass ? 0.0f : 1.0f,
        p.modBypass ? 0.0f : 1.0f,
        p.cloudBypass ? 0.0f : 1.0f
    };

    const float wetGain = std::sin (p.mix * kPi * 0.5f);
    const float dryGain = std::cos (p.mix * kPi * 0.5f);
    const float outGain = std::pow (10.0f, p.outputTrimDb / 20.0f);
    const int channels = impl->channels;

    for (int i = 0; i < frames; ++i)
    {
        impl->bypassBlend += bypassCoeff * (bypassTarget - impl->bypassBlend);
        impl->windowFade += fadeCoeff * (1.0f - impl->windowFade);
        for (int m = 0; m < 5; ++m)
            impl->moduleBlend[m] += moduleCoeff * (moduleTarget[m] - impl->moduleBlend[m]);

        for (int ch = 0; ch < channels; ++ch)
        {
            const float* in = input != nullptr && input[ch] != nullptr ? input[ch] : nullptr;
            const float live = finiteOrZero (in != nullptr ? in[i] : 0.0f);
            impl->hist[ch][static_cast<size_t> (impl->written % impl->historySamples)] = live;
            impl->dry[ch][static_cast<size_t> (impl->dryWrite)] = live;

            float wet = impl->ola[ch][static_cast<size_t> (impl->olaRead)];
            impl->ola[ch][static_cast<size_t> (impl->olaRead)] = 0.0f;
            const float dry = impl->readDry (ch);
            float sample = (dry * dryGain + wet * wetGain) * outGain;
            if (sample > 0.98f || sample < -0.98f)
                sample = softKnee (sample);
            sample *= impl->windowFade;
            const float delayed = dry;
            sample = sample * (1.0f - impl->bypassBlend) + delayed * impl->bypassBlend;
            if (! std::isfinite (sample))
                sample = 0.0f;
            if (output[ch] != nullptr)
                output[ch][i] = sample;
        }

        impl->olaRead += 1;
        if (impl->olaRead == impl->fftSize)
            impl->olaRead = 0;
        impl->dryWrite += 1;
        if (impl->dryWrite == kMaxWindow)
            impl->dryWrite = 0;
        impl->dryCount += 1;
        impl->written += 1;
        impl->untilHop -= 1;
        if (impl->untilHop == 0)
        {
            if (impl->written >= impl->fftSize)
                impl->hopFrame (p);
            impl->untilHop = impl->hop;
        }
    }
}

void StretchEngine::copySpectrum (float* dest, int count) const noexcept
{
    if (dest == nullptr || count <= 0)
        return;
    const int bins = impl->fftSize / 2;
    const int n = std::min (count, bins);
    const float* src = impl->spectrum[impl->published].data();
    std::copy (src, src + n, dest);
    for (int i = n; i < count; ++i)
        dest[i] = 0.0f;
}

void StretchEngine::copyPeakHz (float* dest, int count) const noexcept
{
    if (dest == nullptr || count <= 0)
        return;
    const int n = std::min (count, 3);
    for (int i = 0; i < n; ++i)
        dest[i] = impl->peakHz[static_cast<size_t> (i)];
    for (int i = n; i < count; ++i)
        dest[i] = 0.0f;
}

} // namespace stretchit
