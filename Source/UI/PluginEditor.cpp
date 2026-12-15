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
    title.setFont(lookAndFeel.labelFont(18.0f));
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
        windowButtons[i].setRadioGroupId(41);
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

    addAndMakeVisible(brand);
    addAndMakeVisible(title);
    addAndMakeVisible(readout);
    addAndMakeVisible(presetBox);
    addAndMakeVisible(bypassButton);
    addAndMakeVisible(peakMarkers);
    addAndMakeVisible(spectrum);
    addAndMakeVisible(stretchName);
    addAndMakeVisible(stretchSlider);
    addAndMakeVisible(freezeButton);
    addAndMakeVisible(loadRecording);
    addAndMakeVisible(playRecording);
    addAndMakeVisible(liveInput);
    addAndMakeVisible(saveResult);
    addAndMakeVisible(recordingStatus);
    for (auto& button : windowButtons)
        addAndMakeVisible(button);
    auto addKnob = [this](Knob& knob)
    {
        addAndMakeVisible(knob.name);
        addAndMakeVisible(knob.slider);
    };
    addKnob(pitch); addKnob(shift); addKnob(tilt); addKnob(harmonics);
    addKnob(tonal); addKnob(spread); addKnob(mix); addKnob(trim);
    addAndMakeVisible(textureHeader);
    addAndMakeVisible(feedbackBypass);
    addAndMakeVisible(modBypass);
    addAndMakeVisible(cloudBypass);
    addKnob(feedback); addKnob(feedbackHighpass);
    addAndMakeVisible(modShape);
    addKnob(modDepth); addKnob(modRate); addKnob(modLow); addKnob(modHigh);
    addKnob(cloudMix);
    addAndMakeVisible(filterHeader);
    addAndMakeVisible(gateBypass);
    addAndMakeVisible(peaksBypass);
    addKnob(gateThreshold); addKnob(gateRatio); addKnob(gateAttack); addKnob(gateRelease);
    addAndMakeVisible(peakCount);
    addKnob(peaksModRate);
    for (int i = 0; i < 3; ++i)
    {
        addKnob(peakHz[i]); addKnob(peakQ[i]); addKnob(peakGain[i]); addKnob(peakMod[i]);
    }
    if (missingParameters.isNotEmpty())
        addAndMakeVisible(missingBanner);

    setResizable(true, true);
    setResizeLimits(760, 540, 1600, 1200);
    setSize(900, 560);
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
    knob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 15);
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
    knob.name.setBounds(area.removeFromTop(13));
    knob.slider.setBounds(area);
}

void StretchItEditor::layoutKnobRow(juce::Rectangle<int> row, std::initializer_list<Knob*> knobs)
{
    const int count = static_cast<int>(knobs.size());
    if (count <= 0)
        return;
    const int cell = row.getWidth() / count;
    int index = 0;
    for (auto* knob : knobs)
    {
        auto cellArea = index + 1 == count ? row : row.removeFromLeft(cell);
        layoutKnob(*knob, cellArea.reduced(2, 0));
        ++index;
    }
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

int StretchItEditor::windowIndex() const
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(parameter(ids::windowSize)))
        return juce::jlimit(0, 3, choice->getIndex());
    if (auto* window = parameter(ids::windowSize))
        return juce::jlimit(0, 3, juce::roundToInt(window->convertFrom0to1(window->getValue())));
    return 1;
}

int StretchItEditor::windowSamples() const
{
    const int sizes[4] { 4096, 8192, 16384, 32768 };
    return sizes[windowIndex()];
}

int StretchItEditor::selectedWindowIndex() const
{
    for (int i = 0; i < 4; ++i)
        if (windowButtons[i].getToggleState())
            return i;
    return -1;
}

juce::String StretchItEditor::windowReadout() const
{
    return readout.getText();
}

void StretchItEditor::updateWindowButtons()
{
    const int index = windowIndex();
    for (int i = 0; i < 4; ++i)
        windowButtons[i].setToggleState(i == index, juce::dontSendNotification);
}

void StretchItEditor::updateReadout()
{
    const int window = windowSamples();
    const double rate = feed.sampleRate() > 0.0 ? feed.sampleRate() : 48000.0;
    juce::String text = "window " + juce::String(window);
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
}

void StretchItEditor::setFilterExpanded(bool expanded)
{
    filterExpanded = expanded;
    resized();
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
    auto visible = [this](const juce::Component& component)
    {
        return component.isShowing() && getLocalBounds().contains(component.getBounds());
    };

    if (!visible(stretchSlider) || !visible(freezeButton) || !visible(bypassButton)
        || !visible(loadRecording) || !visible(playRecording) || !visible(liveInput) || !visible(saveResult)
        || !visible(spectrum) || !visible(pitch.slider) || !visible(mix.slider) || !visible(trim.slider))
        return false;
    for (const auto& button : windowButtons)
        if (!visible(button))
            return false;
    if (textureExpanded && (!visible(feedback.slider) || !visible(modDepth.slider) || !visible(cloudMix.slider)
                            || !visible(feedbackBypass) || !visible(modBypass) || !visible(cloudBypass)))
        return false;
    if (filterExpanded && (!visible(gateThreshold.slider) || !visible(peakHz[2].slider) || !visible(peakMod[2].slider)
                           || !visible(gateBypass) || !visible(peaksBypass) || !visible(peakCount)))
        return false;
    return true;
}

