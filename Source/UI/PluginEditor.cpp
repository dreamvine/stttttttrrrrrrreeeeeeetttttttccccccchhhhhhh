#include "PluginEditor.h"
#include "ContractIds.h"
#include "FactoryPresets.h"

namespace stretchit
{
namespace
{
juce::String formatValue(const char* id, float value)
{
    const juce::String key(id);
    if (key == ids::stretch)
        return value >= 100.0f ? juce::String(juce::roundToInt(value)) + "x"
                               : juce::String(value, 1) + "x";
    if (key == ids::pitch)
        return juce::String(value, 1) + " st";
    if (key == ids::shift)
        return juce::String(juce::roundToInt(value)) + " Hz";
    if (key == ids::tilt)
        return juce::String(value, 1) + " dB/oct";
    if (key == ids::outputTrim || key == ids::gateThreshold
        || key.endsWith("Gain"))
        return juce::String(value, 1) + " dB";
    if (key.endsWith("Hz") || key == ids::modRate || key == ids::peaksModRate)
        return value >= 100.0f ? juce::String(juce::roundToInt(value)) + " Hz"
                               : juce::String(value, 2) + " Hz";
    if (key.endsWith("Q") || key == ids::gateRatio)
        return juce::String(value, 2);
    if (key == ids::gateAttack || key == ids::gateRelease)
        return juce::String(value, 1) + " ms";
    return juce::String(juce::roundToInt(value)) + "%";
}

void styleToggle(juce::ToggleButton& button, const char* componentId)
{
    button.setComponentID(componentId);
    button.setClickingTogglesState(true);
}
} // namespace

StretchItEditor::StretchItEditor(juce::AudioProcessor& processorToUse,
                                 juce::AudioProcessorValueTreeState& stateToUse,
                                 const SpectrumFeed& spectrumToUse,
                                 RecordingControls* recordingToUse)
    : AudioProcessorEditor(&processorToUse),
      state(stateToUse),
      recording(recordingToUse),
      spectrum(spectrumToUse),
      feed(spectrumToUse)
{
    setLookAndFeel(&lookAndFeel);
    setWantsKeyboardFocus(true);

    brand.setText("DREAMVINE", juce::dontSendNotification);
    brand.setColour(juce::Label::textColourId, StretchLookAndFeel::amber);
    brand.setFont(lookAndFeel.labelFont(11.0f));
    title.setText("Stretch It", juce::dontSendNotification);
    title.setColour(juce::Label::textColourId, StretchLookAndFeel::ink);
    title.setFont(lookAndFeel.labelFont(26.0f));
    readout.setColour(juce::Label::textColourId, StretchLookAndFeel::muted);
    readout.setFont(lookAndFeel.labelFont(12.0f));
    missingBanner.setColour(juce::Label::textColourId, StretchLookAndFeel::freeze);
    missingBanner.setFont(lookAndFeel.labelFont(12.0f));

    presetBox.addItem("Default", 1);
    for (int i = 0; i < factoryPresetCount(); ++i)
        presetBox.addItem(factoryPresetName(i), i + 2);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0)
            return;
        applyingPreset = true;
        if (auto* processor = getAudioProcessor())
            processor->setCurrentProgram(id - 1);
        else if (id == 1)
        {
            for (int i = 0; i < ids::allParameterIdCount; ++i)
            {
                if (auto* parameterToReset = state.getParameter(ids::allParameterIds[i]))
                    parameterToReset->setValueNotifyingHost(parameterToReset->getDefaultValue());
            }
            lastPreset = -1;
        }
        else
        {
            applyFactoryPreset(state, id - 2);
            lastPreset = id - 2;
        }
        applyingPreset = false;
        updateWindowButtons();
        resized();
    };

    styleToggle(bypassButton, "bypass");
    styleToggle(freezeButton, "freeze");
    styleToggle(peakMarkers, "markers");
    peakMarkers.setToggleState(true, juce::dontSendNotification);
    peakMarkers.onClick = [this] { spectrum.setShowPeakMarkers(peakMarkers.getToggleState()); };
    styleToggle(feedbackBypass, "bypass");
    styleToggle(modBypass, "bypass");
    styleToggle(cloudBypass, "bypass");
    styleToggle(gateBypass, "bypass");
    styleToggle(peaksBypass, "bypass");

    stretchSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    stretchSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 22);
    stretchName.setText("Stretch", juce::dontSendNotification);
    stretchName.setColour(juce::Label::textColourId, StretchLookAndFeel::muted);
    stretchName.setFont(lookAndFeel.labelFont(12.0f));
    if (parameter(ids::stretch) != nullptr)
    {
        stretchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            state, ids::stretch, stretchSlider);
        stretchSlider.textFromValueFunction = [](double value) { return formatValue(ids::stretch, static_cast<float>(value)); };
        stretchSlider.updateText();
    }

    const char* windowLabels[4] { "4k", "8k", "16k", "32k" };
    for (int i = 0; i < 4; ++i)
    {
        windowButtons[i].setButtonText(windowLabels[i]);
        windowButtons[i].setClickingTogglesState(false);
        windowButtons[i].onClick = [this, i] { chooseWindow(i); };
    }
    if (auto* window = parameter(ids::windowSize))
    {
        windowAttachment = std::make_unique<juce::ParameterAttachment>(
            *window,
            [this](float) { updateWindowButtons(); },
            nullptr);
        windowAttachment->sendInitialUpdate();
    }

    buildKnob(pitch, ids::pitch, "Pitch");
    buildKnob(shift, ids::shift, "Shift");
    buildKnob(tilt, ids::tilt, "Tilt");
    buildKnob(harmonics, ids::harmonics, "Harmonics");
    buildKnob(tonal, ids::tonal, "Tonal");
    buildKnob(spread, ids::spread, "Spread");
    buildKnob(mix, ids::mix, "Mix");
    buildKnob(trim, ids::outputTrim, "Trim");

    buildKnob(feedback, ids::feedbackAmount, "Feedback");
    buildKnob(feedbackHighpass, ids::feedbackHighpass, "Highpass");
    buildKnob(modDepth, ids::modDepth, "Depth");
    buildKnob(modRate, ids::modRate, "Rate");
    buildKnob(modLow, ids::modLowHz, "Low");
    buildKnob(modHigh, ids::modHighHz, "High");
    buildKnob(cloudMix, ids::cloudMix, "Cloud mix");
    buildKnob(gateThreshold, ids::gateThreshold, "Threshold");
    buildKnob(gateRatio, ids::gateRatio, "Ratio");
    buildKnob(gateAttack, ids::gateAttack, "Attack");
    buildKnob(gateRelease, ids::gateRelease, "Release");
    buildKnob(peaksModRate, ids::peaksModRate, "Mod rate");

    const char* hzIds[3] { ids::peak1Hz, ids::peak2Hz, ids::peak3Hz };
    const char* qIds[3] { ids::peak1Q, ids::peak2Q, ids::peak3Q };
    const char* gIds[3] { ids::peak1Gain, ids::peak2Gain, ids::peak3Gain };
    const char* mIds[3] { ids::peak1Mod, ids::peak2Mod, ids::peak3Mod };
    for (int i = 0; i < 3; ++i)
    {
        buildKnob(peakHz[i], hzIds[i], "Freq");
        buildKnob(peakQ[i], qIds[i], "Q");
        buildKnob(peakGain[i], gIds[i], "Gain");
        buildKnob(peakMod[i], mIds[i], "Mod");
    }

    modShape.addItem("LFO", 1);
    modShape.addItem("Noise", 2);
    peakCount.addItem("1 peak", 1);
    peakCount.addItem("2 peaks", 2);
    peakCount.addItem("3 peaks", 3);
    if (parameter(ids::modShape) != nullptr)
        modShapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, ids::modShape, modShape);
    if (parameter(ids::peakCount) != nullptr)
        peakCountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, ids::peakCount, peakCount);

    auto attachButton = [this](const char* id, juce::Button& button)
        -> std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
    {
        if (parameter(id) == nullptr)
            return nullptr;
        return std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, id, button);
    };
    bypassAttachment = attachButton(ids::bypass, bypassButton);
    freezeAttachment = attachButton(ids::freeze, freezeButton);
    feedbackBypassAttachment = attachButton(ids::feedbackBypass, feedbackBypass);
    modBypassAttachment = attachButton(ids::modBypass, modBypass);
    cloudBypassAttachment = attachButton(ids::cloudBypass, cloudBypass);
    gateBypassAttachment = attachButton(ids::gateBypass, gateBypass);
    peaksBypassAttachment = attachButton(ids::peaksBypass, peaksBypass);

    if (bypassAttachment == nullptr)
    {
        if (auto* hostBypass = dynamic_cast<juce::RangedAudioParameter*>(processorToUse.getBypassParameter()))
        {
            hostBypassAttachment = std::make_unique<juce::ParameterAttachment>(
                *hostBypass,
                [this](float value) { bypassButton.setToggleState(value >= 0.5f, juce::dontSendNotification); },
                nullptr);
            bypassButton.onClick = [this, hostBypass]
            {
                hostBypass->setValueNotifyingHost(bypassButton.getToggleState() ? 1.0f : 0.0f);
            };
            hostBypassAttachment->sendInitialUpdate();
        }
    }

    loadRecording.onClick = [this] { chooseRecording(); };
    playRecording.onClick = [this]
    {
        if (recording == nullptr)
            return;
        recording->setRecordingPlaying(!recording->recordingPlaying());
        refreshRecordingButtons();
    };
    liveInput.onClick = [this]
    {
        if (recording == nullptr)
            return;
        recording->useLiveInput();
        refreshRecordingButtons();
    };
    saveResult.onClick = [this] { chooseSave(); };
    recordingStatus.setColour(juce::Label::textColourId, StretchLookAndFeel::muted);
    recordingStatus.setFont(lookAndFeel.labelFont(12.0f));
    // The host wrapper is not fully constructed yet, so do not call into
    // RecordingControls here. The timer reads the status after construction.
    recordingStatus.setText("Live input", juce::dontSendNotification);

    textureHeader.setClickingTogglesState(false);
    filterHeader.setClickingTogglesState(false);
    textureHeader.onClick = [this] { setTextureExpanded(!textureExpanded); };
    filterHeader.onClick = [this] { setFilterExpanded(!filterExpanded); };

    juce::StringArray missing;
    for (int i = 0; i < ids::allParameterIdCount; ++i)
        if (parameter(ids::allParameterIds[i]) == nullptr)
            missing.add(ids::allParameterIds[i]);
    missingParameters = missing.joinIntoString(", ");
    if (missingParameters.isNotEmpty())
        missingBanner.setText("Missing parameters: " + missingParameters, juce::dontSendNotification);

    addAndMakeVisible(fixedBar);
    fixedBar.addAndMakeVisible(brand);
    fixedBar.addAndMakeVisible(title);
    fixedBar.addAndMakeVisible(readout);
    fixedBar.addAndMakeVisible(presetBox);
    fixedBar.addAndMakeVisible(bypassButton);
    fixedBar.addAndMakeVisible(peakMarkers);
    fixedBar.addAndMakeVisible(spectrum);
    fixedBar.addAndMakeVisible(stretchName);
    fixedBar.addAndMakeVisible(stretchSlider);
    fixedBar.addAndMakeVisible(freezeButton);
    fixedBar.addAndMakeVisible(loadRecording);
    fixedBar.addAndMakeVisible(playRecording);
    fixedBar.addAndMakeVisible(liveInput);
    fixedBar.addAndMakeVisible(saveResult);
    fixedBar.addAndMakeVisible(recordingStatus);
    for (auto& button : windowButtons)
        fixedBar.addAndMakeVisible(button);
    auto addKnob = [](juce::Component& parent, Knob& knob)
    {
        parent.addAndMakeVisible(knob.name);
        parent.addAndMakeVisible(knob.slider);
    };
    addKnob(fixedBar, pitch); addKnob(fixedBar, shift); addKnob(fixedBar, tilt); addKnob(fixedBar, harmonics);
    addKnob(fixedBar, tonal); addKnob(fixedBar, spread); addKnob(fixedBar, mix); addKnob(fixedBar, trim);
    content.addAndMakeVisible(textureHeader);
    content.addAndMakeVisible(feedbackBypass);
    content.addAndMakeVisible(modBypass);
    content.addAndMakeVisible(cloudBypass);
    addKnob(content, feedback); addKnob(content, feedbackHighpass);
    content.addAndMakeVisible(modShape);
    addKnob(content, modDepth); addKnob(content, modRate); addKnob(content, modLow); addKnob(content, modHigh);
    addKnob(content, cloudMix);
    content.addAndMakeVisible(filterHeader);
    content.addAndMakeVisible(gateBypass);
    content.addAndMakeVisible(peaksBypass);
    addKnob(content, gateThreshold); addKnob(content, gateRatio); addKnob(content, gateAttack); addKnob(content, gateRelease);
    content.addAndMakeVisible(peakCount);
    addKnob(content, peaksModRate);
    for (int i = 0; i < 3; ++i)
    {
        addKnob(content, peakHz[i]); addKnob(content, peakQ[i]); addKnob(content, peakGain[i]); addKnob(content, peakMod[i]);
    }
    if (missingParameters.isNotEmpty())
        fixedBar.addAndMakeVisible(missingBanner);

    viewport.setViewedComponent(&content, false);
    viewport.setScrollBarsShown(true, false);
    viewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
    addAndMakeVisible(viewport);

    // 760x640 must be inside the limits. Open short enough for a 900-point display.
    setResizable(true, true);
    setResizeLimits(640, 420, 1800, 1600);
    setSize(860, 640);
}

