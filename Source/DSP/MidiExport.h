#pragma once
#include <vector>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>
#include "Sequencer.h"

// Pyschadelic - turns the current pattern into a Standard MIDI File (format 0).
// Pure C++ (no JUCE) so it can be unit-tested offline.
namespace psy
{
struct MidiExportSettings
{
    int    length = 16;          // pattern length in steps
    float  swing = 0.0f;         // 0..1, same meaning as the sequencer
    float  gate = 0.55f;         // gate length as fraction of a step
    int    transpose = 0;        // semitones
    int    baseNote = 36;        // C2, same as the plugin's sequencer
    double bpm = 125.0;
    int    accentVelocity = 127; // >= 100 so the plugin's EXT mode treats it as accent
    int    normalVelocity = 85;
};

inline std::vector<uint8_t> buildPatternMidi (const Pattern& pattern, const MidiExportSettings& s)
{
    constexpr int ppq = 960;
    const int S = ppq / 4;                                        // one 16th note in ticks
    const int len = std::clamp (s.length, 1, kMaxSteps);

    struct Ev { long tick; int order; std::vector<uint8_t> bytes; };
    std::vector<Ev> evs;

    // same step timing as StepSequencer: odd steps are delayed by swing * half a step
    auto stepStart = [&] (int i) -> double
    {
        const int pair = i / 2;
        return (double) (pair * 2 * S) + ((i & 1) ? (double) S * (1.0 + 0.5 * (double) s.swing) : 0.0);
    };
    auto stepEnd = [&] (int i) -> double
    {
        const int pair = i / 2;
        return (i & 1) ? (double) ((pair + 1) * 2 * S) : stepStart (i + 1);
    };

    // meta events at tick 0
    const std::string name = "Pyschadelic";
    std::vector<uint8_t> nm { 0xFF, 0x03, (uint8_t) name.size() };
    nm.insert (nm.end(), name.begin(), name.end());
    evs.push_back ({ 0, 0, nm });

    const uint32_t mpq = (uint32_t) std::lround (60000000.0 / std::clamp (s.bpm, 20.0, 400.0));
    evs.push_back ({ 0, 0, { 0xFF, 0x51, 0x03, (uint8_t) (mpq >> 16), (uint8_t) (mpq >> 8), (uint8_t) mpq } });
    evs.push_back ({ 0, 0, { 0xFF, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08 } });   // 4/4

    const long total = (long) len * S;

    for (int i = 0; i < len; ++i)
    {
        const Step st = pattern.get (i);
        if (! st.gate) continue;

        const int note = std::clamp (s.baseNote + s.transpose + st.pitchOffset(), 0, 127);
        const double start = stepStart (i);
        double end = start + (stepEnd (i) - start) * (double) std::clamp (s.gate, 0.05f, 1.0f);

        // slide into the next step: hold this note past the next note-on (legato overlap)
        if (i + 1 < len)
        {
            const Step nx = pattern.get (i + 1);
            if (nx.gate && nx.slide)
            {
                const int nextNote = std::clamp (s.baseNote + s.transpose + nx.pitchOffset(), 0, 127);
                end = stepStart (i + 1) + (nextNote == note ? 0.0 : 12.0);
            }
        }
        end = std::max (end, start + 10.0);

        const uint8_t vel = (uint8_t) (st.accent ? s.accentVelocity : s.normalVelocity);
        evs.push_back ({ std::lround (start), 2, { 0x90, (uint8_t) note, vel } });
        evs.push_back ({ std::lround (end),   1, { 0x80, (uint8_t) note, 0 } });
    }

    long last = total;
    for (auto& e : evs) last = std::max (last, e.tick);
    evs.push_back ({ last, 3, { 0xFF, 0x2F, 0x00 } });

    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b)
    {
        return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;   // note-off before note-on at same tick
    });

    auto putVlq = [] (std::vector<uint8_t>& out, uint32_t v)
    {
        uint8_t buf[5]; int n = 0;
        buf[n++] = (uint8_t) (v & 0x7F);
        while ((v >>= 7) != 0) buf[n++] = (uint8_t) ((v & 0x7F) | 0x80);
        while (n--) out.push_back (buf[n]);
    };

    std::vector<uint8_t> track;
    long prev = 0;
    for (auto& e : evs)
    {
        putVlq (track, (uint32_t) (e.tick - prev));
        prev = e.tick;
        track.insert (track.end(), e.bytes.begin(), e.bytes.end());
    }

    std::vector<uint8_t> file { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, (uint8_t) (ppq >> 8), (uint8_t) (ppq & 0xFF) };
    file.insert (file.end(), { 'M', 'T', 'r', 'k' });
    const uint32_t n = (uint32_t) track.size();
    file.insert (file.end(), { (uint8_t) (n >> 24), (uint8_t) (n >> 16), (uint8_t) (n >> 8), (uint8_t) n });
    file.insert (file.end(), track.begin(), track.end());
    return file;
}
} // namespace psy
