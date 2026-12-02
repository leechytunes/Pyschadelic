#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

// ---------------------------------------------------------------------------
// Parameter layout
// ---------------------------------------------------------------------------
namespace
{
using R = juce::NormalisableRange<float>;

R skewed (float lo, float hi, float centre)
{
    R r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

std::unique_ptr<juce::AudioParameterFloat> mkFloat (const char* id, const char* name, R range, float def,
                                                    const char* unit, int decimals)
{
    auto attrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([unit, decimals] (float v, int) { return juce::String (v, decimals) + unit; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attrs);
}

// Cutoff shows as "850 Hz" below 1 kHz and "4.20 kHz" above; typing "2k" also works.
std::unique_ptr<juce::AudioParameterFloat> mkCutoff (R range, float def)
{
    auto attrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                : juce::String (v, v < 100.0f ? 1 : 0) + " Hz";
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            const float v = t.getFloatValue();
            return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
        });
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { PID::cutoff, 1 }, "Cutoff", range, def, attrs);
}

std::unique_ptr<juce::AudioParameterChoice> mkChoice (const char* id, const char* name, juce::StringArray items, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def);
}
} // namespace

APVTS::ParameterLayout PsychedelicProcessor::createLayout()
{
    APVTS::ParameterLayout layout;

    layout.add (mkFloat (PID::tempo, "Tempo", R (40.0f, 240.0f, 0.1f), 125.0f, " BPM", 0));

    // oscillator
    layout.add (mkChoice (PID::wave, "Waveform", { "Saw", "Square" }, 0));
    layout.add (mkFloat (PID::tune, "Tune", R (-12.0f, 12.0f, 0.01f), 0.0f, " st", 2));
    layout.add (mkFloat (PID::sub,  "Sub",  R (0.0f, 1.0f, 0.001f), 0.0f, "", 2));

    // filter + envelope
    layout.add (mkCutoff (skewed (12.0f, 18000.0f, 800.0f), 700.0f));            // 12 Hz .. 18 kHz
    layout.add (mkFloat (PID::res,    "Resonance", R (0.0f, 1.0f, 0.001f), 0.7f, "", 2));
    layout.add (mkFloat (PID::envmod, "Env Mod",   R (0.0f, 1.0f, 0.001f), 0.6f, "", 2));
    layout.add (mkFloat (PID::decay,  "Decay",     skewed (0.03f, 2.0f, 0.35f), 0.4f, " s", 2));
    layout.add (mkFloat (PID::accent, "Accent",    R (0.0f, 1.0f, 0.001f), 0.6f, "", 2));
    layout.add (mkFloat (PID::slide,  "Slide",     skewed (0.005f, 0.4f, 0.06f), 0.06f, " s", 3));
    layout.add (mkFloat (PID::level,  "Level",     R (-24.0f, 6.0f, 0.1f), -3.0f, " dB", 1));

    // distortion
    juce::StringArray models;
    for (int i = 0; i < psy::kNumDistModels; ++i) models.add (psy::kDistNames[i]);
    layout.add (mkChoice (PID::driveMode, "Distortion Model", models, 0));
    layout.add (mkFloat (PID::drive,    "Drive",     R (0.0f, 1.0f, 0.001f), 0.2f, "", 2));
    layout.add (mkFloat (PID::distTone, "Dist Tone", R (0.0f, 1.0f, 0.001f), 0.8f, "", 2));
    layout.add (mkFloat (PID::distMix,  "Dist Mix",  R (0.0f, 1.0f, 0.001f), 1.0f, "", 2));
    layout.add (mkFloat (PID::distLowCut, "Dist Low Cut", R (20.0f, 400.0f, 1.0f, 0.5f), 20.0f, " Hz", 0));

    // EQ
    layout.add (mkFloat (PID::eqLow,   "EQ Low",    R (-12.0f, 12.0f, 0.1f), 0.0f, " dB", 1));
    layout.add (mkFloat (PID::eqMid,   "EQ Mid",    R (-12.0f, 12.0f, 0.1f), 0.0f, " dB", 1));
    layout.add (mkFloat (PID::eqMidHz, "EQ Mid Hz", skewed (200.0f, 5000.0f, 1000.0f), 1000.0f, " Hz", 0));
    layout.add (mkFloat (PID::eqHigh,  "EQ High",   R (-12.0f, 12.0f, 0.1f), 0.0f, " dB", 1));

    // chorus
    layout.add (mkFloat (PID::chRate,  "Chorus Rate",  skewed (0.1f, 6.0f, 0.8f), 0.8f, " Hz", 2));
    layout.add (mkFloat (PID::chDepth, "Chorus Depth", R (0.0f, 1.0f, 0.001f), 0.5f, "", 2));
    layout.add (mkFloat (PID::chMix,   "Chorus Mix",   R (0.0f, 1.0f, 0.001f), 0.0f, "", 2));

    // delay
    juce::StringArray syncs;
    for (int i = 0; i < psy::StereoDelay::kNumSync; ++i) syncs.add (psy::StereoDelay::kSyncNames[i]);
    layout.add (mkChoice (PID::dlySync, "Delay Sync", syncs, 0));
    layout.add (mkFloat  (PID::dlyTime, "Delay Time", skewed (20.0f, 1500.0f, 300.0f), 300.0f, " ms", 0));
    layout.add (mkFloat  (PID::dlyFb,   "Delay Fdbk", R (0.0f, 0.92f, 0.001f), 0.4f, "", 2));
    layout.add (mkFloat  (PID::dlyMix,  "Delay Mix",  R (0.0f, 1.0f, 0.001f), 0.15f, "", 2));

    // reverb
    layout.add (mkFloat (PID::revSize, "Reverb Size", R (0.0f, 1.0f, 0.001f), 0.6f, "", 2));
    layout.add (mkFloat (PID::revDamp, "Reverb Damp", R (0.0f, 1.0f, 0.001f), 0.5f, "", 2));
    layout.add (mkFloat (PID::revMix,  "Reverb Mix",  R (0.0f, 1.0f, 0.001f), 0.1f, "", 2));
    layout.add (mkFloat (PID::revPre,  "Reverb Predelay", R (0.0f, 100.0f, 0.1f), 0.0f, " ms", 1));
    layout.add (mkFloat (PID::revEL,   "Reverb Early/Late", R (0.0f, 1.0f, 0.001f), 0.5f, "", 2));
    layout.add (mkFloat (PID::attack,  "Attack", skewed (0.001f, 0.5f, 0.02f), 0.003f, " s", 3));
    layout.add (mkFloat (PID::limThresh, "Limiter Threshold", R (-18.0f, 0.0f, 0.1f), 0.0f, " dB", 1));
    layout.add (mkFloat (PID::limRel,  "Limiter Release", skewed (10.0f, 500.0f, 80.0f), 80.0f, " ms", 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { PID::eqOn, 1 }, "EQ On", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { PID::distOn, 1 }, "Distortion On", true));

    // limiter
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { PID::limOn, 1 }, "Limiter", true));
    layout.add (mkFloat (PID::limGain, "Limiter Gain",    R (0.0f, 12.0f, 0.1f), 0.0f, " dB", 1));
    layout.add (mkFloat (PID::limCeil, "Limiter Ceiling", R (-12.0f, 0.0f, 0.1f), -1.0f, " dB", 1));

    // LFO
    layout.add (mkChoice (PID::lfoShape,  "LFO Shape",  { "Sine", "Tri", "Square", "S&H" }, 0));
    layout.add (mkChoice (PID::lfoTarget, "LFO Target", { "Off", "Cutoff", "Reso", "Pitch" }, 0));
    layout.add (mkFloat  (PID::lfoRate,   "LFO Rate",   skewed (0.05f, 20.0f, 2.0f), 1.0f, " Hz", 2));
    layout.add (mkFloat  (PID::lfoDepth,  "LFO Depth",  R (0.0f, 1.0f, 0.001f), 0.0f, "", 2));

    // LFO sync, LFO 2 and the modulation matrix (v3)
    juce::StringArray lfoSyncs, shapes, srcs, dsts;
    for (auto* n : psy::kLfoSyncNames) lfoSyncs.add (n);
    for (auto* n : psy::kLfoShapeNames) shapes.add (n);
    for (auto* n : psy::kModSrcNames) srcs.add (n);
    for (auto* n : psy::kModDstNames) dsts.add (n);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::lfo1Sync, 2 },  "LFO 1 Sync",  lfoSyncs, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::lfo2Shape, 2 }, "LFO 2 Shape", shapes, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::lfo2Sync, 2 },  "LFO 2 Sync",  lfoSyncs, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { PID::lfo2Rate, 2 }, "LFO 2 Rate", skewed (0.05f, 20.0f, 2.0f), 0.5f,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " Hz"; })));
    for (int i = 0; i < 6; ++i)
    {
        const auto n = juce::String (i + 1);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::modSrc[i], 2 }, "Mod " + n + " Source", srcs, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::modDst[i], 2 }, "Mod " + n + " Target", dsts, 0));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { PID::modAmt[i], 2 }, "Mod " + n + " Amount", R (-1.0f, 1.0f, 0.001f), 0.0f,
                        juce::AudioParameterFloatAttributes()
                            .withStringFromValueFunction ([] (float v, int) { return (v > 0.0f ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
                            .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; })));
    }

    // arpeggiator (v3)
    juce::StringArray arpModes, arpRates, arpAcc, arpSl;
    for (auto* n : psy::kArpModeNames) arpModes.add (n);
    for (auto* n : psy::kArpRateNames) arpRates.add (n);
    for (auto* n : psy::kArpAccentNames) arpAcc.add (n);
    for (auto* n : psy::kArpSlideNames) arpSl.add (n);
    layout.add (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { PID::tempoSync, 2 }, "Follow Host Tempo", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::playMode, 2 }, "Play Mode", juce::StringArray { "EXT", "SEQ", "ARP" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::arpMode, 2 },  "Arp Mode", arpModes, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::arpRate, 2 },  "Arp Rate", arpRates, 3));
    layout.add (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { PID::arpOct, 2 },   "Arp Octaves", 1, 4, 1));
    layout.add (mkFloat (PID::arpGate, "Arp Gate", R (0.1f, 1.0f, 0.001f), 0.6f, "", 2));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::arpAccent, 2 }, "Arp Accent", arpAcc, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { PID::arpSlide, 2 },  "Arp Slide", arpSl, 0));
    layout.add (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { PID::arpLatch, 2 },  "Arp Latch", false));

    // sequencer (used by pattern preview + MIDI export)
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { PID::seqLen, 1 }, "Length", 1, 16, 16));
    layout.add (mkFloat (PID::swing, "Swing", R (0.0f, 1.0f, 0.001f), 0.0f, "", 2));
    layout.add (mkFloat (PID::gate,  "Gate",  R (0.1f, 1.0f, 0.001f), 0.55f, "", 2));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { PID::transpose, 1 }, "Transpose", -12, 12, 0));

    return layout;
}

