#include "RecordingSession.h"
#include "UI/ContractIds.h"
#include "UI/FactoryPresets.h"
#include "UI/PluginEditor.h"
#include "UI/RecordingControls.h"
#include "UI/SpectrumFeed.h"

#include <cmath>
#include <iostream>

namespace
{
class PreviewProcessor : public juce::AudioProcessor, public stretchit::RecordingControls
{
public:
    PreviewProcessor()
        : AudioProcessor(BusesProperties()
                             .withInput("Input", juce::AudioChannelSet::stereo(), true)
                             .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          state(*this, nullptr, "StretchIt", stretchit::createContractParameterLayout())
    {
    }

    const juce::String getName() const override { return "Stretch It UI Preview"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1 + stretchit::factoryPresetCount(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override
    {
        if (index < 0 || index >= getNumPrograms())
            return;
        program = index;
        if (index == 0)
        {
            for (int i = 0; i < stretchit::ids::allParameterIdCount; ++i)
                if (auto* parameter = state.getParameter(stretchit::ids::allParameterIds[i]))
                    parameter->setValueNotifyingHost(parameter->getDefaultValue());
            return;
        }
        stretchit::applyFactoryPreset(state, index - 1);
    }
    const juce::String getProgramName(int index) override
    {
        if (index == 0)
            return "Default";
        return stretchit::factoryPresetName(index - 1);
    }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override
    {
        return layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet();
    }

    juce::AudioProcessorValueTreeState state;

    juce::String loadRecording (const juce::File& file) override { return recording.loadFile (file, 48000.0); }
    void useLiveInput() override { recording.clear(); }
    void setRecordingPlaying (bool shouldPlay) override { recording.setPlaying (shouldPlay); }
    bool recordingPlaying() const override { return recording.isPlaying(); }
    bool hasRecording() const override { return recording.hasFile(); }
    juce::String recordingStatus() const override { return recording.status(); }
    void saveProcessedRecording (const juce::File& dest, std::function<void (juce::String)> finished) override
    {
        stretchit::EngineParams params;
        recording.startSave (dest, 48000.0, params, false, std::move (finished));
    }

private:
    int program = 0;
    RecordingSession recording;
};

class PreviewFeed : public stretchit::SpectrumFeed
{
public:
    explicit PreviewFeed(PreviewProcessor& processorToUse) : processor(processorToUse) {}

    void copySpectrum(float* dest, int count) const noexcept override
    {
        const int window = windowSize();
        const float binHz = 48000.0f / static_cast<float>(window);
        const float peaksOn = processor.state.getRawParameterValue(stretchit::ids::peaksBypass)->load() < 0.5f;
        for (int i = 0; i < count; ++i)
        {
            const float hz = static_cast<float>(i) * binHz;
            float mag = 0.015f + 0.01f * std::sin(phase * 0.7f + hz * 0.002f);
            mag += 0.08f / (1.0f + std::abs(hz - 220.0f) * 0.04f);
            mag += 0.04f / (1.0f + std::abs(hz - 660.0f) * 0.03f);
            if (peaksOn > 0.5f)
            {
                mag += 0.22f / (1.0f + std::abs(hz - peakHz(0)) * 0.05f);
                mag += 0.16f / (1.0f + std::abs(hz - peakHz(1)) * 0.04f);
                mag += 0.12f / (1.0f + std::abs(hz - peakHz(2)) * 0.03f);
            }
            dest[i] = mag;
        }
        phase += 0.08f;
    }

    void copyPeakHz(float* dest, int count) const noexcept override
    {
        const bool bypassed = processor.state.getRawParameterValue(stretchit::ids::peaksBypass)->load() >= 0.5f;
        for (int i = 0; i < count; ++i)
            dest[i] = (!bypassed && i < 3) ? peakHz(i) : 0.0f;
    }

    int windowSize() const noexcept override
    {
        const int index = juce::jlimit(0, 3, juce::roundToInt(processor.state.getRawParameterValue(stretchit::ids::windowSize)->load()));
        const int sizes[4] { 4096, 8192, 16384, 32768 };
        return sizes[index];
    }

    double sampleRate() const noexcept override { return 48000.0; }

private:
    float peakHz(int index) const
    {
        const char* ids[3] { stretchit::ids::peak1Hz, stretchit::ids::peak2Hz, stretchit::ids::peak3Hz };
        const float base = processor.state.getRawParameterValue(ids[index])->load();
        return base * std::pow(2.0f, 0.08f * std::sin(phase + static_cast<float>(index)));
    }

    PreviewProcessor& processor;
    mutable float phase = 0.0f;
};

class PreviewWindow : public juce::DocumentWindow
{
public:
    PreviewWindow(PreviewProcessor& processor, PreviewFeed& feed)
        : DocumentWindow("Stretch It UI Preview", stretchit::StretchLookAndFeel::background, DocumentWindow::allButtons),
          editor(processor, processor.state, feed, &processor)
    {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&editor, true);
        setResizable(true, true);
        centreWithSize(editor.getWidth(), editor.getHeight() + 28);
        setVisible(true);
        editor.startUiTimer();
    }

    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }

    stretchit::StretchItEditor& getEditor() { return editor; }

private:
    stretchit::StretchItEditor editor;
};

bool writeSnapshot(juce::Component& component, const juce::File& file, float scale)
{
    auto image = component.createComponentSnapshot(component.getLocalBounds(), true, scale);
    file.getParentDirectory().createDirectory();
    juce::FileOutputStream stream(file);
    if (!stream.openedOk())
        return false;
    stream.setPosition(0);
    stream.truncate();
    return juce::PNGImageFormat().writeImageToStream(image, stream);
}

class PreviewApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Stretch It UI Preview"; }
    const juce::String getApplicationVersion() override { return "1.0"; }

