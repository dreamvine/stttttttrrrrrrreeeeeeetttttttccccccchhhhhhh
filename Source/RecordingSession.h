#pragma once

#include "StretchEngine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <cstdint>

// File decode, playback flags, and offline export. Reads and writes stay off the audio thread.
// The audio thread only copies already-decoded samples when playback is active.
class RecordingSession
{
public:
    RecordingSession();
    ~RecordingSession();

    juce::String loadFile (const juce::File& file, double sessionRate);
    void clear();
    void setPlaying (bool shouldPlay) noexcept;
    bool isPlaying() const noexcept { return playing.load(); }
    bool hasFile() const noexcept { return owned != nullptr; }
    juce::String fileName() const;
    juce::String status() const;

    // Audio thread. Replaces the buffer with the next file samples when playing.
    // Returns true when the file supplied the input. No allocation or file I/O.
    bool fillIfPlaying (juce::AudioBuffer<float>& buffer) noexcept;

    // Message thread starts the export. The worker owns its own StretchEngine.
    void startSave (const juce::File& dest, double sampleRate, stretchit::EngineParams params, bool bypass,
                    std::function<void (juce::String)> finished);
    bool isSaving() const noexcept { return saving.load(); }

private:
    struct Clip
    {
        juce::AudioBuffer<float> audio;
        juce::String name;
        double sampleRate = 48000.0;
    };

    void publishStatus (juce::String text);
    void publishClip (std::shared_ptr<const Clip> next);
    void waitForAudioHandoff() noexcept;

    // Owning copies stay on the message thread and the save worker.
    // The audio thread only loads this trivially copyable pointer.
    std::shared_ptr<const Clip> owned;
    std::atomic<const Clip*> published { nullptr };
    std::atomic<std::uint64_t> audioEnter { 0 };
    std::atomic<std::uint64_t> audioLeave { 0 };
    std::atomic<int> position { 0 };
    std::atomic<bool> playing { false };
    std::atomic<bool> saving { false };
    juce::String statusText { "Live input" };
    juce::CriticalSection statusLock;
    std::thread saveThread;
};