// ---------------------------------------------------------------------------
PsychedelicProcessor::PsychedelicProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    performer.setPattern (&pattern);
    midiEvents.reserve (1024);
    loadSettings();
}

bool PsychedelicProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void PsychedelicProcessor::prepareToPlay (double sr, int)
{
    sampleRateHz = sr;
    performer.prepare (sr);
    setLatencySamples (performer.latency());
}

// ---------------------------------------------------------------------------
// Patch <-> parameters
// ---------------------------------------------------------------------------
psy::Patch PsychedelicProcessor::readPatch() const
{
    psy::Patch p;
    p.wave = (int) get (PID::wave);       p.tune = get (PID::tune);       p.sub = get (PID::sub);
    p.cutoff = get (PID::cutoff);         p.res = get (PID::res);         p.envmod = get (PID::envmod);
    p.decay = get (PID::decay);           p.accent = get (PID::accent);   p.slide = get (PID::slide);
    p.level = get (PID::level);
    p.distModel = juce::jlimit (0, psy::kNumDistModels - 1, (int) get (PID::driveMode));
    p.drive = get (PID::drive);           p.distTone = get (PID::distTone); p.distMix = get (PID::distMix);
    p.distLowCut = get (PID::distLowCut);
    p.eqLow = get (PID::eqLow);           p.eqMid = get (PID::eqMid);     p.eqMidHz = get (PID::eqMidHz);   p.eqHigh = get (PID::eqHigh);
    p.chRate = get (PID::chRate);         p.chDepth = get (PID::chDepth); p.chMix = get (PID::chMix);
    p.dlySync = (int) get (PID::dlySync); p.dlyTime = get (PID::dlyTime); p.dlyFb = get (PID::dlyFb);       p.dlyMix = get (PID::dlyMix);
    p.revSize = get (PID::revSize);       p.revDamp = get (PID::revDamp); p.revMix = get (PID::revMix);
    p.revPre = get (PID::revPre);         p.revEL = get (PID::revEL);     p.attack = get (PID::attack);
    p.limThresh = get (PID::limThresh);   p.limRel = get (PID::limRel);
    p.eqOn = get (PID::eqOn) > 0.5f ? 1 : 0;  p.distOn = get (PID::distOn) > 0.5f ? 1 : 0;
    p.limOn = get (PID::limOn) > 0.5f ? 1 : 0;
    p.limGain = get (PID::limGain);       p.limCeil = get (PID::limCeil);
    p.lfoShape = (int) get (PID::lfoShape); p.lfoTarget = (int) get (PID::lfoTarget);
    p.lfoRate = get (PID::lfoRate);       p.lfoDepth = get (PID::lfoDepth);
    p.tempo = get (PID::tempo);
    p.lfo1Sync = (int) get (PID::lfo1Sync);   p.lfo2Shape = (int) get (PID::lfo2Shape);
    p.lfo2Sync = (int) get (PID::lfo2Sync);   p.lfo2Rate = get (PID::lfo2Rate);
    for (int i = 0; i < 6; ++i)
    {
        p.mod[i].src = juce::jlimit (0, psy::kNumModSrc - 1, (int) get (PID::modSrc[i]));
        p.mod[i].dst = juce::jlimit (0, psy::kNumModDst - 1, (int) get (PID::modDst[i]));
        p.mod[i].amt = get (PID::modAmt[i]);
    }
    return p;
}

void PsychedelicProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
}

void PsychedelicProcessor::applyPatch (const psy::Patch& p)
{
    setParam (PID::wave, (float) p.wave);       setParam (PID::tune, p.tune);          setParam (PID::sub, p.sub);
    setParam (PID::cutoff, p.cutoff);           setParam (PID::res, p.res);            setParam (PID::envmod, p.envmod);
    setParam (PID::decay, p.decay);             setParam (PID::accent, p.accent);      setParam (PID::slide, p.slide);
    setParam (PID::level, p.level);
    setParam (PID::driveMode, (float) p.distModel); setParam (PID::drive, p.drive);
    setParam (PID::distTone, p.distTone);       setParam (PID::distMix, p.distMix);
    setParam (PID::distLowCut, p.distLowCut);
    setParam (PID::eqLow, p.eqLow);             setParam (PID::eqMid, p.eqMid);
    setParam (PID::eqMidHz, p.eqMidHz);         setParam (PID::eqHigh, p.eqHigh);
    setParam (PID::chRate, p.chRate);           setParam (PID::chDepth, p.chDepth);    setParam (PID::chMix, p.chMix);
    setParam (PID::dlySync, (float) p.dlySync); setParam (PID::dlyTime, p.dlyTime);
    setParam (PID::dlyFb, p.dlyFb);             setParam (PID::dlyMix, p.dlyMix);
    setParam (PID::revSize, p.revSize);         setParam (PID::revDamp, p.revDamp);    setParam (PID::revMix, p.revMix);
    setParam (PID::revPre, p.revPre);           setParam (PID::revEL, p.revEL);        setParam (PID::attack, p.attack);
    setParam (PID::limThresh, p.limThresh);     setParam (PID::limRel, p.limRel);
    setParam (PID::eqOn, p.eqOn ? 1.0f : 0.0f); setParam (PID::distOn, p.distOn ? 1.0f : 0.0f);
    setParam (PID::limOn, p.limOn ? 1.0f : 0.0f);
    setParam (PID::limGain, p.limGain);         setParam (PID::limCeil, p.limCeil);
    setParam (PID::lfoShape, (float) p.lfoShape); setParam (PID::lfoTarget, (float) p.lfoTarget);
    setParam (PID::lfoRate, p.lfoRate);         setParam (PID::lfoDepth, p.lfoDepth);
    setParam (PID::tempo, p.tempo);
    setParam (PID::lfo1Sync, (float) p.lfo1Sync);   setParam (PID::lfo2Shape, (float) p.lfo2Shape);
    setParam (PID::lfo2Sync, (float) p.lfo2Sync);   setParam (PID::lfo2Rate, p.lfo2Rate);
    for (int i = 0; i < 6; ++i)
    {
        setParam (PID::modSrc[i], (float) p.mod[i].src);
        setParam (PID::modDst[i], (float) p.mod[i].dst);
        setParam (PID::modAmt[i], p.mod[i].amt);
    }
}

