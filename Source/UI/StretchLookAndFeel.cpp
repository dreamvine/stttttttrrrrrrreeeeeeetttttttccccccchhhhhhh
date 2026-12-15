#include "StretchLookAndFeel.h"

#include <cmath>

namespace stretchit
{
// Dark charcoal hardware with cyan glow accents, synthesized from the modular
// dark refs: elevated plates, generous spacing cues, monochrome restraint.
const juce::Colour StretchLookAndFeel::background { 0xff080a0c };
const juce::Colour StretchLookAndFeel::backgroundBottom { 0xff0e1216 };
const juce::Colour StretchLookAndFeel::panel { 0xff151a20 };
const juce::Colour StretchLookAndFeel::card { 0xff171c22 };
const juce::Colour StretchLookAndFeel::cardHeader { 0xff1d242c };
const juce::Colour StretchLookAndFeel::ink { 0xffeef3f7 };
const juce::Colour StretchLookAndFeel::muted { 0xff8b98a8 };
const juce::Colour StretchLookAndFeel::line { 0xff2a333d };
const juce::Colour StretchLookAndFeel::lineSubtle { 0xff1f262e };
const juce::Colour StretchLookAndFeel::accent { 0xff3dd6ea };
const juce::Colour StretchLookAndFeel::accentInk { 0xff041218 };
const juce::Colour StretchLookAndFeel::accentSoft { 0xff1f8fa3 };
const juce::Colour StretchLookAndFeel::freeze { 0xff5ce1f2 };
const juce::Colour StretchLookAndFeel::well { 0xff0b0f13 };
const juce::Colour StretchLookAndFeel::track { 0xff252c35 };

void StretchLookAndFeel::drawPlate(juce::Graphics& g,
                                   juce::Rectangle<int> bounds,
                                   juce::Colour topAccent,
                                   int headerHeight)
{
    const auto r = bounds.toFloat();

    // Soft hardware lift under the plate.
    g.setColour(juce::Colour(0x66000000));
    g.fillRoundedRectangle(r.translated(0.0f, 2.0f), 10.0f);

    g.setColour(card);
    g.fillRoundedRectangle(r, 10.0f);

    if (headerHeight > 0)
    {
        juce::Graphics::ScopedSaveState state(g);
        juce::Path clip;
        clip.addRoundedRectangle(r, 10.0f);
        g.reduceClipRegion(clip);

        g.setColour(cardHeader);
        g.fillRect(r.getX(), r.getY(), r.getWidth(), static_cast<float>(headerHeight));

        g.setColour(lineSubtle);
        g.fillRect(r.getX(), r.getY() + static_cast<float>(headerHeight), r.getWidth(), 1.0f);

        if (topAccent.getAlpha() > 0)
        {
            g.setColour(topAccent);
            g.fillRect(r.getX(), r.getY(), r.getWidth(), 2.0f);
        }
    }

    g.setColour(line.brighter(0.08f));
    g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
}

StretchLookAndFeel::StretchLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, background);
    setColour(juce::Label::textColourId, ink);
    setColour(juce::Slider::textBoxTextColourId, muted.brighter(0.20f));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::backgroundColourId, well);
    setColour(juce::ComboBox::outlineColourId, line);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::PopupMenu::backgroundColourId, card);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha(0.22f));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::TextButton::buttonColourId, well);
    setColour(juce::TextButton::textColourOffId, muted);
    setColour(juce::TextButton::textColourOnId, ink);
    setColour(juce::ToggleButton::textColourId, ink);
    setColour(juce::ScrollBar::thumbColourId, line.brighter(0.25f));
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
                                               static_cast<float>(width), static_cast<float>(height)).reduced(2.5f);
    const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
    if (diameter <= 4.0f)
        return;

    const auto radius = diameter * 0.5f;
    const auto centre = bounds.getCentre();
    const auto arcRadius = juce::jmax(2.0f, radius - 2.0f);
    const auto bodyRadius = juce::jmax(2.0f, arcRadius - 5.0f);
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool hovered = slider.isMouseOverOrDragging();
    const bool enabled = slider.isEnabled();

    // Outer glow ring for hardware presence.
    if (enabled)
    {
        g.setColour(accent.withAlpha(hovered ? 0.18f : 0.08f));
        g.drawEllipse(centre.x - arcRadius - 2.0f, centre.y - arcRadius - 2.0f,
                      (arcRadius + 2.0f) * 2.0f, (arcRadius + 2.0f) * 2.0f, 3.0f);
    }

    juce::Path trackPath;
    trackPath.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                            rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(track);
    g.strokePath(trackPath, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                        rotaryStartAngle, angle, true);
    g.setColour((enabled ? accent : muted).withAlpha(hovered ? 0.30f : 0.16f));
    g.strokePath(value, juce::PathStrokeType(6.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(enabled ? (hovered ? accent.brighter(0.18f) : accent) : muted);
    g.strokePath(value, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(juce::Colour(0xaa000000));
    g.fillEllipse(centre.x - bodyRadius - 0.5f, centre.y - bodyRadius + 1.4f,
                  bodyRadius * 2.0f + 1.0f, bodyRadius * 2.0f + 1.0f);

    juce::ColourGradient cap(juce::Colour(0xff2a323c), centre.x - bodyRadius * 0.55f, centre.y - bodyRadius * 0.7f,
                             juce::Colour(0xff12161b), centre.x + bodyRadius * 0.5f, centre.y + bodyRadius * 0.85f, false);
    g.setGradientFill(cap);
    g.fillEllipse(centre.x - bodyRadius, centre.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);

    g.setColour(hovered ? accent.withAlpha(0.75f) : juce::Colour(0xff3a4552));
    g.drawEllipse(centre.x - bodyRadius + 0.5f, centre.y - bodyRadius + 0.5f,
                  bodyRadius * 2.0f - 1.0f, bodyRadius * 2.0f - 1.0f, 1.1f);

    const float pointerOuter = bodyRadius - 2.2f;
    const float pointerInner = juce::jmax(2.0f, bodyRadius * 0.30f);
    const float sinA = std::sin(angle);
    const float cosA = -std::cos(angle);
    g.setColour(hovered ? juce::Colours::white : ink);
    g.drawLine(centre.x + sinA * pointerInner, centre.y + cosA * pointerInner,
               centre.x + sinA * pointerOuter, centre.y + cosA * pointerOuter, 2.2f);
}

void StretchLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float, float,
                                          juce::Slider::SliderStyle, juce::Slider& slider)
{
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float trackX = static_cast<float>(x) + 4.0f;
    const float trackW = juce::jmax(4.0f, static_cast<float>(width) - 8.0f);
    const float trackH = 5.0f;
    const float clamped = juce::jlimit(trackX, trackX + trackW, sliderPos);
    const bool hovered = slider.isMouseOverOrDragging();

    g.setColour(well);
    g.fillRoundedRectangle(trackX, cy - trackH * 0.5f - 1.0f, trackW, trackH + 2.0f, (trackH + 2.0f) * 0.5f);
    g.setColour(track);
    g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, trackW, trackH, trackH * 0.5f);

    const float fillW = juce::jmax(0.0f, clamped - trackX);
    if (fillW > 0.5f)
    {
        g.setColour(accent.withAlpha(hovered ? 0.34f : 0.18f));
        g.fillRoundedRectangle(trackX, cy - trackH - 1.0f, fillW, trackH * 2.0f + 2.0f, trackH);
        g.setColour(hovered ? accent.brighter(0.14f) : accent);
        g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, fillW, trackH, trackH * 0.5f);
    }

    const float thumbR = hovered ? 6.4f : 5.6f;
    g.setColour(juce::Colour(0xaa000000));
    g.fillEllipse(clamped - thumbR, cy - thumbR + 1.2f, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(ink);
    g.fillEllipse(clamped - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(accent);
    g.drawEllipse(clamped - thumbR + 0.7f, cy - thumbR + 0.7f, thumbR * 2.0f - 1.4f, thumbR * 2.0f - 1.4f, 1.8f);
}

void StretchLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                              bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = button.getToggleState();
    const float corner = 6.0f;
    juce::Colour fill = on ? accent.withAlpha(0.95f) : well;
    if (button.getComponentID() == "freeze" && on)
        fill = freeze;
    if (button.getComponentID() == "bypass" && on)
        fill = juce::Colour(0xff2f3a46);
    if (button.getComponentID() == "section")
        fill = highlighted || down ? cardHeader.brighter(0.05f) : juce::Colours::transparentBlack;
    if (down)
        fill = fill.brighter(0.10f);
    else if (highlighted && button.getComponentID() != "section")
        fill = fill.brighter(0.06f);

    g.setColour(fill);
    if (button.getComponentID() != "section" || on)
        g.fillRoundedRectangle(bounds, corner);

    if (button.getComponentID() != "section")
    {
        g.setColour(on ? fill.brighter(0.05f) : (highlighted ? accent.withAlpha(0.60f) : line));
        g.drawRoundedRectangle(bounds, corner, 1.0f);
    }
}

void StretchLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const bool on = button.getToggleState();
    auto colour = on ? accentInk : muted.brighter(0.18f);
    if (button.getComponentID() == "freeze" && on)
        colour = accentInk;
    if (button.getComponentID() == "bypass" && on)
        colour = ink;
    if (button.getComponentID() == "section")
        colour = ink;
    if (!button.isEnabled())
        colour = colour.withMultipliedAlpha(0.45f);

    g.setColour(colour);
    const float size = button.getComponentID() == "section"
        ? 11.5f
        : juce::jmin(12.5f, static_cast<float>(button.getHeight()) * 0.46f);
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
    const float corner = 6.0f;

    if (on)
    {
        juce::Colour fill = accent.withAlpha(highlighted ? 0.30f : 0.20f);
        if (button.getComponentID() == "freeze")
            fill = freeze.withAlpha(highlighted ? 0.36f : 0.28f);
        if (button.getComponentID() == "bypass")
            fill = juce::Colour(0xff2f3a46).withAlpha(0.85f);
        g.setColour(fill);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(button.getComponentID() == "freeze" ? freeze : accent.withAlpha(0.90f));
        if (button.getComponentID() == "bypass")
            g.setColour(line.brighter(0.25f));
        g.drawRoundedRectangle(bounds, corner, 1.0f);
    }
    else
    {
        g.setColour(highlighted ? well.brighter(0.08f) : well);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(highlighted ? accent.withAlpha(0.45f) : line);
        g.drawRoundedRectangle(bounds, corner, 1.0f);
    }

    const float dot = 5.5f;
    const float dotX = bounds.getX() + 9.0f;
    const float dotY = bounds.getCentreY() - dot * 0.5f;
    if (on)
    {
        auto led = button.getComponentID() == "freeze" ? freeze : accent;
        if (button.getComponentID() == "bypass")
            led = muted.brighter(0.25f);
        g.setColour(led.withAlpha(0.40f));
        g.fillEllipse(dotX - 2.5f, dotY - 2.5f, dot + 5.0f, dot + 5.0f);
        g.setColour(led);
        g.fillEllipse(dotX, dotY, dot, dot);
    }
    else
    {
        g.setColour(muted.withAlpha(0.50f));
        g.fillEllipse(dotX, dotY, dot, dot);
    }

    g.setColour(on ? ink : muted.brighter(0.12f));
    g.setFont(labelFont(11.5f));
    g.drawFittedText(button.getButtonText(),
                     button.getLocalBounds().withTrimmedLeft(20).withTrimmedRight(6),
                     juce::Justification::centredLeft, 1);
}

void StretchLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    const bool hovered = box.isMouseOver() || isButtonDown || box.isPopupActive();
    g.setColour(hovered ? well.brighter(0.08f) : well);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(hovered ? accent.withAlpha(0.80f) : line);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    const float arrow = 4.0f;
    const float cx = static_cast<float>(width) - 12.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    juce::Path chevron;
    chevron.startNewSubPath(cx - arrow, cy - arrow * 0.42f);
    chevron.lineTo(cx, cy + arrow * 0.55f);
    chevron.lineTo(cx + arrow, cy - arrow * 0.42f);
    g.setColour(hovered ? accent.brighter(0.15f) : accent.withAlpha(0.85f));
    g.strokePath(chevron, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font StretchLookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return labelFont(juce::jlimit(11.0f, 13.0f, static_cast<float>(box.getHeight()) * 0.5f));
}

juce::Font StretchLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return labelFont(juce::jlimit(11.0f, 12.5f, static_cast<float>(buttonHeight) * 0.46f));
}

juce::Label* StretchLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(labelFont(10.5f));
    label->setColour(juce::Label::textColourId, muted.brighter(0.30f));
    label->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    label->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return label;
}
} // namespace stretchit
