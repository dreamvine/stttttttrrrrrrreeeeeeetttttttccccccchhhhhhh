#pragma once

// Compile-only stand-in so the magnitude-module tests can link StretchEngine.cpp
// on a host without Apple Accelerate. The FFT entry points must not be called.

#include <cstddef>

using vDSP_Length = unsigned long;

struct DSPComplex {
    float real;
    float imag;
};

struct DSPSplitComplex {
    float* realp;
    float* imagp;
};

using FFTSetup = void*;

enum {
    kFFTRadix2 = 0,
    FFT_FORWARD = 1,
    FFT_INVERSE = -1
};

inline FFTSetup vDSP_create_fftsetup(vDSP_Length, int) {
    return reinterpret_cast<FFTSetup>(1);
}

inline void vDSP_destroy_fftsetup(FFTSetup) {}

inline void vDSP_ctoz(const DSPComplex*, vDSP_Length, DSPSplitComplex*, vDSP_Length, vDSP_Length) {}

inline void vDSP_ztoc(const DSPSplitComplex*, vDSP_Length, DSPComplex*, vDSP_Length, vDSP_Length) {}

inline void vDSP_fft_zrip(FFTSetup, DSPSplitComplex*, vDSP_Length, vDSP_Length, int) {}
