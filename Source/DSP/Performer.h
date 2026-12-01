#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include "Synth.h"
#include "Sequencer.h"
#include "Arp.h"

// Psychedelic - the performance logic: incoming MIDI + the optional pattern PREVIEW -> synth.
//
// The rules (this is what fixes the Ableton problem):
//   1. MIDI notes ALWAYS play the synth. A MIDI clip in Ableton, a keyboard, the DRAG MIDI file - all work.
//   2. The internal sequencer runs ONLY while pattern preview is on. Pressing play in the host never starts it.
//   3. While preview is on and the host is rolling, the preview locks to the host's beat grid.
//   4. Held MIDI notes take priority over the preview. Stopping the host never leaves a note hanging.
//   5. With the ARP on, held notes (or an Ableton chord) feed the arpeggiator instead of playing directly.
//   6. KEYS PLAY PATTERN (keySeq): while a key is held the PATTERN plays, transposed to that key (C2 = the pattern as written),
//      and stops when the key is released. Locks to the host grid when the host is rolling. Ignored while the ARP is on.
// Pure C++ (no JUCE) so it is unit-tested offline (Tests/performer_test.cpp).
namespace psy
{
struct MidiEvent
{
    enum Type { NoteOn, NoteOff, AllNotesOff, PitchBend, ModWheel };
    int pos = 0;                 // sample offset in the block
    Type type = NoteOn;
    int note = 60, velocity = 100;
    float value = 0.0f;          // PitchBend: -1..1 (full range), ModWheel: 0..1
};

struct BlockContext
{
    bool hostPlaying = false, hasPpq = false, hasBpm = false;
    double hostPpq = 0.0, hostBpm = 120.0;
    bool preview = false, keySeq = false;
    bool hostSync = true;                  // true: follow the project tempo/beat grid when the host gives one; false: use the TEMPO slider
    int seqLen = 16; float swing = 0.0f, gate = 0.55f; int transpose = 0;
    ArpSettings arp;
};

class Performer
{
public:
    static constexpr int kBaseNote = 36;         // C2 = pattern note 0
    static constexpr int kAccentVelocity = 110;  // velocity at/above this is an accent (Ableton's default 100 is not)

    void setPattern (const Pattern* p) { sequencer.setPattern (p); }
    void prepare (double sr) { fs = sr; synth.prepare (sr); reset(); }
    void reset()
    {
        synth.reset(); sequencer.reset(); held.clear(); modWheel = pitchBend = 0.0f; keyRun = wasKeyActive = wasKeyRun = false;
        internalPpq = 0.0; arpPpq = 0.0; arp.reset(); wasArpOn = wasArpLatch = wasArpActive = false; arpOn = false;
        wasPreview = wasHostClock = wasHostPlaying = false; noteOnCount = 0; step = -1;
    }
    int latency() const { return synth.latency(); }
    int currentStep() const { return step; }
    int noteOns() const { return noteOnCount; }
    const std::vector<int>& heldNotes() const { return held; }

