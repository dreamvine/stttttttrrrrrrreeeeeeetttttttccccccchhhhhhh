// Host-facing processBlock checks. Built only when the JUCE processor and
// JUCE headers are present. auval drives processBlock on the message thread.

#include "TestHarness.h"

#include <algorithm>
#include <cmath>
#include <vector>

#if defined(STRETCHIT_PROCESSOR_HEADER)
#include STRETCHIT_PROCESSOR_HEADER
#else
#error "Processor header was not provided"
#endif

#ifndef STRETCHIT_PROCESSOR_CLASS
#define STRETCHIT_PROCESSOR_CLASS StretchItProcessor
#endif

namespace {

void fillBuffer(juce::AudioBuffer<float>& buffer, double sampleRate, float amp) {
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float sample = amp * static_cast<float>(
                std::sin(2.0 * 3.14159265358979323846 * 220.0 * i / sampleRate));
            buffer.setSample(ch, i, sample);
        }
    }
}

bool bufferFinite(const juce::AudioBuffer<float>& buffer) {
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        if (!stretchit_test::allFinite(buffer.getReadPointer(ch), buffer.getNumSamples())) return false;
    }
    return true;
}

float bufferPeak(const juce::AudioBuffer<float>& buffer) {
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        peak = std::max(peak, stretchit_test::peakAbs(buffer.getReadPointer(ch), buffer.getNumSamples()));
    }
    return peak;
}

void processMany(STRETCHIT_PROCESSOR_CLASS& processor, double sampleRate, int channels, int block, int blocks) {
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer(channels, block);
    for (int i = 0; i < blocks; ++i) {
        fillBuffer(buffer, sampleRate, 0.2f);
        processor.processBlock(buffer, midi);
        CHECK(bufferFinite(buffer));
    }
}

void testMessageThreadAndRates() {
    const double rates[] = {44100.0, 48000.0, 96000.0};
    const int blocks[] = {0, 1, 16, 64, 127, 512};
    for (double rate : rates) {
        STRETCHIT_PROCESSOR_CLASS processor;
        processor.prepareToPlay(rate, 512);
        CHECK(processor.getLatencySamples() == 8192 || processor.getLatencySamples() > 0);
        for (int block : blocks) {
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> buffer(2, std::max(block, 0));
            if (block > 0) fillBuffer(buffer, rate, 0.15f);
            processor.processBlock(buffer, midi);
            if (block > 0) CHECK(bufferFinite(buffer));
        }
        juce::AudioBuffer<float> silent(2, 256);
        silent.clear();
        juce::MidiBuffer midi;
        processor.processBlock(silent, midi);
        CHECK(bufferFinite(silent));
        processMany(processor, rate, 2, 128, 40);
        processor.releaseResources();
    }
}

void testBypassAndState() {
    STRETCHIT_PROCESSOR_CLASS processor;
    processor.prepareToPlay(48000.0, 256);
    if (auto* bypass = processor.getBypassParameter()) {
        bypass->setValueNotifyingHost(1.0f);
    }
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer(2, 256);
    fillBuffer(buffer, 48000.0, 0.25f);
    juce::AudioBuffer<float> dry;
    dry.makeCopyOf(buffer);
    processor.processBlock(buffer, midi);
    CHECK(bufferFinite(buffer));

    juce::MemoryBlock state;
    processor.getStateInformation(state);
    CHECK(state.getSize() > 0);
    STRETCHIT_PROCESSOR_CLASS restored;
    restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    restored.prepareToPlay(48000.0, 256);
    fillBuffer(buffer, 48000.0, 0.25f);
    restored.processBlock(buffer, midi);
    CHECK(bufferFinite(buffer));
    CHECK(bufferPeak(buffer) < 8.0f);
    (void)dry;
}

} // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceInit;
    testMessageThreadAndRates();
    testBypassAndState();
    return stretchit_test::report("processor_tests");
}
