// LOW CUT ahead of the distortion: off = unchanged, on = less bass in the distorted path, dry path keeps its bass, no NaN.
#include <cstdio>
#include <cmath>
#include "Distortion.h"
using namespace psy;
static int bad = 0;
#define CHECK(c, m) do { if (!(c)) { printf ("  FAIL: %s\n", m); ++bad; } else printf ("  ok:   %s\n", m); } while (0)
static double bassEnergy (float lowCut, float mix)
{
    Distortion d; d.prepare (88200.0); d.setTone (0.8f); d.setLowCut (lowCut);
    double e = 0; float lp = 0;
    for (int i = 0; i < 88200; ++i)
    {
        const float x = 0.8f * std::sin (6.2831853f * 50.0f * (float) i / 88200.0f);       // 50 Hz bass note
        const float y = d.process (x, 7, 0.6f, mix);
        lp += 0.01f * (y - lp);                                                              // crude low-pass: keeps the bass
        if (i > 20000) e += (double) lp * lp;
        if (! std::isfinite (y)) { ++bad; }
    }
    return e;
}
int main()
{
    printf ("LOW CUT test\n");
    const double off = bassEnergy (20.0f, 1.0f), on = bassEnergy (150.0f, 1.0f), dry = bassEnergy (150.0f, 0.0f), offDry = bassEnergy (20.0f, 0.0f);
    printf ("  bass energy: off %.1f, on(150 Hz) %.1f, dry-mix with lowcut %.1f, dry-mix without %.1f\n", off, on, dry, offDry);
    CHECK (on < off * 0.5, "150 Hz low cut removes most of the bass from the distorted signal");
    CHECK (std::fabs (dry - offDry) < 1e-3 * offDry + 1e-6, "with MIX at 0 the clean bass is untouched");
    CHECK (bad == 0, "output stays finite");
    printf (bad ? "LOW CUT TEST FAILED\n" : "LOW CUT TEST PASSED\n");
    return bad;
}
