// v4 additions: envelope ATTACK, reverb PREDELAY + EARLY/LATE, limiter THRESHOLD + RELEASE, EQ on/off, DISTORTION on/off.
#include <cstdio>
#include <cmath>
#include <vector>
#include "Synth.h"
using namespace psy;
static int bad = 0;
#define CHECK(c, m) do { if (!(c)) { printf ("  FAIL: %s\n", m); ++bad; } else printf ("  ok:   %s\n", m); } while (0)

static std::vector<float> reverbImpulse (float pre, float el, double fs)
{
    Reverb r; r.prepare (fs);
    std::vector<float> out;
    for (int i = 0; i < (int) (fs * 0.4); ++i)
    {
        float l, rr; r.process (i == 0 ? 1.0f : 0.0f, i == 0 ? 1.0f : 0.0f, 0.6f, 0.5f, 1.0f, pre, el, l, rr);
        out.push_back (l - (i == 0 ? 0.65f * 1.0f : 0.0f));
        if (! std::isfinite (l)) ++bad;
    }
    return out;
}
static double energy (const std::vector<float>& v, double fs, double t0, double t1)
{
    double e = 0; for (int i = (int) (t0 * fs); i < (int) (t1 * fs) && i < (int) v.size(); ++i) e += (double) v[(size_t) i] * v[(size_t) i];
    return e;
}
int main()
{
    const double fs = 44100.0;
    printf ("v4 test\n");
    // reverb pre-delay: with 80 ms the first 60 ms after the hit are silent, without it they are not
    auto a = reverbImpulse (0.0f, 0.5f, fs), b = reverbImpulse (80.0f, 0.5f, fs);
    CHECK (energy (a, fs, 0.002, 0.06) > 1e-6, "no predelay: the reverb starts straight away");
    CHECK (energy (b, fs, 0.002, 0.07) < 1e-9, "80 ms predelay: nothing before the delay has passed");
    CHECK (energy (b, fs, 0.085, 0.2) > 1e-6, "80 ms predelay: the reverb arrives afterwards");
    // early / late balance
    auto e0 = reverbImpulse (0.0f, 0.0f, fs), e1 = reverbImpulse (0.0f, 1.0f, fs);
    CHECK (energy (e0, fs, 0.002, 0.06) > energy (e1, fs, 0.002, 0.06), "EARLY side has more early reflections than LATE side");
    CHECK (energy (e1, fs, 0.2, 0.4) > energy (e0, fs, 0.2, 0.4), "LATE side has a louder tail than EARLY side");

    // envelope attack: a slow attack makes the first 15 ms quieter
    auto firstMs = [&] (float att)
    {
        AcidEngine e; e.prepare (fs); VoiceParams v; v.attackSec = att; v.cutoffHz = 3000.0f; v.envMod = 0.0f; v.resonance = 0.1f;
        e.noteOn (48, false, false);
        double s = 0; for (int i = 0; i < (int) (0.015 * fs); ++i) { const float y = e.process (v); s += (double) y * y; if (! std::isfinite (y)) ++bad; }
        return s;
    };
    const double fast = firstMs (0.003f), slow = firstMs (0.2f);
    printf ("  first 15 ms energy: attack 3 ms = %.4f, attack 200 ms = %.4f\n", fast, slow);
    CHECK (slow < fast * 0.2, "ATTACK 200 ms is much softer at the start than 3 ms");

    // limiter threshold pushes harder, release is accepted and stays finite
    auto lim = [&] (float thr, float rel)
    {
        FxChain c; c.prepare (fs); Patch p; p.limOn = 1; p.limGain = 0.0f; p.limThresh = thr; p.limRel = rel; p.revMix = 0.0f; p.dlyMix = 0.0f; p.chMix = 0.0f;
        double e = 0; float l, r;
        for (int i = 0; i < 20000; ++i) { c.process (0.1f * std::sin (6.2831853f * 110.0f * (float) i / (float) fs), p, 125.0, l, r); if (! std::isfinite (l)) ++bad; if (i > 8000) e += (double) l * l; }
        return e;
    };
    CHECK (lim (-12.0f, 80.0f) > lim (0.0f, 80.0f) * 3.0, "THRESH -12 dB makes the output louder than THRESH 0");
    CHECK (std::isfinite (lim (-6.0f, 10.0f)) && std::isfinite (lim (-6.0f, 500.0f)), "RELEASE extremes stay finite");

    // EQ on/off
    auto eqRun = [&] (int on)
    {
        FxChain c; c.prepare (fs); Patch p; p.eqOn = on; p.eqLow = 12.0f; p.limOn = 0; p.revMix = 0.0f; p.dlyMix = 0.0f; p.chMix = 0.0f;
        double e = 0; float l, r;
        for (int i = 0; i < 20000; ++i) { c.process (0.3f * std::sin (6.2831853f * 60.0f * (float) i / (float) fs), p, 125.0, l, r); if (i > 8000) e += (double) l * l; }
        return e;
    };
    CHECK (eqRun (1) > eqRun (0) * 2.0, "EQ on boosts the low end; EQ off leaves it alone");

    // distortion on/off: off equals mix 0
    auto distRun = [&] (int on, float mix)
    {
        SynthCore s; s.prepare (fs); Patch p; p.distOn = on; p.distMix = mix; p.drive = 0.8f; p.limOn = 0; p.revMix = 0.0f; p.dlyMix = 0.0f; p.chMix = 0.0f;
        s.noteOn (40, false, false); double e = 0; float l, r;
        for (int i = 0; i < 20000; ++i) { s.process (p, 125.0, 0.0f, 0.0f, l, r); e += (double) l * l; }
        return e;
    };
    CHECK (std::fabs (distRun (0, 1.0f) - distRun (1, 0.0f)) < 1e-6 * (1.0 + distRun (1, 0.0f)), "DISTORTION off sounds the same as MIX 0");
    CHECK (distRun (1, 1.0f) != distRun (0, 1.0f), "DISTORTION on is different from off");

    printf (bad ? "V4 TEST FAILED\n" : "V4 TEST PASSED\n");
    return bad ? 1 : 0;
}
