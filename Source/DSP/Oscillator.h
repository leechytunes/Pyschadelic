#pragma once
#include <cmath>
#include <algorithm>

// Psychedelic - band-limited oscillator (PolyBLEP). Pure C++, no JUCE.
namespace psy
{
inline float polyBlep (float t, float dt)
{
    if (t < dt)         { t /= dt;               return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt)  { t = (t - 1.0f) / dt;   return t * t + t + t + 1.0f; }
    return 0.0f;
}

class Oscillator
{
public:
    enum Wave { Saw = 0, Square = 1 };

    void setSampleRate (double sr) { fs = (float) sr; }
    void reset()                   { phase = 0.0f; }

    void setFrequency (float hz)
    {
        dt = std::clamp (hz / fs, 1.0e-5f, 0.45f);
    }

    float next (int wave)
    {
        const float t = phase;
        float out;

        if (wave == Saw)
        {
            out = 2.0f * t - 1.0f;
            out -= polyBlep (t, dt);
        }
        else
        {
            out = (t < 0.5f) ? 1.0f : -1.0f;
            out += polyBlep (t, dt);
            float t2 = t + 0.5f; if (t2 >= 1.0f) t2 -= 1.0f;
            out -= polyBlep (t2, dt);
        }

        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }

private:
    float fs = 44100.0f, phase = 0.0f, dt = 0.01f;
};
} // namespace psy
