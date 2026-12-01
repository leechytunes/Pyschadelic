#pragma once
#include <vector>
#include <algorithm>
#include "Sequencer.h"
#include "Randomizer.h"

// Psychedelic - pattern editing tools (pure C++, unit tested in Tests/pattern_tools_test.cpp).
// Every tool works on the first `len` steps (the active pattern length) and leaves the rest alone.
// They build the result off to the side and copy it in step by step, so the sequencer can keep playing safely.
namespace psy
{
namespace PatternTools
{
inline std::vector<Step> grab (const Pattern& p, int len)
{
    std::vector<Step> v;
    for (int i = 0; i < std::clamp (len, 1, kMaxSteps); ++i) v.push_back (p.get (i));
    return v;
}
inline void put (Pattern& p, const std::vector<Step>& v) { for (size_t i = 0; i < v.size() && i < (size_t) kMaxSteps; ++i) p.set ((int) i, v[i]); }

// pitch as one number: -12 .. +23 semitones above the base note
inline int pitchOf (const Step& s) { return s.octave * 12 + s.semitone; }
inline void setPitch (Step& s, int pitch)
{
    pitch = std::clamp (pitch, -12, 23);
    s.octave = (pitch >= 12) ? 1 : (pitch < 0 ? -1 : 0);
    s.semitone = pitch - 12 * s.octave;
}

// move every step 'delta' places to the right (negative = left), wrapping round inside the active length
inline void rotate (Pattern& p, int len, int delta)
{
    auto v = grab (p, len); const int n = (int) v.size(); auto out = v;
    for (int i = 0; i < n; ++i) out[(size_t) (((i + delta) % n + n) % n)] = v[(size_t) i];
    put (p, out);
}
// transpose every played note by 'semis'. All-or-nothing: if any note would leave the pattern's range
// (3 octaves: -12 .. +23 semitones) nothing moves, so the melody's shape is never squashed. Returns true if it moved.
inline bool transposeNotes (Pattern& p, int len, int semis)
{
    auto v = grab (p, len);
    for (auto& s : v) if (s.gate) { const int t = pitchOf (s) + semis; if (t < -12 || t > 23) return false; }
    for (auto& s : v) if (s.gate) setPitch (s, pitchOf (s) + semis);
    put (p, v);
    return true;
}
inline void reverse (Pattern& p, int len) { auto v = grab (p, len); std::reverse (v.begin(), v.end()); put (p, v); }

// flip the melody upside down around its lowest note
inline void invert (Pattern& p, int len)
{
    auto v = grab (p, len); int lo = 99, hi = -99;
    for (auto& s : v) if (s.gate) { lo = std::min (lo, pitchOf (s)); hi = std::max (hi, pitchOf (s)); }
    if (lo > hi) return;
    for (auto& s : v) if (s.gate) setPitch (s, lo + (hi - pitchOf (s)));
    put (p, v);
}
// repeat the active steps to fill twice the length (if it fits). Returns the new length.
inline int doubleLength (Pattern& p, int len)
{
    len = std::clamp (len, 1, kMaxSteps);
    if (len * 2 > kMaxSteps) return len;
    for (int i = 0; i < len; ++i) p.set (len + i, p.get (i));
    return len * 2;
}
// keep the first half. Returns the new length.
inline int halveLength (const Pattern&, int len) { return std::max (1, std::clamp (len, 1, kMaxSteps) / 2); }

// small random changes - a few steps get a new note / accent / slide / rest. Great for evolving a pattern.
inline void mutate (Pattern& p, int len, Rnd& r, int changes = 3)
{
    auto v = grab (p, len); const int n = (int) v.size();
    static const int scale[] = { 0, 0, 3, 5, 7, 10, 12, 15 };
    for (int k = 0; k < changes; ++k)
    {
        const int i = r.i (0, n - 1);
        Step& s = v[(size_t) i];
        switch (r.i (0, 4))
        {
            case 0: s.gate = ! s.gate; if (! s.gate) { s.accent = false; s.slide = false; } break;
            case 1: { s.gate = true; setPitch (s, scale[r.i (0, 7)]); break; }
            case 2: if (s.gate) s.accent = ! s.accent; break;
            case 3: if (s.gate && i > 0 && v[(size_t) i - 1].gate) s.slide = ! s.slide; break;
            default: if (s.gate) setPitch (s, pitchOf (s) + (r.chance (0.5f) ? 12 : -12)); break;
        }
    }
    put (p, v);
}
} // namespace PatternTools
} // namespace psy
