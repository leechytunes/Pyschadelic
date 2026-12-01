// Simulates Ableton: transport rolling / stopped, with and without a MIDI clip, with and without pattern preview.
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
#include "Performer.h"
using namespace psy;
static int bad = 0;
#define CHECK(c, msg) do { if (!(c)) { printf ("  FAIL: %s\n", msg); ++bad; } else printf ("  ok:   %s\n", msg); } while (0)

struct Result { double rms = 0; float peak = 0; int steps = 0; double freq = 0; };
static double estimateFreq (const std::vector<float>& x, double fs, size_t from, size_t to)
{
    int cross = 0; long first = -1, last = -1;
    for (size_t i = from; i + 1 < to; ++i) if (x[i] <= 0 && x[i + 1] > 0) { if (first < 0) first = (long) i; last = (long) i; ++cross; }
    return cross < 3 ? 0.0 : (double) (cross - 1) / ((double) (last - first) / fs);
}

// run `seconds` of audio in 512-sample blocks. host* = what Ableton reports. events are placed at absolute sample positions.
struct Sim
{
    Performer p; Pattern pat; double fs = 44100.0; Patch patch;
    std::vector<float> out;
    Sim() { p.setPattern (&pat); p.prepare (fs); patch.res = 0.3f; patch.cutoff = 3000.0f; patch.envmod = 0.2f; patch.limOn = 0; patch.dlyMix = 0; patch.revMix = 0; patch.drive = 0; patch.tempo = 120; patch.level = 0; }
    void setTempo (float t) { patch.tempo = t; }

    bool keySeq = false, hostSync = true; double slider = 120.0;
    void run (double seconds, bool hostPlaying, bool preview, const std::vector<std::pair<long, MidiEvent>>& events, double startPpq = 0.0, bool hasPpq = true)
    {
        const int B = 512; long total = (long) (seconds * fs), t = 0; double ppq = startPpq; const double bpm = 120.0;
        while (t < total)
        {
            const int n = (int) std::min<long> (B, total - t);
            BlockContext c; c.hostPlaying = hostPlaying; c.hasPpq = hasPpq; c.hostPpq = ppq; c.hasBpm = true; c.hostBpm = bpm; c.preview = preview; c.keySeq = keySeq; c.hostSync = hostSync;
            std::vector<MidiEvent> ev; for (auto& e : events) if (e.first >= t && e.first < t + n) { MidiEvent m = e.second; m.pos = (int) (e.first - t); ev.push_back (m); }
            std::vector<float> L ((size_t) n), R ((size_t) n);
            p.process (patch, c, ev.data(), (int) ev.size(), L.data(), R.data(), n);
            out.insert (out.end(), L.begin(), L.end());
            t += n; if (hostPlaying) ppq += n * bpm / 60.0 / fs;
        }
    }
    static MidiEvent on (int note, int vel = 100) { MidiEvent m; m.type = MidiEvent::NoteOn; m.note = note; m.velocity = vel; return m; }
    static MidiEvent off (int note) { MidiEvent m; m.type = MidiEvent::NoteOff; m.note = note; return m; }
    double rms (size_t a, size_t b) const { double s = 0; for (size_t i = a; i < b && i < out.size(); ++i) s += (double) out[i] * out[i]; return std::sqrt (s / std::max<size_t> (1, b - a)); }
};

