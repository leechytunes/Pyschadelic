#pragma once
#include <cmath>
#include <algorithm>
#include "Filter.h"   // fastTanh

// Psychedelic - 20 distortion models. Pure C++ (no JUCE).
//
// Each model is a waveshaper. "drive" (0..1) sets how hard the signal is pushed into it, the "tone"
// control rolls off the top end after the shaper (to take the digital fizz off hard models), and "mix"
// blends the distorted signal with the clean one (parallel distortion keeps the low end solid).
// Every model is level-matched (kNorm) so switching models does not suddenly get louder.
namespace psy
{
constexpr int kNumDistModels = 20;

inline const char* const kDistNames[kNumDistModels] =
{
    "Soft Tube", "Warm Tape", "Smooth Sat", "Arctan", "Hard Clip", "Cubic Clip", "Diode", "Overdrive",
    "Fuzz Bias", "Big Fuzz", "Triode", "Sine Shaper", "Sine Fold", "Triangle Fold", "Soft Fold", "Half Rect",
    "Full Rect", "Chebyshev", "Bit Crush", "Industrial"
};

// level-matching gains at drive 0.1 / 0.5 / 1.0, measured offline by Tests/dist_test.cpp
// (re-run `dist_test --norm` and paste the output here if you change a model)
inline constexpr float kDistNorm[kNumDistModels][3] =
{
    { 0.8271f, 0.4275f, 0.3781f },
    { 0.8398f, 0.4296f, 0.3786f },
    { 1.0684f, 0.6455f, 0.5252f },
    { 0.8620f, 0.5118f, 0.4430f },
    { 0.7941f, 0.3838f, 0.3612f },
    { 0.8192f, 0.4026f, 0.3672f },
    { 0.9331f, 0.5247f, 0.4400f },
    { 0.7688f, 0.4035f, 0.3688f },
    { 0.7641f, 0.3720f, 0.3533f },
    { 0.5129f, 0.3420f, 0.3876f },
    { 0.8248f, 0.4239f, 0.3765f },
    { 0.5363f, 0.3508f, 0.3554f },
    { 0.8134f, 0.4090f, 0.4549f },
    { 0.7941f, 0.5061f, 0.5935f },
    { 0.4050f, 0.3635f, 0.4781f },
    { 1.4714f, 0.7257f, 0.7080f },
    { 1.7244f, 1.1544f, 1.5708f },
    { 1.1316f, 0.4958f, 0.3329f },
    { 0.8271f, 0.4275f, 0.3779f },
    { 0.7868f, 0.3934f, 0.3646f }
};

inline float distNorm (int model, float drive)
{
#ifdef PSY_DIST_RAW
    (void) model; (void) drive; return 1.0f;                 // used by the measuring test
#else
    const float* n = kDistNorm[model];
    if (drive <= 0.1f) return 1.0f + (n[0] - 1.0f) * (drive / 0.1f);
    if (drive <= 0.5f) return n[0] + (n[1] - n[0]) * ((drive - 0.1f) / 0.4f);
    return n[1] + (n[2] - n[1]) * ((std::min (drive, 1.0f) - 0.5f) / 0.5f);
#endif
}

inline float distGain (float drive) { return 1.0f + 14.0f * std::pow (std::clamp (drive, 0.0f, 1.0f), 1.4f); }

// the raw shaper, input already multiplied by distGain. Output is roughly -1..1
inline float distShape (int model, float u, float drive)
{
    constexpr float pi = 3.14159265f;
    switch (model)
    {
        case 0:  return fastTanh (u);                                                      // Soft Tube
        case 1:  return fastTanh (u + 0.14f) - fastTanh (0.14f);                           // Warm Tape (slight asymmetry)
        case 2:  return u / (1.0f + std::fabs (u));                                        // Smooth Sat
        case 3:  return (2.0f / pi) * std::atan (1.6f * u);                                // Arctan
        case 4:  return std::clamp (u, -1.0f, 1.0f);                                       // Hard Clip
        case 5: { const float x = std::clamp (u * 0.66f, -1.0f, 1.0f); return 1.5f * (x - x * x * x / 3.0f); } // Cubic Clip
        case 6:  return u >= 0.0f ? 1.0f - std::exp (-u) : -0.85f * (1.0f - std::exp (1.25f * u)); // Diode (asymmetric)
        case 7:  return 0.7f * fastTanh (1.2f * u) + 0.3f * std::clamp (0.8f * u, -1.0f, 1.0f); // Overdrive
        case 8: { const float b = 0.45f * std::min (1.0f, drive * 4.0f);                    // Fuzz Bias
                  return fastTanh ((1.0f + 1.2f * drive) * u + b) - fastTanh (b); }
        case 9:  return fastTanh ((1.0f + 6.0f * drive) * u) * 0.9f + 0.1f * std::sin (3.0f * u); // Big Fuzz
        case 10: { const float t = fastTanh (u); return t + 0.3f * t * t - 0.15f; }        // Triode (even harmonics)
        case 11: return std::sin (std::clamp (u, -1.0f, 1.0f) * 0.5f * pi);                // Sine Shaper
        case 12: return std::sin (u);                                                      // Sine Fold
        case 13: return (2.0f / pi) * std::asin (std::sin (u * 0.5f * pi));                // Triangle Fold
        case 14: return std::sin (0.5f * pi * fastTanh (0.9f * u) * 1.6f);                 // Soft Fold
        case 15: return 0.5f * (u + std::sqrt (u * u + 0.02f)) > 1.0f ? 1.0f                // Half Rect
                        : 0.5f * (u + std::sqrt (u * u + 0.02f));
        case 16: return std::fabs (fastTanh (u));                                          // Full Rect (octave up)
        case 17: { const float x = fastTanh (0.8f * u), b = std::min (1.0f, drive * 1.5f);                // Chebyshev (adds 2nd + 3rd harmonic)
                   return x + b * (0.5f * (2.0f * x * x - 1.0f) + 0.25f * (4.0f * x * x * x - 3.0f * x)); }
        case 18: {                                                                          // Bit Crush
            const float levels = std::exp2 (std::max (4.0f, 9.0f - 4.0f * drive));          // never below 4 bits (no harsh noise)
            return std::round (fastTanh (u) * levels) / levels; }
        case 19: { const float x = std::clamp (u * 0.8f, -1.2f, 1.2f);                      // Industrial
                   return 0.7f * std::sin (1.3f * x) + 0.3f * std::clamp (u, -1.0f, 1.0f); }
        default: return u;
    }
}

class Distortion
{
public:
    void prepare (double sr)
    {
        fs = (float) sr;
        dcR = 1.0f - 6.2831853f * 8.0f / fs;
        reset();
    }
    void reset() { dcX = dcY = lp1 = lp2 = hp1 = hp2 = 0.0f; lastTone = -1.0f; lastLow = -1.0f; }