StretchItEditor::~StretchItEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

juce::RangedAudioParameter* StretchItEditor::parameter(const char* id) const
{
    return state.getParameter(id);
}

void StretchItEditor::buildKnob(Knob& knob, const char* id, const juce::String& name)
{
    knob.id = id;
    knob.name.setText(name, juce::dontSendNotification);
    knob.name.setJustificationType(juce::Justification::centred);
    knob.name.setColour(juce::Label::textColourId, StretchLookAndFeel::muted);
    knob.name.setFont(lookAndFeel.labelFont(12.0f));
    knob.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 78, 18);
    knob.slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.15f,
                                    juce::MathConstants<float>::pi * 2.85f, true);
    if (parameter(id) != nullptr)
    {
        knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, id, knob.slider);
        knob.slider.textFromValueFunction = [id](double value) { return formatValue(id, static_cast<float>(value)); };
        knob.slider.updateText();
    }
}

void StretchItEditor::layoutKnob(Knob& knob, juce::Rectangle<int> area)
{
    knob.name.setBounds(area.removeFromTop(16));
    knob.slider.setBounds(area);
}

void StretchItEditor::setModuleEnabled(const char* bypassId, std::initializer_list<Knob*> knobs)
{
    const bool bypassed = state.getRawParameterValue(bypassId) != nullptr
        && state.getRawParameterValue(bypassId)->load() >= 0.5f;
    for (auto* knob : knobs)
    {
        knob->slider.setEnabled(!bypassed);
        knob->name.setEnabled(!bypassed);
    }
}

