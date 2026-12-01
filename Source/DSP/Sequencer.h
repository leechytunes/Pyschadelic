#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include <sstream>
#include <cstdint>
#include <cstdlib>
#include <algorithm>

namespace psy
{
constexpr int kMaxSteps = 16;

struct Step
{
    int  semitone = 0;     // 0..11  (C..B)
    int  octave   = 0;     // -1, 0, +1
    bool gate     = false;
    bool accent   = false;
    bool slide    = false;

    int pitchOffset() const { return octave * 12 + semitone; }   // -12..+23 from base note

    int pack() const
    {
        return (semitone & 15) | ((octave + 1) << 4) | (gate ? 64 : 0) | (accent ? 128 : 0) | (slide ? 256 : 0);
    }
    static Step unpack (int v)
    {
        Step s;
        s.semitone = std::min (11, v & 15);
        s.octave   = std::clamp (((v >> 4) & 3) - 1, -1, 1);
        s.gate     = (v & 64)  != 0;
        s.accent   = (v & 128) != 0;
        s.slide    = (v & 256) != 0;
        return s;
    }
};

// Lock-free (per step) pattern storage - safe to edit from the GUI while audio runs.
class Pattern
{
public:
    Pattern() { loadText ("C* C C^~ - D#* C - G~ C* A#v C^ - D#~ G C^* -"); }

    Step get (int i) const { return Step::unpack (data[(size_t) wrap (i)].load (std::memory_order_relaxed)); }
    void set (int i, const Step& s) { data[(size_t) wrap (i)].store (s.pack(), std::memory_order_relaxed); }

    void clear() { for (auto& d : data) d.store (Step{}.pack()); }

    void randomise (unsigned seed)
    {
        static const int scale[] = { 0, 0, 3, 5, 7, 10, 12, 15 };   // minor-pentatonic-ish
        std::srand (seed);
        for (int i = 0; i < kMaxSteps; ++i)
        {
            Step s;
            s.gate   = (std::rand() % 100) < 72;
            const int n = scale[std::rand() % 8];
            s.semitone = n % 12;
            s.octave   = (n >= 12) ? 1 : ((std::rand() % 100) < 12 ? -1 : 0);
            s.accent = (std::rand() % 100) < 25;
            s.slide  = (std::rand() % 100) < 20;
            set (i, s);
        }
    }

    // Text format: 16 tokens. "-" rest | note name C..B with optional '#' |
    // suffix ^ (octave up) v (octave down) * (accent) ~ (slide)    e.g.  "C#^*~"
    void loadText (const std::string& text)
    {
        static const char* names = "C D EF G A B";
        std::istringstream ss (text);
        std::string tok;
        int i = 0;
        clear();
        while (ss >> tok && i < kMaxSteps)
        {
            Step s;
            if (tok[0] != '-')
            {
                int idx = -1;
                for (int k = 0; names[k]; ++k) if (names[k] == tok[0]) { idx = k; break; }
                if (idx >= 0)
                {
                    s.gate = true; s.semitone = idx;
                    for (size_t c = 1; c < tok.size(); ++c)
                    {
                        if (tok[c] == '#') s.semitone = std::min (11, s.semitone + 1);
                        if (tok[c] == '^') s.octave = 1;
                        if (tok[c] == 'v') s.octave = -1;
                        if (tok[c] == '*') s.accent = true;
                        if (tok[c] == '~') s.slide = true;
                    }
                }
            }
            set (i++, s);
        }
    }

    // compact save/load for plugin state
    std::string toString() const
    {
        std::string out;
        for (int i = 0; i < kMaxSteps; ++i) { out += std::to_string (get (i).pack()); if (i < kMaxSteps - 1) out += ","; }
        return out;
    }
    void fromString (const std::string& s)
    {
        std::istringstream ss (s); std::string tok; int i = 0;
        while (std::getline (ss, tok, ',') && i < kMaxSteps)
            data[(size_t) i++].store (std::atoi (tok.c_str()));
    }

private:
    static int wrap (int i) { return ((i % kMaxSteps) + kMaxSteps) % kMaxSteps; }
    std::array<std::atomic<int>, kMaxSteps> data {};
};

// Sample-accurate 16th-note step clock driven by a PPQ position.
class StepSequencer
{
public:
    struct Event { bool noteOn = false, noteOff = false, slide = false; int step = 0; Step data; };

    void setPattern (const Pattern* p) { pattern = p; }
    void reset() { lastStepNum = -1000000; gateOpen = false; }

    // call when transport stops: returns true if a note-off is needed
    bool stop()
    {
        const bool was = gateOpen;
        reset();
        return was;
    }

    // swing 0..1 (delays every 2nd 16th up to half a step), gateLen 0.05..1
    Event tick (double ppq, int length, float swing, float gateLen)
    {
        Event ev;
        if (pattern == nullptr || ppq < 0.0) return ev;

        const double pos16 = ppq * 4.0;
        const double pair  = std::floor (pos16 / 2.0);
        const double frac  = pos16 - pair * 2.0;                 // 0..2
        const double off   = (double) swing * 0.5;               // odd step starts at 1+off
        const bool   odd   = frac >= 1.0 + off;
        const long long stepNum = (long long) pair * 2 + (odd ? 1 : 0);
        const double start = odd ? 1.0 + off : 0.0;
        const double end   = odd ? 2.0 : 1.0 + off;
        const double within = (frac - start) / (end - start);
        const int idx = (int) (stepNum % length);
        ev.step = idx;

        if (stepNum != lastStepNum)
        {
            const bool consecutive = (stepNum == lastStepNum + 1);
            lastStepNum = stepNum;
            const Step s = pattern->get (idx);

            if (s.gate)
            {
                ev.noteOn = true;
                ev.slide  = s.slide && consecutive && gateOpen;
                ev.data   = s;
                gateOpen  = true;
            }
            else if (gateOpen)
            {
                ev.noteOff = true;
                gateOpen = false;
            }
        }
        else if (gateOpen && within >= (double) gateLen)
        {
            // hold the note through the gate end if the NEXT step slides into it
            const Step next = pattern->get ((idx + 1) % length);
            if (! (next.gate && next.slide))
            {
                ev.noteOff = true;
                gateOpen = false;
            }
        }
        return ev;
    }

private:
    const Pattern* pattern = nullptr;
    long long lastStepNum = -1000000;
    bool gateOpen = false;
};
} // namespace psy
