// Modulation matrix + LFO 2 + LFO sync: scaling, routing, safety.
#include <cstdio>
#include <cmath>
#include <vector>
#include <random>
#include "Synth.h"
using namespace psy;
static int bad = 0;
#define CHECK(c, msg) do { if (!(c)) { printf ("  FAIL: %s\n", msg); ++bad; } else printf ("  ok:   %s\n", msg); } while (0)

static Patch base()
{
    Patch p; p.res = 0.3f; p.cutoff = 900.0f; p.envmod = 0.0f; p.accent = 0.8f; p.limOn = 0; p.dlyMix = 0; p.revMix = 0; p.chMix = 0; p.drive = 0.0f; p.level = 0.0f; p.tempo = 120;
    return p;
}
// render `sec` seconds of one held note (or several via callback); returns mono
static std::vector<float> render (const Patch& p, double sec, int note, bool accent, double fs = 44100.0)
{
    SynthCore s; s.prepare (fs); s.noteOn (note, accent, false);
    std::vector<float> o; for (long i = 0; i < (long) (sec * fs); ++i) { float l, r; s.process (p, 120.0, 0, 0, l, r); o.push_back (0.5f * (l + r)); }
    return o;
}
static double hfEnergy (const std::vector<float>& x, size_t a, size_t b)      // crude "brightness": energy of the first difference
{ double e = 0, t = 0; for (size_t i = a + 1; i < b && i < x.size(); ++i) { double d = x[i] - x[i - 1]; e += d * d; t += (double) x[i] * x[i]; } return e / std::max (1e-12, t); }
static double freq (const std::vector<float>& x, double fs, size_t a, size_t b)
{ int c = 0; long f = -1, l = -1; for (size_t i = a; i + 1 < b; ++i) if (x[i] <= 0 && x[i + 1] > 0) { if (f < 0) f = (long) i; l = (long) i; ++c; } return c < 3 ? 0 : (c - 1) / ((l - f) / fs); }

