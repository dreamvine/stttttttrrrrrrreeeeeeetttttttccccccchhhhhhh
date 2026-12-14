# Stretch It shared contract

Engine publishes this file. UI, presets, and tests must use these IDs, defaults, ranges, and entry points. Do not rename a parameter ID after this publication.

Audio Unit: type `aufx`, subtype `StIt`, manufacturer `Drvn`.
Product name: Stretch It.
Parameter version hint: `1` (`juce::ParameterID { id, 1 }`).

Plugin bypass is the host bypass parameter. In JUCE this is `getBypassParameter()`, ID `bypass`. It is not stored in the APVTS parameter tree. State save still includes it through the processor bypass flag.

## Audio and window

| Item | Value |
| --- | --- |
| Channels | mono or stereo, input layout equals output layout |
| Sample rates for validation | 44100, 48000, 96000. Engine accepts 8000–192000. |
| Window sizes | 4096, 8192, 16384, 32768 |
| Default window | 8192 (choice index 1) |
| Hop | window / 8 |
| Reported latency | active window length in samples |
| COLA gain | `2 / 8 = 0.25` |
| Random-phase loudness trim | `2.2906` |
| History | 12 seconds of live input |
| FFT | Apple Accelerate `vDSP_fft_zrip`, `DSPSplitComplex` |
| Packed spectrum | `realp[0]` is DC, `imagp[0]` is Nyquist. Both are forced to 0 after analysis and before the inverse FFT. |
| Forward scale | vDSP forward `zrip` is 2× a mathematical DFT. Magnitudes divide by 2. |
| Inverse scale | multiply the inverse `zrip` result by `1 / (2 * window)`. |

Window change: the processor calls `setLatencySamples(newWindow)` before the next `processBlock` that uses that window. The audio thread may apply the new window at the start of the block, after latency has already been published.

## Smoothing

One-pole, per sample, on the audio thread. Time is the time constant.

| Target | Time |
| --- | --- |
| Continuous controls, including mix, trim, stretch, pitch, shift, tilt, harmonics, tonal, spread, and every continuous module control | 20 ms |
| Plugin bypass and each module bypass | 15 ms |
| Freeze | 15 ms magnitude crossfade between the live spectrum and the held spectrum |
| Window size | immediate DSP switch, 8 ms output fade |

Bypass ramps must not click. A bypassed module still advances its own state, then the magnitude is mixed back toward the pre-module magnitude with the smoothed bypass amount. Plugin bypass outputs latency-compensated dry audio.

## Parameters

Choice and bool parameters use the ranges below. Float ranges are inclusive.

### Core

| ID | Name | Type | Default | Range | Unit | Smoothing |
| --- | --- | --- | --- | --- | --- | --- |
| `stretch` | Stretch | float, log | 16 | 1–1000 | x | 20 ms |
| `windowSize` | Window Size | choice | 1 | 0=4096, 1=8192, 2=16384, 3=32768 | samples | immediate, 8 ms fade |
| `freeze` | Freeze | bool | false | off, on | | 15 ms |
| `pitch` | Pitch | float | 0 | −24–24 | st | 20 ms |
| `shift` | Shift | float | 0 | −2000–2000 | Hz | 20 ms |
| `tilt` | Tilt | float | 0 | −6–6 | dB/oct | 20 ms |
| `harmonics` | Harmonics | float | 0 | −100–100 | % | 20 ms |
| `tonal` | Tonal | float | 0 | −100–100 | % | 20 ms |
| `spread` | Stereo Spread | float | 100 | 0–100 | % | 20 ms |
| `mix` | Mix | float | 100 | 0–100 | % | 20 ms |
| `outputTrim` | Output Trim | float | 0 | −24–12 | dB | 20 ms |
| `bypass` | Bypass | bool | false | off, on | | 15 ms |

Harmonics and tonal are stored as percent. The engine divides by 100 before the spectral edit, matching the browser range −1–1.

Stereo spread 0 is mono with one shared phase. 100 keeps independent channel phases. A mono source stays mono at 100.

Mix is an equal-power blend. Dry is delayed by the active window.

### Spectral feedback

| ID | Name | Type | Default | Range | Unit | Smoothing |
| --- | --- | --- | --- | --- | --- | --- |
| `feedbackBypass` | Feedback Bypass | bool | true | off, on | | 15 ms |
| `feedbackAmount` | Feedback | float | 0 | 0–98 | % | 20 ms |
| `feedbackHighpass` | Feedback Highpass | float | 0 | 0–100 | % | 20 ms |

Decay is `feedbackAmount / 100` and is clamped below 1. The high-pass is a one-pole low estimate subtracted from the feedback magnitude. Amount 0 leaves the spectrum unchanged and still refreshes the feedback memory.

### Dynamic spectral gate

