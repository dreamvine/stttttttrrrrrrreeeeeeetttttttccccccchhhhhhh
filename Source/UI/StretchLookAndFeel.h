#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace stretchit
{
class StretchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StretchLookAndFeel();

    juce::Font labelFont(float size) const;
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                      int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;

    static void drawPlate(juce::Graphics& g,
                          juce::Rectangle<int> bounds,
                          juce::Colour topAccent = juce::Colours::transparentBlack,
                          int headerHeight = 0);

    static const juce::Colour background;
    static const juce::Colour backgroundBottom;
    static const juce::Colour panel;
    static const juce::Colour card;
    static const juce::Colour cardHeader;
    static const juce::Colour ink;
    static const juce::Colour muted;
    static const juce::Colour line;
    static const juce::Colour lineSubtle;
    static const juce::Colour accent;
    static const juce::Colour accentInk;
    static const juce::Colour accentSoft;
    static const juce::Colour freeze;
    static const juce::Colour well;
    static const juce::Colour track;
};
} // namespace stretchit