void StretchItEditor::chooseWindow(int index)
{
    if (auto* window = parameter(ids::windowSize))
        window->setValueNotifyingHost(window->convertTo0to1(static_cast<float>(index)));
}

void StretchItEditor::updateWindowButtons()
{
    int index = 1;
    if (auto* raw = state.getRawParameterValue(ids::windowSize))
        index = juce::jlimit(0, 3, juce::roundToInt(raw->load()));
    for (int i = 0; i < 4; ++i)
        windowButtons[i].setToggleState(i == index, juce::dontSendNotification);
}

void StretchItEditor::updateReadout()
{
    const int window = feed.windowSize() > 0 ? feed.windowSize() : 8192;
    const double rate = feed.sampleRate() > 0.0 ? feed.sampleRate() : 0.0;
    juce::String text = "window " + juce::String(window);
    if (rate > 0.0)
        text << "  latency " << juce::String(juce::roundToInt(1000.0 * window / rate)) << " ms";
    text << "  " << juce::String(spectrum.paintedFrames()) << " frames";
    readout.setText(text, juce::dontSendNotification);
}

void StretchItEditor::refreshPresetMenu()
{
    if (applyingPreset)
        return;
    bool atDefault = true;
    for (int i = 0; i < ids::allParameterIdCount; ++i)
    {
        if (auto* parameterToCheck = state.getParameter(ids::allParameterIds[i]))
        {
            if (std::abs(parameterToCheck->getValue() - parameterToCheck->getDefaultValue()) > 0.001f)
                atDefault = false;
        }
    }

    int match = -1;
    for (int i = 0; i < factoryPresetCount(); ++i)
        if (parametersMatchPreset(state, i))
            match = i;

    const int id = atDefault ? 1 : (match >= 0 ? match + 2 : 0);
    if (id == 0)
    {
        if (presetBox.getSelectedId() != 0)
            presetBox.setText("Custom", juce::dontSendNotification);
        lastPreset = -2;
    }
    else if (presetBox.getSelectedId() != id)
    {
        presetBox.setSelectedId(id, juce::dontSendNotification);
        lastPreset = match;
    }
}

