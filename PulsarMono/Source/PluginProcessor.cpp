#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace pulsar
{
using APF  = juce::AudioParameterFloat;
using APC  = juce::AudioParameterChoice;
using APB  = juce::AudioParameterBool;
namespace Range = juce::NormalisableRange<float>;

static juce::StringArray waveChoices { "Saw", "Square", "Triangle", "Sine", "PWM" };
static juce::StringArray filterTypeChoices { "Low Pass", "High Pass", "Band Pass", "Notch" };
static juce::StringArray filterSlopeChoices { "12 dB", "24 dB" };
static juce::StringArray voiceModeChoices { "Mono", "Legato", "Poly" };
static juce::StringArray glideModeChoices { "Always", "Legato Only" };
static juce::StringArray lfoShapeChoices { "Sine", "Triangle", "Square", "Saw", "Sample & Hold" };

PulsarMonoProcessor::PulsarMonoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PulsarMonoProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto lin = [] (float lo, float hi, float step = 0.0f) { return juce::NormalisableRange<float> (lo, hi, step); };

    // Voice
    p.push_back (std::make_unique<APC> ("voiceMode", "Voice Mode", voiceModeChoices, 1));
    p.push_back (std::make_unique<APC> ("glideMode", "Glide Mode", glideModeChoices, 1));
    p.push_back (std::make_unique<APF> ("glideMs", "Glide Time", lin (0.0f, 2000.0f), 60.0f));

    // Osc 1 / 2
    p.push_back (std::make_unique<APC> ("osc1Shape", "Osc 1 Shape", waveChoices, 0));
    p.push_back (std::make_unique<APC> ("osc2Shape", "Osc 2 Shape", waveChoices, 0));
    p.push_back (std::make_unique<APF> ("osc1Coarse", "Osc 1 Coarse", lin (-24.0f, 24.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("osc2Coarse", "Osc 2 Coarse", lin (-24.0f, 24.0f, 1.0f), -12.0f));
    p.push_back (std::make_unique<APF> ("osc1Fine", "Osc 1 Fine", lin (-50.0f, 50.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("osc2Fine", "Osc 2 Fine", lin (-50.0f, 50.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("osc1Level", "Osc 1 Level", lin (0.0f, 1.0f), 0.8f));
    p.push_back (std::make_unique<APF> ("osc2Level", "Osc 2 Level", lin (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<APF> ("pwm", "PWM Width", lin (0.02f, 0.98f), 0.5f));
    p.push_back (std::make_unique<APF> ("subLevel", "Sub Level", lin (0.0f, 1.0f), 0.4f));
    p.push_back (std::make_unique<APF> ("subOctave", "Sub Octave", lin (-2.0f, -1.0f, 1.0f), -1.0f));
    p.push_back (std::make_unique<APF> ("noiseLevel", "Noise Level", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("unisonVoices", "Unison Voices", lin (1.0f, 7.0f, 1.0f), 1.0f));
    p.push_back (std::make_unique<APF> ("unisonDetune", "Unison Detune", lin (0.0f, 50.0f), 12.0f));

    // Filter
    p.push_back (std::make_unique<APC> ("filterType", "Filter Type", filterTypeChoices, 0));
    p.push_back (std::make_unique<APC> ("filterSlope", "Filter Slope", filterSlopeChoices, 1));
    p.push_back (std::make_unique<APF> ("cutoff", "Cutoff", juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f), 2000.0f));
    p.push_back (std::make_unique<APF> ("resonance", "Resonance", lin (0.0f, 1.0f), 0.3f));
    p.push_back (std::make_unique<APF> ("drive", "Drive", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("keyTrack", "Key Track", lin (0.0f, 1.0f), 0.3f));
    p.push_back (std::make_unique<APF> ("filterEnvAmt", "Filter Env Amount", lin (-1.0f, 1.0f), 0.5f));

    // Amp Envelope
    p.push_back (std::make_unique<APF> ("ampA", "Amp Attack", juce::NormalisableRange<float> (1.0f, 5000.0f, 1.0f, 0.3f), 5.0f));
    p.push_back (std::make_unique<APF> ("ampD", "Amp Decay", juce::NormalisableRange<float> (1.0f, 5000.0f, 1.0f, 0.3f), 150.0f));
    p.push_back (std::make_unique<APF> ("ampS", "Amp Sustain", lin (0.0f, 1.0f), 0.7f));
    p.push_back (std::make_unique<APF> ("ampR", "Amp Release", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 250.0f));

    // Filter Envelope
    p.push_back (std::make_unique<APF> ("filtA", "Filter Attack", juce::NormalisableRange<float> (1.0f, 5000.0f, 1.0f, 0.3f), 5.0f));
    p.push_back (std::make_unique<APF> ("filtD", "Filter Decay", juce::NormalisableRange<float> (1.0f, 5000.0f, 1.0f, 0.3f), 300.0f));
    p.push_back (std::make_unique<APF> ("filtS", "Filter Sustain", lin (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<APF> ("filtR", "Filter Release", juce::NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.3f), 400.0f));

    // LFO 1 / 2
    p.push_back (std::make_unique<APC> ("lfo1Shape", "LFO 1 Shape", lfoShapeChoices, 0));
    p.push_back (std::make_unique<APF> ("lfo1Rate", "LFO 1 Rate", lin (0.02f, 20.0f), 4.0f));
    p.push_back (std::make_unique<APB> ("lfo1Sync", "LFO 1 Sync", false));
    p.push_back (std::make_unique<APF> ("lfo1ToPitch", "LFO1 -> Pitch", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("lfo1ToFilter", "LFO1 -> Filter", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("lfo1ToPWM", "LFO1 -> PWM", lin (0.0f, 1.0f), 0.0f));

    p.push_back (std::make_unique<APC> ("lfo2Shape", "LFO 2 Shape", lfoShapeChoices, 1));
    p.push_back (std::make_unique<APF> ("lfo2Rate", "LFO 2 Rate", lin (0.02f, 20.0f), 0.5f));
    p.push_back (std::make_unique<APB> ("lfo2Sync", "LFO 2 Sync", false));
    p.push_back (std::make_unique<APF> ("lfo2ToPitch", "LFO2 -> Pitch", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("lfo2ToFilter", "LFO2 -> Filter", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("lfo2ToPWM", "LFO2 -> PWM", lin (0.0f, 1.0f), 0.0f));

    // FX: ColorCrusher
    p.push_back (std::make_unique<APF> ("crushBits", "Crush Bits", lin (1.0f, 16.0f, 1.0f), 16.0f));
    p.push_back (std::make_unique<APF> ("crushSR", "Crush SR Reduce", lin (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> ("crushAsym", "Crush Asymmetry", lin (0.0f, 1.0f), 0.3f));
    p.push_back (std::make_unique<APF> ("crushDrive", "Crush Drive", lin (0.0f, 1.0f), 0.2f));
    p.push_back (std::make_unique<APF> ("crushTone", "Crush Tone", juce::NormalisableRange<float> (100.0f, 8000.0f, 1.0f, 0.4f), 2000.0f));
    p.push_back (std::make_unique<APF> ("crushMix", "Crush Mix", lin (0.0f, 1.0f), 0.0f));

    // FX: Chorus
    p.push_back (std::make_unique<APF> ("chorusRate", "Chorus Rate", lin (0.05f, 5.0f), 0.6f));
    p.push_back (std::make_unique<APF> ("chorusDepth", "Chorus Depth", lin (0.0f, 1.0f), 0.2f));
    p.push_back (std::make_unique<APF> ("chorusMix", "Chorus Mix", lin (0.0f, 1.0f), 0.15f));

    // FX: Delay
    p.push_back (std::make_unique<APF> ("delayTime", "Delay Time", lin (1.0f, 2000.0f), 280.0f));
    p.push_back (std::make_unique<APF> ("delayFeedback", "Delay Feedback", lin (0.0f, 0.95f), 0.25f));
    p.push_back (std::make_unique<APF> ("delayMix", "Delay Mix", lin (0.0f, 1.0f), 0.12f));

    // FX: Reverb
    p.push_back (std::make_unique<APF> ("reverbSize", "Reverb Size", lin (0.0f, 1.0f), 0.3f));
    p.push_back (std::make_unique<APF> ("reverbMix", "Reverb Mix", lin (0.0f, 1.0f), 0.18f));

    // Master
    p.push_back (std::make_unique<APF> ("masterGain", "Master Gain", lin (0.0f, 1.0f), 0.8f));

    return { p.begin(), p.end() };
}

void PulsarMonoProcessor::prepareToPlay (double sr, int blockSize)
{
    engine.prepare (sr);
    fx.prepare (sr, blockSize, 2);
    fx.prepareDelayLines (sr);
}

bool PulsarMonoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void PulsarMonoProcessor::updateEngineParamsFromAPVTS()
{
    auto& vp = engine.params;
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    vp.voiceMode = (VoiceMode) (int) get ("voiceMode");
    vp.glideMode = (GlideMode) (int) get ("glideMode");
    vp.glideTimeMs = get ("glideMs");

    vp.osc1Shape = (WaveShape) (int) get ("osc1Shape");
    vp.osc2Shape = (WaveShape) (int) get ("osc2Shape");
    vp.osc1Coarse = get ("osc1Coarse"); vp.osc2Coarse = get ("osc2Coarse");
    vp.osc1Fine = get ("osc1Fine"); vp.osc2Fine = get ("osc2Fine");
    vp.osc1Level = get ("osc1Level"); vp.osc2Level = get ("osc2Level");
    vp.pwmAmount = get ("pwm");
    vp.subLevel = get ("subLevel"); vp.subOctave = get ("subOctave");
    vp.noiseLevel = get ("noiseLevel");
    vp.unisonVoices = (int) get ("unisonVoices");
    vp.unisonDetuneCents = get ("unisonDetune");

    vp.filterType = (FilterType) (int) get ("filterType");
    vp.filterSlope = (FilterSlope) (int) get ("filterSlope");
    vp.filterCutoffHz = get ("cutoff");
    vp.filterResonance = get ("resonance");
    vp.filterDrive = get ("drive");
    vp.filterKeyTrack = get ("keyTrack");
    vp.filterEnvAmount = get ("filterEnvAmt");

    vp.ampEnv = { get ("ampA"), get ("ampD"), get ("ampS"), get ("ampR"), 0.35f, 0.25f, 0.25f };
    vp.filterEnv = { get ("filtA"), get ("filtD"), get ("filtS"), get ("filtR"), 0.35f, 0.25f, 0.25f };

    vp.lfo1Shape = (LFOShape) (int) get ("lfo1Shape");
    vp.lfo1RateHz = get ("lfo1Rate"); vp.lfo1Synced = get ("lfo1Sync") > 0.5f;
    vp.lfo1ToPitch = get ("lfo1ToPitch"); vp.lfo1ToFilter = get ("lfo1ToFilter"); vp.lfo1ToPWM = get ("lfo1ToPWM");

    vp.lfo2Shape = (LFOShape) (int) get ("lfo2Shape");
    vp.lfo2RateHz = get ("lfo2Rate"); vp.lfo2Synced = get ("lfo2Sync") > 0.5f;
    vp.lfo2ToPitch = get ("lfo2ToPitch"); vp.lfo2ToFilter = get ("lfo2ToFilter"); vp.lfo2ToPWM = get ("lfo2ToPWM");

    vp.masterGain = get ("masterGain");

    fx.setCrusherParams (get ("crushBits"), get ("crushSR"), get ("crushAsym"), get ("crushDrive"), get ("crushTone"), 0.5f, get ("crushMix"));
    fx.setChorusParams (get ("chorusRate"), get ("chorusDepth"), get ("chorusMix"), 0.15f);
    fx.setDelayParams (get ("delayTime"), get ("delayFeedback"), get ("delayMix"), false, 120.0, 0.25f);
    fx.setReverbParams (get ("reverbSize"), 0.5f, get ("reverbMix"));
}

void PulsarMonoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    updateEngineParamsFromAPVTS();

    if (auto* playHead = getPlayHead())
        if (auto pos = playHead->getPosition())
            if (pos->getBpm())
                engine.params.bpm = *pos->getBpm();

    buffer.clear();

    int sampleOffset = 0;
    for (const auto meta : midi)
    {
        auto msg = meta.getMessage();
        int msgPos = meta.samplePosition;
        if (msgPos > sampleOffset)
        {
            engine.renderNextBlock (buffer, sampleOffset, msgPos - sampleOffset);
            sampleOffset = msgPos;
        }
        if (msg.isNoteOn())      engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allNotesOff();
    }
    if (sampleOffset < buffer.getNumSamples())
        engine.renderNextBlock (buffer, sampleOffset, buffer.getNumSamples() - sampleOffset);

    fx.processBlock (buffer);
}

juce::AudioProcessorEditor* PulsarMonoProcessor::createEditor()
{
    return new PulsarMonoEditor (*this);
}

void PulsarMonoProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) getFactoryPresets().size())) return;
    currentProgram = index;
    applyPreset (getFactoryPresets()[(size_t) index]);
}

void PulsarMonoProcessor::applyPreset (const PresetData& d)
{
    auto set = [this] (const char* id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    auto setChoice = [this] (const char* id, int v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); };

    setChoice ("voiceMode", (int) d.voiceMode); setChoice ("glideMode", (int) d.glideMode); set ("glideMs", d.glideMs);
    setChoice ("osc1Shape", (int) d.osc1); setChoice ("osc2Shape", (int) d.osc2);
    set ("osc1Coarse", d.osc1Coarse); set ("osc2Coarse", d.osc2Coarse);
    set ("osc1Level", d.osc1Level); set ("osc2Level", d.osc2Level); set ("pwm", d.pwm);
    set ("subLevel", d.subLevel); set ("subOctave", d.subOctave); set ("noiseLevel", d.noiseLevel);
    set ("unisonVoices", (float) d.unisonVoices); set ("unisonDetune", d.unisonDetuneCents);

    setChoice ("filterType", (int) d.filterType); setChoice ("filterSlope", (int) d.filterSlope);
    set ("cutoff", d.cutoffHz); set ("resonance", d.resonance); set ("drive", d.drive);
    set ("keyTrack", d.keyTrack); set ("filterEnvAmt", d.filterEnvAmt);

    set ("ampA", d.ampA); set ("ampD", d.ampD); set ("ampS", d.ampS); set ("ampR", d.ampR);
    set ("filtA", d.filtA); set ("filtD", d.filtD); set ("filtS", d.filtS); set ("filtR", d.filtR);

    setChoice ("lfo1Shape", (int) d.lfo1Shape); set ("lfo1Rate", d.lfo1RateHz);
    if (auto* bp = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("lfo1Sync"))) *bp = d.lfo1Sync;
    set ("lfo1ToFilter", d.lfo1ToFilter); set ("lfo1ToPitch", d.lfo1ToPitch); set ("lfo1ToPWM", d.lfo1ToPWM);

    set ("crushBits", d.crushBits); set ("crushSR", d.crushSR); set ("crushAsym", d.crushAsym);
    set ("crushDrive", d.crushDrive); set ("crushTone", d.crushToneHz); set ("crushMix", d.crushMix);
    set ("chorusRate", d.chorusRate); set ("chorusDepth", d.chorusDepth); set ("chorusMix", d.chorusMix);
    set ("delayTime", d.delayTimeMs); set ("delayFeedback", d.delayFeedback); set ("delayMix", d.delayMix);
    set ("reverbSize", d.reverbSize); set ("reverbMix", d.reverbMix);
}

void PulsarMonoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void PulsarMonoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (tree);
        currentProgram = tree.getProperty ("currentProgram", 0);
    }
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new pulsar::PulsarMonoProcessor();
}