bool StretchItEditor::contentCanScroll() const
{
    return false;
}

void StretchItEditor::timerCallback()
{
    updateWindowButtons();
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

void StretchItEditor::layoutControls(juce::Rectangle<int> area)
{
    const int width = area.getWidth();
    const bool tight = getHeight() < 620;
    const int knobHeight = tight ? 46 : 52;

    auto header = area.removeFromTop(tight ? 24 : 28);
    title.setBounds(header.removeFromLeft(118));
    brand.setBounds(header.removeFromLeft(78).withTrimmedTop(6));
    bypassButton.setBounds(header.removeFromRight(78).reduced(0, 1));
    header.removeFromRight(6);
    presetBox.setBounds(header.removeFromRight(juce::jmin(180, juce::jmax(120, header.getWidth() / 2))).reduced(0, 1));

    area.removeFromTop(4);
    auto files = area.removeFromTop(24);
    loadRecording.setBounds(files.removeFromLeft(118).reduced(0, 1));
    files.removeFromLeft(4);
    playRecording.setBounds(files.removeFromLeft(56).reduced(0, 1));
    files.removeFromLeft(4);
    liveInput.setBounds(files.removeFromLeft(84).reduced(0, 1));
    files.removeFromLeft(4);
    saveResult.setBounds(files.removeFromLeft(92).reduced(0, 1));
    files.removeFromLeft(8);
    recordingStatus.setBounds(files);

    if (missingParameters.isNotEmpty())
        missingBanner.setBounds(area.removeFromTop(16));

    area.removeFromTop(4);
    auto stretchRow = area.removeFromTop(26);
    stretchName.setBounds(stretchRow.removeFromLeft(58));
    freezeButton.setBounds(stretchRow.removeFromRight(72).reduced(0, 1));
    stretchRow.removeFromRight(6);
    const int windowWidth = 44;
    for (int i = 3; i >= 0; --i)
        windowButtons[i].setBounds(stretchRow.removeFromRight(windowWidth).reduced(2, 1));
    stretchRow.removeFromRight(6);
    stretchSlider.setBounds(stretchRow);

    const int coreColumns = width >= 760 ? 8 : 4;
    const int coreRows = 8 / coreColumns;
    Knob* core[] { &pitch, &shift, &tilt, &harmonics, &tonal, &spread, &mix, &trim };

    auto textureBar = juce::Rectangle<int>();
    auto filterBar = juce::Rectangle<int>();
    const int textureRows = textureExpanded ? (width >= 820 ? 1 : 2) : 0;
    const int filterRows = filterExpanded ? (width >= 860 ? 2 : 4) : 0;
    const int controlBlock = coreRows * knobHeight + 22 + textureRows * knobHeight + 22 + filterRows * knobHeight + 8;
    const int knobRows = coreRows + textureRows + filterRows;
    int spectrumHeight = 78;
    int rowHeight = knobHeight;
    int spare = area.getHeight() - controlBlock - spectrumHeight - 22;
    if (spare > 0)
    {
        const int spectrumExtra = juce::jmin(spare, 70);
        spectrumHeight += spectrumExtra;
        spare -= spectrumExtra;
    }
    if (spare > 0 && knobRows > 0)
        rowHeight += juce::jmin(14, spare / knobRows);
    spectrum.setBounds(area.removeFromTop(spectrumHeight));
    auto meta = area.removeFromTop(18);
    peakMarkers.setBounds(meta.removeFromRight(108));
    readout.setBounds(meta);

    area.removeFromTop(2);
    for (int row = 0; row < coreRows; ++row)
    {
        auto rowArea = area.removeFromTop(rowHeight);
        std::initializer_list<Knob*> unused;
        juce::ignoreUnused(unused);
        const int cell = rowArea.getWidth() / coreColumns;
        for (int col = 0; col < coreColumns; ++col)
            layoutKnob(*core[row * coreColumns + col], (col + 1 == coreColumns ? rowArea : rowArea.removeFromLeft(cell)).reduced(2, 0));
    }

    textureBar = area.removeFromTop(20);
    textureHeader.setButtonText(textureExpanded ? "Texture" : "Texture +");
    textureHeader.setBounds(textureBar.removeFromLeft(78));
    feedbackBypass.setBounds(textureBar.removeFromLeft(108).reduced(2, 1));
    modBypass.setBounds(textureBar.removeFromLeft(96).reduced(2, 1));
    cloudBypass.setBounds(textureBar.removeFromLeft(104).reduced(2, 1));

    Knob* textureKnobs[] { &feedback, &feedbackHighpass, &modDepth, &modRate, &modLow, &modHigh, &cloudMix };
    for (auto* knob : textureKnobs)
    {
        knob->name.setVisible(textureExpanded);
        knob->slider.setVisible(textureExpanded);
    }
    modShape.setVisible(textureExpanded);

    if (textureExpanded)
    {
        if (width >= 820)
        {
            auto row = area.removeFromTop(rowHeight);
            const int cell = row.getWidth() / 8;
            layoutKnob(feedback, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(feedbackHighpass, row.removeFromLeft(cell).reduced(2, 0));
            modShape.setBounds(row.removeFromLeft(cell).reduced(4, 16));
            layoutKnob(modDepth, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(modRate, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(modLow, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(modHigh, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(cloudMix, row.reduced(2, 0));
        }
        else
        {
            layoutKnobRow(area.removeFromTop(rowHeight), { &feedback, &feedbackHighpass, &modDepth, &modRate });
            auto row = area.removeFromTop(rowHeight);
            const int cell = row.getWidth() / 4;
            modShape.setBounds(row.removeFromLeft(cell).reduced(6, 14));
            layoutKnob(modLow, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(modHigh, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(cloudMix, row.reduced(2, 0));
        }
    }

    filterBar = area.removeFromTop(20);
    filterHeader.setButtonText(filterExpanded ? "Filter" : "Filter +");
    filterHeader.setBounds(filterBar.removeFromLeft(68));
    gateBypass.setBounds(filterBar.removeFromLeft(100).reduced(2, 1));
    peaksBypass.setBounds(filterBar.removeFromLeft(104).reduced(2, 1));

    Knob* filterKnobs[] { &gateThreshold, &gateRatio, &gateAttack, &gateRelease, &peaksModRate };
    for (auto* knob : filterKnobs)
    {
        knob->name.setVisible(filterExpanded);
        knob->slider.setVisible(filterExpanded);
    }
    for (int i = 0; i < 3; ++i)
    {
        peakHz[i].name.setVisible(filterExpanded);
        peakHz[i].slider.setVisible(filterExpanded);
        peakQ[i].name.setVisible(filterExpanded);
        peakQ[i].slider.setVisible(filterExpanded);
        peakGain[i].name.setVisible(filterExpanded);
        peakGain[i].slider.setVisible(filterExpanded);
        peakMod[i].name.setVisible(filterExpanded);
        peakMod[i].slider.setVisible(filterExpanded);
    }
    peakCount.setVisible(filterExpanded);

    if (filterExpanded)
    {
        if (width >= 860)
        {
            auto row = area.removeFromTop(rowHeight);
            const int cell = row.getWidth() / 6;
            layoutKnob(gateThreshold, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(gateRatio, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(gateAttack, row.removeFromLeft(cell).reduced(2, 0));
            layoutKnob(gateRelease, row.removeFromLeft(cell).reduced(2, 0));
            peakCount.setBounds(row.removeFromLeft(cell).reduced(6, 14));
            layoutKnob(peaksModRate, row.reduced(2, 0));

            row = area.removeFromTop(rowHeight);
            const int peakCell = row.getWidth() / 12;
            for (int i = 0; i < 3; ++i)
            {
                layoutKnob(peakHz[i], row.removeFromLeft(peakCell).reduced(1, 0));
                layoutKnob(peakQ[i], row.removeFromLeft(peakCell).reduced(1, 0));
                layoutKnob(peakGain[i], row.removeFromLeft(peakCell).reduced(1, 0));
                layoutKnob(peakMod[i], (i == 2 ? row : row.removeFromLeft(peakCell)).reduced(1, 0));
            }
        }
        else
        {
            layoutKnobRow(area.removeFromTop(rowHeight), { &gateThreshold, &gateRatio, &gateAttack, &gateRelease });
            auto row = area.removeFromTop(rowHeight);
            const int cell = row.getWidth() / 4;
            peakCount.setBounds(row.removeFromLeft(cell).reduced(6, 14));
            layoutKnob(peaksModRate, row.removeFromLeft(cell).reduced(2, 0));
            row = area.removeFromTop(rowHeight);
            const int peakCell = row.getWidth() / 6;
            for (int i = 0; i < 3; ++i)
            {
                if (i == 1 || i == 2)
                {
                    // Second and third peaks continue on the next rows.
                }
            }
            layoutKnob(peakHz[0], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakQ[0], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakGain[0], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakMod[0], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakHz[1], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakQ[1], row.reduced(1, 0));

            row = area.removeFromTop(rowHeight);
            layoutKnob(peakGain[1], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakMod[1], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakHz[2], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakQ[2], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakGain[2], row.removeFromLeft(peakCell).reduced(1, 0));
            layoutKnob(peakMod[2], row.reduced(1, 0));
        }
    }
}

void StretchItEditor::resized()
{
    layoutControls(getLocalBounds().reduced(8, 6));
}
} // namespace stretchit