void StretchItEditor::startUiTimer()
{
    startTimerHz(20);
    spectrum.startUpdates();
}

void StretchItEditor::applyPresetForTest(int index)
{
    presetBox.setSelectedId(index + 2, juce::sendNotificationSync);
}

void StretchItEditor::setTextureExpanded(bool expanded)
{
    textureExpanded = expanded;
    resized();
    if (!textureExpanded && !filterExpanded)
        fitCollapsedWindow();
}

void StretchItEditor::setFilterExpanded(bool expanded)
{
    filterExpanded = expanded;
    resized();
    if (!textureExpanded && !filterExpanded)
        fitCollapsedWindow();
}

int StretchItEditor::sectionContentHeight() const
{
    int height = 16;
    height += 36;
    if (textureExpanded)
        height += 8 + 78 + 78;
    height += 8 + 36;
    if (filterExpanded)
        height += 8 + 78 + 78 + 78 * 3;
    return height + 16;
}

void StretchItEditor::fitCollapsedWindow()
{
    const int fitted = fixedHeight + sectionContentHeight();
    if (fitted < getHeight())
        setSize(getWidth(), juce::jmax(420, fitted));
}

juce::String StretchItEditor::loadRecordingForTest(const juce::File& file)
{
    if (recording == nullptr)
        return "Recording controls unavailable";
    const auto status = recording->loadRecording(file);
    refreshRecordingButtons();
    return status;
}

