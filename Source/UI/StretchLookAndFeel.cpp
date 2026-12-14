#include "StretchLookAndFeel.h"

namespace stretchit
{
const juce::Colour StretchLookAndFeel::background { 0xff100e0c };
const juce::Colour StretchLookAndFeel::panel { 0xff1b1714 };
const juce::Colour StretchLookAndFeel::ink { 0xfff4efe6 };
const juce::Colour StretchLookAndFeel::muted { 0xff9c9186 };
const juce::Colour StretchLookAndFeel::line { 0xff3c342c };
const juce::Colour StretchLookAndFeel::amber { 0xffe4a15c };
const juce::Colour StretchLookAndFeel::amberInk { 0xff2a1c10 };
const juce::Colour StretchLookAndFeel::teal { 0xff8fbfb2 };
const juce::Colour StretchLookAndFeel::freeze { 0xffd4654f };
const juce::Colour StretchLookAndFeel::well { 0xff120f0d };

StretchLookAndFeel::StretchLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, background);
    setColour(juce::Label::textColourId, ink);
    setColour(juce::Slider::textBoxTextColourId, ink);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff26211c));
    setColour(juce::ComboBox::outlineColourId, line);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::PopupMenu::backgroundColourId, panel);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, amber);
    setColour(juce::PopupMenu::highlightedTextColourId, amberInk);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff26211c));
    setColour(juce::TextButton::textColourOffId, ink);
    setColour(juce::TextButton::textColourOnId, amberInk);
    setColour(juce::ToggleButton::textColourId, ink);
    setColour(juce::ScrollBar::thumbColourId, line);
}

juce::Font StretchLookAndFeel::labelFont(float size) const
{
    return juce::Font(juce::FontOptions("Avenir Next", size, juce::Font::plain));
}

void StretchLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto lineW = juce::jmax(1.5f, radius * 0.12f);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius - lineW, radius - lineW, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(line);
    g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, radius - lineW, radius - lineW, 0.0f,
                        rotaryStartAngle, angle, true);
    g.setColour(slider.isEnabled() ? amber : muted);
    g.strokePath(value, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    const auto pointerLength = radius * 0.55f;
    pointer.addRoundedRectangle(-lineW * 0.35f, -pointerLength, lineW * 0.7f, pointerLength, lineW * 0.3f);
    g.setColour(ink);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

void StretchLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float, float,
                                          juce::Slider::SliderStyle, juce::Slider& slider)
{
    const auto trackY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const auto left = static_cast<float>(x);
    const auto right = static_cast<float>(x + width);
    const auto thickness = juce::jmax(3.0f, static_cast<float>(height) * 0.18f);

    g.setColour(line);
    g.fillRoundedRectangle(left, trackY - thickness * 0.5f, right - left, thickness, thickness * 0.5f);

    g.setColour(slider.isEnabled() ? amber : muted);
    g.fillRoundedRectangle(left, trackY - thickness * 0.5f, juce::jmax(thickness, sliderPos - left), thickness, thickness * 0.5f);

    const auto thumb = juce::jmax(10.0f, static_cast<float>(height) * 0.62f);
    g.setColour(ink);
    g.fillEllipse(sliderPos - thumb * 0.5f, trackY - thumb * 0.5f, thumb, thumb);
}

void StretchLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                              bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = button.getToggleState();
    auto fill = on ? amber : juce::Colour(0xff26211c);
    if (button.getComponentID() == "freeze" && on)
        fill = freeze;
    if (button.getComponentID() == "bypass" && on)
        fill = juce::Colour(0xff6e6258);
    if (down)
        fill = fill.brighter(0.08f);
    else if (highlighted)
        fill = fill.brighter(0.04f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(on ? fill : line);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
}

void StretchLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const bool on = button.getToggleState();
    auto colour = on ? amberInk : ink;
    if (button.getComponentID() == "freeze" && on)
        colour = juce::Colour(0xff2a100c);
    if (button.getComponentID() == "bypass" && on)
        colour = ink;
    if (!button.isEnabled())
        colour = colour.withMultipliedAlpha(0.45f);

    g.setColour(colour);
    g.setFont(labelFont(juce::jmin(14.0f, static_cast<float>(button.getHeight()) * 0.42f)));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2), juce::Justification::centred, 1);
}

void StretchLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down)
{
    drawButtonBackground(g, button, {}, highlighted, down);
    g.setColour(button.getToggleState() ? amberInk : ink);
    if (button.getComponentID() == "bypass" && button.getToggleState())
        g.setColour(ink);
    g.setFont(labelFont(juce::jmin(13.0f, static_cast<float>(button.getHeight()) * 0.42f)));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 1), juce::Justification::centred, 1);
}

void StretchLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(juce::Colour(0xff26211c));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(box.hasKeyboardFocus(true) ? amber : line);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    juce::Path arrow;
    const auto cx = static_cast<float>(width) - 14.0f;
    const auto cy = static_cast<float>(height) * 0.5f;
    arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour(muted);
    g.fillPath(arrow);
}

juce::Font StretchLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return labelFont(14.0f);
}

juce::Font StretchLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return labelFont(juce::jmin(14.0f, static_cast<float>(buttonHeight) * 0.42f));
}

juce::Label* StretchLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(labelFont(12.0f));
    label->setColour(juce::Label::textColourId, ink);
    label->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    label->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return label;
}
} // namespace stretchit