int main()
{
    printf ("1) matrix maths\n");
    { Patch p; ModSources s; s.v[SrcLfo2] = 1.0f; s.v[SrcAccent] = 0.5f;
      p.mod[0] = { SrcLfo2, DstCutoff, 0.5f }; p.mod[1] = { SrcAccent, DstDrive, -1.0f }; p.mod[2] = { SrcLfo2, DstCutoff, 0.25f }; p.mod[3] = { SrcOff, DstReso, 1.0f }; p.mod[4] = { SrcLfo1, DstOff, 1.0f };
      auto o = evaluateMatrix (p, s);
      CHECK (std::fabs (o.cutoffOct - (0.5f + 0.25f) * 4.0f) < 1e-5, "two slots to the same target add up (0.75 x 4 octaves)");
      CHECK (std::fabs (o.drive - (-0.5f * 0.6f)) < 1e-5, "negative amount inverts the source");
      CHECK (o.reso == 0.0f && o.pitchSemis == 0.0f, "source=Off and destination=Off slots do nothing"); }
    CHECK (std::fabs (lfoRateHz (5, 3.0f, 120.0) - 2.0f) < 1e-4, "sync 1/4 at 120 BPM = 2.00 Hz");
    CHECK (std::fabs (lfoRateHz (3, 3.0f, 120.0) - 0.5f) < 1e-4, "sync 1 bar at 120 BPM = 0.50 Hz");
    CHECK (std::fabs (lfoRateHz (0, 3.0f, 120.0) - 3.0f) < 1e-6, "free = the Hz knob");

    printf ("2) no routing = exactly the old sound\n");
    { Patch a = base(), b = base(); b.mod[0] = { SrcLfo2, DstCutoff, 0.0f }; b.mod[1] = { SrcAccent, DstDrive, 0.0f }; b.lfo2Shape = 3; b.lfo2Rate = 7.0f;
      auto x = render (a, 0.5, 40, true), y = render (b, 0.5, 40, true); double d = 0; for (size_t i = 0; i < x.size(); ++i) d = std::max (d, (double) std::fabs (x[i] - y[i]));
      CHECK (d < 1e-6, "amount 0 gives a bit-identical signal"); }

    printf ("3) routes really move the sound\n");
    { Patch a = base(), b = base(); b.mod[0] = { SrcAccent, DstCutoff, 0.6f };
      auto x = render (a, 0.6, 40, true), y = render (b, 0.6, 40, true), x2 = render (a, 0.6, 40, false), y2 = render (b, 0.6, 40, false);
      const size_t m = 22050;
      CHECK (hfEnergy (y, m, m + 8000) > hfEnergy (x, m, m + 8000) * 1.15, "Accent -> Cutoff: accented notes get brighter");
      double dd = 0; for (size_t i = 0; i < x2.size(); ++i) dd = std::max (dd, (double) std::fabs (x2[i] - y2[i]));
      CHECK (dd < 1e-3, "...but plain notes are unaffected (accent source is 0)"); }
    { Patch a = base(), b = base(); b.lfo2Shape = 0; b.lfo2Sync = 3; b.mod[0] = { SrcLfo2, DstCutoff, 0.7f };          // 1 bar @120 = 2 s cycle
      auto y = render (b, 4.0, 40, false), x = render (a, 4.0, 40, false);
      double mn = 1e9, mx = 0, mnx = 1e9, mxx = 0; for (int w = 0; w < 16; ++w) { size_t s0 = (size_t) (w * 11025); double e = hfEnergy (y, s0 + 2000, s0 + 9000), e0 = hfEnergy (x, s0 + 2000, s0 + 9000); mn = std::min (mn, e); mx = std::max (mx, e); mnx = std::min (mnx, e0); mxx = std::max (mxx, e0); }
      printf ("  brightness swing with LFO2: %.1fx   without: %.2fx\n", mx / mn, mxx / mnx);
      CHECK (mx / mn > 3.0 && mxx / mnx < 1.2, "LFO 2 (tempo-synced) sweeps the cutoff; the unmodulated sound stays still"); }
    { Patch b = base(); b.mod[0] = { SrcNoteRandom, DstPitch, 0.3f };
      SynthCore s; s.prepare (44100); std::vector<double> f;
      for (int n = 0; n < 6; ++n) { s.noteOff(); for (int i = 0; i < 4000; ++i) { float l, r; s.process (b, 120, 0, 0, l, r); }
          s.noteOn (45, false, false); std::vector<float> o; for (int i = 0; i < 20000; ++i) { float l, r; s.process (b, 120, 0, 0, l, r); o.push_back (l); } f.push_back (freq (o, 44100, 6000, 20000)); }
      double mn = *std::min_element (f.begin(), f.end()), mx = *std::max_element (f.begin(), f.end());
      printf ("  same note, six times: %.1f .. %.1f Hz\n", mn, mx);
      CHECK (mx - mn > 3.0, "Note Random -> Pitch: the same key sounds slightly different each time"); }
    { Patch a = base(), b = base(); a.dlyMix = b.dlyMix = 0.0f; b.mod[0] = { SrcAccent, DstReverbMix, 0.4f }; b.revSize = 0.7f;
      auto x = render (a, 0.8, 40, true), y = render (b, 0.8, 40, true); double d = 0; for (size_t i = 0; i < x.size(); ++i) d = std::max (d, (double) std::fabs (x[i] - y[i]));
      CHECK (d > 0.005, "Accent -> Reverb Mix reaches the FX chain"); }

    printf ("3b) the original LFO still works the same way (older presets)\n");
    { Patch a = base(), b = base(); b.lfoTarget = 1; b.lfoDepth = 0.5f; b.lfoRate = 3.0f; auto x = render (a, 1.0, 40, false), y = render (b, 1.0, 40, false);
      double d = 0; for (size_t i = 0; i < x.size(); ++i) d = std::max (d, (double) std::fabs (x[i] - y[i])); CHECK (d > 0.01, "LFO 1 -> cutoff still modulates"); }

    printf ("4) safety: 3000 random extreme matrices stay finite and bounded\n");
    {
        std::mt19937 g (7); auto U = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (g); };
        auto I = [&] (int a, int b) { return std::uniform_int_distribution<int> (a, b) (g); };
        int nan = 0, loud = 0; float worst = 0;
        for (int run = 0; run < 3000; ++run)
        {
            Patch p; p.wave = I (0, 1); p.cutoff = U (12, 18000); p.res = U (0, 1); p.envmod = U (0, 1); p.decay = U (0.03f, 2); p.accent = U (0, 1); p.drive = U (0, 1); p.distModel = I (0, 19);
            p.distTone = U (0, 1); p.distMix = U (0, 1); p.level = U (-6, 6); p.limOn = 1; p.limGain = U (0, 12); p.limCeil = -1; p.lfoShape = I (0, 3); p.lfoRate = U (0.05f, 20); p.lfo2Shape = I (0, 3);
            p.lfo2Rate = U (0.05f, 20); p.lfo1Sync = I (0, 7); p.lfo2Sync = I (0, 7); p.dlyMix = U (0, 1); p.revMix = U (0, 1); p.dlyFb = U (0, 0.92f);
            for (auto& m : p.mod) { m.src = I (0, kNumModSrc - 1); m.dst = I (0, kNumModDst - 1); m.amt = U (-1, 1); }
            SynthCore s; s.prepare (44100); float pk = 0;
            for (int i = 0; i < 9000; ++i)
            {
                if (i % 1500 == 0) s.noteOn (I (24, 72), I (0, 1) != 0, I (0, 1) != 0);
                if (i % 1500 == 1000) s.noteOff();
                float l, r; s.process (p, U (40, 240), U (-2, 2), U (0, 1), l, r);
                if (! std::isfinite (l) || ! std::isfinite (r)) { ++nan; break; } pk = std::max (pk, std::max (std::fabs (l), std::fabs (r)));
            }
            worst = std::max (worst, pk); if (pk > 1.6f) ++loud;
        }
        printf ("  worst peak %.3f\n", worst);
        CHECK (nan == 0, "never NaN / infinite"); CHECK (loud == 0, "never louder than the limiter ceiling allows (peak < 1.6)");
    }
    printf (bad ? "\nMOD TEST FAILED (%d)\n" : "\nMOD TEST PASSED\n", bad);
    return bad ? 1 : 0;
}