    void initialise(const juce::String& commandLine) override
    {
        processor = std::make_unique<PreviewProcessor>();
        feed = std::make_unique<PreviewFeed>(*processor);
        window = std::make_unique<PreviewWindow>(*processor, *feed);

        const auto args = juce::StringArray::fromTokens(commandLine, true);
        const bool selfTest = args.contains("--self-test");
        juce::File snapshotDir;
        for (int i = 0; i < args.size() - 1; ++i)
            if (args[i] == "--snapshot-dir")
                snapshotDir = juce::File(args[i + 1]);

        if (!selfTest && snapshotDir == juce::File())
            return;

        selfTestTimer = std::make_unique<SelfTestTimer>(*this, selfTest, snapshotDir);
        selfTestTimer->startTimer(300);
    }

    void shutdown() override
    {
        selfTestTimer.reset();
        window.reset();
        feed.reset();
        processor.reset();
    }

    std::unique_ptr<PreviewProcessor> processor;
    std::unique_ptr<PreviewFeed> feed;
    std::unique_ptr<PreviewWindow> window;
    std::unique_ptr<juce::Timer> selfTestTimer;

private:
    struct SelfTestTimer : juce::Timer
    {
        SelfTestTimer(PreviewApp& appToUse, bool selfTestToUse, juce::File snapshotDirToUse)
            : app(appToUse), selfTest(selfTestToUse), snapshotDir(std::move(snapshotDirToUse))
        {
        }

        void fail(const juce::String& message)
        {
            std::cerr << message << std::endl;
            ++failures;
        }

        void snapshot(const juce::String& name)
        {
            if (snapshotDir == juce::File())
                return;
            writeSnapshot(app.window->getEditor(), snapshotDir.getChildFile(name), 2.0f);
        }