// ---------------------------------------------------------------------------
// Audio: the rules live in psy::Performer (see DSP/Performer.h):
//   * MIDI notes (Ableton clip, keyboard, DRAG MIDI file) ALWAYS play the synth.
//   * The internal pattern runs ONLY while PLAY PATTERN (previewOn) is on - the host's play button never starts it.
// ---------------------------------------------------------------------------
void PsychedelicProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);       // notes clicked on the on-screen keys

    // translate JUCE MIDI into plain events
    midiEvents.clear();
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        psy::MidiEvent e;
        e.pos = meta.samplePosition;
        if (m.isNoteOn())            { e.type = psy::MidiEvent::NoteOn;  e.note = m.getNoteNumber(); e.velocity = m.getVelocity(); }
        else if (m.isNoteOff())      { e.type = psy::MidiEvent::NoteOff; e.note = m.getNoteNumber(); }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) e.type = psy::MidiEvent::AllNotesOff;
        else if (m.isPitchWheel())   { e.type = psy::MidiEvent::PitchBend; e.value = ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f; }
        else if (m.isController() && m.getControllerNumber() == 1) { e.type = psy::MidiEvent::ModWheel; e.value = (float) m.getControllerValue() / 127.0f; }
        else continue;
        if (midiEvents.size() < midiEvents.capacity()) midiEvents.push_back (e);
    }

    psy::BlockContext ctx;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            ctx.hostPlaying = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) { ctx.hostPpq = *p; ctx.hasPpq = true; }
            if (auto b = pos->getBpm())         { ctx.hostBpm = *b; ctx.hasBpm = true; }
        }
    ctx.preview   = previewOn.load (std::memory_order_relaxed);
    const int mode = juce::jlimit (0, 2, (int) get (PID::playMode));
    ctx.keySeq    = mode == 1;
    ctx.hostSync  = get (PID::tempoSync) > 0.5f;
    ctx.seqLen    = juce::jlimit (1, 16, (int) get (PID::seqLen));
    ctx.swing     = get (PID::swing);
    ctx.gate      = get (PID::gate);
    ctx.transpose = (int) get (PID::transpose);
    ctx.arp.on      = mode == 2;
    ctx.arp.latch   = get (PID::arpLatch) > 0.5f;
    ctx.arp.mode    = juce::jlimit (0, psy::kNumArpModes - 1, (int) get (PID::arpMode));
    ctx.arp.rate    = juce::jlimit (0, psy::kNumArpRates - 1, (int) get (PID::arpRate));
    ctx.arp.octaves = juce::jlimit (1, 4, (int) get (PID::arpOct));
    ctx.arp.gate    = get (PID::arpGate);
    ctx.arp.accent  = juce::jlimit (0, 3, (int) get (PID::arpAccent));
    ctx.arp.slide   = juce::jlimit (0, 2, (int) get (PID::arpSlide));

    const psy::Patch patch = readPatch();
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    performer.process (patch, ctx, midiEvents.data(), (int) midiEvents.size(), outL, outR, numSamples);

    {   // ease the output down / up when a preset is being swapped (see FadeScope) so there is never a click
        const float tgt = duckTarget.load (std::memory_order_relaxed);
        if (duckGain != tgt)
        {
            const float coef = 1.0f - std::exp (-1.0f / (0.003f * (float) sampleRateHz));
            for (int n = 0; n < numSamples; ++n)
            {
                duckGain += (tgt - duckGain) * coef;
                outL[n] *= duckGain;
                if (outR != nullptr) outR[n] *= duckGain;
            }
            if (std::fabs (duckGain - tgt) < 1e-4f) duckGain = tgt;
        }
    }

    lastBpm.store (performer.lastBpm(), std::memory_order_relaxed);
    currentStep.store (ctx.preview ? performer.currentStep() : -1, std::memory_order_relaxed);
    midiActivity.store (performer.noteOns(), std::memory_order_relaxed);

    // feed the scope / level meter
    float blockPeak = 0.0f;
    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int n = 0; n < numSamples; ++n)
    {
        const float s = outR != nullptr ? 0.5f * (outL[n] + outR[n]) : outL[n];
        blockPeak = std::max (blockPeak, std::fabs (s));
        if ((n & 1) == 0)
        {
            scope[(size_t) w].store (s, std::memory_order_relaxed);
            w = (w + 1) % kScopeSize;
        }
    }
    scopeWrite.store (w, std::memory_order_relaxed);
    outputLevel.store (blockPeak, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------
// State + presets
// ---------------------------------------------------------------------------
static std::unique_ptr<juce::XmlElement> makeStateXml (PsychedelicProcessor& p)
{
    auto xml = p.apvts.copyState().createXml();
    if (xml != nullptr)
    {
        xml->setAttribute ("pattern", juce::String (p.pattern.toString()));
        xml->setAttribute ("psyVersion", 3);
    }
    return xml;
}

static void applyStateXml (PsychedelicProcessor& p, const juce::XmlElement& xml)
{
    if (! xml.hasTagName (p.apvts.state.getType().toString())) return;
    if (xml.hasAttribute ("pattern")) p.pattern.fromString (xml.getStringAttribute ("pattern").toStdString());
    p.apvts.replaceState (juce::ValueTree::fromXml (xml));
}

void PsychedelicProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = makeStateXml (*this)) copyXmlToBinary (*xml, dest);
}

void PsychedelicProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size)) applyStateXml (*this, *xml);
}

void PsychedelicProcessor::loadFactoryPreset (int index)
{
    const auto& fp = Presets::factory (index);
    pushUndo();
    FadeScope fade (*this);
    pattern.loadText (Presets::patternText (fp.pattern));
    applyPatch (fp.patch);
    setParam (PID::seqLen, 16.0f);   setParam (PID::swing, 0.0f);
    setParam (PID::gate, 0.55f);     setParam (PID::transpose, 0.0f);
}

void PsychedelicProcessor::loadFactoryPattern (int index)
{
    pushUndo();
    pattern.loadText (Presets::patternText (Presets::factory (index).pattern));
    setParam (PID::seqLen, 16.0f);
}

void PsychedelicProcessor::toggleFavourite (int presetIndex)
{
    auto it = std::find (favourites.begin(), favourites.end(), presetIndex);
    if (it != favourites.end()) favourites.erase (it); else favourites.push_back (presetIndex);
    saveSettings();
}

juce::File PsychedelicProcessor::getUserPresetFolder()
{
    // visible and easy to find: Documents/Psychedelic/User Presets
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Psychedelic").getChildFile ("User Presets");
}

juce::File PsychedelicProcessor::getLegacyPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Psychedelic").getChildFile ("Presets");
}

