#pragma once
#include <cmath>
#include <algorithm>

namespace psy
{
// Filter envelope: very short attack, exponential decay (like the original box).
class DecayEnvelope
{
public:
    void setSampleRate (double sr) { fs = (float) sr; }
    void setDecay (float seconds)
    {
        seconds = std::max (seconds, 0.005f);
        coef = std::exp (-6.9f / (seconds * fs));   // ~ -60 dB after 'seconds'
    }
    void setAttack (float seconds) { attackSamples = std::max (1.0f, std::max (seconds, 0.0005f) * fs); }
    void trigger (float peakValue = 1.0f) { peak = peakValue; attacking = true; }
    void reset() { value = 0.0f; attacking = false; }

    float next()
    {
        if (attacking)
        {
            value += peak / attackSamples;   // attack time set by ATTACK (default 3 ms)
            if (value >= peak) { value = peak; attacking = false; }
        }
        else
            value *= coef;
        return value;
    }

private:
    float fs = 44100.0f, coef = 0.999f, value = 0.0f, peak = 1.0f, attackSamples = 132.0f;
    bool attacking = false;
};

// Amp envelope: gate driven, click-free fast attack / short release.
class GateEnvelope
{
public:
    void setSampleRate (double sr)
    {
        fs = (float) sr; lastAtk = -1.0f;
        setAttack (0.0015f);
        rel = 1.0f - std::exp (-1.0f / (0.0060f * (float) sr));
    }
    void setAttack (float seconds)
    {
        seconds = std::max (seconds, 0.0003f);
        if (seconds == lastAtk) return;
        lastAtk = seconds;
        atk = 1.0f - std::exp (-1.0f / (seconds * fs));
    }
    void reset() { value = 0.0f; }
    float next (bool gate)
    {
        value += ((gate ? 1.0f : 0.0f) - value) * (gate ? atk : rel);
        return value;
    }
private:
    float atk = 0.1f, rel = 0.05f, value = 0.0f, fs = 44100.0f, lastAtk = -1.0f;
};
} // namespace psy
