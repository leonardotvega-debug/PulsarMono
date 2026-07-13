#pragma once
#include <JuceHeader.h>
#include "../DSP/ADSR.h"
#include "GlowKnobLookAndFeel.h"

namespace pulsar
{
// Glowing ADSR shape preview. Redraws instantly whenever any of the four
// (or six, incl. curve amount) envelope knobs move.
class EnvelopeDisplay : public juce::Component
{
public:
    EnvelopeDisplay (juce::Colour glow) : glowColour (glow) {}

    void setParams (const ADSR::Params& p) { params = p; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (SectionColour::Panel);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

        auto plot = bounds.reduced (8.0f);
        std::vector<juce::Point<float>> pts;
        ADSR::buildPreviewShape (params, pts, 128);

        juce::Path p;
        for (size_t i = 0; i < pts.size(); ++i)
        {
            float x = plot.getX() + pts[i].x * plot.getWidth();
            float y = plot.getBottom() - pts[i].y * plot.getHeight();
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }

        juce::Path fill = p;
        fill.lineTo (plot.getRight(), plot.getBottom());
        fill.lineTo (plot.getX(), plot.getBottom());
        fill.closeSubPath();
        g.setColour (glowColour.withAlpha (0.12f));
        g.fillPath (fill);

        g.setColour (glowColour.withAlpha (0.3f));
        g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (glowColour);
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    ADSR::Params params;
    juce::Colour glowColour;
};
}
