#pragma once
#include <JuceHeader.h>
#include "../DSP/MultiModeFilter.h"
#include "GlowKnobLookAndFeel.h"

namespace pulsar
{
// Glowing frequency-response curve (20Hz-20kHz, log x-axis) that redraws as
// the user turns the cutoff/resonance/type knobs. A vertical marker line
// shows the current cutoff position.
class FilterCurveDisplay : public juce::Component
{
public:
    void setParams (FilterType t, float cutoffHz, float resonance01)
    {
        type = t; cutoff = cutoffHz; resonance = resonance01;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (SectionColour::Panel);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

        auto plot = bounds.reduced (8.0f);

        // grid lines at 100Hz, 1kHz, 10kHz
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (float f : { 100.0f, 1000.0f, 10000.0f })
        {
            float t = std::log (f / 20.0f) / std::log (1000.0f);
            float x = plot.getX() + plot.getWidth() * t;
            g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        }

        MultiModeFilter tmp;
        tmp.setSampleRate (44100.0);
        tmp.setType (type);
        constexpr int N = 150;
        float mags[N];
        tmp.computeResponseCurve (mags, N, cutoff, resonance);

        juce::Path p;
        for (int i = 0; i < N; ++i)
        {
            float x = plot.getX() + plot.getWidth() * (float) i / (float) (N - 1);
            float y = plot.getBottom() - juce::jlimit (0.0f, 1.3f, mags[i]) * plot.getHeight() * 0.85f;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }

        auto colour = SectionColour::Filter;
        juce::Path fill = p;
        fill.lineTo (plot.getRight(), plot.getBottom());
        fill.lineTo (plot.getX(), plot.getBottom());
        fill.closeSubPath();
        g.setColour (colour.withAlpha (0.12f));
        g.fillPath (fill);

        g.setColour (colour.withAlpha (0.3f));
        g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // cutoff marker line
        float t = std::log (juce::jmax (20.0f, cutoff) / 20.0f) / std::log (1000.0f);
        float mx = plot.getX() + plot.getWidth() * juce::jlimit (0.0f, 1.0f, t);
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawVerticalLine ((int) mx, plot.getY(), plot.getBottom());
    }

private:
    FilterType type = FilterType::LowPass;
    float cutoff = 1000.0f, resonance = 0.3f;
};
}
