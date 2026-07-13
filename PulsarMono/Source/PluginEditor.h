#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/GlowKnobLookAndFeel.h"
#include "UI/WaveformDisplay.h"
#include "UI/FilterCurveDisplay.h"
#include "UI/EnvelopeDisplay.h"

namespace pulsar
{
using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

// One glowing knob + its label, bundled together for layout convenience.
struct KnobUnit : public juce::Component
{
    KnobUnit (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID,
               const juce::String& labelText, juce::Colour colour)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 16);
        GlowKnobLookAndFeel::setSectionColour (slider, colour);
        addAndMakeVisible (slider);

        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (label);

        attachment = std::make_unique<SliderAttachment> (apvts, paramID, slider);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        label.setBounds (b.removeFromBottom (14));
        slider.setBounds (b);
    }

    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<SliderAttachment> attachment;
};

// A titled panel with a colored header strip - the visual "section" grouping.
struct SectionPanel : public juce::Component
{
    SectionPanel (const juce::String& title, juce::Colour colour) : titleText (title), sectionColour (colour) {}

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (SectionColour::Panel);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (sectionColour.withAlpha (0.5f));
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.2f);

        auto header = b.removeFromTop (20.0f);
        g.setColour (sectionColour);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)).withExtraKerningFactor (0.08f));
        g.drawFittedText (titleText.toUpperCase(), header.reduced (8.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 1);
    }

    juce::String titleText;
    juce::Colour sectionColour;
};

class PulsarMonoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PulsarMonoEditor (PulsarMonoProcessor&);
    ~PulsarMonoEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    std::unique_ptr<KnobUnit> makeKnob (juce::Component& parent, const juce::String& id, const juce::String& label, juce::Colour colour);

    PulsarMonoProcessor& processor;
    GlowKnobLookAndFeel laf;

    SectionPanel voicePanel   { "Voice / Glide", SectionColour::Voice };
    SectionPanel oscPanel     { "Oscillators", SectionColour::Osc };
    SectionPanel filterPanel  { "Filter", SectionColour::Filter };
    SectionPanel ampEnvPanel  { "Amp Envelope", SectionColour::EnvAmp };
    SectionPanel filtEnvPanel { "Filter Envelope", SectionColour::EnvFilt };
    SectionPanel lfoPanel     { "LFOs", SectionColour::LFO };
    SectionPanel fxPanel      { "Effects", SectionColour::FX };

    juce::ComboBox voiceModeBox, glideModeBox, osc1ShapeBox, osc2ShapeBox, filterTypeBox, filterSlopeBox, lfo1ShapeBox, lfo2ShapeBox, presetBox;
    std::unique_ptr<ComboAttachment> voiceModeAtt, glideModeAtt, osc1ShapeAtt, osc2ShapeAtt, filterTypeAtt, filterSlopeAtt, lfo1ShapeAtt, lfo2ShapeAtt;

    juce::OwnedArray<KnobUnit> knobs;

    WaveformDisplay osc1Display { SectionColour::Osc }, osc2Display { SectionColour::Osc };
    FilterCurveDisplay filterDisplay;
    EnvelopeDisplay ampEnvDisplay { SectionColour::EnvAmp }, filtEnvDisplay { SectionColour::EnvFilt };

    juce::TextButton klaxonButton { "KLAXON" };

    juce::Label titleLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PulsarMonoEditor)
};
}
