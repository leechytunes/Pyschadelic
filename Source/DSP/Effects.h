#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
#include "Filter.h"

namespace psy
{
// One-pole parameter smoother
struct Smooth
{
    float v = 0.0f, a = 0.01f;
    void setTime (float seconds, double sr) { a = 1.0f - std::exp (-1.0f / (std::max (seconds, 1.0e-4f) * (float) sr)); }
    void snap (float x) { v = x; }
    float next (float target) { v += (target - v) * a; return v; }
};

// Distortion with 4 flavours
class Drive
{
public:
    enum Mode { Soft = 0, Hard = 1, Fold = 2, Fuzz = 3 };

    float process (float x, int mode, float amount) const
    {
        if (amount < 0.001f) return x;
        const float gain = 1.0f + amount * 24.0f;
        const float u = x * gain;
        float y;
        switch (mode)
        {
            case Hard: y = std::clamp (u, -1.0f, 1.0f); break;
            case Fold: y = std::sin (u * 1.5707963f); break;
            case Fuzz: y = fastTanh (u + 0.35f) - fastTanh (0.35f); break;
            default:   y = fastTanh (u); break;
        }
        return y / (1.0f + amount);
    }
};

// 4th-order Butterworth low-pass used to decimate the 2x oversampled signal
class Decimator2x
{
public:
    void prepare (double overSampleRate)
    {
        const double fc = 0.2125 * overSampleRate;    // ~0.425 * host Nyquist-ish margin
        design (b1, fc, overSampleRate, 0.5412);
        design (b2, fc, overSampleRate, 1.3066);
        reset();
    }
    void reset() { b1.z1 = b1.z2 = b2.z1 = b2.z2 = 0.0f; }

    // Feed two oversampled samples, get one host-rate sample
    float push (float s0, float s1)
    {
        run2 (s0);
        return run2 (s1);
    }

private:
    struct Biquad { float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0; };
    Biquad b1, b2;

    static void design (Biquad& q, double fc, double fs, double Q)
    {
        const double w = 2.0 * 3.14159265358979 * fc / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * Q);
        const double a0 = 1.0 + alpha;
        q.b0 = (float) (((1.0 - cw) * 0.5) / a0);
        q.b1 = (float) ((1.0 - cw) / a0);
        q.b2 = q.b0;
        q.a1 = (float) ((-2.0 * cw) / a0);
        q.a2 = (float) ((1.0 - alpha) / a0);
    }
    static float run (Biquad& q, float x)
    {
        const float y = q.b0 * x + q.z1;
        q.z1 = q.b1 * x - q.a1 * y + q.z2;
        q.z2 = q.b2 * x - q.a2 * y;
        return y;
    }
    float run2 (float x) { return run (b2, run (b1, x)); }
};

// Low frequency oscillator, output -1..1
class Lfo
{
public:
    enum Shape { Sine = 0, Triangle = 1, Square = 2, SampleHold = 3 };
    void setSampleRate (double sr) { fs = (float) sr; }
    void seed (uint32_t s) { rng = s; held = randomBipolar(); }
    float next (int shape, float rateHz)
    {
        phase += rateHz / fs;
        if (phase >= 1.0f) { phase -= 1.0f; held = randomBipolar(); }
        switch (shape)
        {
            case Triangle:   return 4.0f * std::fabs (phase - 0.5f) - 1.0f;
            case Square:     return phase < 0.5f ? 1.0f : -1.0f;
            case SampleHold: return held;
            default:         return std::sin (6.2831853f * phase);
        }
    }
private:
    float randomBipolar() { rng = rng * 1664525u + 1013904223u; return (float) (rng >> 8) / 8388608.0f - 1.0f; }
    float fs = 44100.0f, phase = 0.0f, held = 0.0f;
    uint32_t rng = 12345u;
};

// Stereo ping-pong delay with darkened feedback
class PingPongDelay
{
public:
    void prepare (double sr)
    {
        fs = (float) sr;
        size = (int) (2.1 * sr) + 4;
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        w = 0; lpL = lpR = 0.0f;
        timeSmooth.setTime (0.08f, sr);
        timeSmooth.snap (0.3f * fs);
        lpCoef = 1.0f - std::exp (-6.2831853f * 5500.0f / fs);
    }

    void process (float in, float timeMs, float feedback, float mix, float& outL, float& outR)
    {
        const float dSamp = std::clamp (timeSmooth.next (timeMs * 0.001f * fs), 1.0f, (float) (size - 3));
        float rp = (float) w - dSamp; if (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp; const float fr = rp - (float) i0; const int i1 = (i0 + 1) % size;
        const float dl = bufL[(size_t) i0] + fr * (bufL[(size_t) i1] - bufL[(size_t) i0]);
        const float dr = bufR[(size_t) i0] + fr * (bufR[(size_t) i1] - bufR[(size_t) i0]);

        lpL += lpCoef * (dl - lpL);
        lpR += lpCoef * (dr - lpR);

        // ping-pong: input -> L, L feedback -> R, R feedback -> L
        bufL[(size_t) w] = in + lpR * feedback;
        bufR[(size_t) w] = lpL * feedback;
        w = (w + 1) % size;

        outL = in + dl * mix;
        outR = in + dr * mix;
    }
private:
    std::vector<float> bufL, bufR;
    int size = 1, w = 0;
    float fs = 44100.0f, lpL = 0, lpR = 0, lpCoef = 0.5f;
    Smooth timeSmooth;
};
} // namespace psy