void StretchItEditor::saveRecordingForTest(const juce::File& file)
{
    lastSaveStatus.clear();
    if (recording == nullptr)
    {
        lastSaveStatus = "Recording controls unavailable";
        return;
    }
    recording->saveProcessedRecording(file, [this](juce::String status)
    {
        lastSaveStatus = status;
        recordingStatus.setText(status, juce::dontSendNotification);
    });
}

bool StretchItEditor::coreControlsReachable() const
{
    return stretchSlider.isShowing() && mix.slider.isShowing() && freezeButton.isShowing()
        && loadRecording.isShowing()
        && fixedBar.getLocalBounds().contains(stretchSlider.getBounds())
        && fixedBar.getLocalBounds().contains(mix.slider.getBounds());
}

bool StretchItEditor::contentCanScroll() const
{
    return content.getHeight() > viewport.getHeight();
}

void StretchItEditor::timerCallback()
{
    updateReadout();
    refreshPresetMenu();
    refreshRecordingButtons();
    setModuleEnabled(ids::feedbackBypass, { &feedback, &feedbackHighpass });
    setModuleEnabled(ids::modBypass, { &modDepth, &modRate, &modLow, &modHigh });
    modShape.setEnabled(state.getRawParameterValue(ids::modBypass) == nullptr
                        || state.getRawParameterValue(ids::modBypass)->load() < 0.5f);
    setModuleEnabled(ids::cloudBypass, { &cloudMix });
    setModuleEnabled(ids::gateBypass, { &gateThreshold, &gateRatio, &gateAttack, &gateRelease });
    setModuleEnabled(ids::peaksBypass, { &peaksModRate, &peakHz[0], &peakQ[0], &peakGain[0], &peakMod[0],
                                         &peakHz[1], &peakQ[1], &peakGain[1], &peakMod[1],
                                         &peakHz[2], &peakQ[2], &peakGain[2], &peakMod[2] });
    peakCount.setEnabled(state.getRawParameterValue(ids::peaksBypass) == nullptr
                         || state.getRawParameterValue(ids::peaksBypass)->load() < 0.5f);
}