| ID | Name | Type | Default | Range | Unit | Smoothing |
| --- | --- | --- | --- | --- | --- | --- |
| `gateBypass` | Gate Bypass | bool | true | off, on | | 15 ms |
| `gateThreshold` | Gate Threshold | float | −48 | −80–0 | dB | 20 ms |
| `gateRatio` | Gate Ratio | float | 1 | 1–20 | | 20 ms |
| `gateAttack` | Gate Attack | float | 8 | 0.5–200 | ms | 20 ms |
| `gateRelease` | Gate Release | float | 80 | 1–1000 | ms | 20 ms |

Attack and release are hop-smoothed per bin. Ratio 1 is identity.

### Resonant moving peaks

| ID | Name | Type | Default | Range | Unit | Smoothing |
| --- | --- | --- | --- | --- | --- | --- |
| `peaksBypass` | Peaks Bypass | bool | true | off, on | | 15 ms |
| `peakCount` | Peak Count | choice | 0 | 0=1, 1=2, 2=3 | | immediate |
| `peak1Hz` | Peak 1 Freq | float, log | 220 | 40–12000 | Hz | 20 ms |
| `peak1Q` | Peak 1 Q | float, log | 4 | 0.5–24 | | 20 ms |
| `peak1Gain` | Peak 1 Gain | float | 0 | −24–18 | dB | 20 ms |
| `peak1Mod` | Peak 1 Mod | float | 0 | 0–100 | % | 20 ms |
| `peak2Hz` | Peak 2 Freq | float, log | 660 | 40–12000 | Hz | 20 ms |
| `peak2Q` | Peak 2 Q | float, log | 4 | 0.5–24 | | 20 ms |
| `peak2Gain` | Peak 2 Gain | float | 0 | −24–18 | dB | 20 ms |
| `peak2Mod` | Peak 2 Mod | float | 0 | 0–100 | % | 20 ms |
| `peak3Hz` | Peak 3 Freq | float, log | 1760 | 40–12000 | Hz | 20 ms |
| `peak3Q` | Peak 3 Q | float, log | 4 | 0.5–24 | | 20 ms |
| `peak3Gain` | Peak 3 Gain | float | 0 | −24–18 | dB | 20 ms |
| `peak3Mod` | Peak 3 Mod | float | 0 | 0–100 | % | 20 ms |
| `peaksModRate` | Peaks Mod Rate | float, log | 0.15 | 0.01–4 | Hz | 20 ms |

Gain 0 dB is identity. Modulation moves the peak center by up to half an octave times the mod amount, on a slow sine at `peaksModRate`.

### Spectral modulation

| ID | Name | Type | Default | Range | Unit | Smoothing |
| --- | --- | --- | --- | --- | --- | --- |
| `modBypass` | Mod Bypass | bool | true | off, on | | 15 ms |
| `modShape` | Mod Shape | choice | 0 | 0=LFO, 1=Noise | | immediate |
| `modDepth` | Mod Depth | float | 0 | 0–100 | % | 20 ms |
| `modRate` | Mod Rate | float, log | 0.2 | 0.01–8 | Hz | 20 ms |
| `modLowHz` | Mod Low | float, log | 20 | 20–20000 | Hz | 20 ms |
| `modHighHz` | Mod High | float, log | 20000 | 20–20000 | Hz | 20 ms |

Depth 0 is identity. Bins outside the band are unchanged. If low is above high, the engine swaps them for the hop.

### Granular cloud

| ID | Name | Type | Default | Range | Unit | Smoothing |
| --- | --- | --- | --- | --- | --- | --- |
| `cloudBypass` | Cloud Bypass | bool | true | off, on | | 15 ms |
| `cloudMix` | Cloud Mix | float | 0 | 0–100 | % | 20 ms |

Cloud mix is the only cloud control. The module blends the current magnitudes with a short randomized earlier magnitude frame. Mix 0 is identity.

Default module bypass is on, and default module amounts are identity, so the default patch matches the browser stretch with feedback at 0.

## Processing order

1. Hann analysis, magnitude, protect DC and Nyquist.
2. Pitch, shift, tilt, harmonics, tonal.
3. Stereo spread.
4. Freeze hold, with the 15 ms freeze crossfade.
5. Feedback, gate, peaks, modulation, cloud. Each may be bypassed.
6. Random phase, inverse FFT, overlap-add, equal-power mix, output trim, soft knee above 0.98.

## Core entry points

