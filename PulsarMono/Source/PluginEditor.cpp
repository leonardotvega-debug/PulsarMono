#include "PluginEditor.h"

namespace pulsar
{
std::unique_ptr<KnobUnit> PulsarMonoEditor::makeKnob (juce::Component& parent, const juce::String& id,
                                                       const juce::String& label, juce::Colour colour)
{
    auto k = std::make_unique<KnobUnit> (processor.apvts, id, label, colour);
    parent.addAndMakeVisible (*k);
    return k;
}

PulsarMonoEditor::PulsarMonoEditor (PulsarMonoProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setSize (1180, 780);

    titleLabel.setText ("PULSAR MONO  //  Hitclub DSP", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (titleLabel);

    addAndMakeVisible (voicePanel); addAndMakeVisible (oscPanel); addAndMakeVisible (filterPanel);
    addAndMakeVisible (ampEnvPanel); addAndMakeVisible (filtEnvPanel); addAndMakeVisible (lfoPanel);
    addAndMakeVisible (fxPanel);

    // --- Preset selector ---
    for (auto& preset : getFactoryPresets())
        presetBox.addItem (preset.name + "  [" + preset.category + "]", presetBox.getNumItems() + 1);
    presetBox.setSelectedItemIndex (0, juce::dontSendNotification);
    presetBox.onChange = [this] { processor.setCurrentProgram (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    // --- Voice section ---
    voiceModeBox.addItemList ({ "Mono", "Legato", "Poly" }, 1);
    glideModeBox.addItemList ({ "Always", "Legato Only" }, 1);
    voicePanel.addAndMakeVisible (voiceModeBox);
    voicePanel.addAndMakeVisible (glideModeBox);
    voiceModeAtt = std::make_unique<ComboAttachment> (processor.apvts, "voiceMode", voiceModeBox);
    glideModeAtt = std::make_unique<ComboAttachment> (processor.apvts, "glideMode", glideModeBox);
    knobs.add (makeKnob (voicePanel, "glideMs", "Glide", SectionColour::Voice).release());

    // --- Oscillator section ---
    osc1ShapeBox.addItemList ({ "Saw", "Square", "Triangle", "Sine", "PWM" }, 1);
    osc2ShapeBox.addItemList ({ "Saw", "Square", "Triangle", "Sine", "PWM" }, 1);
    oscPanel.addAndMakeVisible (osc1ShapeBox); oscPanel.addAndMakeVisible (osc2ShapeBox);
    osc1ShapeAtt = std::make_unique<ComboAttachment> (processor.apvts, "osc1Shape", osc1ShapeBox);
    osc2ShapeAtt = std::make_unique<ComboAttachment> (processor.apvts, "osc2Shape", osc2ShapeBox);
    oscPanel.addAndMakeVisible (osc1Display); oscPanel.addAndMakeVisible (osc2Display);

    for (auto& idLbl : std::vector<std::pair<juce::String, juce::String>> {
            { "osc1Coarse", "O1 Coarse" }, { "osc1Fine", "O1 Fine" }, { "osc1Level", "O1 Level" },
            { "osc2Coarse", "O2 Coarse" }, { "osc2Fine", "O2 Fine" }, { "osc2Level", "O2 Level" },
            { "pwm", "PWM" }, { "subLevel", "Sub Lvl" }, { "subOctave", "Sub Oct" },
            { "noiseLevel", "Noise" }, { "unisonVoices", "Unison" }, { "unisonDetune", "Detune" } })
        knobs.add (makeKnob (oscPanel, idLbl.first, idLbl.second, SectionColour::Osc).release());

    // --- Filter section ---
    filterTypeBox.addItemList ({ "Low Pass", "High Pass", "Band Pass", "Notch" }, 1);
    filterSlopeBox.addItemList ({ "12 dB", "24 dB" }, 1);
    filterPanel.addAndMakeVisible (filterTypeBox); filterPanel.addAndMakeVisible (filterSlopeBox);
    filterTypeAtt = std::make_unique<ComboAttachment> (processor.apvts, "filterType", filterTypeBox);
    filterSlopeAtt = std::make_unique<ComboAttachment> (processor.apvts, "filterSlope", filterSlopeBox);
    filterPanel.addAndMakeVisible (filterDisplay);
    for (auto& idLbl : std::vector<std::pair<juce::String, juce::String>> {
            { "cutoff", "Cutoff" }, { "resonance", "Reso" }, { "drive", "Drive" },
            { "keyTrack", "Key Trk" }, { "filterEnvAmt", "Env Amt" } })
        knobs.add (makeKnob (filterPanel, idLbl.first, idLbl.second, SectionColour::Filter).release());

    // --- Amp envelope ---
    ampEnvPanel.addAndMakeVisible (ampEnvDisplay);
    for (auto& idLbl : std::vector<std::pair<juce::String, juce::String>> {
            { "ampA", "Attack" }, { "ampD", "Decay" }, { "ampS", "Sustain" }, { "ampR", "Release" } })
        knobs.add (makeKnob (ampEnvPanel, idLbl.first, idLbl.second, SectionColour::EnvAmp).release());

    // --- Filter envelope ---
    filtEnvPanel.addAndMakeVisible (filtEnvDisplay);
    for (auto& idLbl : std::vector<std::pair<juce::String, juce::String>> {
            { "filtA", "Attack" }, { "filtD", "Decay" }, { "filtS", "Sustain" }, { "filtR", "Release" } })
        knobs.add (makeKnob (filtEnvPanel, idLbl.first, idLbl.second, SectionColour::EnvFilt).release());

    // --- LFOs ---
    lfo1ShapeBox.addItemList ({ "Sine", "Triangle", "Square", "Saw", "S&H" }, 1);
    lfo2ShapeBox.addItemList ({ "Sine", "Triangle", "Square", "Saw", "S&H" }, 1);
    lfoPanel.addAndMakeVisible (lfo1ShapeBox); lfoPanel.addAndMakeVisible (lfo2ShapeBox);
    lfo1ShapeAtt = std::make_unique<ComboAttachment> (processor.apvts, "lfo1Shape", lfo1ShapeBox);
    lfo2ShapeAtt = std::make_unique<ComboAttachment> (processor.apvts, "lfo2Shape", lfo2ShapeBox);
    for (auto& idLbl : std::vector<std::pair<juce::String, juce::String>> {
            { "lfo1Rate", "LFO1 Rate" }, { "lfo1ToPitch", "1>Pitch" }, { "lfo1ToFilter", "1>Filt" }, { "lfo1ToPWM", "1>PWM" },
            { "lfo2Rate", "LFO2 Rate" }, { "lfo2ToPitch", "2>Pitch" }, { "lfo2ToFilter", "2>Filt" }, { "lfo2ToPWM", "2>PWM" } })
        knobs.add (makeKnob (lfoPanel, idLbl.first, idLbl.second, SectionColour::LFO).release());

    // --- FX chain ---
    for (auto& idLbl : std::vector<std::pair<juce::String, juce::String>> {
            { "crushBits", "Bits" }, { "crushSR", "SR Reduce" }, { "crushAsym", "Asymm" }, { "crushDrive", "Crush Drv" },
            { "crushTone", "Tone" }, { "crushMix", "Crush Mix" },
            { "chorusRate", "Cho Rate" }, { "chorusDepth", "Cho Depth" }, { "chorusMix", "Cho Mix" },
            { "delayTime", "Dly Time" }, { "delayFeedback", "Dly Fbk" }, { "delayMix", "Dly Mix" },
            { "reverbSize", "Rev Size" }, { "reverbMix", "Rev Mix" }, { "masterGain", "Master" } })
        knobs.add (makeKnob (fxPanel, idLbl.first, idLbl.second, SectionColour::FX).release());

    // --- KLAXON fun button ---
    GlowKnobLookAndFeel::setSectionColour (klaxonButton, SectionColour::Klaxon);
    klaxonButton.setClickingTogglesState (false);
    klaxonButton.onClick = [this] { processor.fireKlaxon(); };
    addAndMakeVisible (klaxonButton);

    startTimerHz (30);
}

PulsarMonoEditor::~PulsarMonoEditor() { setLookAndFeel (nullptr); }

void PulsarMonoEditor::paint (juce::Graphics& g)
{
    g.fillAll (SectionColour::Background);

    juce::ColourGradient bg (SectionColour::Background.brighter (0.05f), 0, 0,
                              SectionColour::Background.darker (0.3f), (float) getWidth(), (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillRect (getLocalBounds());
}

void PulsarMonoEditor::resized()
{
    auto r = getLocalBounds().reduced (12);

    auto topRow = r.removeFromTop (30);
    titleLabel.setBounds (topRow.removeFromLeft (400));
    presetBox.setBounds (topRow.removeFromRight (280));

    r.removeFromTop (8);

    auto klaxonArea = r.removeFromRight (120);
    klaxonButton.setBounds (klaxonArea.removeFromTop (90).reduced (4));

    // Left column: Voice + LFOs stacked
    auto leftCol = r.removeFromLeft (200);
    voicePanel.setBounds (leftCol.removeFromTop (170));
    leftCol.removeFromTop (8);
    lfoPanel.setBounds (leftCol);

    r.removeFromLeft (8);

    // Middle: Oscillators (top), Filter (mid), Envelopes (bottom row)
    auto midCol = r.removeFromLeft (560);
    oscPanel.setBounds (midCol.removeFromTop (260));
    midCol.removeFromTop (8);
    filterPanel.setBounds (midCol.removeFromTop (180));
    midCol.removeFromTop (8);
    auto envRow = midCol;
    ampEnvPanel.setBounds (envRow.removeFromLeft (envRow.getWidth() / 2 - 4));
    envRow.removeFromLeft (8);
    filtEnvPanel.setBounds (envRow);

    r.removeFromLeft (8);

    // Right: FX chain
    fxPanel.setBounds (r);

    // --- Inner layouts ---
    { auto b = voicePanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      voiceModeBox.setBounds (b.removeFromTop (26)); b.removeFromTop (6);
      glideModeBox.setBounds (b.removeFromTop (26)); b.removeFromTop (6);
      if (! knobs.isEmpty()) knobs[0]->setBounds (b.removeFromTop (90)); }

    { auto b = oscPanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      auto shapeRow = b.removeFromTop (24);
      osc1ShapeBox.setBounds (shapeRow.removeFromLeft (b.getWidth() / 2 - 4));
      shapeRow.removeFromLeft (8);
      osc2ShapeBox.setBounds (shapeRow);
      b.removeFromTop (6);
      auto dispRow = b.removeFromTop (56);
      osc1Display.setBounds (dispRow.removeFromLeft (b.getWidth() / 2 - 4));
      dispRow.removeFromLeft (8);
      osc2Display.setBounds (dispRow);
      b.removeFromTop (8);
      juce::Grid grid; using Track = juce::Grid::TrackInfo;
      grid.templateRows = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      grid.templateColumns = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)),
                                Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      for (int i = 1; i <= 12 && i < knobs.size(); ++i) grid.items.add (juce::GridItem (*knobs[(size_t) i]));
      grid.performLayout (b); }

    { auto b = filterPanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      auto typeRow = b.removeFromTop (24);
      filterTypeBox.setBounds (typeRow.removeFromLeft (b.getWidth() / 2 - 4));
      typeRow.removeFromLeft (8);
      filterSlopeBox.setBounds (typeRow);
      b.removeFromTop (6);
      filterDisplay.setBounds (b.removeFromTop (50));
      b.removeFromTop (6);
      juce::Grid grid; using Track = juce::Grid::TrackInfo;
      grid.templateRows = { Track (juce::Grid::Fr (1)) };
      grid.templateColumns = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)),
                                Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      for (int i = 13; i <= 17 && i < knobs.size(); ++i) grid.items.add (juce::GridItem (*knobs[(size_t) i]));
      grid.performLayout (b); }

    { auto b = ampEnvPanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      ampEnvDisplay.setBounds (b.removeFromTop (50)); b.removeFromTop (6);
      juce::Grid grid; using Track = juce::Grid::TrackInfo;
      grid.templateRows = { Track (juce::Grid::Fr (1)) };
      grid.templateColumns = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      for (int i = 18; i <= 21 && i < knobs.size(); ++i) grid.items.add (juce::GridItem (*knobs[(size_t) i]));
      grid.performLayout (b); }

    { auto b = filtEnvPanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      filtEnvDisplay.setBounds (b.removeFromTop (50)); b.removeFromTop (6);
      juce::Grid grid; using Track = juce::Grid::TrackInfo;
      grid.templateRows = { Track (juce::Grid::Fr (1)) };
      grid.templateColumns = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      for (int i = 22; i <= 25 && i < knobs.size(); ++i) grid.items.add (juce::GridItem (*knobs[(size_t) i]));
      grid.performLayout (b); }

    { auto b = lfoPanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      lfo1ShapeBox.setBounds (b.removeFromTop (24)); b.removeFromTop (6);
      lfo2ShapeBox.setBounds (b.removeFromTop (24)); b.removeFromTop (6);
      juce::Grid grid; using Track = juce::Grid::TrackInfo;
      grid.templateRows = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      grid.templateColumns = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      for (int i = 26; i <= 33 && i < knobs.size(); ++i) grid.items.add (juce::GridItem (*knobs[(size_t) i]));
      grid.performLayout (b); }

    { auto b = fxPanel.getLocalBounds().reduced (10); b.removeFromTop (20);
      juce::Grid grid; using Track = juce::Grid::TrackInfo;
      grid.templateRows = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      grid.templateColumns = { Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)), Track (juce::Grid::Fr (1)) };
      for (int i = 34; i < knobs.size(); ++i) grid.items.add (juce::GridItem (*knobs[(size_t) i]));
      grid.performLayout (b); }
}

void PulsarMonoEditor::timerCallback()
{
    const auto& vp = processor.getVoiceParamsForDisplay();
    osc1Display.setShape (vp.osc1Shape); osc1Display.setPulseWidth (vp.pwmAmount);
    osc2Display.setShape (vp.osc2Shape); osc2Display.setPulseWidth (vp.pwmAmount);
    filterDisplay.setParams (vp.filterType, vp.filterCutoffHz, vp.filterResonance);
    ampEnvDisplay.setParams (vp.ampEnv);
    filtEnvDisplay.setParams (vp.filterEnv);

    bool klaxonActive = processor.getVoiceParamsForDisplay().masterGain >= 0.0f; // always enabled visual pulse handled in LAF via toggle state proxy
    juce::ignoreUnused (klaxonActive);
}
}
