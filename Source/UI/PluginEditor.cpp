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
                                 const SpectrumFeed& spectrumToUse)
    : AudioProcessorEditor(&processorToUse),
      state(stateToUse),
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

    content.addAndMakeVisible(brand);
    content.addAndMakeVisible(title);
    content.addAndMakeVisible(readout);
    content.addAndMakeVisible(presetBox);
    content.addAndMakeVisible(bypassButton);
    content.addAndMakeVisible(peakMarkers);
    content.addAndMakeVisible(spectrum);
    content.addAndMakeVisible(stretchName);
    content.addAndMakeVisible(stretchSlider);
    content.addAndMakeVisible(freezeButton);
    for (auto& button : windowButtons)
        content.addAndMakeVisible(button);
    auto addKnob = [this](Knob& knob)
    {
        content.addAndMakeVisible(knob.name);
        content.addAndMakeVisible(knob.slider);
    };
    addKnob(pitch); addKnob(shift); addKnob(tilt); addKnob(harmonics);
    addKnob(tonal); addKnob(spread); addKnob(mix); addKnob(trim);
    content.addAndMakeVisible(textureHeader);
    content.addAndMakeVisible(feedbackBypass);
    content.addAndMakeVisible(modBypass);
    content.addAndMakeVisible(cloudBypass);
    addKnob(feedback); addKnob(feedbackHighpass);
    content.addAndMakeVisible(modShape);
    addKnob(modDepth); addKnob(modRate); addKnob(modLow); addKnob(modHigh);
    addKnob(cloudMix);
    content.addAndMakeVisible(filterHeader);
    content.addAndMakeVisible(gateBypass);
    content.addAndMakeVisible(peaksBypass);
    addKnob(gateThreshold); addKnob(gateRatio); addKnob(gateAttack); addKnob(gateRelease);
    content.addAndMakeVisible(peakCount);
    addKnob(peaksModRate);
    for (int i = 0; i < 3; ++i)
    {
        addKnob(peakHz[i]); addKnob(peakQ[i]); addKnob(peakGain[i]); addKnob(peakMod[i]);
    }
    if (missingParameters.isNotEmpty())
        content.addAndMakeVisible(missingBanner);

    viewport.setViewedComponent(&content, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    setResizable(true, true);
    setResizeLimits(720, 560, 1600, 1400);
    setSize(980, 860);
    startTimerHz(20);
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

int StretchItEditor::preferredContentHeight() const
{
    int height = 16 + 36 + 168 + 22 + 56 + 36 + 2 * 92 + 40;
    if (textureExpanded)
        height += 8 + 92 + 92 + 28;
    if (filterExpanded)
        height += 8 + 92 + 92 * 3 + 28;
    return height + 20;
}

void StretchItEditor::timerCallback()
{
    updateReadout();
    refreshPresetMenu();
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

void StretchItEditor::resized()
{
    viewport.setBounds(getLocalBounds());
    const int width = juce::jmax(getWidth(), 720);
    const int height = juce::jmax(getHeight(), preferredContentHeight());
    content.setSize(width, height);

    auto area = content.getLocalBounds().reduced(juce::jmax(12, width / 55));
    auto header = area.removeFromTop(40);
    auto titles = header.removeFromLeft(juce::jmax(180, width / 4));
    brand.setBounds(titles.removeFromTop(14));
    title.setBounds(titles);
    bypassButton.setBounds(header.removeFromRight(84).reduced(0, 6));
    header.removeFromRight(8);
    presetBox.setBounds(header.removeFromRight(juce::jmin(220, header.getWidth() / 2)).reduced(0, 6));

    if (missingParameters.isNotEmpty())
        missingBanner.setBounds(area.removeFromTop(18));

    const int spectrumHeight = juce::jlimit(120, 210, height / 5);
    spectrum.setBounds(area.removeFromTop(spectrumHeight));
    auto meta = area.removeFromTop(22);
    peakMarkers.setBounds(meta.removeFromRight(120));
    readout.setBounds(meta);

    auto stretchRow = area.removeFromTop(48);
    stretchName.setBounds(stretchRow.removeFromLeft(64));
    stretchSlider.setBounds(stretchRow);

    auto windowRow = area.removeFromTop(34);
    freezeButton.setBounds(windowRow.removeFromRight(88).reduced(0, 2));
    windowRow.removeFromRight(8);
    const int windowWidth = juce::jmax(52, windowRow.getWidth() / 8);
    for (auto& button : windowButtons)
    {
        button.setBounds(windowRow.removeFromLeft(windowWidth).reduced(3, 2));
    }

    area.removeFromTop(8);
    const int columns = width >= 900 ? 4 : 2;
    const int knobHeight = 92;
    Knob* core[] { &pitch, &shift, &tilt, &harmonics, &tonal, &spread, &mix, &trim };
    for (int row = 0; row < 2; ++row)
    {
        auto rowArea = area.removeFromTop(knobHeight);
        const int cell = rowArea.getWidth() / columns;
        for (int col = 0; col < columns; ++col)
        {
            const int index = row * columns + col;
            if (index >= 8)
                break;
            layoutKnob(*core[index], rowArea.removeFromLeft(cell).reduced(4, 0));
        }
    }

    area.removeFromTop(8);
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
        peakCount.setBounds(row.removeFromLeft(cell).reduced(8, 28));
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
} // namespace stretchit