bool StretchItEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getTextCharacter() == 'f' || key.getTextCharacter() == 'F')
    {
        freezeButton.triggerClick();
        return true;
    }
    return false;
}

void StretchItEditor::paint(juce::Graphics& g)
{
    g.fillAll(StretchLookAndFeel::background);
}

void StretchItEditor::parentSizeChanged()
{
    if (followingParent)
        return;

    if (auto* parent = getParentComponent())
    {
        const int width = parent->getWidth();
        const int height = parent->getHeight();
        if (width >= 320 && height >= 240 && (width != getWidth() || height != getHeight()))
        {
            followingParent = true;
            setBounds(0, 0, width, height);
            followingParent = false;
        }
    }
}

void StretchItEditor::chooseRecording()
{
    chooser = std::make_unique<juce::FileChooser>(
        "Load recording", juce::File(), "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.ogg;*.m4a;*.caf");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& picked)
    {
        const auto file = picked.getResult();
        if (file == juce::File() || recording == nullptr)
            return;
        recordingStatus.setText(recording->loadRecording(file), juce::dontSendNotification);
        refreshRecordingButtons();
    });
}

void StretchItEditor::chooseSave()
{
    if (recording == nullptr || !recording->hasRecording())
    {
        recordingStatus.setText("Load a recording first", juce::dontSendNotification);
        return;
    }

    chooser = std::make_unique<juce::FileChooser>("Save processed result", juce::File(), "*.wav");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
                         [this](const juce::FileChooser& picked)
    {
        auto file = picked.getResult();
        if (file == juce::File() || recording == nullptr)
            return;
        if (!file.hasFileExtension("wav"))
            file = file.withFileExtension("wav");
        recording->saveProcessedRecording(file, [this](juce::String status)
        {
            recordingStatus.setText(status, juce::dontSendNotification);
        });
    });
}

void StretchItEditor::refreshRecordingButtons()
{
    const bool loaded = recording != nullptr && recording->hasRecording();
    const bool playing = recording != nullptr && recording->recordingPlaying();
    playRecording.setEnabled(loaded);
    saveResult.setEnabled(loaded && (recording == nullptr || !recording->recordingStatus().contains("Saving")));
    playRecording.setButtonText(playing ? "Stop" : "Play");
    if (recording != nullptr && !chooser)
        recordingStatus.setText(recording->recordingStatus(), juce::dontSendNotification);
}

