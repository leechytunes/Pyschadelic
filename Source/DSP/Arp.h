#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>

// Pyschadelic - arpeggiator for held MIDI notes (pure C++, unit tested in Tests/arp_test.cpp).
// Turns whatever chord you hold (or that Ableton plays from a clip) into a stream of single acid notes,
// with optional accent and slide on top. It runs on the host's beat grid when the host is rolling,
// otherwise on its own clock.
namespace psy
{
enum ArpMode { ArpUp = 0, ArpDown, ArpUpDown, ArpPlayed, ArpRandom, ArpBounce, kNumArpModes };
inline const char* const kArpModeNames[kNumArpModes] = { "Up", "Down", "Up-Down", "As Played", "Random", "Bounce" };

constexpr int kNumArpRates = 6;
inline const char* const kArpRateNames[kNumArpRates] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline double arpRateBeats (int idx)
{
    static const double b[kNumArpRates] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return b[std::clamp (idx, 0, kNumArpRates - 1)];
}
inline const char* const kArpAccentNames[4] = { "Off", "Velocity", "Every 4th", "Cycle start" };
inline const char* const kArpSlideNames[3]  = { "Off", "Every 2nd", "All" };

struct ArpSettings
{
    bool  on = false, latch = false;
    int   mode = ArpUp, rate = 3, octaves = 1;       // rate: index into kArpRateNames, octaves 1..4
    float gate = 0.60f;                               // fraction of a step the note is held
    int   accent = 1, slide = 0;
    float swing = 0.0f;
};

class Arpeggiator
{
public:
    struct Event { bool noteOn = false, noteOff = false, slide = false, accent = false; int note = 0; };

    void reset()
    {
        phys.clear(); pool.clear(); gateOpen = false; lastStepNum = -1000000000LL; immediate = false; rng = 0xC0FFEEu;
    }
    bool hasNotes() const { return ! pool.empty(); }
    int  poolSize() const { return (int) pool.size(); }

    void noteOn (int note, int vel, bool latch)
    {
        const bool idle = pool.empty();
        if (latch && phys.empty()) pool.clear();                      // latched chord: a fresh chord replaces the old one
        remove (phys, note); phys.push_back ({ note, vel });
        remove (pool, note); pool.push_back ({ note, vel });
        if (idle || pool.size() == 1) immediate = true;               // first note of a chord starts right away
    }
    void noteOff (int note, bool latch)
    {
        remove (phys, note);
        if (! latch) remove (pool, note);
    }
    void setLatch (bool latch)                                       // turning latch off lets go of notes no longer held
    {
        if (! latch) pool = phys;
    }
    void allOff() { phys.clear(); pool.clear(); }

    // ppq = position on the grid (host or internal); returns what to do at this sample.
    Event tick (double ppq, const ArpSettings& s)
    {
        Event ev;
        if (pool.empty())
        {
            if (gateOpen) { ev.noteOff = true; gateOpen = false; }
            lastStepNum = -1000000000LL;
            return ev;
        }
        const double stepBeats = arpRateBeats (s.rate);
        if (ppq < 0.0) return ev;

        // step index with swing (every 2nd step is pushed later by up to half a step)
        const double pos  = ppq / stepBeats;
        const double pair = std::floor (pos / 2.0);
        const double frac = pos - pair * 2.0;
        const double off  = (double) s.swing * 0.5;
        const bool   odd  = frac >= 1.0 + off;
        const long long stepNum = (long long) pair * 2 + (odd ? 1 : 0);

        const bool newStep = (stepNum != lastStepNum) || immediate;
        if (newStep)
        {
            const bool consecutive = (stepNum == lastStepNum + 1) && ! immediate;
            const bool wasImmediate = immediate;
            lastStepNum = stepNum;
            immediate = false;
            if (wasImmediate) cycle = 0;
            const long long idx = cycle++;

            const auto seq = buildSequence (s);
            const Entry e = pick (seq, idx, s);
            ev.noteOn = true; ev.note = e.note;
            ev.accent = accentFor (s, e, idx, (int) seq.size());
            ev.slide  = slideFor (s, idx) && consecutive && gateOpen;
            gateOpen = true;
            trigPpq = ppq;
            gateEndPpq = ppq + (double) std::clamp (s.gate, 0.05f, 1.0f) * stepBeats;
            holdThrough = slideFor (s, idx + 1);                      // next step slides in -> keep the note open
        }
        else if (gateOpen && (ppq >= gateEndPpq || ppq < trigPpq - 1e-9))
        {
            if (! holdThrough) { ev.noteOff = true; gateOpen = false; }
        }
        return ev;
    }

private:
    struct Entry { int note; int vel; };
    static void remove (std::vector<Entry>& v, int note)
    {
        v.erase (std::remove_if (v.begin(), v.end(), [note] (const Entry& e) { return e.note == note; }), v.end());
    }

    std::vector<Entry> buildSequence (const ArpSettings& s) const
    {
        std::vector<Entry> base = pool;
        if (s.mode != ArpPlayed && s.mode != ArpRandom)
            std::sort (base.begin(), base.end(), [] (const Entry& a, const Entry& b) { return a.note < b.note; });

        std::vector<Entry> all;
        const int oct = std::clamp (s.octaves, 1, 4);
        for (int o = 0; o < oct; ++o)
            for (const auto& e : base) { const int n = e.note + 12 * o; if (n <= 127) all.push_back ({ n, e.vel }); }
        if (all.empty()) return all;

        switch (s.mode)
        {
            case ArpDown: std::reverse (all.begin(), all.end()); return all;
            case ArpUpDown:
            {
                std::vector<Entry> out = all;
                for (int i = (int) all.size() - 2; i >= 1; --i) out.push_back (all[(size_t) i]);
                return out;
            }
            case ArpBounce:
            {
                std::vector<Entry> out;
                for (size_t i = 1; i < all.size(); ++i) { out.push_back (all[0]); out.push_back (all[i]); }
                if (out.empty()) out.push_back (all[0]);
                return out;
            }
            default: return all;                                      // Up, As Played, Random (random picks later)
        }
    }

    Entry pick (const std::vector<Entry>& seq, long long idx, const ArpSettings& s)
    {
        if (s.mode == ArpRandom)
        {
            rng = rng * 1664525u + 1013904223u;
            return seq[(size_t) ((rng >> 8) % (uint32_t) seq.size())];
        }
        return seq[(size_t) (idx % (long long) seq.size())];
    }

    static bool accentFor (const ArpSettings& s, const Entry& e, long long idx, int seqSize)
    {
        switch (s.accent)
        {
            case 1:  return e.vel >= 110;
            case 2:  return (idx % 4) == 0;
            case 3:  return seqSize > 0 && (idx % seqSize) == 0;
            default: return false;
        }
    }
    static bool slideFor (const ArpSettings& s, long long idx)
    {
        if (s.slide == 1) return (idx % 2) == 1;
        if (s.slide == 2) return true;
        return false;
    }

    std::vector<Entry> phys, pool;
    bool gateOpen = false, immediate = false, holdThrough = false;
    long long lastStepNum = -1000000000LL, cycle = 0;
    double trigPpq = 0.0, gateEndPpq = 0.0;
    uint32_t rng = 0xC0FFEEu;
};
} // namespace psy
