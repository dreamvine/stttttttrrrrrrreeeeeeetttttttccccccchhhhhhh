#include "RecordingSession.h"
#include <juce_events/juce_events.h>

#include <cmath>

namespace
{
constexpr double kMaxSeconds = 10.0 * 60.0;

juce::AudioBuffer<float> resampleClip (const juce::AudioBuffer<float>& source, double fromRate, double toRate)
{
    if (source.getNumSamples() <= 0 || std::abs (fromRate - toRate) < 0.5)
        return source;

    const int channels = juce::jmax (1, source.getNumChannels());
    const int frames = juce::jmax (1, juce::roundToInt (source.getNumSamples() * toRate / fromRate));
    juce::AudioBuffer<float> dest (channels, frames);
    const double step = fromRate / toRate;
    for (int ch = 0; ch < channels; ++ch)
    {
        const float* in = source.getReadPointer (ch);
        float* out = dest.getWritePointer (ch);
        for (int i = 0; i < frames; ++i)
        {
            const double pos = static_cast<double> (i) * step;
            const int i0 = juce::jlimit (0, source.getNumSamples() - 1, static_cast<int> (pos));
            const int i1 = juce::jmin (source.getNumSamples() - 1, i0 + 1);
            const float frac = static_cast<float> (pos - static_cast<double> (i0));
            out[i] = in[i0] + (in[i1] - in[i0]) * frac;
        }
    }
    return dest;
}
} // namespace

RecordingSession::RecordingSession() = default;

RecordingSession::~RecordingSession()
{
    playing.store (false);
    publishClip (nullptr);
    if (saveThread.joinable())
        saveThread.join();
}

void RecordingSession::publishStatus (juce::String text)
{
    const juce::ScopedLock lock (statusLock);
    statusText = std::move (text);
}

juce::String RecordingSession::status() const
{
    const juce::ScopedLock lock (statusLock);
    return statusText;
}

juce::String RecordingSession::fileName() const
{
    if (owned != nullptr)
        return owned->name;
    return {};
}

void RecordingSession::waitForAudioHandoff() noexcept
{
    // Callbacks that entered before this sample may still hold the previous pointer.
    // A callback that enters afterwards observes the pointer already published.
    const auto entered = audioEnter.load (std::memory_order_seq_cst);
    while (audioLeave.load (std::memory_order_seq_cst) < entered)
        std::this_thread::yield();
}

void RecordingSession::publishClip (std::shared_ptr<const Clip> next)
{
    auto previous = std::move (owned);
    owned = std::move (next);
    published.store (owned.get(), std::memory_order_seq_cst);
    waitForAudioHandoff();
}