void StretchItEditor::layoutFixedControls(juce::Rectangle<int> area)
{
    const int width = area.getWidth();
    auto header = area.removeFromTop(36);
    auto titles = header.removeFromLeft(juce::jmax(160, width / 4));
    brand.setBounds(titles.removeFromTop(14));
    title.setBounds(titles);
    bypassButton.setBounds(header.removeFromRight(84).reduced(0, 4));
    header.removeFromRight(8);
    presetBox.setBounds(header.removeFromRight(juce::jmin(200, juce::jmax(120, header.getWidth() / 2))).reduced(0, 4));

    auto files = area.removeFromTop(30);
    loadRecording.setBounds(files.removeFromLeft(128).reduced(0, 2));
    files.removeFromLeft(6);
    playRecording.setBounds(files.removeFromLeft(64).reduced(0, 2));
    files.removeFromLeft(6);
    liveInput.setBounds(files.removeFromLeft(88).reduced(0, 2));
    files.removeFromLeft(6);
    saveResult.setBounds(files.removeFromLeft(100).reduced(0, 2));
    files.removeFromLeft(8);
    recordingStatus.setBounds(files);

    if (missingParameters.isNotEmpty())
        missingBanner.setBounds(area.removeFromTop(18));

    const int spectrumHeight = juce::jlimit(64, 120, getHeight() / 8);
    spectrum.setBounds(area.removeFromTop(spectrumHeight));
    auto meta = area.removeFromTop(20);
    peakMarkers.setBounds(meta.removeFromRight(120));
    readout.setBounds(meta);

    auto stretchRow = area.removeFromTop(36);
    stretchName.setBounds(stretchRow.removeFromLeft(64));
    stretchSlider.setBounds(stretchRow);

    auto windowRow = area.removeFromTop(28);
    freezeButton.setBounds(windowRow.removeFromRight(88).reduced(0, 1));
    windowRow.removeFromRight(8);
    const int windowWidth = juce::jmax(48, windowRow.getWidth() / 8);
    for (auto& button : windowButtons)
        button.setBounds(windowRow.removeFromLeft(windowWidth).reduced(3, 1));

    area.removeFromTop(4);
    const int columns = width >= 780 ? 4 : 2;
    const int rows = 8 / columns;
    const int knobHeight = juce::jmax(52, area.getHeight() / juce::jmax(1, rows));
    Knob* core[] { &pitch, &shift, &tilt, &harmonics, &tonal, &spread, &mix, &trim };
    for (int row = 0; row < rows; ++row)
    {
        auto rowArea = area.removeFromTop(knobHeight);
        const int cell = rowArea.getWidth() / columns;
        for (int col = 0; col < columns; ++col)
        {
            const int index = row * columns + col;
            if (index >= 8)
                break;
            layoutKnob(*core[index], rowArea.removeFromLeft(cell).reduced(3, 0));
        }
    }
}

