#include <cstdio>
#include <cmath>
#include <random>
#include "Performer.h"
using namespace psy;
int main()
{
    int bad = 0, stuck = 0;
    for (int seed = 1; seed <= 300; ++seed)
    {
        std::mt19937 r (seed); auto U = [&] (int n) { return (int) (r() % (unsigned) n); };
        Performer p; Pattern pat; p.setPattern (&pat); p.prepare (44100.0);
        Patch patch; patch.limOn = 0; patch.dlyMix = 0; patch.revMix = 0; patch.chMix = 0; patch.tempo = 100 + U(80);
        double ppq = 0; bool playing = false; std::vector<int> down;
        for (int blk = 0; blk < 400; ++blk)
        {
            BlockContext c; c.hasBpm = U(4) != 0; c.hostBpm = 90 + U(70); c.hasPpq = U(5) != 0; c.hostPlaying = playing; c.hostPpq = ppq;
            if (U(40) == 0) playing = ! playing;
            c.preview = U(3) == 0; c.keySeq = U(3) == 0; c.hostSync = U(4) != 0; c.arp.on = U(4) == 0; c.arp.latch = U(6) == 0;
            c.arp.mode = U(kNumArpModes); c.arp.rate = U(kNumArpRates); c.arp.octaves = 1 + U(4); c.arp.gate = 0.2f + 0.1f * U(8);
            c.arp.accent = U(4); c.arp.slide = U(3); c.seqLen = 1 + U(16); c.swing = 0.01f * U(60); c.gate = 0.2f + 0.1f * U(7); c.transpose = U(25) - 12;
            std::vector<MidiEvent> ev;
            for (int k = 0; k < U(4); ++k)
            {
                MidiEvent m; m.pos = U(512);
                const int t = U(10);
                if (t < 5 || down.empty()) { m.type = MidiEvent::NoteOn; m.note = 24 + U(60); m.velocity = 1 + U(127); down.push_back (m.note); }
                else if (t < 9) { m.type = MidiEvent::NoteOff; const int i = U((int) down.size()); m.note = down[(size_t) i]; down.erase (down.begin() + i); }
                else m.type = (t == 9 && U(2)) ? MidiEvent::AllNotesOff : MidiEvent::PitchBend;
                if (m.type == MidiEvent::AllNotesOff) down.clear();
                ev.push_back (m);
            }
            std::sort (ev.begin(), ev.end(), [] (const MidiEvent& a, const MidiEvent& b) { return a.pos < b.pos; });
            float L[512], R[512];
            p.process (patch, c, ev.data(), (int) ev.size(), L, R, 512);
            for (int i = 0; i < 512; ++i) if (! std::isfinite (L[i]) || ! std::isfinite (R[i]) || std::fabs (L[i]) > 8.0f) { ++bad; break; }
            if (playing) ppq += 512 * c.hostBpm / 60.0 / 44100.0;
        }
        // release everything, everything off -> must go silent (no stuck note)
        MidiEvent o; o.type = MidiEvent::AllNotesOff; o.pos = 0;
        BlockContext c; c.hasBpm = true; c.hostBpm = 120; float L[512], R[512];
        for (int b = 0; b < 40; ++b) { p.process (patch, c, b == 0 ? &o : nullptr, b == 0 ? 1 : 0, L, R, 512); }
        double e = 0; for (int i = 0; i < 512; ++i) e += L[i] * L[i];
        if (e > 1e-6) { ++stuck; if (stuck < 4) printf ("  stuck note after all-off, seed %d (energy %.5f)\n", seed, e); }
    }
    printf ("fuzz: %d non-finite blocks, %d stuck-note runs (of 300)\n", bad, stuck);
    return 0;
}
