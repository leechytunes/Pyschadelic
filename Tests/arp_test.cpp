// Arpeggiator: note order for every mode, octaves, latch, gate, accent, slide, swing, and the Performer integration.
#include <cstdio>
#include <cmath>
#include <vector>
#include <set>
#include "Performer.h"
using namespace psy;
static int bad = 0;
#define CHECK(c, msg) do { if (!(c)) { printf ("  FAIL: %s\n", msg); ++bad; } else printf ("  ok:   %s\n", msg); } while (0)

struct Ev { double ppq; Arpeggiator::Event e; };
// run the arp at 1/64-beat resolution, collecting every event
static std::vector<Ev> run (Arpeggiator& a, const ArpSettings& s, double from, double to, double dp = 1.0 / 2000.0)
{
    std::vector<Ev> out;
    for (double p = from; p < to; p += dp) { auto e = a.tick (p, s); if (e.noteOn || e.noteOff) out.push_back ({ p, e }); }
    return out;
}
static std::vector<int> notes (const std::vector<Ev>& v) { std::vector<int> n; for (auto& e : v) if (e.e.noteOn) n.push_back (e.e.note); return n; }
static bool startsWith (const std::vector<int>& got, std::initializer_list<int> want)
{
    size_t i = 0; for (int w : want) { if (i >= got.size() || got[i] != w) return false; ++i; } return true;
}
static void chord (Arpeggiator& a, std::initializer_list<int> ns, int vel = 100) { for (int n : ns) a.noteOn (n, vel, false); }