bool PsychedelicProcessor::saveUserPreset (const juce::String& name)
{
    auto cleaned = juce::File::createLegalFileName (name.trim());
    if (cleaned.isEmpty()) return false;
    auto folder = getUserPresetFolder();
    if (! folder.createDirectory()) return false;
    auto xml = makeStateXml (*this);
    return xml != nullptr && folder.getChildFile (cleaned + ".psy").replaceWithText (xml->toString());
}

bool PsychedelicProcessor::loadUserPreset (const juce::File& file)
{
    if (auto xml = juce::parseXML (file)) { FadeScope fade (*this); applyStateXml (*this, *xml); return true; }
    return false;
}

// ---------------------------------------------------------------------------
// Randomizer
// ---------------------------------------------------------------------------
void PsychedelicProcessor::randomise (psy::RandomMode mode)
{
    psy::Rnd rng ((unsigned) (juce::Time::currentTimeMillis() & 0x7fffffff) ^ (unsigned) juce::Time::getHighResolutionTicks());

    pushUndo();
    psy::Pattern next;                                            // build everything off to the side first (the slow, checked part)...
    const bool newPattern = (mode == psy::RandomMode::Pattern || mode == psy::RandomMode::Both);
    const bool newSound   = (mode == psy::RandomMode::Sound   || mode == psy::RandomMode::Both);
    if (newPattern) psy::randomPattern (next, rng);
    else            for (int i = 0; i < psy::kMaxSteps; ++i) next.set (i, pattern.get (i));
    psy::Patch p;
    if (newSound) p = psy::randomSound (rng, next);              // checked offline against the pattern that will play

    FadeScope fade (*this);                                       // ...then swap it in with a short click-free fade
    if (newPattern) for (int i = 0; i < psy::kMaxSteps; ++i) pattern.set (i, next.get (i));
    if (newSound)
    {
        applyPatch (p);
        if (mode == psy::RandomMode::Both)
        {
            setParam (PID::seqLen, 16.0f);  setParam (PID::swing, 0.0f);
            setParam (PID::gate, 0.55f);    setParam (PID::transpose, 0.0f);
        }
    }
}

