#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace stretchit_test {

inline int gFailures = 0;
inline int gChecks = 0;

inline void check(bool condition, const char* expression, const char* file, int line) {
    ++gChecks;
    if (!condition) {
        ++gFailures;
        std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, expression);
    }
}

#define CHECK(expr) ::stretchit_test::check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

inline bool finiteSample(float value) {
    return std::isfinite(value);
}

inline float peakAbs(const float* data, int count) {
    float peak = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float a = std::fabs(data[i]);
        if (a > peak) peak = a;
    }
    return peak;
}

inline double rms(const float* data, int from, int to) {
    if (to <= from) return 0.0;
    double sum = 0.0;
    for (int i = from; i < to; ++i) sum += static_cast<double>(data[i]) * data[i];
    return std::sqrt(sum / static_cast<double>(to - from));
}

inline bool allFinite(const float* data, int count) {
    for (int i = 0; i < count; ++i) {
        if (!finiteSample(data[i])) return false;
    }
    return true;
}

inline float maxAbsDiff(const float* a, const float* b, int count) {
    float diff = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float d = std::fabs(a[i] - b[i]);
        if (d > diff) diff = d;
    }
    return diff;
}

inline void fillSine(float* dest, int frames, double sampleRate, double hz, float amp) {
    for (int i = 0; i < frames; ++i) {
        dest[i] = amp * static_cast<float>(std::sin(2.0 * 3.14159265358979323846 * hz * i / sampleRate));
    }
}

inline void fillNoise(float* dest, int frames, std::uint32_t seed, float amp) {
    std::uint32_t state = seed ? seed : 1u;
    for (int i = 0; i < frames; ++i) {
        state = state * 1664525u + 1013904223u;
        dest[i] = (static_cast<float>(state) / 4294967296.0f - 0.5f) * 2.0f * amp;
    }
}

inline int report(const char* suite) {
    if (gFailures == 0) {
        std::printf("%s: %d checks passed\n", suite, gChecks);
        return 0;
    }
    std::fprintf(stderr, "%s: %d of %d checks failed\n", suite, gFailures, gChecks);
    return 1;
}

} // namespace stretchit_test
