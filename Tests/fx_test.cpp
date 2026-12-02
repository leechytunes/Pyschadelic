#include <cstdio>
#include <cmath>
#include <vector>
#include "Fx.h"
using namespace psy;
static int bad = 0;
#define CHECK(c, msg) do { if (!(c)) { printf ("  FAIL: %s\n", msg); ++bad; } else printf ("  ok:   %s\n", msg); } while (0)

int main()
{
    const double fs = 48000.0;
    // ---- EQ: gains at 60 Hz / 1 kHz / 10 kHz
    {
        auto gain = [&] (float lo, float mi, float mf, float hi, double f)
        {
            Eq3 e; e.prepare (fs); e.set (lo, mi, mf, hi); double s = 0, si = 0;
            for (int i = 0; i < (int) fs; ++i) { float x = (float) std::sin (6.2831853 * f * i / fs) * 0.1f; float y = e.process (x); if (i > 24000) { s += y * y; si += x * x; } }
            return 20 * std::log10 (std::sqrt (s / si));
        };
        printf ("EQ\n");
        CHECK (std::fabs (gain (6, 0, 1000, 0, 40) - 6) < 1.5, "low shelf +6 dB at 40 Hz");
        CHECK (std::fabs (gain (0, 6, 1000, 0, 1000) - 6) < 0.5, "mid +6 dB at 1 kHz");
        CHECK (std::fabs (gain (0, 0, 1000, -8, 12000) + 8) < 1.5, "high shelf -8 dB at 12 kHz");
        CHECK (std::fabs (gain (0, 0, 1000, 0, 1000)) < 0.01, "flat when all zero");
    }
    // ---- limiter: nothing may pass the ceiling, even with +12 dB in and nasty input
    {
        printf ("Limiter\n");
        Limiter lim; lim.prepare (fs); float peak = 0; double dcBad = 0; int nan = 0;
        for (int i = 0; i < (int) fs * 2; ++i)
        {
            float x = (i % 24000 < 600 ? 1.8f : 0.5f) * (float) std::sin (6.2831853 * 110.0 * i / fs);
            if (i == 5000) x = 4.0f;
            float l, r; lim.process (x, -x, 12.0f, -1.0f, true, 80.0f, l, r);
            if (! std::isfinite (l)) ++nan; peak = std::max (peak, std::fabs (l)); dcBad += l;
        }
        const float ceil = std::pow (10.0f, -1.0f / 20.0f);
        printf ("  peak %.4f (ceiling %.4f)\n", peak, ceil);
        CHECK (peak <= ceil + 1e-5f, "output never exceeds ceiling");
        CHECK (nan == 0, "no NaN");
        Limiter lim2; lim2.prepare (fs); float y1 = 0, yl, yr; for (int i = 0; i < 4800; ++i) lim2.process (0.3f, 0.3f, 0.0f, -0.3f, true, 80.0f, yl, yr), y1 = yl;
        CHECK (std::fabs (y1 - 0.3f) < 0.002f, "quiet signal passes untouched");
    }
    // ---- reverb: stable, decays, bigger size = longer tail
    {
        printf ("Reverb\n");
        auto tail = [&] (float size)
        {
            Reverb r; r.prepare (fs); double late = 0; float l, rr; bool fin = true;
            for (int i = 0; i < (int) fs * 8; ++i)
            {
                r.process (i == 0 ? 1.0f : 0.0f, i == 0 ? 1.0f : 0.0f, size, 0.5f, 1.0f, 0.0f, 0.5f, l, rr);
                if (! std::isfinite (l)) fin = false;
                if (i > (int) (fs * 4)) late += l * l;
            }
            return fin ? late : -1.0;
        };
        double a = tail (0.2f), b = tail (0.6f), c = tail (1.0f);
        printf ("  tail energy 4-8 s: size .2 = %.2e, .6 = %.2e, 1.0 = %.2e\n", a, b, c);
        CHECK (a >= 0 && b >= 0 && c >= 0, "finite at every size");
        CHECK (a < b && b < c, "larger size gives a longer tail");
        CHECK (c < 5.0, "maximum size still decays (no runaway)");
    }
    // ---- delay + chorus smoke test
    {
        printf ("Delay / Chorus\n");
        StereoDelay d; d.prepare (fs); Chorus ch; ch.prepare (fs); float l, r; int nan = 0; float pk = 0;
        for (int i = 0; i < (int) fs * 3; ++i)
        {
            float x = (i % 12000 < 200) ? 0.8f : 0.0f, cl, cr;
            ch.process (x, 0.8f, 0.7f, 0.6f, cl, cr);
            d.process (cl, cr, 0.375f * (float) fs, 0.92f, 0.8f, l, r);
            if (! std::isfinite (l) || ! std::isfinite (r)) ++nan; pk = std::max (pk, std::fabs (l));
        }
        printf ("  peak at max feedback %.2f\n", pk);
        CHECK (nan == 0 && pk < 6.0f, "stable at max feedback");
        // delay lands at the right time: impulse -> echo at 0.25 s
        StereoDelay d2; d2.prepare (fs); int echoAt = -1; float a, b;
        for (int i = 0; i < (int) fs; ++i) { d2.process (i == 0 ? 1.0f : 0.0f, i == 0 ? 1.0f : 0.0f, 0.25f * (float) fs, 0.0f, 1.0f, a, b); if (i > 100 && std::fabs (a) > 0.2f && echoAt < 0) echoAt = i; }
        printf ("  echo at %.1f ms (expected 250)\n", 1000.0 * echoAt / fs);
        CHECK (std::fabs (echoAt - 0.25 * fs) < 40, "delay time is accurate");
    }
    printf ("%s (%d problems)\n", bad ? "FAILED" : "ALL OK", bad);
    return bad;
}