        void timerCallback() override
        {
            auto& editor = app.window->getEditor();
            auto& processor = *app.processor;

            if (step == 0)
            {
                editor.setSize(1080, 680);
                if (editor.missingParameterSummary().isNotEmpty())
                    fail("missing parameters: " + editor.missingParameterSummary());
                if (std::abs(processor.state.getRawParameterValue(stretchit::ids::stretch)->load() - 16.0f) > 0.05f)
                    fail("default stretch is not 16");
                if (juce::roundToInt(processor.state.getRawParameterValue(stretchit::ids::windowSize)->load()) != 1)
                    fail("default window is not 8192");
                if (editor.getWidth() != 1080 || editor.getHeight() != 680)
                    fail("editor did not open at 1080x680: "
                         + juce::String(editor.getWidth()) + "x" + juce::String(editor.getHeight()));
                if (!editor.coreControlsReachable())
                    fail("controls left the visible area at the opening size");
                if (editor.selectedWindowIndex() != 1)
                    fail("default window button is not 8k");
                if (!editor.windowReadout().contains("window 8192") || !editor.windowReadout().contains("171 ms"))
                    fail("default readout does not match window 8192: " + editor.windowReadout());
            }
            else if (step == 1)
            {
                snapshot("ui-default.png");
                editor.applyPresetForTest(0);
            }
            else if (step >= 2 && step <= stretchit::factoryPresetCount() + 1)
            {
                const int preset = step - 2;
                if (!stretchit::parametersMatchPreset(processor.state, preset))
                    fail(juce::String("preset did not apply: ") + stretchit::factoryPresetName(preset));
                const juce::String name = juce::String(stretchit::factoryPresetName(preset)).toLowerCase().replaceCharacter(' ', '-');
                snapshot("ui-" + name + ".png");
                if (preset + 1 < stretchit::factoryPresetCount())
                    editor.applyPresetForTest(preset + 1);
            }
            else if (step == stretchit::factoryPresetCount() + 2)
            {
                editor.setTextureExpanded(false);
                editor.setFilterExpanded(false);
                editor.setSize(1080, 680);
            }
            else if (step == stretchit::factoryPresetCount() + 3)
            {
                if (editor.getWidth() != 1080 || editor.getHeight() != 680)
                    fail("editor did not accept 1080x680");
                if (!editor.coreControlsReachable())
                    fail("controls left the visible area at 1080x680");
                if (editor.contentCanScroll())
                    fail("editor still scrolls at 1080x680");
                snapshot("ui-collapsed-resized.png");
                editor.setTextureExpanded(true);
                editor.setFilterExpanded(true);
                editor.setSize(1080, 680);
            }
            else if (step == stretchit::factoryPresetCount() + 4)
            {
                if (!editor.coreControlsReachable())
                    fail("expanded controls left the visible area at 1080x680");
                if (editor.contentCanScroll())
                    fail("expanded editor still scrolls at 1080x680");
                snapshot("ui-expanded-short.png");
                snapshot("ui-plates-default.png");
                if (auto* window = processor.state.getParameter(stretchit::ids::windowSize))
                    window->setValueNotifyingHost(window->convertTo0to1(3.0f));
                writeTone("/tmp/stretch-it-load.wav");
            }
            else if (step == stretchit::factoryPresetCount() + 5)
            {
                if (editor.selectedWindowIndex() != 3)
                    fail("32k window button is not selected");
                if (!editor.windowReadout().contains("window 32768") || !editor.windowReadout().contains("683 ms"))
                    fail("readout does not match window 32768: " + editor.windowReadout());
                snapshot("ui-window-32k.png");
                const auto status = editor.loadRecordingForTest(juce::File("/tmp/stretch-it-load.wav"));
                if (!status.contains("Loaded"))
                    fail("load recording failed: " + status);
                editor.saveRecordingForTest(juce::File("/tmp/stretch-it-saved.wav"));
            }
            else if (step == stretchit::factoryPresetCount() + 6)
            {
                if (!juce::File("/tmp/stretch-it-saved.wav").existsAsFile())
                    fail("save result did not write a file");
                editor.setTextureExpanded(true);
                editor.setFilterExpanded(true);
                editor.setSize(1200, 860);
            }
            else
            {
                snapshot("ui-expanded-wide.png");
                if (editor.spectrumView().paintedFrames() < 4)
                    fail("spectrum timer did not paint");
                stopTimer();
                if (selfTest)
                {
                    std::cout << (failures == 0 ? "ui self-test ok" : "ui self-test failed")
                              << " frames=" << editor.spectrumView().paintedFrames() << std::endl;
                    app.setApplicationReturnValue(failures == 0 ? 0 : 1);
                    app.quit();
                }
                return;
            }

            ++step;
        }

        static void writeTone (const juce::String& path)
        {
            juce::WavAudioFormat wav;
            juce::File file (path);
            file.deleteFile();
            std::unique_ptr<juce::FileOutputStream> stream (file.createOutputStream());
            if (stream == nullptr)
                return;
            std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), 48000.0, 2, 16, {}, 0));
            if (writer == nullptr)
                return;
            stream.release();
            juce::AudioBuffer<float> tone (2, 4800);
            for (int i = 0; i < tone.getNumSamples(); ++i)
            {
                const float sample = 0.2f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * static_cast<float> (i) / 48000.0f);
                tone.setSample (0, i, sample);
                tone.setSample (1, i, sample);
            }
            writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples());
        }

        PreviewApp& app;
        bool selfTest = false;
        juce::File snapshotDir;
        int step = 0;
        int failures = 0;
    };
};
} // namespace

START_JUCE_APPLICATION(PreviewApp)
