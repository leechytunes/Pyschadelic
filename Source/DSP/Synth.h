#pragma once
#include <cmath>
#include "Patch.h"
#include "Engine.h"
#include "Chain.h"
#include "Modulation.h"

namespace psy
{
inline VoiceParams voiceFromPatch (const Patch& p)
{
    VoiceParams v;
    v.waveform = p.wave;  v.sub = p.sub;  v.tuneSemis = p.tune;
    v.cutoffHz = p.cutoff; v.resonance = p.res; v.envMod = p.envmod; v.decaySec = p.decay;
    v.accentAmt = p.accent; v.slideSec = p.slide;
    v.level = std::pow (10.0f, p.level / 20.0f);
    v.distModel = p.distModel; v.distDrive = p.drive; v.distTone = p.distTone; v.distMix = p.distOn ? p.distMix : 0.0f;
    v.distLowCut = p.distLowCut;
    v.attackSec = p.attack;
    return v;
}

// voice + 2 LFOs + modulation matrix + FX chain. The plugin and the offline tools both run exactly this.
class SynthCore
{
public:
    void prepare (double sr)
    {
        fs = sr; engine.prepare (sr); lfo1.setSampleRate (sr); lfo2.setSampleRate (sr); lfo2.seed (987654321u);
        follower.setSampleRate (sr); chain.prepare (sr); reset();
    }
    void reset() { engine.reset(); chain.reset(); follower.reset(); vibPhase = 0.0f; lastEngineOut = 0.0f; noteRand = 0.0f; }
    int  latency() const { return chain.latency(); }

    void noteOn (int note, bool accent, bool slide)
    {
        engine.noteOn (note, accent, slide);
        rng = rng * 1664525u + 1013904223u;
        noteRand = (float) (rng >> 8) / 8388608.0f - 1.0f;           // new random value for every note (-1..1)
    }
    void noteOff()                                  { engine.noteOff(); }
    bool gateOpen() const                           { return engine.isGateOpen(); }

    void process (const Patch& p, double bpm, float bendSemis, float modWheel, float& outL, float& outR)
    {
        VoiceParams v = voiceFromPatch (p);
        Patch pm = p;                                                 // per-sample copy that the matrix may nudge (FX amounts)

        // ---- sources ----
        const float l1 = lfo1.next (p.lfoShape,  lfoRateHz (p.lfo1Sync, p.lfoRate,  bpm));
        const float l2 = lfo2.next (p.lfo2Shape, lfoRateHz (p.lfo2Sync, p.lfo2Rate, bpm));
        ModSources src;
        src.v[SrcLfo1] = l1;                 src.v[SrcLfo2] = l2;
        src.v[SrcFollower] = follower.push (lastEngineOut);
        src.v[SrcWheel] = modWheel;          src.v[SrcAccent] = std::min (1.0f, engine.accentLevel());
        src.v[SrcNoteRandom] = noteRand;     src.v[SrcFilterEnv] = std::min (1.0f, engine.filterEnvLevel());
        const ModOffsets o = evaluateMatrix (p, src);

        // ---- the original single-LFO routing (kept so every older preset sounds the same) ----
        const float l = l1 * p.lfoDepth;
        v.lfoCutoffOct  = (p.lfoTarget == 1) ? l * 2.5f : 0.0f;
        v.lfoResonance  = (p.lfoTarget == 2) ? l * 0.3f : 0.0f;
        v.lfoPitchSemis = (p.lfoTarget == 3) ? l * 3.0f : 0.0f;

        // ---- matrix routing ----
        v.lfoCutoffOct  += o.cutoffOct;
        v.lfoResonance  += o.reso;
        v.lfoPitchSemis += o.pitchSemis;
        v.distDrive = std::clamp (v.distDrive + o.drive, 0.0f, 1.0f);
        v.envMod    = std::clamp (v.envMod + o.envMod, 0.0f, 1.0f);
        v.level     = v.level * std::clamp (1.0f + o.level, 0.0f, 2.0f);
        v.distTone  = std::clamp (v.distTone + o.tone, 0.0f, 1.0f);
        v.distMix   = std::clamp (v.distMix + o.distMix, 0.0f, 1.0f);
        pm.dlyMix   = std::clamp (pm.dlyMix + o.delayMix, 0.0f, 1.0f);
        pm.revMix   = std::clamp (pm.revMix + o.reverbMix, 0.0f, 1.0f);

        vibPhase += 5.5f / (float) fs; if (vibPhase >= 1.0f) vibPhase -= 1.0f;
        v.lfoPitchSemis += bendSemis + modWheel * 0.45f * std::sin (6.2831853f * vibPhase);

        lastEngineOut = engine.process (v);
        chain.process (lastEngineOut, pm, bpm, outL, outR);
    }
private:
    double fs = 44100.0;
    AcidEngine engine; Lfo lfo1, lfo2; Follower follower; FxChain chain;
    float vibPhase = 0.0f, lastEngineOut = 0.0f, noteRand = 0.0f;
    uint32_t rng = 20240601u;
};
} // namespace psy