int main()
{
    printf ("1) Ableton PLAYS, no MIDI clip, preview OFF  ->  must be SILENT\n");
    { Sim s; s.run (3.0, true, false, {}); CHECK (s.rms (0, s.out.size()) < 1e-6, "output is completely silent");
      CHECK (s.p.noteOns() == 0 && s.p.currentStep() == -1, "internal sequencer never started"); }

    printf ("2) Ableton PLAYS a MIDI clip (A2 = 110 Hz, then E3 = 164.8 Hz), preview OFF  ->  plays the clip's notes\n");
    { Sim s; const long q = 22050;                       // half a second per note
      s.run (2.0, true, false, { { 0, Sim::on (45) }, { q * 2 - 100, Sim::off (45) }, { q * 2, Sim::on (52) }, { q * 4 - 100, Sim::off (52) } });
      const size_t half = (size_t) q;
      double f1 = estimateFreq (s.out, 44100, half / 4, half * 2 - 2000), f2 = estimateFreq (s.out, 44100, half * 2 + half / 4, half * 4 - 2000);
      printf ("  measured %.1f Hz then %.1f Hz\n", f1, f2);
      CHECK (std::fabs (f1 - 110.0) < 3.0 && std::fabs (f2 - 164.8) < 4.0, "pitches match the MIDI notes");
      CHECK (s.rms (0, s.out.size()) > 0.02 && s.p.noteOns() == 2, "audible, 2 notes received");
      CHECK (s.p.currentStep() == -1, "pattern did not play"); }

    printf ("3) Ableton STOPPED, no MIDI, preview OFF  ->  silent\n");
    { Sim s; s.run (2.0, false, false, {}); CHECK (s.rms (0, s.out.size()) < 1e-6, "silent"); }

    printf ("4) PLAY PATTERN pressed, Ableton stopped  ->  pattern plays on the internal clock\n");
    { Sim s; s.run (2.0, false, true, {}); CHECK (s.rms (0, s.out.size()) > 0.03, "audible"); CHECK (s.p.noteOns() == 0, "(these are sequencer notes, not MIDI)"); }

    printf ("5) PLAY PATTERN on, then Ableton hits play  ->  stays in time, locks to host beat grid (no restart glitch)\n");
    { Sim s; s.run (1.0, false, true, {}); size_t split = s.out.size(); s.run (2.0, true, true, {}, 8.0);
      CHECK (s.rms (split, s.out.size()) > 0.03, "still playing after transport start"); }

    printf ("6) PLAY PATTERN switched OFF -> goes silent (note released)\n");
    { Sim s; s.run (1.0, false, true, {}); size_t split = s.out.size(); s.run (1.0, false, false, {});
      CHECK (s.rms (split + 4410, s.out.size()) < 1e-3, "silent after stop"); }

    printf ("7) MIDI note while preview is running  ->  the played note wins, pattern resumes afterwards\n");
    { Sim s; s.run (1.0, false, true, {}); size_t a = s.out.size();
      s.run (1.0, false, true, { { 0, Sim::on (33) } });          // A1 = 55 Hz held for 1 s
      double f = estimateFreq (s.out, 44100, a + 4000, a + 40000); printf ("  measured %.1f Hz\n", f);
      CHECK (std::fabs (f - 55.0) < 2.0, "held MIDI note overrides the pattern");
      size_t b = s.out.size(); s.run (1.0, false, true, { { 0, Sim::off (33) } });
      CHECK (s.rms (b + 22050, s.out.size()) > 0.03, "pattern resumes after the key is released"); }

    printf ("8) Host stops mid-note (Ableton sends no note-off)  ->  nothing hangs\n");
    { Sim s; s.run (0.5, true, false, { { 0, Sim::on (40) } }); size_t a = s.out.size(); s.run (1.0, false, false, {});
      CHECK (s.rms (a + 4410, s.out.size()) < 1e-3, "note released when transport stops"); }

    printf ("9) accent + legato slide through MIDI\n");
    { Sim s; s.run (0.4, false, false, { { 0, Sim::on (36, 127) } });            // hard hit = accent
      Sim t; t.run (0.4, false, false, { { 0, Sim::on (36, 90) } });
      CHECK (s.rms (2000, s.out.size()) > t.rms (2000, t.out.size()), "velocity 127 is louder than 90 (accent)");
      Sim u; u.run (0.6, false, false, { { 0, Sim::on (36) }, { 11000, Sim::on (48) }, { 13000, Sim::off (36) }, { 24000, Sim::off (48) } });
      CHECK (u.rms (14000, 22000) > 0.02, "overlapping notes keep sounding (slide)"); }

    printf ("10) PLAY MODE = SEQ (keys play the pattern): holding a key plays the PATTERN (not just the note), transposed; release stops it\n");
    { Sim s; s.keySeq = true; s.pat.loadText ("C - D# - G - A# - C^ - A# - G - D# -");     // note names: C D# G A# C^ ...
      s.run (0.4, false, false, {});
      CHECK (s.rms (0, s.out.size()) < 1e-6, "silent until a key is pressed (pattern does not start by itself)");
      Sim a; a.keySeq = true; a.pat.loadText ("C - D# - G - A# - C^ - A# - G - D# -"); a.run (2.0, false, false, { { 0, Sim::on (36) }, { 44100, Sim::off (36) } });
      CHECK (a.rms (4000, 40000) > 0.02, "pattern plays while the key is held");
      CHECK (a.p.currentStep() >= 0, "sequencer ran from a key press");
      CHECK (a.rms (44100 + 8820, a.out.size()) < 1e-3, "silent after the key is released");
      // transposition: a pattern of a single note C; key 36 -> 65.4 Hz, key 43 (G2) -> 98 Hz
      Sim b; b.keySeq = true; b.pat.loadText ("C C C C C C C C C C C C C C C C"); b.run (1.0, false, false, { { 0, Sim::on (36) } });
      Sim c2; c2.keySeq = true; c2.pat.loadText ("C C C C C C C C C C C C C C C C"); c2.run (1.0, false, false, { { 0, Sim::on (43) } });
      double fb = estimateFreq (b.out, 44100, 4000, 20000), fc = estimateFreq (c2.out, 44100, 4000, 20000);
      printf ("  C2 key %.1f Hz, G2 key %.1f Hz\n", fb, fc);
      CHECK (std::fabs (fb - 65.4) < 3.0 && std::fabs (fc - 98.0) < 4.0, "pattern is transposed to the key that is held");
      Sim d; d.keySeq = false; d.pat.loadText ("C C C C C C C C C C C C C C C C"); d.run (1.0, false, false, { { 0, Sim::on (43) } });
      CHECK (d.p.currentStep() == -1, "with the switch OFF keys just play notes (no pattern)"); }

    printf ("11) TEMPO slider: with HOST BPM off the slider sets the speed even inside a host\n");
    { auto stepsIn = [] (bool sync, float tempo) { Sim s; s.hostSync = sync; s.setTempo (tempo); s.run (4.0, true, true, {}); return s.p.noteOns() + (int) s.p.lastBpm(); };
      Sim a; a.hostSync = false; a.setTempo (60.0f); a.run (1.0, true, true, {});
      Sim b; b.hostSync = false; b.setTempo (180.0f); b.run (1.0, true, true, {});
      Sim c; c.hostSync = true;  c.setTempo (60.0f); c.run (1.0, true, true, {});
      (void) stepsIn;
      printf ("  tempo used: slider60 %.0f, slider180 %.0f, host-follow %.0f (host says 120)\n", a.p.lastBpm(), b.p.lastBpm(), c.p.lastBpm());
      CHECK (std::fabs (a.p.lastBpm() - 60.0) < 0.01 && std::fabs (b.p.lastBpm() - 180.0) < 0.01, "slider tempo is used when HOST BPM is off");
      CHECK (std::fabs (c.p.lastBpm() - 120.0) < 0.01, "host tempo is used when HOST BPM is on"); }

    printf ("12) dial moved SEQ -> EXT while a key is held  ->  that key keeps sounding as a plain note\n");
    { Sim s; s.keySeq = true; s.pat.loadText ("C - - - - - - - - - - - - - - -"); s.run (0.3, false, false, { { 0, Sim::on (43) } });
      s.keySeq = false; size_t a = s.out.size(); s.run (0.6, false, false, {});
      double f = estimateFreq (s.out, 44100, a + 4000, s.out.size());
      printf ("  measured %.1f Hz\n", f);
      CHECK (s.rms (a + 4000, s.out.size()) > 0.02 && std::fabs (f - 98.0) < 4.0, "held G2 plays as a note after switching to EXT"); }

    printf ("%s (%d problems)\n", bad ? "FAILED" : "ALL OK", bad);
    return bad;
}
