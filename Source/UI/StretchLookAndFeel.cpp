#include "StretchLookAndFeel.h"

#include <cmath>

namespace stretchit
{
// Light modular hardware: white / off-white panels, dark type, soft separation.
// Calm utilitarian look for Logic AU — no dark theme.
const juce::Colour StretchLookAndFeel::background { 0xffeceff2 };
const juce::Colour StretchLookAndFeel::backgroundBottom { 0xffe4e8ec };
const juce::Colour StretchLookAndFeel::panel { 0xfff7f8fa };
const juce::Colour StretchLookAndFeel::card { 0xffffffff };
const juce::Colour StretchLookAndFeel::cardHeader { 0xfff5f6f8 };
const juce::Colour StretchLookAndFeel::ink { 0xff1a1f24 };
const juce::Colour StretchLookAndFeel::muted { 0xff5f6b76 };
const juce::Colour StretchLookAndFeel::line { 0xffd0d6dd };
const juce::Colour StretchLookAndFeel::lineSubtle { 0xffe6eaee };
const juce::Colour StretchLookAndFeel::accent { 0xff2f6f86 };
const juce::Colour StretchLookAndFeel::accentInk { 0xffffffff };
const juce::Colour StretchLookAndFeel::accentSoft { 0xff7aa6b8 };
const juce::Colour StretchLookAndFeel::freeze { 0xff1f7a8c };
const juce::Colour StretchLookAndFeel::well { 0xfff0f2f5 };
const juce::Colour StretchLookAndFeel::track { 0xffc8cfd6 };

void StretchLookAndFeel::drawPlate(juce::Graphics& g,
                                   juce::Rectangle<int> bounds,
                                   juce::Colour topAccent,
                                   int headerHeight)
{
    const auto r = bounds.toFloat();

    // Soft lift under the white panel.
    g.setColour(juce::Colour(0x14000000));
    g.fillRoundedRectangle(r.translated(0.0f, 1.5f), 12.0f);

    g.setColour(card);
    g.fillRoundedRectangle(r, 12.0f);

    if (headerHeight > 0)
    {
        juce::Graphics::ScopedSaveState state(g);
        juce::Path clip;
        clip.addRoundedRectangle(r, 12.0f);
        g.reduceClipRegion(clip);

        g.setColour(cardHeader);
        g.fillRect(r.getX(), r.getY(), r.getWidth(), static_cast<float>(headerHeight));

        g.setColour(lineSubtle);
        g.fillRect(r.getX(), r.getY() + static_cast<float>(headerHeight), r.getWidth(), 1.0f);

        if (topAccent.getAlpha() > 0)
        {
            g.setColour(topAccent.withAlpha(0.85f));
            g.fillRect(r.getX(), r.getY(), r.getWidth(), 2.0f);
        }
    }

    g.setColour(line);
    g.drawRoundedRectangle(r.reduced(0.5f), 12.0f, 1.0f);
}

StretchLookAndFeel::StretchLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, background);
    setColour(juce::Label::textColourId, ink);
    setColour(juce::Slider::textBoxTextColourId, ink);
    setColour(juce::Slider::textBoxOutlineColourId, line);
    setColour(juce::Slider::textBoxBackgroundColourId, well);
    setColour(juce::ComboBox::backgroundColourId, well);
    setColour(juce::ComboBox::outlineColourId, line);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::PopupMenu::backgroundColourId, card);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha(0.16f));
    setColour(juce::PopupMenu::highlightedTextColourId, ink);
    setColour(juce::TextButton::buttonColourId, well);
    setColour(juce::TextButton::textColourOffId, muted);
    setColour(juce::TextButton::textColourOnId, accentInk);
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
                                               static_cast<float>(width), static_cast<float>(height)).reduced(2.0f);
    const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
    if (diameter <= 4.0f)
        return;

    const auto radius = diameter * 0.5f;
    const auto centre = bounds.getCentre();
    const auto arcRadius = juce::jmax(2.0f, radius - 1.5f);
    const auto bodyRadius = juce::jmax(2.0f, arcRadius - 6.0f);
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool hovered = slider.isMouseOverOrDragging();
    const bool enabled = slider.isEnabled();

    juce::Path trackPath;
    trackPath.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                            rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(track);
    g.strokePath(trackPath, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                        rotaryStartAngle, angle, true);
    g.setColour((enabled ? accent : muted).withAlpha(hovered ? 0.28f : 0.16f));
    g.strokePath(value, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(enabled ? (hovered ? accent.brighter(0.12f) : accent) : muted);
    g.strokePath(value, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(juce::Colour(0x18000000));
    g.fillEllipse(centre.x - bodyRadius, centre.y - bodyRadius + 1.2f,
                  bodyRadius * 2.0f, bodyRadius * 2.0f);

    juce::ColourGradient cap(juce::Colour(0xffffffff), centre.x - bodyRadius * 0.55f, centre.y - bodyRadius * 0.7f,
                             juce::Colour(0xffe7ebef), centre.x + bodyRadius * 0.45f, centre.y + bodyRadius * 0.85f, false);
    g.setGradientFill(cap);
    g.fillEllipse(centre.x - bodyRadius, centre.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);

    g.setColour(hovered ? accent.withAlpha(0.55f) : line);
    g.drawEllipse(centre.x - bodyRadius + 0.5f, centre.y - bodyRadius + 0.5f,
                  bodyRadius * 2.0f - 1.0f, bodyRadius * 2.0f - 1.0f, 1.2f);

    const float pointerOuter = bodyRadius - 2.4f;
    const float pointerInner = juce::jmax(2.0f, bodyRadius * 0.28f);
    const float sinA = std::sin(angle);
    const float cosA = -std::cos(angle);
    g.setColour(hovered ? accent : ink);
    g.drawLine(centre.x + sinA * pointerInner, centre.y + cosA * pointerInner,
               centre.x + sinA * pointerOuter, centre.y + cosA * pointerOuter, 2.4f);
}

void StretchLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float, float,
                                          juce::Slider::SliderStyle, juce::Slider& slider)
{
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float trackX = static_cast<float>(x) + 4.0f;
    const float trackW = juce::jmax(4.0f, static_cast<float>(width) - 8.0f);
    const float trackH = 8.0f;
    const float clamped = juce::jlimit(trackX, trackX + trackW, sliderPos);
    const bool hovered = slider.isMouseOverOrDragging();

    g.setColour(well);
    g.fillRoundedRectangle(trackX, cy - trackH * 0.5f - 1.0f, trackW, trackH + 2.0f, (trackH + 2.0f) * 0.5f);
    g.setColour(track);
    g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, trackW, trackH, trackH * 0.5f);

    const float fillW = juce::jmax(0.0f, clamped - trackX);
    if (fillW > 0.5f)
    {
        g.setColour(accent.withAlpha(hovered ? 0.28f : 0.16f));
        g.fillRoundedRectangle(trackX, cy - trackH - 1.0f, fillW, trackH * 2.0f + 2.0f, trackH);
        g.setColour(hovered ? accent.brighter(0.10f) : accent);
        g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, fillW, trackH, trackH * 0.5f);
    }

    const float thumbR = hovered ? 8.0f : 7.2f;
    g.setColour(juce::Colour(0x22000000));
    g.fillEllipse(clamped - thumbR, cy - thumbR + 1.2f, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(card);
    g.fillEllipse(clamped - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(accent);
    g.drawEllipse(clamped - thumbR + 0.7f, cy - thumbR + 0.7f, thumbR * 2.0f - 1.4f, thumbR * 2.0f - 1.4f, 2.0f);
}

void StretchLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                              bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = button.getToggleState();
    const float corner = 8.0f;
    juce::Colour fill = on ? accent : well;
    if (button.getComponentID() == "freeze" && on)
        fill = freeze;
    if (button.getComponentID() == "bypass" && on)
        fill = juce::Colour(0xff4a5560);
    if (button.getComponentID() == "section")
        fill = highlighted || down ? cardHeader : juce::Colours::transparentBlack;
    if (down)
        fill = fill.darker(0.04f);
    else if (highlighted && button.getComponentID() != "section")
        fill = on ? fill.brighter(0.06f) : fill.brighter(0.02f);

    g.setColour(fill);
    if (button.getComponentID() != "section" || on)
        g.fillRoundedRectangle(bounds, corner);

    if (button.getComponentID() != "section")
    {
        g.setColour(on ? fill.darker(0.08f) : (highlighted ? accent.withAlpha(0.55f) : line));
        g.drawRoundedRectangle(bounds, corner, 1.1f);
    }
}

void StretchLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const bool on = button.getToggleState();
    auto colour = on ? accentInk : muted;
    if (button.getComponentID() == "freeze" && on)
        colour = accentInk;
    if (button.getComponentID() == "bypass" && on)
        colour = accentInk;
    if (button.getComponentID() == "section")
        colour = ink;
    if (!button.isEnabled())
        colour = colour.withMultipliedAlpha(0.45f);

    g.setColour(colour);
    const float size = button.getComponentID() == "section"
        ? 13.0f
        : juce::jmin(14.0f, static_cast<float>(button.getHeight()) * 0.48f);
    g.setFont(labelFont(size).boldened());
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2),
                     button.getComponentID() == "section" ? juce::Justification::centredLeft
                                                          : juce::Justification::centred,
                     1);
}

void StretchLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f, 1.0f);
    const bool on = button.getToggleState();
    const float corner = 8.0f;

    if (on)
    {
        juce::Colour fill = accent.withAlpha(highlighted ? 0.22f : 0.14f);
        if (button.getComponentID() == "freeze")
            fill = freeze.withAlpha(highlighted ? 0.28f : 0.18f);
        if (button.getComponentID() == "bypass")
            fill = juce::Colour(0xff4a5560).withAlpha(0.16f);
        g.setColour(fill);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(button.getComponentID() == "freeze" ? freeze : accent);
        if (button.getComponentID() == "bypass")
            g.setColour(juce::Colour(0xff4a5560));
        g.drawRoundedRectangle(bounds, corner, 1.2f);
    }
    else
    {
        g.setColour(highlighted ? well.brighter(0.02f) : well);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(highlighted ? accent.withAlpha(0.45f) : line);
        g.drawRoundedRectangle(bounds, corner, 1.1f);
    }

    const float dot = 6.5f;
    const float dotX = bounds.getX() + 10.0f;
    const float dotY = bounds.getCentreY() - dot * 0.5f;
    if (on)
    {
        auto led = button.getComponentID() == "freeze" ? freeze : accent;
        if (button.getComponentID() == "bypass")
            led = juce::Colour(0xff4a5560);
        g.setColour(led.withAlpha(0.28f));
        g.fillEllipse(dotX - 2.5f, dotY - 2.5f, dot + 5.0f, dot + 5.0f);
        g.setColour(led);
        g.fillEllipse(dotX, dotY, dot, dot);
    }
    else
    {
        g.setColour(muted.withAlpha(0.45f));
        g.fillEllipse(dotX, dotY, dot, dot);
    }

    g.setColour(on ? ink : muted);
    g.setFont(labelFont(12.5f));
    g.drawFittedText(button.getButtonText(),
                     button.getLocalBounds().withTrimmedLeft(22).withTrimmedRight(6),
                     juce::Justification::centredLeft, 1);
}

void StretchLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    const bool hovered = box.isMouseOver() || isButtonDown || box.isPopupActive();
    g.setColour(hovered ? card : well);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(hovered ? accent.withAlpha(0.70f) : line);
    g.drawRoundedRectangle(bounds, 8.0f, 1.1f);

    const float arrow = 4.5f;
    const float cx = static_cast<float>(width) - 14.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    juce::Path chevron;
    chevron.startNewSubPath(cx - arrow, cy - arrow * 0.42f);
    chevron.lineTo(cx, cy + arrow * 0.55f);
    chevron.lineTo(cx + arrow, cy - arrow * 0.42f);
    g.setColour(hovered ? accent : muted);
    g.strokePath(chevron, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font StretchLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return labelFont(juce::jlimit(12.0f, 14.0f, static_cast<float>(box.getHeight()) * 0.48f));
}

juce::Font StretchLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return labelFont(juce::jlimit(12.0f, 14.0f, static_cast<float>(buttonHeight) * 0.46f));
}

juce::Label* StretchLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(labelFont(12.0f));
    label->setColour(juce::Label::textColourId, ink);
    label->setColour(juce::Label::backgroundColourId, well);
    label->setColour(juce::Label::outlineColourId, line);
    return label;
}
} // namespace stretchit
