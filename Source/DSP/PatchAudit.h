#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include "Synth.h"
#include "Sequencer.h"

// Pyschadelic - offline quality check. Renders a patch with a pattern through the same SynthCore the plugin
// uses, and measures: raw peak (before the limiter), loudness, clipping, silence and harshness.
namespace psy
{
struct AuditResult
{
    float rawPeak = 0, rms = 0, hfRatio = 0, clipFrac = 0, activity = 0;
    bool silent = false, tooLoud = false, harsh = false, bad = false;
};

struct AuditLimits { float harshHf = 0.0030f; float silentRms = 0.03f; float targetPeak = 0.80f; };

inline AuditResult auditPatch (Patch p, const Pattern& pat, int steps = 32, double sr = 44100.0, const AuditLimits& lim = {})
{
    p.limOn = 0;                                 // measure the raw signal, before the limiter
    SynthCore s; s.prepare (sr);
    StepSequencer seq; seq.setPattern (&pat);
    Biquad hp1, hp2;                             // 4th-order high-pass at 9 kHz = "fizz" detector
    {   const double w = 6.283185307 * 9000.0 / sr, c = std::cos (w);
        for (Biquad* b : { &hp1, &hp2 })
        {   const double q = (b == &hp1) ? 0.5412 : 1.3066, al = std::sin (w) / (2 * q), a0 = 1 + al;
            b->b0 = (float) ((1 + c) * 0.5 / a0); b->b1 = (float) (-(1 + c) / a0); b->b2 = b->b0;
            b->a1 = (float) (-2 * c / a0);        b->a2 = (float) ((1 - al) / a0); } }

    const double bpm = p.tempo, dp = bpm / 60.0 / sr;
    const long total = (long) (sr * 60.0 / bpm * steps / 4.0), skip = (long) (0.15 * sr);
    double ppq = 0, sum = 0, hf = 0; long n = 0, clip = 0, active = 0; float pk = 0;
    for (long i = 0; i < total; ++i, ppq += dp)
    {
        const auto ev = seq.tick (ppq, 16, 0.0f, 0.55f);
        if (ev.noteOff) s.noteOff();
        if (ev.noteOn)  s.noteOn (36 + ev.data.pitchOffset(), ev.data.accent, ev.slide);
        float l, r; s.process (p, bpm, 0.0f, 0.0f, l, r);
        const float m = 0.5f * (l + r);
        if (! std::isfinite (m)) { AuditResult a; a.bad = true; return a; }
        if (i < skip) continue;
        const float h = hp2.run (hp1.run (m));
        sum += (double) m * m; hf += (double) h * h; ++n;
        const float a = std::max (std::fabs (l), std::fabs (r));
        pk = std::max (pk, a); if (a > 0.98f) ++clip; if (a > 0.02f) ++active;
    }
    AuditResult a;
    a.rawPeak = pk; a.rms = (float) std::sqrt (sum / std::max (1L, n));
    a.hfRatio = (float) (hf / std::max (1e-12, sum)); a.clipFrac = (float) clip / (float) std::max (1L, n);
    a.activity = (float) active / (float) std::max (1L, n);
    a.silent  = a.rms < lim.silentRms || a.activity < 0.12f;
    a.tooLoud = a.clipFrac > 0.002f;
    a.harsh   = a.hfRatio > lim.harshHf;
    a.bad     = a.silent || a.tooLoud || a.harsh;
    return a;
}

// Set patch.level so the raw peak lands on the target. Returns the audit of the final result.
inline AuditResult normalisePatchLevel (Patch& p, const Pattern& pat, const AuditLimits& lim = {})
{
    for (int pass = 0; pass < 3; ++pass)
    {
        const AuditResult a = auditPatch (p, pat, 32, 44100.0, lim);
        if (a.rawPeak < 1e-4f) break;
        const float diff = 20.0f * std::log10 (lim.targetPeak / a.rawPeak);
        p.level = std::clamp (p.level + diff, -24.0f, 6.0f);
        if (std::fabs (diff) < 0.4f) break;
    }
    return auditPatch (p, pat, 32, 44100.0, lim);
}
} // namespace psy
