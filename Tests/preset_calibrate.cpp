// Offline preset calibrator: sets each preset's level (raw peak -> 0.80), repairs harshness by easing tone/drive,
// and prints calib.json for the generator. The 11 hand-designed "premium & clean" presets are held to a stricter limit.
#include <cstdio>
#include <set>
#include <string>
#include "PatchAudit.h"
#include "Presets.h"
using namespace psy;
int main (int argc, char** argv)
{
    std::set<std::string> clean = { "Sunrise Bassline","Fizzing Lead","Chrome Whistle","Piercing Slime","Steel Shutters","Rust Belt","Sweat Drip","Gaffer Tape","Bunker Party","Last Orders","Velvet Loop" };
    const bool report = argc > 1;
    printf ("{\n"); int hard = 0, N = Presets::numFactory();
    for (int i = 0; i < N; ++i)
    {
        const auto& fp = Presets::factory (i);
        Patch p = fp.patch; Pattern pat; pat.loadText (Presets::patternText (fp.pattern));
        AuditLimits lim; if (clean.count (fp.name)) lim.harshHf = 0.0012f;
        AuditResult a = normalisePatchLevel (p, pat, lim);
        for (int fix = 0; fix < 6 && a.harsh; ++fix) { p.distTone = std::max (0.2f, p.distTone * 0.85f); p.drive = std::max (0.05f, p.drive * 0.92f); a = normalisePatchLevel (p, pat, lim); }
        if (a.bad) { ++hard; fprintf (stderr, "UNRESOLVED: %-22s peak %.2f rms %.3f hf %.4f silent %d harsh %d\n", fp.name, a.rawPeak, a.rms, a.hfRatio, a.silent, a.harsh); }
        if (report) fprintf (stderr, "%-3d %-22s lvl %+5.1f  tone %.2f drv %.2f  peak %.2f rms %.3f hf %.4f%s\n", i, fp.name, p.level, p.distTone, p.drive, a.rawPeak, a.rms, a.hfRatio, clean.count (fp.name) ? "  [clean]" : "");
        printf ("  \"%s\": {\"level\": %.1f, \"distTone\": %.2f, \"drive\": %.2f}%s\n", fp.name, p.level, p.distTone, p.drive, i < N - 1 ? "," : "");
    }
    printf ("}\n"); fprintf (stderr, "unresolved: %d / %d\n", hard, N);
    return hard;
}
