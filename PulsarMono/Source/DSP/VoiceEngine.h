#pragma once
#include <JuceHeader.h>
#include "SynthVoice.h"
#include "KlaxonEffect.h"

namespace pulsar
{
static constexpr int kMaxPolyVoices = 8;

// Owns all PulsarVoice instances and implements the three voice modes:
//  - Poly:   standard round-robin/steal polyphony, no glide between different notes
//  - Mono:   exactly one voice; always glides between consecutive notes per glide settings
//  - Legato: one voice; only glides when a new note arrives WHILE a previous one is
//            still held (true legato playing), otherwise re-triggers envelopes cleanly
// A last-note-priority stack is kept so releasing the top note in mono/legato
// modes correctly falls back to the next held note underneath, matching classic
// analog mono-synth playing behaviour.
class VoiceEngine
{
public:
    void prepare (double sr)
    {
        for (auto& v : voices) { v.prepare (sr); v.setParamsPointer (&params); }
        klaxon.prepare (sr);
    }

    VoiceParams params;

    void noteOn (int midiNote, float velocity)
    {
        heldNotes.removeAllInstancesOf (midiNote);
        heldNotes.add (midiNote);

        if (params.voiceMode == VoiceMode::Poly)
        {
            auto* v = findFreeVoice();
            v->startNoteInternal (midiNote, velocity, false);
        }
        else // Mono or Legato
        {
            auto& v = voices[0];
            bool anotherNoteHeld = heldNotes.size() > 1;
            bool doGlide = (params.voiceMode == VoiceMode::Mono)
                             ? (params.glideMode == GlideMode::Always || anotherNoteHeld)
                             : (params.glideMode == GlideMode::Always) || (anotherNoteHeld); // legato: glide only when overlapping
            v.startNoteInternal (midiNote, velocity, doGlide);
        }
    }

    void noteOff (int midiNote)
    {
        heldNotes.removeAllInstancesOf (midiNote);

        if (params.voiceMode == VoiceMode::Poly)
        {
            for (auto& v : voices)
                if (v.isVoiceActive() && v.getCurrentlyPlayingNoteNumber() == midiNote)
                    v.stopNote (0.0f, true);
        }
        else
        {
            auto& v = voices[0];
            if (! heldNotes.isEmpty())
            {
                // Fall back to previous held note (last-note-priority), gliding to it.
                int fallbackNote = heldNotes.getLast();
                v.startNoteInternal (fallbackNote, 1.0f, true);
            }
            else
            {
                v.stopNote (0.0f, true);
            }
        }
    }

    void allNotesOff()
    {
        heldNotes.clear();
        for (auto& v : voices) v.stopNote (0.0f, false);
    }

    void triggerKlaxon() { klaxon.trigger(); }

    void renderNextBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        int activeCount = (params.voiceMode == VoiceMode::Poly) ? kMaxPolyVoices : 1;
        for (int i = 0; i < activeCount; ++i)
            if (voices[(size_t) i].isVoiceActive())
                voices[(size_t) i].renderNextBlock (buffer, startSample, numSamples);

        if (klaxon.isActive())
        {
            auto* l = buffer.getWritePointer (0);
            auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
            for (int i = 0; i < numSamples; ++i)
            {
                float k = klaxon.renderNextSample();
                l[startSample + i] += k;
                if (r != l) r[startSample + i] += k;
            }
        }
    }

private:
    PulsarVoice* findFreeVoice()
    {
        for (auto& v : voices) if (! v.isVoiceActive()) return &v;
        return &voices[0]; // steal oldest if all busy
    }

    std::array<PulsarVoice, kMaxPolyVoices> voices;
    juce::Array<int> heldNotes;

public:
    KlaxonEffect klaxon;
};
}