juce::String RecordingSession::loadFile (const juce::File& file, double sessionRate)
{
    playing.store (false);
    if (! file.existsAsFile())
    {
        publishStatus ("File not found");
        return status();
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
   #if JUCE_MAC
    formats.registerFormat (new juce::CoreAudioFormat(), false);
   #endif

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
    {
        publishStatus ("Could not read that audio file");
        return status();
    }

    const double fileRate = reader->sampleRate > 0.0 ? reader->sampleRate : 48000.0;
    const double rate = sessionRate >= 8000.0 ? sessionRate : fileRate;
    const juce::int64 maxFrames = static_cast<juce::int64> (fileRate * kMaxSeconds);
    const int frames = static_cast<int> (juce::jmin (reader->lengthInSamples, maxFrames));
    const int channels = juce::jlimit (1, 2, static_cast<int> (reader->numChannels));

    juce::AudioBuffer<float> decoded (channels, frames);
    reader->read (&decoded, 0, frames, 0, true, channels > 1);
    if (channels == 1)
    {
        decoded.setSize (2, frames, true, true, true);
        decoded.copyFrom (1, 0, decoded, 0, 0, frames);
    }

    auto clip = std::make_shared<Clip>();
    clip->audio = resampleClip (decoded, fileRate, rate);
    clip->name = file.getFileName();
    clip->sampleRate = rate;
    publishClip (clip);
    position.store (0);

    juce::String text = "Loaded " + clip->name;
    if (reader->lengthInSamples > maxFrames)
        text << " (first 10 minutes)";
    publishStatus (text);
    return status();
}

void RecordingSession::clear()
{
    playing.store (false);
    publishClip (nullptr);
    position.store (0);
    publishStatus ("Live input");
}

void RecordingSession::setPlaying (bool shouldPlay) noexcept
{
    if (shouldPlay && owned == nullptr)
        return;
    if (shouldPlay)
        position.store (0);
    playing.store (shouldPlay);
}

bool RecordingSession::fillIfPlaying (juce::AudioBuffer<float>& buffer) noexcept
{
    audioEnter.fetch_add (1, std::memory_order_seq_cst);

    if (! playing.load())
    {
        audioLeave.fetch_add (1, std::memory_order_seq_cst);
        return false;
    }

    const Clip* clip = published.load (std::memory_order_seq_cst);
    if (clip == nullptr)
    {
        playing.store (false);
        audioLeave.fetch_add (1, std::memory_order_seq_cst);
        return false;
    }

    const int frames = buffer.getNumSamples();
    const int channels = juce::jmin (2, buffer.getNumChannels());
    int cursor = position.load();
    const int available = clip->audio.getNumSamples();

    for (int i = 0; i < frames; ++i)
    {
        const bool inside = cursor < available;
        for (int ch = 0; ch < channels; ++ch)
        {
            const int sourceChannel = juce::jmin (ch, clip->audio.getNumChannels() - 1);
            buffer.setSample (ch, i, inside ? clip->audio.getSample (sourceChannel, cursor) : 0.0f);
        }
        if (inside)
            ++cursor;
    }

    position.store (cursor);
    if (cursor >= available)
        playing.store (false);
    audioLeave.fetch_add (1, std::memory_order_seq_cst);
    return true;
}

void RecordingSession::startSave (const juce::File& dest, double sampleRate, stretchit::EngineParams params, bool bypass,
                                  std::function<void (juce::String)> finished)
{
    if (saving.load())
    {
        if (finished)
            finished ("Save already running");
        return;
    }

    auto clip = owned;
    if (clip == nullptr)
    {
        if (finished)
            finished ("Load a recording first");
        return;
    }

    if (saveThread.joinable())
        saveThread.join();

    saving.store (true);
    publishStatus ("Saving processed audio");
    saveThread = std::thread ([this, clip, dest, sampleRate, params, bypass, finished]
    {
        juce::String result;
        const double rate = sampleRate >= 8000.0 ? sampleRate : clip->sampleRate;
        const int channels = 2;
        const int block = 512;
        stretchit::StretchEngine engine;
        engine.prepare (rate, channels, block);
        engine.setWindowSize (params.windowSize);

        const int tail = engine.latencySamples() + params.windowSize;
        const int total = clip->audio.getNumSamples() + tail;
        juce::AudioBuffer<float> rendered (channels, total);
        juce::AudioBuffer<float> input (channels, block);
        juce::AudioBuffer<float> output (channels, block);

        int written = 0;
        while (written < total)
        {
            const int frames = juce::jmin (block, total - written);
            input.clear();
            for (int i = 0; i < frames; ++i)
            {
                const int source = written + i;
                if (source < clip->audio.getNumSamples())
                {
                    input.setSample (0, i, clip->audio.getSample (0, source));
                    input.setSample (1, i, clip->audio.getSample (juce::jmin (1, clip->audio.getNumChannels() - 1), source));
                }
            }

            const float* ins[2] { input.getReadPointer (0), input.getReadPointer (1) };
            float* outs[2] { output.getWritePointer (0), output.getWritePointer (1) };
            engine.process (ins, outs, frames, params, bypass);
            rendered.copyFrom (0, written, output, 0, 0, frames);
            rendered.copyFrom (1, written, output, 1, 0, frames);
            written += frames;
        }

        dest.getParentDirectory().createDirectory();
        dest.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::FileOutputStream> stream (dest.createOutputStream());
        if (stream == nullptr)
        {
            result = "Could not write that file";
        }
        else
        {
            std::unique_ptr<juce::AudioFormatWriter> writer (
                wav.createWriterFor (stream.get(), rate, 2, 24, {}, 0));
            if (writer == nullptr)
            {
                result = "Could not create the WAV writer";
            }
            else
            {
                stream.release();
                if (writer->writeFromAudioSampleBuffer (rendered, 0, rendered.getNumSamples()))
                    result = "Saved " + dest.getFileName();
                else
                    result = "Save failed";
            }
        }

        publishStatus (result);
        saving.store (false);
        if (finished)
        {
            juce::MessageManager::callAsync ([finished, result] { finished (result); });
        }
    });
}
