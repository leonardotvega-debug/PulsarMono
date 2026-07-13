#include "GlowKnobLookAndFeel.h"

namespace pulsar
{
GlowKnobLookAndFeel::GlowKnobLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
    setColour (juce::ComboBox::backgroundColourId, SectionColour::Panel);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha (0.15f));
}

juce::Colour GlowKnobLookAndFeel::colourFor (juce::Component& c, juce::Colour fallback) const
{
    if (c.getProperties().contains ("sectionColour"))
        return juce::Colour ((juce::uint32) (int) c.getProperties()["sectionColour"]);
    return fallback;
}

void GlowKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                             juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    auto colour = colourFor (slider, SectionColour::Osc);
    auto centre = bounds.getCentre();
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // --- Soft outer bloom glow (several translucent expanding rings) ---
    for (int i = 5; i >= 1; --i)
    {
        float glowAlpha = 0.05f * sliderPos + 0.015f;
        g.setColour (colour.withAlpha (glowAlpha * (float) i * 0.35f));
        g.fillEllipse (bounds.expanded ((float) i * 2.2f));
    }

    // --- Recessed dark knob body ---
    auto bodyBounds = bounds.reduced (radius * 0.18f);
    juce::ColourGradient bodyGrad (juce::Colour (0xff23252f), centre.x, bodyBounds.getY(),
                                    juce::Colour (0xff0d0e13), centre.x, bodyBounds.getBottom(), false);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (bodyBounds);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (bodyBounds, 1.2f);

    // --- Background track arc (dim) ---
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius * 0.92f, radius * 0.92f, 0.0f,
                          rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.strokePath (track, juce::PathStrokeType (radius * 0.14f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // --- Glowing value arc ---
    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius * 0.92f, radius * 0.92f, 0.0f,
                             rotaryStartAngle, angle, true);
    g.setColour (colour.withAlpha (0.35f));
    g.strokePath (valueArc, juce::PathStrokeType (radius * 0.26f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (colour);
    g.strokePath (valueArc, juce::PathStrokeType (radius * 0.14f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // --- Indicator needle with glowing tip dot ---
    juce::Path needle;
    float needleLen = radius * 0.7f;
    needle.startNewSubPath (centre);
    needle.lineTo (centre.getPointOnCircumference (needleLen, angle));
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.strokePath (needle, juce::PathStrokeType (radius * 0.07f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto tip = centre.getPointOnCircumference (needleLen, angle);
    g.setColour (colour.withAlpha (0.5f));
    g.fillEllipse (juce::Rectangle<float> (radius * 0.28f, radius * 0.28f).withCentre (tip));
    g.setColour (juce::Colours::white);
    g.fillEllipse (juce::Rectangle<float> (radius * 0.14f, radius * 0.14f).withCentre (tip));

    // Center cap
    g.setColour (juce::Colour (0xff0a0a0e));
    g.fillEllipse (juce::Rectangle<float> (radius * 0.3f, radius * 0.3f).withCentre (centre));
    g.setColour (colour.withAlpha (0.6f));
    g.drawEllipse (juce::Rectangle<float> (radius * 0.3f, radius * 0.3f).withCentre (centre), 1.0f);

    juce::ignoreUnused (height, width);
}

juce::Label* GlowKnobLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.85f));
    l->setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    return l;
}

void GlowKnobLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.setColour (label.findColour (juce::Label::textColourId));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)).withExtraKerningFactor (0.05f));
    g.drawFittedText (label.getText().toUpperCase(), label.getLocalBounds(), juce::Justification::centred, 1);
}

void GlowKnobLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                                 bool isHighlighted, bool isDown)
{
    auto colour = colourFor (button, SectionColour::FX);
    auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
    float glow = isDown ? 1.0f : (isHighlighted ? 0.6f : 0.35f);

    for (int i = 4; i >= 1; --i)
    {
        g.setColour (colour.withAlpha (0.05f * glow * (float) i));
        g.fillRoundedRectangle (bounds.expanded ((float) i * 2.0f), 8.0f);
    }

    juce::ColourGradient grad (colour.withAlpha (0.9f * glow), bounds.getTopLeft(),
                                colour.darker (1.2f).withAlpha (0.9f * glow), bounds.getBottomRight(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawRoundedRectangle (bounds, 8.0f, 1.2f);
}

void GlowKnobLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                             bool isHighlighted, bool isDown)
{
    auto colour = colourFor (button, SectionColour::Voice);
    auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
    bool on = button.getToggleState();
    float glow = on ? 1.0f : (isHighlighted ? 0.4f : 0.15f);

    for (int i = 3; i >= 1; --i)
    {
        g.setColour (colour.withAlpha (0.06f * glow * (float) i));
        g.fillRoundedRectangle (bounds.expanded ((float) i * 1.6f), 6.0f);
    }

    g.setColour (on ? colour.withAlpha (0.85f) : juce::Colour (0xff1c1e28));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.6f : 0.2f));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

    g.setColour (on ? juce::Colours::black.withAlpha (0.85f) : juce::Colours::white.withAlpha (0.6f));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawFittedText (button.getButtonText(), bounds.toNearestInt(), juce::Justification::centred, 1);

    juce::ignoreUnused (isDown);
}
}
