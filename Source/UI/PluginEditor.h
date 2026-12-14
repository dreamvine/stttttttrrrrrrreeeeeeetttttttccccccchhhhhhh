#pragma once

#include "SpectrumFeed.h"
#include "SpectrumView.h"
#include "StretchLookAndFeel.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace stretchit
{
// Retina utilitarian editor. Bind only to contract parameter IDs.
// Processor::createEditor should construct this with the processor APVTS
// and a SpectrumFeed that forwards copySpectrum / copyPeakHz.
class StretchItEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    StretchItEditor(juce::AudioProcessor& processor,
                    juce::AudioProcessorValueTreeState& state,
                    const SpectrumFeed& spectrum);
    ~StretchItEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

    void setTextureExpanded(bool expanded);
    void setFilterExpanded(bool expanded);
    bool isTextureExpanded() const noexcept { return textureExpanded; }
    bool isFilterExpanded() const noexcept { return filterExpanded; }
    SpectrumView& spectrumView() noexcept { return spectrum; }
    juce::String missingParameterSummary() const { return missingParameters; }

    // Used by the Linux preview snapshot path.
    void applyPresetForTest(int index);
    void refreshPresetMenu();

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        const char* id = nullptr;
    };

    void timerCallback() override;
    void buildKnob(Knob& knob, const char* id, const juce::String& name);
    void layoutKnob(Knob& knob, juce::Rectangle<int> area);
    void setModuleEnabled(const char* bypassId, std::initializer_list<Knob*> knobs);
    void updateReadout();
    void updateWindowButtons();
    void chooseWindow(int index);
    int preferredContentHeight() const;
    juce::RangedAudioParameter* parameter(const char* id) const;

    juce::AudioProcessorValueTreeState& state;
    StretchLookAndFeel lookAndFeel;
    SpectrumView spectrum;

    juce::Label brand;
    juce::Label title;
    juce::Label readout;
    juce::Label missingBanner;
    juce::ComboBox presetBox;
    juce::ToggleButton bypassButton { "Bypass" };
    juce::ToggleButton peakMarkers { "Peak markers" };
    juce::ToggleButton freezeButton { "Freeze" };

    juce::Slider stretchSlider;
    juce::Label stretchName;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> stretchAttachment;

    juce::TextButton windowButtons[4];
    std::unique_ptr<juce::ParameterAttachment> windowAttachment;

    Knob pitch, shift, tilt, harmonics, tonal, spread, mix, trim;
    Knob feedback, feedbackHighpass;
    Knob modDepth, modRate, modLow, modHigh;
    Knob cloudMix;
    Knob gateThreshold, gateRatio, gateAttack, gateRelease;
    Knob peaksModRate;
    Knob peakHz[3], peakQ[3], peakGain[3], peakMod[3];

    juce::ComboBox modShape;
    juce::ComboBox peakCount;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modShapeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> peakCountAttachment;

    juce::TextButton textureHeader { "Texture" };
    juce::TextButton filterHeader { "Filter" };
    juce::ToggleButton feedbackBypass { "Recirc bypass" };
    juce::ToggleButton modBypass { "Mod bypass" };
    juce::ToggleButton cloudBypass { "Cloud bypass" };
    juce::ToggleButton gateBypass { "Gate bypass" };
    juce::ToggleButton peaksBypass { "Peaks bypass" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> feedbackBypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modBypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cloudBypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gateBypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> peaksBypassAttachment;
    std::unique_ptr<juce::ParameterAttachment> hostBypassAttachment;

    juce::Viewport viewport;
    juce::Component content;

    bool textureExpanded = true;
    bool filterExpanded = true;
    bool applyingPreset = false;
    int lastPreset = -1;
    juce::String missingParameters;
    const SpectrumFeed& feed;
};
} // namespace stretchit
