#pragma once

// Parameter IDs, defaults, and ranges from docs/shared-contract.md.
// Do not rename these IDs. The editor binds by ID and does not own DSP.

namespace stretchit::ids
{
inline constexpr const char* stretch = "stretch";
inline constexpr const char* windowSize = "windowSize";
inline constexpr const char* freeze = "freeze";
inline constexpr const char* pitch = "pitch";
inline constexpr const char* shift = "shift";
inline constexpr const char* tilt = "tilt";
inline constexpr const char* harmonics = "harmonics";
inline constexpr const char* tonal = "tonal";
inline constexpr const char* spread = "spread";
inline constexpr const char* mix = "mix";
inline constexpr const char* outputTrim = "outputTrim";
inline constexpr const char* bypass = "bypass";

inline constexpr const char* feedbackBypass = "feedbackBypass";
inline constexpr const char* feedbackAmount = "feedbackAmount";
inline constexpr const char* feedbackHighpass = "feedbackHighpass";

inline constexpr const char* gateBypass = "gateBypass";
inline constexpr const char* gateThreshold = "gateThreshold";
inline constexpr const char* gateRatio = "gateRatio";
inline constexpr const char* gateAttack = "gateAttack";
inline constexpr const char* gateRelease = "gateRelease";

inline constexpr const char* peaksBypass = "peaksBypass";
inline constexpr const char* peakCount = "peakCount";
inline constexpr const char* peak1Hz = "peak1Hz";
inline constexpr const char* peak1Q = "peak1Q";
inline constexpr const char* peak1Gain = "peak1Gain";
inline constexpr const char* peak1Mod = "peak1Mod";
inline constexpr const char* peak2Hz = "peak2Hz";
inline constexpr const char* peak2Q = "peak2Q";
inline constexpr const char* peak2Gain = "peak2Gain";
inline constexpr const char* peak2Mod = "peak2Mod";
inline constexpr const char* peak3Hz = "peak3Hz";
inline constexpr const char* peak3Q = "peak3Q";
inline constexpr const char* peak3Gain = "peak3Gain";
inline constexpr const char* peak3Mod = "peak3Mod";
inline constexpr const char* peaksModRate = "peaksModRate";

inline constexpr const char* modBypass = "modBypass";
inline constexpr const char* modShape = "modShape";
inline constexpr const char* modDepth = "modDepth";
inline constexpr const char* modRate = "modRate";
inline constexpr const char* modLowHz = "modLowHz";
inline constexpr const char* modHighHz = "modHighHz";

inline constexpr const char* cloudBypass = "cloudBypass";
inline constexpr const char* cloudMix = "cloudMix";

inline constexpr int parameterVersion = 1;

inline constexpr const char* allParameterIds[] = {
    stretch, windowSize, freeze, pitch, shift, tilt, harmonics, tonal, spread, mix, outputTrim,
    feedbackBypass, feedbackAmount, feedbackHighpass,
    gateBypass, gateThreshold, gateRatio, gateAttack, gateRelease,
    peaksBypass, peakCount, peak1Hz, peak1Q, peak1Gain, peak1Mod,
    peak2Hz, peak2Q, peak2Gain, peak2Mod, peak3Hz, peak3Q, peak3Gain, peak3Mod, peaksModRate,
    modBypass, modShape, modDepth, modRate, modLowHz, modHighHz,
    cloudBypass, cloudMix
};

inline constexpr int allParameterIdCount = static_cast<int>(sizeof(allParameterIds) / sizeof(allParameterIds[0]));
} // namespace stretchit::ids