```cpp
namespace stretchit {

struct PeakParams {
    float hz;
    float q;
    float gainDb;
    float mod; // 0..1
};

struct EngineParams {
    float stretch;          // 1..1000
    int windowSize;         // 4096, 8192, 16384, or 32768
    bool freeze;
    float pitch;            // semitones
    float shiftHz;
    float tilt;             // dB/oct
    float harmonics;        // -1..1
    float tonal;            // -1..1
    float spread;           // 0..1
    float mix;              // 0..1
    float outputTrimDb;

    bool feedbackBypass;
    float feedbackAmount;   // 0..0.98
    float feedbackHighpass; // 0..1

    bool gateBypass;
    float gateThresholdDb;
    float gateRatio;
    float gateAttackMs;
    float gateReleaseMs;

    bool peaksBypass;
    int peakCount;          // 1..3
    PeakParams peaks[3];
    float peaksModRateHz;

    bool modBypass;
    int modShape;           // 0 LFO, 1 noise
    float modDepth;         // 0..1
    float modRateHz;
    float modLowHz;
    float modHighHz;

    bool cloudBypass;
    float cloudMix;         // 0..1
};

class StretchEngine {
public:
    static constexpr int kWindowSizes[4] = {4096, 8192, 16384, 32768};
    static constexpr int kDefaultWindow = 8192;
    static constexpr int kOverlap = 8;
    static constexpr float kColaGain = 2.0f / 8.0f;
    static constexpr float kRandomTrim = 2.2906f;

    void prepare(double sampleRate, int channels, int maxBlockSize);
    void reset() noexcept;
    // Returns the window actually selected. No allocation.
    int setWindowSize(int samples) noexcept;
    int windowSize() const noexcept;
    int latencySamples() const noexcept;
    // planar, channels 1 or 2. frames may be 0. No allocation, lock, or file I/O.
    void process(const float* const* input, float* const* output, int frames,
                 const EngineParams& params, bool bypass) noexcept;
    // Post-module magnitudes of channel 0, bins = window/2. Safe to call off the audio thread
    // only as a snapshot the audio thread last published. count is clamped.
    void copySpectrum(float* dest, int count) const noexcept;
    void copyPeakHz(float* dest, int count) const noexcept;
};

} // namespace stretchit
```

`prepare` allocates every FFT setup, window, history buffer, split-complex buffer, and module scratch buffer. `process`, `reset`, and `setWindowSize` allocate nothing.

The processor owns one `StretchEngine`. `prepareToPlay` calls `prepare`. A sample-rate change calls `prepare` again. `processBlock` reads smoothed parameters, publishes latency if `windowSize` changed, then calls `process`.

State: `getStateInformation` writes the APVTS XML plus a bypass attribute. `setStateInformation` restores both. Unknown children are ignored. Missing parameters keep their current values only if the host replaces the whole tree; a full tree restore uses the stored values.

## Magnitude-module signatures

These functions are pure with respect to allocation. They write `mag` in place. `bins` is `window/2 + 1`. Index 0 and index `bins - 1` stay 0. Scratch pointers are preallocated by the caller and are at least `bins` floats. No function allocates, locks, or touches a file.

```cpp
namespace stretchit {

// amount is 0..0.98. highpass is 0..1.
// memory and lowState are bins floats, owned by the caller, one set per channel.
void applySpectralFeedback(float* mag, int bins, float amount, float highpass,
                           float* memory, float* lowState) noexcept;

// thresholdDb, ratio >= 1, attackMs, releaseMs, hopSeconds.
// envelope is bins floats.
void applySpectralGate(float* mag, int bins, float binHz, float thresholdDb,
                       float ratio, float attackMs, float releaseMs,
                       float hopSeconds, float* envelope) noexcept;

// peakCount 1..3. modPhase is the shared slow-modulation phase in radians.
void applyResonantPeaks(float* mag, int bins, float binHz, int peakCount,
                        const PeakParams* peaks, float modPhase) noexcept;

// shape 0 = sine LFO, 1 = slow noise. depth 0..1. phase is radians for the LFO.
// noiseState is one uint32, advanced deterministically.
void applySpectralModulation(float* mag, int bins, float binHz, int shape,
                             float depth, float phase, float lowHz, float highHz,
                             std::uint32_t* noiseState) noexcept;

// mix 0..1. history holds `historyFrames` magnitude frames, each `bins` floats,
// stored oldest-to-newest in a ring. writeIndex is the next frame to overwrite.
// rngState is advanced deterministically.
void applyGranularCloud(float* mag, int bins, float mix, const float* history,
                        int historyFrames, int writeIndex,
                        std::uint32_t* rngState) noexcept;

} // namespace stretchit
```

Bypass is applied by the engine after each function, not inside it:

```text
wet = module(copy of mag)
mag = mag + bypassAmount * (wet - mag)
```

`bypassAmount` is 0 when the module is fully bypassed and 1 when it is fully active.

## Spectrum snapshot

The engine publishes the post-module channel-0 magnitudes once per hop into a double buffer. `copySpectrum` copies the latest frame. Peak marker frequencies are the three current peak centers after modulation, or 0 when peaks are bypassed.

## Codes

| Field | Value |
| --- | --- |
| Type | `aufx` |
| Subtype | `StIt` |
| Manufacturer | `Drvn` |
| Bundle | `Stretch It.component` |
| Install | `~/Library/Audio/Plug-Ins/Components/Stretch It.component` |
