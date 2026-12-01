#pragma once
#include <cmath>
#include <algorithm>

// Psychedelic - resonant ladder filter, rebuilt as a zero-delay-feedback (TPT) design.
//
// Why it was rewritten: the old filter fed its resonance back through a one-sample delay, so its
// self-oscillation pitch drifted away from the cutoff knob and the resonance peak was uneven across
// the range. This version solves the feedback loop in the same sample (so the cutoff is where you
// hear it, from 12 Hz to 18 kHz), saturates every stage like a transistor/diode ladder, loses bass
// as resonance goes up (the classic acid behaviour) and tames the level when it screams.
namespace psy
{
inline float fastTanh (float x)
{
    x = std::clamp (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// tanh(x)/x, Pade approximation (used as a per-stage gain)
inline float tanhXdX (float x)
{
    x = std::clamp (x, -8.0f, 8.0f);
    const float a = x * x;
    return ((a + 105.0f) * a + 945.0f) / ((15.0f * a + 420.0f) * a + 945.0f);
}

class LadderFilter
{
public:
    static constexpr float kMaxRes  = 4.25f;   // feedback gain at resonance = 1.0 (self-oscillation)
    static constexpr float kTapMix  = 0.45f;   // 0 = pure 24 dB/oct tap, 1 = pure 18 dB/oct tap
    static constexpr float kInGain  = 1.6f;    // how hard the first stage is driven

    void setSampleRate (double sr) { fs = (float) sr; }
    void reset() { s[0] = s[1] = s[2] = s[3] = 0.0f; zi = 0.0f; }

    // resonance 0..1 (about 0.93+ self-oscillates)
    void setParams (float cutoffHz, float resonance)
    {
        cutoffHz = std::clamp (cutoffHz, 10.0f, 0.45f * fs);
        f = std::tan (3.14159265f * cutoffHz / fs);
        const float res = std::clamp (resonance, 0.0f, 1.0f);
        r = res * kMaxRes;
        // classic ladder bass loss is kept, but only partly compensated so loud resonance stays controlled
        makeup = 1.0f + 0.18f * r;
        screamTrim = 1.0f / (1.0f + 0.9f * res * res * res);
    }

    float process (float x)
    {
        const float in = x * kInGain;
        const float ih = 0.5f * (in + zi);                   // half-sample-delayed input for the nonlinearity
        zi = in;

        const float t0 = tanhXdX (ih - r * s[3]);
        const float t1 = tanhXdX (s[0]);
        const float t2 = tanhXdX (s[1]);
        const float t3 = tanhXdX (s[2]);
        const float t4 = tanhXdX (s[3]);

        const float g0 = 1.0f / (1.0f + f * t1), g1 = 1.0f / (1.0f + f * t2),
                    g2 = 1.0f / (1.0f + f * t3), g3 = 1.0f / (1.0f + f * t4);

        const float f3 = f * t3 * g3, f2 = f * t2 * g2 * f3, f1 = f * t1 * g1 * f2, f0 = f * t0 * g0 * f1;

        const float y3 = (g3 * s[3] + f3 * g2 * s[2] + f2 * g1 * s[1] + f1 * g0 * s[0] + f0 * in) / (1.0f + r * f0);

        const float xx = t0 * (in - r * y3);
        const float y0 = t1 * g0 * (s[0] + f * xx);
        const float y1 = t2 * g1 * (s[1] + f * y0);
        const float y2 = t3 * g2 * (s[2] + f * y1);

        s[0] += 2.0f * f * (xx - y0);
        s[1] += 2.0f * f * (y0 - y1);
        s[2] += 2.0f * f * (y1 - y2);
        s[3] += 2.0f * f * (y2 - y3);

        if (! (std::fabs (y3) < 50.0f))                       // safety net: never let a NaN / blow-up escape
        {
            reset();
            return 0.0f;
        }
        const float out = kTapMix * y2 + (1.0f - kTapMix) * y3;
        return out * makeup * screamTrim;
    }

private:
    float fs = 44100.0f, f = 0.1f, r = 0.0f, makeup = 1.0f, screamTrim = 1.0f;
    float s[4] = { 0, 0, 0, 0 };
    float zi = 0.0f;
};
} // namespace psy