int main()
{
    ArpSettings s; s.on = true; s.rate = 3; s.gate = 0.6f; s.accent = 0; s.slide = 0;     // 1/16 = 0.25 beat

    printf ("1) note order\n");
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpUp;     auto n = notes (run (a, s, 0, 2.0)); CHECK (startsWith (n, { 48, 52, 55, 48, 52, 55 }), "Up: 48 52 55 48 52 55"); CHECK (n.size() == 8, "8 steps in 2 beats at 1/16"); }
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpDown;   auto n = notes (run (a, s, 0, 2.0)); CHECK (startsWith (n, { 55, 52, 48, 55, 52, 48 }), "Down: 55 52 48 ..."); }
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpUpDown; auto n = notes (run (a, s, 0, 2.5)); CHECK (startsWith (n, { 48, 52, 55, 52, 48, 52, 55, 52 }), "Up-Down: 48 52 55 52 48 52 55 52"); }
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpPlayed; auto n = notes (run (a, s, 0, 2.0)); CHECK (startsWith (n, { 55, 48, 52, 55, 48, 52 }), "As Played: 55 48 52 ..."); }
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpBounce; auto n = notes (run (a, s, 0, 2.0)); CHECK (startsWith (n, { 48, 52, 48, 55, 48, 52, 48, 55 }), "Bounce: root, 52, root, 55 ..."); }
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpRandom; s.octaves = 1; auto n = notes (run (a, s, 0, 50.0, 1.0 / 400)); std::set<int> u (n.begin(), n.end());
      CHECK (u == std::set<int> ({ 48, 52, 55 }), "Random: only chord notes, all of them appear"); }
    { Arpeggiator a; a.reset(); chord (a, { 55, 48, 52 }); s.mode = ArpUp; s.octaves = 2; auto n = notes (run (a, s, 0, 2.0)); CHECK (startsWith (n, { 48, 52, 55, 60, 64, 67, 48, 52 }), "2 octaves: 48 52 55 60 64 67 then loops"); }
    { Arpeggiator a; a.reset(); chord (a, { 40 }); s.mode = ArpUp; s.octaves = 1; auto n = notes (run (a, s, 0, 1.0)); CHECK (n.size() == 4 && n[0] == 40 && n[3] == 40, "single note repeats on every step"); }
    s.octaves = 1; s.mode = ArpUp;

    printf ("2) rates\n");
    for (int r = 0; r < kNumArpRates; ++r)
    {
        Arpeggiator a; a.reset(); chord (a, { 48, 52 }); ArpSettings t = s; t.rate = r;
        auto n = notes (run (a, t, 0, 4.0)); const double want = 4.0 / arpRateBeats (r);
        char m[96]; snprintf (m, sizeof m, "rate %s: %zu steps in 4 beats (expected %.0f)", kArpRateNames[r], n.size(), want);
        CHECK (std::fabs ((double) n.size() - want) <= 1.0, m);
    }

    printf ("3) gate / release\n");
    { Arpeggiator a; a.reset(); chord (a, { 48, 52, 55 }); auto ev = run (a, s, 0, 1.0);
      // step 0 starts at 0, note off at 0.6 * 0.25 = 0.15 beats
      double off0 = -1; for (auto& e : ev) if (e.e.noteOff) { off0 = e.ppq; break; }
      CHECK (std::fabs (off0 - 0.15) < 0.003, "note-off lands at 60% of the step (0.15 beat)"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52 }); run (a, s, 0, 0.6);
      a.noteOff (48, false); a.noteOff (52, false); auto ev = run (a, s, 0.6, 1.2);
      bool anyOn = false; for (auto& e : ev) anyOn |= e.e.noteOn;
      CHECK (! anyOn, "no notes once every key is released"); }
    { Arpeggiator a; a.reset(); a.noteOn (48, 100, false); auto ev = run (a, s, 0, 0.06); a.noteOff (48, false); auto ev2 = run (a, s, 0.06, 0.07);
      bool off = false; for (auto& e : ev2) off |= e.e.noteOff; CHECK (off, "releasing the last key cuts the sounding note at once"); }

    printf ("4) latch\n");
    { Arpeggiator a; a.reset(); a.noteOn (48, 100, true); a.noteOn (52, 100, true); run (a, s, 0, 0.5);
      a.noteOff (48, true); a.noteOff (52, true); auto n = notes (run (a, s, 0.5, 1.5));
      CHECK (n.size() >= 3, "latched chord keeps playing after the keys are released");
      a.noteOn (60, 100, true); auto n2 = notes (run (a, s, 1.5, 2.5)); std::set<int> u (n2.begin(), n2.end());
      CHECK (u == std::set<int> ({ 60 }), "a new chord replaces the latched one");
      a.noteOff (60, true); a.setLatch (false); auto n3 = notes (run (a, s, 2.5, 3.5)); CHECK (n3.empty(), "latch off + no keys held = silence"); }

    printf ("5) accent / slide / swing\n");
    { Arpeggiator a; a.reset(); chord (a, { 48, 52, 55 }); ArpSettings t = s; t.accent = 3;                     // cycle start
      auto ev = run (a, t, 0, 3.0); int n = 0; bool ok = true; for (auto& e : ev) if (e.e.noteOn) { if (e.e.accent != (n % 3 == 0)) ok = false; ++n; }
      CHECK (ok, "accent on the first note of every cycle"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52, 55 }, 120); ArpSettings t = s; t.accent = 1;
      auto ev = run (a, t, 0, 1.0); bool all = true; for (auto& e : ev) if (e.e.noteOn && ! e.e.accent) all = false; CHECK (all, "velocity >= 110 gives accents"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52, 55 }, 100); ArpSettings t = s; t.accent = 1;
      auto ev = run (a, t, 0, 1.0); bool none = true; for (auto& e : ev) if (e.e.noteOn && e.e.accent) none = false; CHECK (none, "velocity 100 (Ableton default) gives no accents"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52, 55 }); ArpSettings t = s; t.slide = 2;
      auto ev = run (a, t, 0, 2.0); int on = 0, slides = 0, offs = 0; for (auto& e : ev) { on += e.e.noteOn; slides += e.e.slide; offs += e.e.noteOff; }
      CHECK (slides == on - 1 && offs == 0, "slide=All: every note after the first glides, no gaps"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52, 55 }); ArpSettings t = s; t.slide = 1;
      auto ev = run (a, t, 0, 2.0); int slides = 0, on = 0; for (auto& e : ev) { on += e.e.noteOn; slides += e.e.slide; }
      CHECK (slides == on / 2, "slide=Every 2nd: half of the notes glide"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52 }); ArpSettings t = s; t.swing = 0.5f;
      auto ev = run (a, t, 0, 1.0); std::vector<double> at; for (auto& e : ev) if (e.e.noteOn) at.push_back (e.ppq);
      CHECK (at.size() >= 3 && std::fabs (at[1] - 0.3125) < 0.004 && std::fabs (at[2] - 0.5) < 0.004, "swing 50% delays every 2nd step (0.3125 beat)"); }

    printf ("6) starts at once, wherever the grid is\n");
    { Arpeggiator a; a.reset(); a.noteOn (48, 100, false); auto ev = run (a, s, 7.37, 8.0, 1.0 / 4000); CHECK (! ev.empty() && std::fabs (ev[0].ppq - 7.37) < 0.001, "first note plays immediately, mid-step"); }
    { Arpeggiator a; a.reset(); chord (a, { 48, 52 }); auto ev = run (a, s, 100.0, 101.0); CHECK (notes (ev).size() == 4, "works far into a song (ppq 100)"); }

    printf ("7) Performer integration (pitch really alternates, nothing hangs)\n");
    {
        auto est = [] (const std::vector<float>& x, double fs, size_t from, size_t to)
        { int c = 0; long f = -1, l = -1; for (size_t i = from; i + 1 < to; ++i) if (x[i] <= 0 && x[i + 1] > 0) { if (f < 0) f = (long) i; l = (long) i; ++c; }
          return c < 3 ? 0.0 : (double) (c - 1) / ((double) (l - f) / fs); };
        const double fs = 44100.0; Performer p; Pattern pat; p.setPattern (&pat); p.prepare (fs);
        Patch patch; patch.res = 0.2f; patch.cutoff = 4000.0f; patch.envmod = 0.1f; patch.limOn = 0; patch.dlyMix = 0; patch.revMix = 0; patch.drive = 0; patch.level = 0; patch.tempo = 120;
        std::vector<float> out;
        auto block = [&] (int n, bool host, double ppq, const std::vector<MidiEvent>& ev, bool arp, bool latch = false)
        {
            BlockContext c; c.hostPlaying = host; c.hasPpq = host; c.hostPpq = ppq; c.hasBpm = true; c.hostBpm = 120; c.arp.on = arp; c.arp.latch = latch; c.arp.rate = 1; c.arp.gate = 0.8f; c.arp.accent = 0;   // 1/8 = 0.25 s
            std::vector<float> L ((size_t) n), R ((size_t) n);
            p.process (patch, c, ev.data(), (int) ev.size(), L.data(), R.data(), n); out.insert (out.end(), L.begin(), L.end());
        };
        auto on = [] (int n) { MidiEvent m; m.type = MidiEvent::NoteOn; m.note = n; m.velocity = 100; m.pos = 0; return m; };
        auto off = [] (int n) { MidiEvent m; m.type = MidiEvent::NoteOff; m.note = n; m.pos = 0; return m; };

        block (512, false, 0, { on (45), on (52) }, true);                         // hold A2 + E3, arp on, host stopped
        for (int i = 0; i < 80; ++i) block (512, false, 0, {}, true);              // ~0.95 s
        const size_t step = (size_t) (0.25 * fs);
        double f0 = est (out, fs, step * 0 + step / 5, step * 0 + step * 3 / 4), f1 = est (out, fs, step * 1 + step / 5, step * 1 + step * 3 / 4),
               f2 = est (out, fs, step * 2 + step / 5, step * 2 + step * 3 / 4);
        printf ("  measured %.1f / %.1f / %.1f Hz\n", f0, f1, f2);
        CHECK (std::fabs (f0 - 110.0) < 4 && std::fabs (f1 - 164.8) < 6 && std::fabs (f2 - 110.0) < 4, "alternates A2 (110 Hz) and E3 (164.8 Hz) at 1/8 notes");
        block (512, false, 0, { off (45), off (52) }, true);
        const size_t from = out.size();
        for (int i = 0; i < 60; ++i) block (512, false, 0, {}, true);
        double r = 0; for (size_t i = from + 6000; i < out.size(); ++i) r += (double) out[i] * out[i]; r = std::sqrt (r / (double) (out.size() - from - 6000));
        CHECK (r < 1e-4, "silent after the keys are released");

        // Ableton rolling, clip plays a chord, arp locks to the host grid; stop transport -> silence
        const size_t base = out.size(); double ppq = 16.0;
        block (512, true, ppq, { on (45), on (52) }, true); ppq += 512 * 2.0 / fs;
        for (int i = 0; i < 60; ++i) { block (512, true, ppq, {}, true); ppq += 512 * 2.0 / fs; }
        double rr = 0; for (size_t i = base; i < out.size(); ++i) rr += (double) out[i] * out[i]; rr = std::sqrt (rr / (double) (out.size() - base));
        CHECK (rr > 0.02, "chord from an Ableton clip is arpeggiated while the host rolls");
        const size_t b2 = out.size();
        for (int i = 0; i < 60; ++i) block (512, false, 0, {}, true);              // transport stopped, note-offs never arrived
        double r3 = 0; for (size_t i = b2 + 8000; i < out.size(); ++i) r3 += (double) out[i] * out[i]; r3 = std::sqrt (r3 / (double) (out.size() - b2 - 8000));
        CHECK (r3 < 1e-4, "stopping the transport never leaves the arp hanging");

        // arp off -> notes play directly again
        const size_t b3 = out.size();
        block (512, false, 0, { on (45) }, false); for (int i = 0; i < 40; ++i) block (512, false, 0, {}, false);
        double f = est (out, fs, b3 + 4000, out.size() - 1000); CHECK (std::fabs (f - 110.0) < 4, "arp off: the key plays its own note");
    }
    printf ("8) audition (PLAY PATTERN) and the arp share the synth politely\n");
    {
        const double fs = 44100.0; Performer p; Pattern pat; pat.loadText ("A A A A A A A A A A A A A A A A"); p.setPattern (&pat); p.prepare (fs);
        Patch patch; patch.res = 0.2f; patch.cutoff = 4000.0f; patch.envmod = 0.1f; patch.limOn = 0; patch.dlyMix = 0; patch.revMix = 0; patch.drive = 0; patch.level = 0; patch.tempo = 120;
        std::vector<float> out;
        auto block = [&] (int n, bool preview, bool arp, const std::vector<MidiEvent>& ev)
        {
            BlockContext c; c.hostPlaying = false; c.hasBpm = true; c.hostBpm = 120; c.preview = preview; c.arp.on = arp; c.arp.rate = 1; c.arp.gate = 0.8f; c.arp.accent = 0;
            std::vector<float> L ((size_t) n), R ((size_t) n); p.process (patch, c, ev.data(), (int) ev.size(), L.data(), R.data(), n); out.insert (out.end(), L.begin(), L.end());
        };
        auto est = [] (const std::vector<float>& x, double fs, size_t from, size_t to)
        { int c = 0; long f = -1, l = -1; for (size_t i = from; i + 1 < to; ++i) if (x[i] <= 0 && x[i + 1] > 0) { if (f < 0) f = (long) i; l = (long) i; ++c; } return c < 3 ? 0.0 : (double) (c - 1) / ((double) (l - f) / fs); };
        auto rms = [&] (size_t a, size_t b) { double s = 0; for (size_t i = a; i < b && i < out.size(); ++i) s += (double) out[i] * out[i]; return std::sqrt (s / (double) std::max<size_t> (1, b - a)); };
        for (int i = 0; i < 90; ++i) block (512, true, true, {});                       // arp ON, nothing held: the pattern still auditions
        CHECK (rms (8000, out.size()) > 0.03, "arp on + no keys held: the pattern audition is audible");
        MidiEvent on; on.type = MidiEvent::NoteOn; on.note = 57; on.velocity = 100; on.pos = 0;   // A3 = 220 Hz
        const size_t b = out.size(); block (512, true, true, { on }); for (int i = 0; i < 60; ++i) block (512, true, true, {});
        double f = est (out, fs, b + 6000, out.size() - 500); printf ("  with a key held: %.1f Hz (key A3 = 220, pattern A2 = 110)\n", f);
        CHECK (std::fabs (f - 220.0) < 6.0, "holding a key hands the synth to the arp (preview steps aside)");
        MidiEvent offE; offE.type = MidiEvent::NoteOff; offE.note = 57; offE.pos = 0;
        block (512, true, true, { offE }); for (int i = 0; i < 20; ++i) block (512, true, true, {});
        const size_t b2 = out.size(); for (int i = 0; i < 60; ++i) block (512, true, true, {});
        double f2 = est (out, fs, b2 + 3000, out.size() - 500); printf ("  after release: %.1f Hz\n", f2);
        CHECK (std::fabs (f2 - 110.0) < 4.0, "release the key and the audition carries on");
    }
    printf (bad ? "\nARP TEST FAILED (%d)\n" : "\nARP TEST PASSED\n", bad);
    return bad ? 1 : 0;
}
