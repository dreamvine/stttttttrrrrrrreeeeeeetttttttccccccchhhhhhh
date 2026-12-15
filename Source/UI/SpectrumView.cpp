#include "SpectrumView.h"
#include "StretchLookAndFeel.h"

#include <cmath>

namespace stretchit
{
SpectrumView::SpectrumView(const SpectrumFeed& feedToUse)
    : feed(feedToUse)
{
    setOpaque(true);
    setInterceptsMouseClicks(false, false);
}

void SpectrumView::startUpdates()
{
    startTimerHz(60);
}

SpectrumView::~SpectrumView()
{
    stopTimer();
}

void SpectrumView::setShowPeakMarkers(bool shouldShow)
{
    if (showPeakMarkers == shouldShow)
        return;
    showPeakMarkers = shouldShow;
    repaint();
}

void SpectrumView::resized()
{
    repaint();
}

void SpectrumView::timerCallback()
{
    const int window = feed.windowSize() > 0 ? feed.windowSize() : 8192;
    const int wanted = juce::jlimit(1, kMaxBins, window / 2);
    std::fill(magnitudes, magnitudes + kMaxBins, 0.0f);
    feed.copySpectrum(magnitudes, wanted);
    binCount = wanted;

    peakHz[0] = peakHz[1] = peakHz[2] = 0.0f;
    feed.copyPeakHz(peakHz, 3);

    ++frames;
    repaint();
}

float SpectrumView::frequencyToX(float hz, juce::Rectangle<float> plot) const
{
    const double rate = feed.sampleRate() > 0.0 ? feed.sampleRate() : 48000.0;
    const float minHz = 20.0f;
    const float maxHz = juce::jmax(minHz + 1.0f, static_cast<float>(rate * 0.5));
    const float clamped = juce::jlimit(minHz, maxHz, hz);
    const float t = std::log(clamped / minHz) / std::log(maxHz / minHz);
    return plot.getX() + t * plot.getWidth();
}

void SpectrumView::paint(juce::Graphics& g)
{
    g.fillAll(StretchLookAndFeel::well);

    auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(StretchLookAndFeel::line);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    auto plot = bounds.reduced(12.0f, 10.0f);
    plot.removeFromBottom(14.0f);

    const double rate = feed.sampleRate() > 0.0 ? feed.sampleRate() : 48000.0;
    const int window = feed.windowSize() > 0 ? feed.windowSize() : 8192;
    const float binHz = static_cast<float>(rate / static_cast<double>(window));

    g.setColour(StretchLookAndFeel::line.withAlpha(0.7f));
    const float ticks[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    for (float hz : ticks)
    {
        if (hz >= static_cast<float>(rate * 0.5))
            continue;
        const float x = frequencyToX(hz, plot);
        g.setColour(StretchLookAndFeel::line.withAlpha(0.55f));
        g.drawVerticalLine(juce::roundToInt(x), plot.getY(), plot.getBottom());
        g.setColour(StretchLookAndFeel::muted);
        const juce::String label = hz >= 1000.0f ? juce::String(hz / 1000.0f, hz >= 10000.0f ? 0 : 0) + "k"
                                                 : juce::String(juce::roundToInt(hz));
        g.drawText(label, juce::Rectangle<float>(x - 16.0f, plot.getBottom() + 1.0f, 32.0f, 13.0f),
                   juce::Justification::centred, false);
    }

    float peak = 1.0e-6f;
    for (int i = 0; i < binCount; ++i)
        peak = juce::jmax(peak, magnitudes[i]);

    const int columns = juce::jmax(1, juce::roundToInt(plot.getWidth()));
    juce::Path trace;
    juce::Path fill;
    bool started = false;

    for (int column = 0; column < columns; ++column)
    {
        const float x = plot.getX() + static_cast<float>(column);
        const float t0 = static_cast<float>(column) / static_cast<float>(columns);
        const float t1 = static_cast<float>(column + 1) / static_cast<float>(columns);
        const float minHz = 20.0f;
        const float maxHz = juce::jmax(minHz + 1.0f, static_cast<float>(rate * 0.5));
        const float hz0 = minHz * std::pow(maxHz / minHz, t0);
        const float hz1 = minHz * std::pow(maxHz / minHz, t1);
        int bin0 = juce::jlimit(0, juce::jmax(0, binCount - 1), juce::roundToInt(hz0 / juce::jmax(binHz, 1.0e-6f)));
        int bin1 = juce::jlimit(bin0, juce::jmax(0, binCount - 1), juce::roundToInt(hz1 / juce::jmax(binHz, 1.0e-6f)));

        float mag = 0.0f;
        for (int bin = bin0; bin <= bin1; ++bin)
            mag = juce::jmax(mag, magnitudes[bin]);

        const float db = 20.0f * std::log10(juce::jmax(mag, 1.0e-9f) / peak);
        const float amount = juce::jlimit(0.0f, 1.0f, (db + 72.0f) / 72.0f);
        const float y = plot.getBottom() - amount * plot.getHeight();

        if (!started)
        {
            trace.startNewSubPath(x, y);
            fill.startNewSubPath(x, plot.getBottom());
            fill.lineTo(x, y);
            started = true;
        }
        else
        {
            trace.lineTo(x, y);
            fill.lineTo(x, y);
        }
    }

    if (started)
    {
        fill.lineTo(plot.getRight(), plot.getBottom());
        fill.closeSubPath();
        juce::ColourGradient gradient(StretchLookAndFeel::amber.withAlpha(0.82f), 0.0f, plot.getY(),
                                      StretchLookAndFeel::teal.withAlpha(0.08f), 0.0f, plot.getBottom(), false);
        g.setGradientFill(gradient);
        g.fillPath(fill);
        g.setColour(StretchLookAndFeel::ink);
        g.strokePath(trace, juce::PathStrokeType(1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    if (showPeakMarkers)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (peakHz[i] <= 0.0f)
                continue;
            const float x = frequencyToX(peakHz[i], plot);
            g.setColour(StretchLookAndFeel::amber.withAlpha(0.9f));
            const float dash[] = { 3.0f, 3.0f };
            g.drawDashedLine({ x, plot.getY(), x, plot.getBottom() }, dash, 2, 1.2f);
            g.setFont(juce::Font(juce::FontOptions(11.0f)));
            g.drawText(juce::String(juce::roundToInt(peakHz[i])) + " Hz",
                       juce::Rectangle<float>(x + 4.0f, plot.getY() + static_cast<float>(i) * 13.0f, 64.0f, 13.0f),
                       juce::Justification::centredLeft, false);
        }
    }

    g.setColour(StretchLookAndFeel::muted);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("post-module", bounds.reduced(10.0f, 6.0f).removeFromTop(14.0f), juce::Justification::topRight, false);
}
} // namespace stretchit