    // LOW CUT: trims the bass BEFORE the shaper (the dry path keeps its bass), so the overdrive bites and stays tight. <= 22 Hz = off.
    void setLowCut (float hz)
    {
        if (hz == lastLow) return;
        lastLow = hz;
        lowOn = hz > 22.0f;
        hpA = 1.0f - std::exp (-6.2831853f * std::clamp (hz, 20.0f, 0.2f * fs) / fs);
    }

    // call once per sample (cheap), then process()
    void setTone (float tone)
    {
        if (tone == lastTone) return;
        lastTone = tone;
        const float hz = 1200.0f * std::pow (15.0f, std::clamp (tone, 0.0f, 1.0f));
        lpA = 1.0f - std::exp (-6.2831853f * std::min (hz, 0.45f * fs) / fs);
    }

    float process (float x, int model, float drive, float mix)
    {
        if (drive < 0.002f) return x;
        model = std::clamp (model, 0, kNumDistModels - 1);
        float xs = x;
        if (lowOn)                                                                  // 12 dB/oct high-pass ahead of the shaper
        {
            hp1 += hpA * (xs - hp1); xs -= hp1;
            hp2 += hpA * (xs - hp2); xs -= hp2;
        }
        float y = distShape (model, xs * distGain (drive), drive);

        // DC blocker (asymmetric models make DC)
        const float yd = y - dcX + dcR * dcY;
        dcX = y; dcY = yd; y = yd;

        y *= distNorm (model, drive);                                            // level match

        // tone: two one-pole lowpasses (12 dB/oct)
        lp1 += lpA * (y - lp1);
        lp2 += lpA * (lp1 - lp2);
        y = lp2;

        if (! (std::fabs (y) < 8.0f)) y = 0.0f;                                // never pass NaN / runaway
        y = std::clamp (y, -1.25f, 1.25f);                                      // tame transient spikes (Full Rect etc.)
        return x + (y - x) * std::clamp (mix, 0.0f, 1.0f);
    }

private:
    float fs = 44100.0f, dcR = 0.999f, dcX = 0, dcY = 0, lp1 = 0, lp2 = 0, lpA = 0.5f, lastTone = -1.0f;
    float hp1 = 0, hp2 = 0, hpA = 0.01f, lastLow = -1.0f;
    bool lowOn = false;
};
} // namespace psy
