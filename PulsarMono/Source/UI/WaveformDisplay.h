#pragma once
#include <JuceHeader.h>
#include "../DSP/Oscillator.h"
#include "GlowKnobLookAndFeel.h"

namespace pulsar
{
// Small glowing oscilloscope-style panel that redraws the current waveform
// shape whenever the oscillator's wave-select or PWM knob changes. Driven by
// a juce::Timer at ~30fps so PWM animation reads as "live".
class WaveformDisplay : public juce::Component, private juce::Timer
{
public:
    WaveformDisplay (juce::Colour glow) : glowColour (glow) { startTimerHz (30); }

    void setShape (WaveShape s) { shape = s; }
    void setPulseWidth (float pw) { pulseWidth = pw; }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (SectionColour::Panel);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

        BlepOscillator preview;
        constexpr int N = 200;
        float buf[N];
        preview.setShape (shape);
        preview.renderPreviewCycle (buf, N, pulseWidth);

        juce::Path p;
        auto plot = bounds.reduced (8.0f);
        for (int i = 0; i < N; ++i)
        {
            float x = plot.getX() + plot.getWidth() * (float) i / (float) (N - 1);
            float y = plot.getCentreY() - buf[i] * plot.getHeight() * 0.42f;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }

        g.setColour (glowColour.withAlpha (0.25f));
        g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (glowColour);
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    void timerCallback() override { repaint(); }

    WaveShape shape = WaveShape::Saw;
    float pulseWidth = 0.5f;
    juce::Colour glowColour;
};
}
