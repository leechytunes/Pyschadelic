// Torture test: all 20 distortion models x resonance x cutoff (12 Hz..18 kHz) x sample rates x extreme FX settings.
// Nothing may be NaN/inf, and the limited output must never pass the ceiling.
#include <cstdio>
#include <cmath>
#include "Synth.h"
using namespace psy;
int main()
{
    int bad = 0, runs = 0; float worst = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    for (int model = 0; model < kNumDistModels; ++model)
    for (float res : { 0.0f, 0.7f, 1.0f })
    for (float cut : { 12.0f, 800.0f, 18000.0f })
    for (int wave = 0; wave < 2; ++wave)
    {
        Patch p; p.wave = wave; p.distModel = model; p.res = res; p.cutoff = cut; p.drive = 1.0f; p.distTone = 1.0f; p.envmod = 1.0f; p.accent = 1.0f;
        p.sub = 1.0f; p.eqLow = 12; p.eqMid = 12; p.eqHigh = 12; p.chMix = 1; p.chDepth = 1; p.dlyFb = 0.92f; p.dlyMix = 1; p.revSize = 1; p.revMix = 1;
        p.limOn = 1; p.limGain = 12; p.limCeil = -1; p.lfoTarget = 1 + (runs % 3); p.lfoDepth = 1; p.lfoRate = 20; p.level = 6; p.dlySync = runs % 7;
        SynthCore s; s.prepare (sr); float pk = 0; const float ceil = std::pow (10.0f, -1.0f / 20.0f);
        for (int n = 0; n < (int) (sr * 0.7); ++n)
        {
            if (n % 5000 == 0) s.noteOn (24 + (n / 5000) % 30, n % 10000 == 0, n % 15000 == 0);
            if (n % 5000 == 3500) s.noteOff();
            float l, r; s.process (p, 130.0, 0.0f, 1.0f, l, r);
            if (! std::isfinite (l) || ! std::isfinite (r)) { ++bad; break; }
            pk = std::max (pk, std::max (std::fabs (l), std::fabs (r)));
        }
        if (pk > ceil + 1e-4f) { ++bad; if (bad < 5) printf ("OVER CEILING model %d res %.1f cut %.0f sr %.0f: %.3f\n", model, res, cut, sr, pk); }
        worst = std::max (worst, pk); ++runs;
    }
    printf ("%d extreme runs, problems %d, worst limited peak %.3f (ceiling 0.891)\n", runs, bad, worst);
    return bad;
}
