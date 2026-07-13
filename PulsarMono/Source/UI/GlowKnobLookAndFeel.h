#pragma once
#include <JuceHeader.h>

namespace pulsar
{
// Section color coding used throughout the UI (Nexus-style: every module gets
// its own hue so the panel reads instantly without labels).
namespace SectionColour
{
    static const juce::Colour Voice    { 0xff35d0ff }; // cyan   - voice/glide
    static const juce::Colour Osc      { 0xffff5ec4 }; // pink   - oscillators
    static const juce::Colour Filter   { 0xff7dff5e }; // green  - filter
    static const juce::Colour EnvAmp   { 0xffffc23e }; // amber  - amp envelope
    static const juce::Colour EnvFilt  { 0xffff8a3e }; // orange - filter envelope
    static const juce::Colour LFO      { 0xffb98bff }; // violet - LFOs
    static const juce::Colour FX       { 0xff3effc0 }; // teal   - effects
    static const juce::Colour Klaxon   { 0xffff3b3b }; // red    - fun button
    static const juce::Colour Background { 0xff11121a };
    static const juce::Colour Panel      { 0xff181a24 };
}

// A fully custom-painted rotary knob: dark recessed body, a glowing arc that
// fills proportionally to value, a soft outer bloom glow in the section
// colour, and a bright indicator line/dot. No native OS slider look anywhere.
class GlowKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GlowKnobLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle,
                            float rotaryEndAngle, juce::Slider&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                            bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    // Assign a section colour to a slider/button via Component::getProperties() so
    // the LookAndFeel knows which glow colour to paint. Key: "sectionColour" (uint32 ARGB).
    static void setSectionColour (juce::Component& c, juce::Colour colour)
    {
        c.getProperties().set ("sectionColour", (int) colour.getARGB());
    }

private:
    juce::Colour colourFor (juce::Component& c, juce::Colour fallback) const;
};
}
