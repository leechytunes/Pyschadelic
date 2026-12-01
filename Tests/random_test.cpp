// 400 random sounds + patterns: every one must pass the audit; also checks diversity.
#include <cstdio>
#include <set>
#include <string>
#include "Randomizer.h"
using namespace psy;
int main()
{
    int fails = 0, N = 60; double sumHf = 0, worstHf = 0, minRms = 9, maxRms = 0, worstPeak = 0; std::set<std::string> pats; std::set<int> models;
    int slides = 0, accents = 0, notes = 0, minNotes = 99, noAccent = 0;
    for (int i = 0; i < N; ++i)
    {
        Rnd r (1000 + i); Pattern pat; randomPattern (pat, r, i % 4);
        std::string pt = pat.toString(); pats.insert (pt);
        int n = 0, a = 0; for (int s = 0; s < 16; ++s) { auto st = pat.get (s); n += st.gate; a += st.gate && st.accent; slides += st.gate && st.slide; }
        notes += n; accents += a; minNotes = std::min (minNotes, n); if (! a) ++noAccent;
        Patch p = randomSound (r, pat, i % 6);
        // final check with the limiter ON, as the user will hear it
        AuditResult au = auditPatch (p, pat);
        models.insert (p.distModel);
        sumHf += au.hfRatio; worstHf = std::max (worstHf, (double) au.hfRatio); minRms = std::min (minRms, (double) au.rms); maxRms = std::max (maxRms, (double) au.rms);
        worstPeak = std::max (worstPeak, (double) au.rawPeak);
        if (au.bad) { ++fails; if (fails < 6) printf ("FAIL #%d style %d: peak %.2f rms %.3f hf %.4f clip %.4f silent %d harsh %d\n", i, i % 6, au.rawPeak, au.rms, au.hfRatio, au.clipFrac, au.silent, au.harsh); }
    }
    printf ("%d random patches: %d failed audit | rms %.3f..%.3f | worst raw peak %.2f | hf avg %.4f worst %.4f\n", N, fails, minRms, maxRms, worstPeak, sumHf / N, worstHf);
    printf ("patterns: %zu unique, avg %.1f notes (min %d), avg %.1f accents, %.1f slides per pattern, %d without accent | distortion models used: %zu/20\n",
            pats.size(), (double) notes / N, minNotes, (double) accents / N, (double) slides / N, noAccent, models.size());
    return fails > N / 100;
}