void StretchItEditor::layoutSections(juce::Rectangle<int> area)
{
    const int knobHeight = 78;
    auto textureBar = area.removeFromTop(32);
    textureHeader.setButtonText(textureExpanded ? "Texture  –" : "Texture  +");
    textureHeader.setBounds(textureBar.removeFromLeft(110));
    feedbackBypass.setBounds(textureBar.removeFromLeft(120).reduced(4, 2));
    modBypass.setBounds(textureBar.removeFromLeft(110).reduced(4, 2));
    cloudBypass.setBounds(textureBar.removeFromLeft(120).reduced(4, 2));

    auto setTextureVisible = [this](bool visible)
    {
        Knob* knobs[] { &feedback, &feedbackHighpass, &modDepth, &modRate, &modLow, &modHigh, &cloudMix };
        for (auto* knob : knobs)
        {
            knob->name.setVisible(visible);
            knob->slider.setVisible(visible);
        }
        modShape.setVisible(visible);
    };
    setTextureVisible(textureExpanded);

    if (textureExpanded)
    {
        auto row = area.removeFromTop(knobHeight);
        const int cell = row.getWidth() / 4;
        layoutKnob(feedback, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(feedbackHighpass, row.removeFromLeft(cell).reduced(4, 0));
        modShape.setBounds(row.removeFromLeft(cell).reduced(8, 28));
        layoutKnob(cloudMix, row.reduced(4, 0));

        row = area.removeFromTop(knobHeight);
        layoutKnob(modDepth, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(modRate, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(modLow, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(modHigh, row.reduced(4, 0));
    }

    area.removeFromTop(8);
    auto filterBar = area.removeFromTop(32);
    filterHeader.setButtonText(filterExpanded ? "Filter  –" : "Filter  +");
    filterHeader.setBounds(filterBar.removeFromLeft(110));
    gateBypass.setBounds(filterBar.removeFromLeft(120).reduced(4, 2));
    peaksBypass.setBounds(filterBar.removeFromLeft(120).reduced(4, 2));

    auto setFilterVisible = [this](bool visible)
    {
        Knob* knobs[] { &gateThreshold, &gateRatio, &gateAttack, &gateRelease, &peaksModRate };
        for (auto* knob : knobs)
        {
            knob->name.setVisible(visible);
            knob->slider.setVisible(visible);
        }
        for (int i = 0; i < 3; ++i)
        {
            peakHz[i].name.setVisible(visible);
            peakHz[i].slider.setVisible(visible);
            peakQ[i].name.setVisible(visible);
            peakQ[i].slider.setVisible(visible);
            peakGain[i].name.setVisible(visible);
            peakGain[i].slider.setVisible(visible);
            peakMod[i].name.setVisible(visible);
            peakMod[i].slider.setVisible(visible);
        }
        peakCount.setVisible(visible);
    };
    setFilterVisible(filterExpanded);

    if (filterExpanded)
    {
        auto row = area.removeFromTop(knobHeight);
        const int cell = row.getWidth() / 4;
        layoutKnob(gateThreshold, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(gateRatio, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(gateAttack, row.removeFromLeft(cell).reduced(4, 0));
        layoutKnob(gateRelease, row.reduced(4, 0));

        row = area.removeFromTop(knobHeight);
        peakCount.setBounds(row.removeFromLeft(cell).reduced(8, 22));
        layoutKnob(peaksModRate, row.removeFromLeft(cell).reduced(4, 0));

        for (int i = 0; i < 3; ++i)
        {
            row = area.removeFromTop(knobHeight);
            layoutKnob(peakHz[i], row.removeFromLeft(cell).reduced(4, 0));
            layoutKnob(peakQ[i], row.removeFromLeft(cell).reduced(4, 0));
            layoutKnob(peakGain[i], row.removeFromLeft(cell).reduced(4, 0));
            layoutKnob(peakMod[i], row.reduced(4, 0));
        }
    }
}

void StretchItEditor::resized()
{
    auto bounds = getLocalBounds();
    const int margin = 8;
    const int columns = getWidth() >= 780 ? 4 : 2;
    const int coreRows = 8 / columns;
    juce::ignoreUnused(margin, columns, coreRows);
    // Keep Texture and Filter in a scroll area that stays usable on a short window.
    const int scrollStrip = juce::jlimit(140, 220, getHeight() / 3);
    fixedHeight = juce::jmax(220, getHeight() - scrollStrip);

    fixedBar.setBounds(bounds.removeFromTop(fixedHeight));
    layoutFixedControls(fixedBar.getLocalBounds().reduced(margin, 4));

    viewport.setBounds(bounds);
    const int scrollWidth = juce::jmax(200, viewport.getWidth() - viewport.getScrollBarThickness());
    const int contentHeight = juce::jmax(viewport.getHeight(), sectionContentHeight());
    content.setSize(scrollWidth, contentHeight);
    layoutSections(content.getLocalBounds().reduced(margin, 4));
}
} // namespace stretchit