    // renders n samples into L / R (R may be null for mono)
    void process (const Patch& patch, const BlockContext& c, const MidiEvent* ev, int numEvents, float* outL, float* outR, int n)
    {
        const bool useHost = c.hostSync && c.hasBpm;
        const double bpm = useHost ? c.hostBpm : (double) patch.tempo;
        bpmUsed = bpm;
        keyRun = c.keySeq && ! c.arp.on;                           // keys play the pattern (not while the arp owns the keys)
        const bool seqMode = c.preview || keyRun;
        const bool hostClock = seqMode && c.hostPlaying && c.hasPpq && c.hostSync;

        if (wasHostPlaying && ! c.hostPlaying && ! seqMode)      // transport stopped: release anything the host left on
        {
            held.clear(); arp.allOff();
            synth.noteOff();
        }
        if (seqMode != wasPreview || hostClock != wasHostClock)
        {
            sequencer.reset();
            if (! hostClock) internalPpq = 0.0;
            if (! seqMode && held.empty()) synth.noteOff();
            step = -1;
        }
        if (wasKeyRun && ! keyRun && ! c.arp.on && ! held.empty())        // dial moved SEQ -> EXT while a key is held: that key sounds as a plain note
            synth.noteOn (held.back(), false, false);
        wasKeyRun = keyRun;
        wasPreview = seqMode; wasHostClock = hostClock; wasHostPlaying = c.hostPlaying;

        // ---- arpeggiator on/off/latch changes ----
        arpOn = c.arp.on; arpLatch = c.arp.latch;
        if (arpOn != wasArpOn)
        {
            arp.reset(); arpPpq = 0.0; wasArpActive = false;
            if (arpOn) { for (int n : held) arp.noteOn (n, 100, false); synth.noteOff(); }
            else if (! held.empty()) synth.noteOn (held.back(), false, false);
            else synth.noteOff();
        }
        else if (arpOn && arpLatch != wasArpLatch)
            arp.setLatch (arpLatch);
        wasArpOn = arpOn; wasArpLatch = arpLatch;
        const bool arpHost = c.hostPlaying && c.hasPpq && c.hostSync;

        double ppq = hostClock ? c.hostPpq : internalPpq;
        const double ppqStep = bpm / 60.0 / fs;
        int e = 0;

        for (int i = 0; i < n; ++i)
        {
            while (e < numEvents && ev[e].pos <= i) { handle (ev[e]); ++e; }

            if (arpOn)
            {
                const bool active = arp.hasNotes();
                if (active && ! wasArpActive && ! arpHost) arpPpq = 0.0;     // free-running arp starts on the first key
                wasArpActive = active;
                const double aPpq = arpHost ? c.hostPpq + (double) i * ppqStep : arpPpq;
                ArpSettings as = c.arp; as.swing = c.swing;
                const auto a = arp.tick (aPpq, as);
                if (a.noteOff) synth.noteOff();
                if (a.noteOn)  synth.noteOn (a.note, a.accent, a.slide);
                if (! arpHost && active) arpPpq += ppqStep;
            }

            if (seqMode)
            {
                const bool keyActive = keyRun && ! held.empty();
                if (keyActive && ! wasKeyActive && ! hostClock) { sequencer.reset(); ppq = 0.0; }     // pattern starts on step 1 with the key
                if (! keyActive && wasKeyActive && ! c.preview) synth.noteOff();
                wasKeyActive = keyActive;

                if (keyActive || (c.preview && held.empty() && ! arp.hasNotes()))   // played notes win over the preview unless keys play the pattern
                {
                    const int keyShift = keyActive ? held.back() - kBaseNote : 0;
                    const auto s = sequencer.tick (ppq, std::clamp (c.seqLen, 1, 16), c.swing, c.gate);
                    if (s.noteOff) synth.noteOff();
                    if (s.noteOn) synth.noteOn (std::clamp (kBaseNote + keyShift + c.transpose + s.data.pitchOffset(), 0, 127), s.data.accent, s.slide);
                    step = s.step;
                }
                ppq += ppqStep;
            }
            else wasKeyActive = false;

            float l = 0.0f, r = 0.0f;
            synth.process (patch, bpm, pitchBend, modWheel, l, r);
            if (outR != nullptr) { outL[i] = l; outR[i] = r; }
            else                 outL[i] = 0.5f * (l + r);
        }
        if (seqMode && ! hostClock) internalPpq = ppq;
    }
    double lastBpm() const { return bpmUsed; }

private:
    void handle (const MidiEvent& m)
    {
        switch (m.type)
        {
            case MidiEvent::NoteOn:
            {
                const bool legato = ! held.empty();                 // overlapping notes slide
                held.erase (std::remove (held.begin(), held.end(), m.note), held.end());
                held.push_back (m.note);
                if (arpOn) arp.noteOn (m.note, m.velocity, arpLatch);
                else if (keyRun) {}                                    // the pattern plays instead (see process)
                else       synth.noteOn (m.note, m.velocity >= kAccentVelocity, legato);
                ++noteOnCount;
                break;
            }
            case MidiEvent::NoteOff:
            {
                const bool wasLast = ! held.empty() && held.back() == m.note;
                held.erase (std::remove (held.begin(), held.end(), m.note), held.end());
                if (arpOn)          { arp.noteOff (m.note, arpLatch); break; }
                if (keyRun)         { if (held.empty()) synth.noteOff(); break; }
                if (held.empty())   synth.noteOff();
                else if (wasLast)   synth.noteOn (held.back(), false, true);   // fall back to the note still held
                break;
            }
            case MidiEvent::AllNotesOff: held.clear(); arp.allOff(); synth.noteOff(); break;
            case MidiEvent::PitchBend:   pitchBend = m.value * 2.0f; break;      // +-2 semitones
            case MidiEvent::ModWheel:    modWheel = m.value; break;
        }
    }

    double fs = 44100.0, internalPpq = 0.0, bpmUsed = 125.0;
    SynthCore synth; StepSequencer sequencer;
    std::vector<int> held;
    Arpeggiator arp; double arpPpq = 0.0;
    bool arpOn = false, arpLatch = false, wasArpOn = false, wasArpLatch = false, wasArpActive = false;
    float modWheel = 0.0f, pitchBend = 0.0f;
    bool keyRun = false, wasKeyActive = false, wasKeyRun = false;
    bool wasPreview = false, wasHostClock = false, wasHostPlaying = false;
    int noteOnCount = 0, step = -1;
};
} // namespace psy