// A/B compare ---------------------------------------------------------------------------------------------
void PsychedelicProcessor::switchSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abActive) return;
    abState[abActive] = makeStateXml (*this);                     // remember where we are
    abActive = slot;
    if (abState[slot] != nullptr)                                 // first time on a slot: it simply starts as a copy of the other
    {
        FadeScope fade (*this);
        applyStateXml (*this, *abState[slot]);
    }
}

// ---------------------------------------------------------------------------
// Pattern tools, copy / paste and undo (message thread only)
// ---------------------------------------------------------------------------
void PsychedelicProcessor::pushUndo()
{
    undoStack.push_back (pattern.toString() + "|" + std::to_string ((int) get (PID::seqLen)));
    if (undoStack.size() > 32) undoStack.erase (undoStack.begin());
}

void PsychedelicProcessor::undoPattern()
{
    if (undoStack.empty()) return;
    const auto s = undoStack.back(); undoStack.pop_back();
    const auto bar = s.find ('|');
    pattern.fromString (s.substr (0, bar));
    if (bar != std::string::npos) setParam (PID::seqLen, (float) std::atoi (s.c_str() + bar + 1));
}

void PsychedelicProcessor::copyPattern()
{
    clipboardText = pattern.toString() + "|" + std::to_string ((int) get (PID::seqLen));
}

void PsychedelicProcessor::pastePattern()
{
    if (clipboardText.empty()) return;
    pushUndo();
    const auto bar = clipboardText.find ('|');
    pattern.fromString (clipboardText.substr (0, bar));
    if (bar != std::string::npos) setParam (PID::seqLen, (float) std::atoi (clipboardText.c_str() + bar + 1));
}

