#pragma once
#include "Patch.h"
#include "Fx.h"

namespace psy
{
// EQ -> chorus -> delay -> reverb -> limiter, driven by a Patch.
class FxChain
{
public:
    void prepare (double sr)
    {
        fs = sr;
        eq.prepare (sr); chorus.prepare (sr); delay.prepare (sr); reverb.prepare (sr); limiter.prepare (sr);
    }
    void reset() { eq.reset(); chorus.reset(); delay.reset(); reverb.reset(); limiter.reset(); }
    int latency() const { return limiter.latency(); }

    void process (float in, const Patch& p, double bpm, float& outL, float& outR)
    {
        eq.set (p.eqLow, p.eqMid, p.eqMidHz, p.eqHigh);
        const float x = p.eqOn ? eq.process (in) : in;

        float cl, cr;
        chorus.process (x, p.chRate, p.chDepth, p.chMix, cl, cr);

        float dtSamples;
        if (p.dlySync > 0) dtSamples = (float) (StereoDelay::syncBeats (p.dlySync) * 60.0 / std::max (20.0, bpm) * fs);
        else               dtSamples = p.dlyTime * 0.001f * (float) fs;
        float dl, dr;
        delay.process (cl, cr, dtSamples, p.dlyFb, p.dlyMix, dl, dr);

        float rl, rr;
        reverb.process (dl, dr, p.revSize, p.revDamp, p.revMix, p.revPre, p.revEL, rl, rr);

        limiter.process (rl, rr, p.limOn ? (p.limGain - std::min (0.0f, p.limThresh)) : 0.0f, p.limCeil, p.limOn != 0, p.limRel, outL, outR);
    }

private:
    double fs = 44100.0;
    Eq3 eq; Chorus chorus; StereoDelay delay; Reverb reverb; Limiter limiter;
};
} // namespace psy
