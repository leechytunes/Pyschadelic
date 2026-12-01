#pragma once
#include <algorithm>
#include <cmath>
#include "Patch.h"

// Psychedelic - modulation matrix (pure C++, unit tested in Tests/mod_test.cpp).
// Six slots, each: SOURCE -> DESTINATION x AMOUNT (-1..+1). Sources are read every sample.
namespace psy
{
enum ModSrc  { SrcOff = 0, SrcLfo1, SrcLfo2, SrcFollower, SrcWheel, SrcAccent, SrcNoteRandom, SrcFilterEnv, kNumModSrc };
enum ModDst  { DstOff = 0, DstCutoff, DstReso, DstPitch, DstDrive, DstEnvMod, DstLevel, DstTone, DstDistMix, DstDelayMix, DstReverbMix, kNumModDst };

inline const char* const kModSrcNames[kNumModSrc] = { "Off", "LFO 1", "LFO 2", "Env Follow", "Mod Wheel", "Accent", "Note Random", "Filter Env" };
inline const char* const kModDstNames[kNumModDst] = { "Off", "Cutoff", "Resonance", "Pitch", "Drive", "Env Mod", "Level", "Dist Tone", "Dist Mix", "Delay Mix", "Reverb Mix" };

inline const char* const kLfoShapeNames[4] = { "Sine", "Tri", "Square", "S&H" };
inline const char* const kLfoSyncNames[8]  = { "Free", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16" };
inline double lfoSyncBeats (int idx)
{
    static const double b[8] = { 0.0, 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25 };
    return b[std::clamp (idx, 0, 7)];
}
inline float lfoRateHz (int sync, float freeHz, double bpm)
{
    return sync <= 0 ? freeHz : (float) (std::max (20.0, bpm) / 60.0 / lfoSyncBeats (sync));
}

struct ModSources { float v[kNumModSrc] = {}; };

struct ModOffsets
{
    float cutoffOct = 0, reso = 0, pitchSemis = 0, drive = 0, envMod = 0, level = 0, tone = 0, distMix = 0, delayMix = 0, reverbMix = 0;
};

// How much one unit of (source x amount) moves each destination.
inline ModOffsets evaluateMatrix (const Patch& p, const ModSources& s)
{
    ModOffsets o;
    for (const auto& m : p.mod)
    {
        if (m.src <= SrcOff || m.src >= kNumModSrc || m.dst <= DstOff || m.dst >= kNumModDst) continue;
        const float x = s.v[m.src] * m.amt;
        switch (m.dst)
        {
            case DstCutoff:    o.cutoffOct  += x * 4.0f;  break;     // +-4 octaves
            case DstReso:      o.reso       += x * 0.40f; break;
            case DstPitch:     o.pitchSemis += x * 7.0f;  break;     // +-7 semitones
            case DstDrive:     o.drive      += x * 0.60f; break;
            case DstEnvMod:    o.envMod     += x * 0.60f; break;
            case DstLevel:     o.level      += x * 0.60f; break;
            case DstTone:      o.tone       += x * 0.60f; break;
            case DstDistMix:   o.distMix    += x * 0.60f; break;
            case DstDelayMix:  o.delayMix   += x * 0.50f; break;
            case DstReverbMix: o.reverbMix  += x * 0.50f; break;
            default: break;
        }
    }
    return o;
}

// Slow envelope follower (fast attack, ~90 ms release) used as the "Env Follow" source.
class Follower
{
public:
    void setSampleRate (double sr) { atk = std::exp (-1.0f / (0.003f * (float) sr)); rel = std::exp (-1.0f / (0.090f * (float) sr)); }
    void reset() { y = 0.0f; }
    float push (float x)
    {
        const float a = std::fabs (x);
        y = a > y ? a + atk * (y - a) : a + rel * (y - a);
        return std::min (1.0f, y * 2.2f);
    }
    float value() const { return std::min (1.0f, y * 2.2f); }
private:
    float atk = 0.99f, rel = 0.9998f, y = 0.0f;
};
} // namespace psy
