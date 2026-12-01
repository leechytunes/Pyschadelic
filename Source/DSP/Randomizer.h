#pragma once
#include <random>
#include <cmath>
#include <algorithm>
#include "Patch.h"
#include "Sequencer.h"
#include "Modulation.h"
#include "PatchAudit.h"

// Pyschadelic - "production-ready" random sounds and patterns.
//  * Sound   : picks a musical style, rolls every control inside that style's sensible range, then renders the
//              result offline and rejects/repairs it if it is silent, clipping or harsh.
//  * Pattern : builds a 16-step acid line in a scale with accents and slides (never empty, always has a root).
//  * Both    : pattern first, then a sound that was checked against that exact pattern.
namespace psy
{
enum class RandomMode { Sound = 0, Pattern = 1, Both = 2 };

struct Rnd
{
    std::mt19937 g;
    explicit Rnd (unsigned seed) : g (seed) {}
    float f (float a, float b) { return std::uniform_real_distribution<float> (a, b) (g); }
    int   i (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (g); }
    bool  chance (float p)     { return f (0.0f, 1.0f) < p; }
    float logf (float a, float b) { return std::exp (f (std::log (a), std::log (b))); }
    template <class T> T pick (std::initializer_list<T> l) { return *(l.begin() + i (0, (int) l.size() - 1)); }
};

// ----------------------------------------------------------------------------------------- patterns
inline void randomPattern (Pattern& pat, Rnd& r, int style = -1)
{
    static const int minor[]  = { 0, 2, 3, 5, 7, 8, 10 }, phryg[] = { 0, 1, 3, 5, 7, 8, 10 },
                     penta[]  = { 0, 3, 5, 7, 10 },        blues[] = { 0, 3, 5, 6, 7, 10 },
                     harm[]   = { 0, 2, 3, 5, 7, 8, 11 };
    struct Sc { const int* d; int n; };
    const Sc scales[] = { { minor, 7 }, { phryg, 7 }, { penta, 5 }, { blues, 6 }, { harm, 7 } };
    if (style < 0) style = r.i (0, 3);
    const Sc sc = scales[r.pick<int> ({ 0, 1, 2, 3, 4, 0, 2 })];
    const int root = r.pick<int> ({ 0, 0, 2, 3, 5, 7, 9, 10 });

    for (int attempt = 0; attempt < 20; ++attempt)
    {
        pat.clear();
        const float dens = style == 2 ? r.f (0.85f, 1.0f) : (style == 1 ? r.f (0.55f, 0.8f) : r.f (0.65f, 0.92f));
        const float up   = style == 1 ? 0.4f : 0.18f;
        const float acc  = style == 2 ? 0.22f : 0.28f;
        const float sld  = style == 1 ? 0.30f : 0.16f;
        bool prevGate = false;
        for (int s = 0; s < 16; ++s)
        {
            Step st;
            const bool beat = (s % 4 == 0);
            st.gate = beat ? r.chance (0.92f) : r.chance (dens);
            if (style == 2 && s % 4 != 0) st.gate = r.chance (0.95f);
            if (! st.gate) { prevGate = false; pat.set (s, st); continue; }

            int deg = (style == 2 && ! r.chance (0.25f)) ? 0 : sc.d[r.i (0, sc.n - 1)];
            if (s == 0 && r.chance (0.7f)) deg = 0;                        // anchor the loop on the root
            st.semitone = (root + deg) % 12;
            st.octave   = r.chance (up) ? 1 : (r.chance (0.07f) ? -1 : 0);
            st.accent   = r.chance (acc) && ! (s > 0 && pat.get (s - 1).accent);       // no accent pile-ups
            st.slide    = prevGate && r.chance (sld);
            prevGate = true;
            pat.set (s, st);
        }
        int notes = 0, accents = 0; for (int s = 0; s < 16; ++s) { notes += pat.get (s).gate; accents += pat.get (s).accent && pat.get (s).gate; }
        if (notes >= 7 && accents >= 1) return;
    }
}

// ----------------------------------------------------------------------------------------- sounds
struct Style
{
    float cutLo, cutHi, resLo, resHi, envLo, envHi, decLo, decHi, accLo, accHi, sldLo, sldHi, subLo, subHi, drvLo, drvHi, toneLo, toneHi;
    float dlyLo, dlyHi, revLo, revHi, chLo, chHi, tempoLo, tempoHi;
    int models[6]; int nModels;
};

// 0 Classic 303, 1 Squelch Lead, 2 Warehouse, 3 Hypnotic, 4 Rolling Bass, 5 Dark Acid
inline const Style& styleFor (int s)
{
    static const Style st[6] =
    {
        { 350,1100, .60f,.85f, .40f,.75f, .20f,.60f, .5f,.8f, .05f,.09f, 0,.12f, .05f,.30f, .55f,.85f, .05f,.20f, .03f,.12f, 0,.10f, 118,135, {0,1,2,3,6,7}, 6 },
        { 700,2500, .78f,.92f, .60f,.90f, .25f,.70f, .6f,.9f, .06f,.15f, 0,.15f, .15f,.45f, .50f,.80f, .15f,.40f, .10f,.30f, .05f,.25f, 126,140, {3,7,10,13,14,17}, 6 },
        { 500,2200, .50f,.82f, .50f,.90f, .10f,.35f, .7f,1.0f, .03f,.07f, 0,.30f, .35f,.75f, .45f,.75f, .10f,.30f, .08f,.25f, 0,.10f, 135,150, {4,5,7,8,11,19}, 6 },
        { 300,1000, .70f,.90f, .20f,.55f, .50f,1.4f, .3f,.6f, .10f,.25f, .10f,.50f, .05f,.30f, .50f,.80f, .30f,.60f, .30f,.60f, .10f,.35f, 112,128, {0,2,10,12,14,17}, 6 },
        { 180,550,  .30f,.62f, .20f,.50f, .12f,.35f, .3f,.6f, .04f,.10f, .40f,1.0f, .10f,.40f, .45f,.75f, 0,.20f, 0,.15f, 0,.10f, 125,140, {0,1,2,7,10,11}, 6 },
        { 400,1600, .70f,.92f, .50f,.90f, .15f,.50f, .7f,1.0f, .03f,.09f, 0,.40f, .45f,.85f, .40f,.70f, .10f,.35f, .10f,.35f, 0,.10f, 132,150, {4,5,7,9,18,19}, 6 },
    };
    return st[std::clamp (s, 0, 5)];
}

inline Patch randomSoundRaw (Rnd& r, int style, const Patch& keep)
{
    const Style& s = styleFor (style);
    Patch p;
    p.wave = r.chance (style == 4 ? 0.55f : 0.25f) ? 1 : 0;
    p.tune = 0.0f;
    p.sub = r.f (s.subLo, s.subHi);
    p.cutoff = r.logf (s.cutLo, s.cutHi);
    p.res = r.f (s.resLo, s.resHi);
    p.envmod = r.f (s.envLo, s.envHi);
    p.decay = r.logf (std::max (0.05f, s.decLo), s.decHi);
    p.accent = r.f (s.accLo, s.accHi);
    p.slide = r.f (s.sldLo, s.sldHi);
    p.distModel = s.models[r.i (0, s.nModels - 1)];
    p.drive = r.f (s.drvLo, s.drvHi);
    p.distTone = r.f (s.toneLo, s.toneHi);
    p.distMix = r.f (0.7f, 1.0f);
    p.eqLow = r.f (0.0f, 3.0f); p.eqMid = r.f (-2.0f, 2.0f); p.eqMidHz = r.logf (500, 3000); p.eqHigh = r.f (-3.0f, 1.0f);
    p.chRate = r.f (0.4f, 1.6f); p.chDepth = r.f (0.3f, 0.7f); p.chMix = r.chance (0.35f) ? r.f (0.15f, 0.45f) : 0.0f;
    p.dlySync = r.pick<int> ({ 0, 2, 3, 4, 3, 2 });
    p.dlyTime = r.f (180.0f, 420.0f); p.dlyFb = r.f (0.25f, 0.55f); p.dlyMix = r.f (s.dlyLo, s.dlyHi);
    p.revSize = r.f (0.35f, 0.8f); p.revDamp = r.f (0.4f, 0.8f); p.revMix = r.f (s.revLo, s.revHi);
    p.limOn = 1; p.limGain = r.f (0.0f, 2.5f); p.limCeil = -1.0f;
    p.lfoTarget = 0; p.lfoDepth = 0; p.lfoShape = 0; p.lfoRate = 1.0f;
    if (r.chance (style == 3 ? 0.8f : 0.3f))
    {
        p.lfoTarget = r.pick<int> ({ 1, 1, 2, 3 });
        p.lfoShape  = r.pick<int> ({ 0, 1, 0, 2 });
        p.lfoRate   = style == 3 ? r.logf (0.08f, 1.0f) : r.logf (0.25f, 5.0f);
        p.lfoDepth  = p.lfoTarget == 3 ? r.f (0.03f, 0.12f) : r.f (0.12f, 0.45f);
    }
    // ---- v3: LFO 2 + 0..3 musical matrix routings (every one of these is checked by the offline audit too)
    p.lfo1Sync = (style == 3 && r.chance (0.4f)) ? r.pick<int> ({ 3, 4, 5 }) : 0;
    p.lfo2Shape = r.pick<int> ({ 0, 1, 0, 3 });
    p.lfo2Sync = r.chance (0.5f) ? r.pick<int> ({ 3, 4, 5, 6 }) : 0;
    p.lfo2Rate = r.logf (0.1f, 3.0f);
    struct Route { int src, dst; float lo, hi; };
    static const Route routes[] =
    {
        { SrcAccent,     DstCutoff,    0.10f, 0.35f }, { SrcAccent,     DstDrive,     0.10f, 0.35f },
        { SrcFollower,   DstCutoff,    0.08f, 0.25f }, { SrcLfo2,       DstCutoff,    0.08f, 0.30f },
        { SrcLfo2,       DstDistMix,  -0.30f, 0.30f }, { SrcNoteRandom, DstCutoff,    0.05f, 0.20f },
        { SrcNoteRandom, DstReso,      0.05f, 0.15f }, { SrcLfo2,       DstDelayMix,  0.10f, 0.30f },
        { SrcFilterEnv,  DstDrive,     0.10f, 0.30f }, { SrcWheel,      DstCutoff,    0.30f, 0.60f },
        { SrcLfo2,       DstPitch,     0.004f, 0.012f }, { SrcAccent,   DstReverbMix, 0.10f, 0.30f },
    };
    const int nRoutes = r.pick<int> ({ 0, 1, 1, 2, 2, 3 });
    for (int k = 0; k < nRoutes; ++k)
    {
        const Route& rt = routes[r.i (0, (int) (sizeof (routes) / sizeof (routes[0])) - 1)];
        p.mod[k].src = rt.src; p.mod[k].dst = rt.dst; p.mod[k].amt = r.f (rt.lo, rt.hi);
        if (rt.src == SrcLfo2 && p.lfo2Rate > 2.0f) p.lfo2Rate = 1.0f;
    }
    p.tempo = (float) r.i ((int) s.tempoLo, (int) s.tempoHi);
    p.level = -3.0f;
    p.eqMid = std::clamp (p.eqMid, -12.0f, 12.0f);
    (void) keep;
    return p;
}

// Makes a sound that passes the offline checks for this pattern. Falls back to a safe version of the last try.
inline Patch randomSound (Rnd& r, const Pattern& pat, int style = -1)
{
    if (style < 0) style = r.pick<int> ({ 0, 0, 1, 1, 2, 3, 4, 5, 5 });
    Patch best; bool have = false; float bestScore = 1e9f;
    for (int attempt = 0; attempt < 8; ++attempt)
    {
        Patch p = randomSoundRaw (r, style, best);
        AuditResult a = normalisePatchLevel (p, pat);
        // repair passes: if it is harsh, close the tone filter / back off drive and resonance, then re-level
        for (int fix = 0; fix < 3 && (a.harsh || a.silent || a.tooLoud); ++fix)
        {
            if (a.harsh)  { p.distTone = std::max (0.15f, p.distTone * 0.7f); p.drive *= 0.8f; p.res = std::min (p.res, 0.9f - 0.04f * fix); p.cutoff = std::min (p.cutoff, 3500.0f); }
            if (a.silent) { p.cutoff = std::min (p.cutoff * 1.5f, 6000.0f); p.envmod = std::min (1.0f, p.envmod + 0.15f); p.res *= 0.9f; p.level = std::min (6.0f, p.level + 6.0f); }
            a = normalisePatchLevel (p, pat);
        }
        const float score = (a.harsh ? 2.0f : 0.0f) + (a.silent ? 5.0f : 0.0f) + (a.tooLoud ? 1.0f : 0.0f) + a.hfRatio;
        if (score < bestScore) { bestScore = score; best = p; have = true; }
        if (! a.bad) return p;
    }
    if (! have) best = Patch{};
    return best;
}
} // namespace psy