void PsychedelicProcessor::applyPatternTool (PatternTool tool)
{
    using namespace psy::PatternTools;
    const int len = juce::jlimit (1, 16, (int) get (PID::seqLen));
    pushUndo();
    switch (tool)
    {
        case PatternTool::RotateLeft:  rotate (pattern, len, -1); break;
        case PatternTool::RotateRight: rotate (pattern, len, +1); break;
        case PatternTool::OctaveUp:    if (! transposeNotes (pattern, len, +12)) undoStack.pop_back(); break;
        case PatternTool::OctaveDown:  if (! transposeNotes (pattern, len, -12)) undoStack.pop_back(); break;
        case PatternTool::SemiUp:      if (! transposeNotes (pattern, len, +1))  undoStack.pop_back(); break;
        case PatternTool::SemiDown:    if (! transposeNotes (pattern, len, -1))  undoStack.pop_back(); break;
        case PatternTool::Reverse:     reverse (pattern, len); break;
        case PatternTool::Invert:      invert (pattern, len); break;
        case PatternTool::Double:      setParam (PID::seqLen, (float) doubleLength (pattern, len)); break;
        case PatternTool::Halve:       setParam (PID::seqLen, (float) halveLength (pattern, len)); break;
        case PatternTool::Mutate:
        {
            psy::Rnd rng ((unsigned) (juce::Time::currentTimeMillis() & 0x7fffffff) ^ (unsigned) juce::Time::getHighResolutionTicks());
            mutate (pattern, len, rng, 3);
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// MIDI export + settings
// ---------------------------------------------------------------------------
bool PsychedelicProcessor::writePatternMidi (const juce::File& file) const
{
    psy::MidiExportSettings s;
    s.length    = juce::jlimit (1, 16, (int) get (PID::seqLen));
    s.swing     = get (PID::swing);
    s.gate      = get (PID::gate);
    s.transpose = (int) get (PID::transpose);
    s.bpm       = lastBpm.load (std::memory_order_relaxed);

    const auto bytes = psy::buildPatternMidi (pattern, s);
    return file.replaceWithData (bytes.data(), bytes.size());
}

juce::File PsychedelicProcessor::settingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Psychedelic").getChildFile ("settings.xml");
}

void PsychedelicProcessor::loadSettings()
{
    if (auto xml = juce::parseXML (settingsFile()))
    {
        guiScaleAuto = ! xml->hasAttribute ("guiScale");
        const int pct = xml->getIntAttribute ("guiScale", 100);
        guiScalePercent = (pct == 75 || pct == 50 || pct == 25) ? pct : 100;
        autoAudition.store (xml->getBoolAttribute ("autoAudition", true));
        welcomeSeen.store (xml->getBoolAttribute ("welcomeSeen", false));
        favourites.clear();
        for (auto& t : juce::StringArray::fromTokens (xml->getStringAttribute ("favs"), ",", ""))
            if (t.containsOnly ("0123456789") && t.isNotEmpty()) favourites.push_back (t.getIntValue());
    }
}

void PsychedelicProcessor::setGuiScalePercent (int percent)
{
    guiScalePercent = (percent == 75 || percent == 50 || percent == 25) ? percent : 100;
    guiScaleAuto = false;
    saveSettings();
}

void PsychedelicProcessor::setAutoAudition (bool on)
{
    autoAudition.store (on);
    saveSettings();
}

void PsychedelicProcessor::saveSettings() const
{
    juce::XmlElement xml ("PsychedelicSettings");
    if (! guiScaleAuto) xml.setAttribute ("guiScale", guiScalePercent);
    xml.setAttribute ("autoAudition", autoAudition.load());
    xml.setAttribute ("welcomeSeen", welcomeSeen.load());
    { juce::StringArray f; for (int v : favourites) f.add (juce::String (v)); xml.setAttribute ("favs", f.joinIntoString (",")); }
    auto f = settingsFile();
    f.getParentDirectory().createDirectory();
    f.replaceWithText (xml.toString());
}

juce::AudioProcessorEditor* PsychedelicProcessor::createEditor() { return new PsychedelicEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsychedelicProcessor(); }
