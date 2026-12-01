// Measures every distortion model: finite? bounded? level-matched? Prints suggested kDistNorm values.
//   ./dist_test            -> report
//   ./dist_test --norm     -> only prints the 20 norm numbers
#include <cstdio>
#include <cstring>
#include <vector>
#include <cmath>
#include "Distortion.h"
using namespace psy;

struct R { double rms, peak; bool ok; };
static R run (int model, float drive, float norm, float tone = 1.0f, float mix = 1.0f)
{
    const double fs = 88200.0;
    Distortion d; d.prepare (fs); d.setTone (tone);
    double s = 0, pk = 0; long n = 0; bool ok = true;
    // test signal like the filter output: a decaying saw-ish low note, amplitude ~0.45
    double ph = 0, env = 1.0;
    for (int i = 0; i < (int) fs; ++i)
    {
        ph += 110.0 / fs; if (ph >= 1) ph -= 1;
        env = 0.5 + 0.5 * std::exp (-i / (0.25 * fs));
        float x = (float) (0.45 * env * (0.8 * std::sin (6.2831853 * ph) + 0.35 * std::sin (12.566 * ph) + 0.2 * std::sin (18.85 * ph)));
        float y = d.process (x, model, drive, mix);
        if (! std::isfinite (y)) { ok = false; break; }
        y *= (norm > 0 ? 1.0f : 1.0f);
        if (i > (int) (0.1 * fs)) { s += (double) y * y; ++n; pk = std::max (pk, (double) std::fabs (y)); }
    }
    return { std::sqrt (s / std::max (1L, n)), pk, ok };
}
int main (int argc, char** argv)
{
    const bool normOnly = argc > 1 && ! std::strcmp (argv[1], "--norm");
    if (normOnly)
    {
        const double target[3] = { 0.21, 0.30, 0.34 };
        const float drv[3] = { 0.1f, 0.5f, 1.0f };
        for (int m = 0; m < kNumDistModels; ++m)
        {
            printf ("    { ");
            for (int k = 0; k < 3; ++k)
                printf ("%.4ff%s", target[k] / std::max (1e-6, run (m, drv[k], 1.0f).rms), k < 2 ? ", " : "");
            printf (" },%s\n", "");
        }
        return 0;
    }
    int bad = 0; double worstPk = 0, minR = 9, maxR = 0;
    printf ("%-14s | rms @ drive .1 .3 .5 .75 1.0     | peak@1.0 | notes\n", "model");
    for (int m = 0; m < kNumDistModels; ++m)
    {
        double r[5]; int k = 0; double pk1 = 0; bool ok = true;
        for (float dr : { 0.1f, 0.3f, 0.5f, 0.75f, 1.0f }) { R x = run (m, dr, 1.0f); r[k++] = x.rms; ok = ok && x.ok; if (dr == 1.0f) pk1 = x.peak; }
        R t = run (m, 1.0f, 1.0f, 0.0f); ok = ok && t.ok;     // tone fully closed
        R mx = run (m, 1.0f, 1.0f, 1.0f, 0.0f); ok = ok && mx.ok;
        for (int i = 1; i < 5; ++i) { minR = std::min (minR, r[i]); maxR = std::max (maxR, r[i]); }
        worstPk = std::max (worstPk, pk1);
        const bool loud = pk1 > 1.6, quiet = r[2] < 0.12;
        printf ("%-14s | %.2f %.2f %.2f %.2f %.2f | %.2f | %s%s%s\n", kDistNames[m], r[0], r[1], r[2], r[3], r[4], pk1, ok ? "" : "NAN! ", loud ? "LOUD " : "", quiet ? "QUIET" : "");
        if (! ok || loud || quiet) ++bad;
    }
    printf ("levels from drive .3 to 1.0: %.2f .. %.2f rms, worst peak %.2f, problems %d\n", minR, maxR, worstPk, bad);
    return bad;
}
