#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>

// Psychedelic - output FX chain (pure C++): 3-band EQ -> chorus -> delay -> reverb -> limiter.
// Everything here is stereo and allocation-free after prepare().
namespace psy
{
// ------------------------------------------------------------------ small helpers
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0.0f; }

    // RBJ cookbook
    void setPeak (double fs, double f0, double gainDb, double q)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 6.283185307 * f0 / fs, al = std::sin (w) / (2.0 * q), c = std::cos (w);
        const double a0 = 1 + al / A;
        b0 = (float) ((1 + al * A) / a0); b1 = (float) ((-2 * c) / a0); b2 = (float) ((1 - al * A) / a0);
        a1 = (float) ((-2 * c) / a0);     a2 = (float) ((1 - al / A) / a0);
    }
    void setLowShelf (double fs, double f0, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 6.283185307 * f0 / fs, c = std::cos (w), s = std::sin (w);
        const double al = s / 2.0 * std::sqrt (2.0), tA = 2.0 * std::sqrt (A) * al;
        const double a0 = (A + 1) + (A - 1) * c + tA;
        b0 = (float) (A * ((A + 1) - (A - 1) * c + tA) / a0);
        b1 = (float) (2 * A * ((A - 1) - (A + 1) * c) / a0);
        b2 = (float) (A * ((A + 1) - (A - 1) * c - tA) / a0);
        a1 = (float) (-2 * ((A - 1) + (A + 1) * c) / a0);
        a2 = (float) (((A + 1) + (A - 1) * c - tA) / a0);
    }
    void setHighShelf (double fs, double f0, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 6.283185307 * f0 / fs, c = std::cos (w), s = std::sin (w);
        const double al = s / 2.0 * std::sqrt (2.0), tA = 2.0 * std::sqrt (A) * al;
        const double a0 = (A + 1) - (A - 1) * c + tA;
        b0 = (float) (A * ((A + 1) + (A - 1) * c + tA) / a0);
        b1 = (float) (-2 * A * ((A - 1) + (A + 1) * c) / a0);
        b2 = (float) (A * ((A + 1) + (A - 1) * c - tA) / a0);
        a1 = (float) (2 * ((A - 1) - (A + 1) * c) / a0);
        a2 = (float) (((A + 1) - (A - 1) * c - tA) / a0);
    }
};

// ------------------------------------------------------------------ 3-band EQ (low shelf 120 Hz, mid peak, high shelf 5 kHz)
class Eq3
{
public:
    void prepare (double sr) { fs = sr; lastLow = lastMid = lastHigh = lastFreq = -999.0f; reset(); }
    void reset() { lo.reset(); mid.reset(); hi.reset(); }

    void set (float lowDb, float midDb, float midHz, float highDb)
    {
        if (lowDb != lastLow)   { lo.setLowShelf (fs, 120.0, lowDb);   lastLow = lowDb; }
        if (midDb != lastMid || midHz != lastFreq) { mid.setPeak (fs, std::clamp ((double) midHz, 60.0, 0.45 * fs), midDb, 0.8); lastMid = midDb; lastFreq = midHz; }
        if (highDb != lastHigh) { hi.setHighShelf (fs, std::min (5000.0, 0.45 * fs), highDb); lastHigh = highDb; }
        active = std::fabs (lowDb) > 0.05f || std::fabs (midDb) > 0.05f || std::fabs (highDb) > 0.05f;
    }
    float process (float x) { return active ? hi.run (mid.run (lo.run (x))) : x; }

private:
    double fs = 44100.0; Biquad lo, mid, hi; bool active = false;
    float lastLow = -999, lastMid = -999, lastHigh = -999, lastFreq = -999;
};

// ------------------------------------------------------------------ chorus (two modulated delay lines, L/R in quadrature)
class Chorus
{
public:
    void prepare (double sr)
    {
        fs = (float) sr; size = (int) (0.05 * sr) + 8; buf.assign ((size_t) size, 0.0f); w = 0; phase = 0.0f;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); phase = 0.0f; }

    // in: mono. rate Hz, depth 0..1, mix 0..1
    void process (float in, float rate, float depth, float mix, float& outL, float& outR)
    {
        buf[(size_t) w] = in;
        phase += rate / fs; if (phase >= 1.0f) phase -= 1.0f;
        const float base = 0.0135f * fs, span = (0.0008f + 0.0042f * std::clamp (depth, 0.0f, 1.0f)) * fs;
        const float mL = 0.5f + 0.5f * std::sin (6.2831853f * phase);
        const float mR = 0.5f + 0.5f * std::sin (6.2831853f * (phase + 0.25f));
        const float l = tap (base + span * mL), r = tap (base + span * mR);
        mix = std::clamp (mix, 0.0f, 1.0f);
        outL = in * (1.0f - 0.5f * mix) + l * mix * 0.7f;
        outR = in * (1.0f - 0.5f * mix) + r * mix * 0.7f;
        w = (w + 1) % size;
    }
private:
    float tap (float delay) const
    {
        float rp = (float) w - delay; if (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp, i1 = (i0 + 1) % size; const float f = rp - (float) i0;
        return buf[(size_t) i0] + f * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
    std::vector<float> buf; int size = 1, w = 0; float fs = 44100.0f, phase = 0.0f;
};

// ------------------------------------------------------------------ ping-pong delay (free time or tempo synced)
class StereoDelay
{
public:
    // sync steps: 0 = free, then note lengths in beats (quarter = 1.0)
    static constexpr int kNumSync = 7;
    static inline const char* const kSyncNames[kNumSync] = { "Free", "1/16", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2" };
    static float syncBeats (int idx)
    {
        static const float b[kNumSync] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
        return b[std::clamp (idx, 0, kNumSync - 1)];
    }

    void prepare (double sr)
    {
        fs = (float) sr; size = (int) (2.6 * sr) + 4;
        bufL.assign ((size_t) size, 0.0f); bufR.assign ((size_t) size, 0.0f); w = 0; lpL = lpR = 0.0f; cur = 0.3f * fs; first = true;
        lpCoef = 1.0f - std::exp (-6.2831853f * 5200.0f / fs);
        slew = 1.0f - std::exp (-1.0f / (0.06f * fs));
    }
    void reset() { std::fill (bufL.begin(), bufL.end(), 0.0f); std::fill (bufR.begin(), bufR.end(), 0.0f); lpL = lpR = 0.0f; }

    // timeSamples = delay length in samples (caller works out ms or tempo sync)
    void process (float inL, float inR, float timeSamples, float feedback, float mix, float& outL, float& outR)
    {
        const float target = std::clamp (timeSamples, 8.0f, (float) (size - 3));
        if (first) { cur = target; first = false; }
        cur += (target - cur) * slew;
        float rp = (float) w - cur; if (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp, i1 = (i0 + 1) % size; const float fr = rp - (float) i0;
        const float dl = bufL[(size_t) i0] + fr * (bufL[(size_t) i1] - bufL[(size_t) i0]);
        const float dr = bufR[(size_t) i0] + fr * (bufR[(size_t) i1] - bufR[(size_t) i0]);
        lpL += lpCoef * (dl - lpL); lpR += lpCoef * (dr - lpR);

        const float in = 0.5f * (inL + inR);
        feedback = std::clamp (feedback, 0.0f, 0.92f);
        bufL[(size_t) w] = std::clamp (in + lpR * feedback, -4.0f, 4.0f);     // ping-pong: R feeds L, L feeds R
        bufR[(size_t) w] = std::clamp (lpL * feedback, -4.0f, 4.0f);
        w = (w + 1) % size;
        outL = inL + dl * mix;
        outR = inR + dr * mix;
    }
private:
    std::vector<float> bufL, bufR; int size = 1, w = 0; float fs = 44100.0f, lpL = 0, lpR = 0, lpCoef = 0.5f, cur = 0, slew = 0.001f; bool first = true;
};

// ------------------------------------------------------------------ reverb (Freeverb layout: 8 combs + 4 allpass per side)
class Reverb
{
public:
    void prepare (double sr)
    {
        fsr = sr;
        pre.assign ((size_t) (0.12 * sr) + 8, 0.0f); early.assign ((size_t) (0.06 * sr) + 8, 0.0f); pw = ew = 0;
        const double k = sr / 44100.0;
        static const int combT[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
        static const int apT[4]   = { 556, 441, 341, 225 };
        for (int c = 0; c < 2; ++c)
        {
            const int spread = c * 23;
            for (int i = 0; i < 8; ++i) { comb[c][i].init ((int) ((combT[i] + spread) * k)); }
            for (int i = 0; i < 4; ++i) { ap[c][i].init ((int) ((apT[i] + spread) * k)); }
        }
    }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { for (auto& x : comb[c]) x.clear(); for (auto& x : ap[c]) x.clear(); }
        std::fill (pre.begin(), pre.end(), 0.0f); std::fill (early.begin(), early.end(), 0.0f); pw = ew = 0;
    }

    // size 0..1 (tail length), damp 0..1 (high cut in the tail), mix 0..1, preMs 0..100 (delay before the reverb starts),
    // earlyLate 0..1 (0 = mostly early reflections, 1 = mostly the long tail; 0.5 = the original balance)
    void process (float inL, float inR, float size, float damp, float mix, float preMs, float earlyLate, float& outL, float& outR)
    {
        // pre-delay on the mono input
        const float mono = (inL + inR);
        pre[(size_t) pw] = mono;
        const int pd = std::clamp ((int) (preMs * 0.001f * (float) fsr), 0, (int) pre.size() - 1);
        const float delayedIn = pre[(size_t) ((pw - pd + (int) pre.size()) % (int) pre.size())] * 0.5f;
        pw = (pw + 1) % (int) pre.size();
        // early reflections: a few short taps
        early[(size_t) ew] = delayedIn;
        static const float tapMs[6] = { 7.0f, 13.0f, 19.0f, 27.0f, 36.0f, 47.0f };
        static const float tapG[6]  = { 0.60f, 0.50f, 0.42f, 0.34f, 0.26f, 0.20f };
        float eL = 0.0f, eR = 0.0f;
        for (int t = 0; t < 6; ++t)
        {
            const int d = std::min ((int) (tapMs[t] * 0.001f * (float) fsr), (int) early.size() - 1);
            const float v = early[(size_t) ((ew - d + (int) early.size()) % (int) early.size())] * tapG[t];
            ((t & 1) ? eR : eL) += v;
        }
        ew = (ew + 1) % (int) early.size();
        const float el = std::clamp (earlyLate, 0.0f, 1.0f);
        const float lateG = 2.0f * el, earlyG = 2.0f * (1.0f - el) * 0.9f;

        const float fb = 0.70f + 0.28f * std::clamp (size, 0.0f, 1.0f);       // 0.70 .. 0.98
        const float d = 0.05f + 0.85f * std::clamp (damp, 0.0f, 1.0f);
        const float in = delayedIn * 0.03f;
        float l = 0.0f, r = 0.0f;
        for (int i = 0; i < 8; ++i) { l += comb[0][i].run (in, fb, d); r += comb[1][i].run (in, fb, d); }
        for (int i = 0; i < 4; ++i) { l = ap[0][i].run (l); r = ap[1][i].run (r); }
        mix = std::clamp (mix, 0.0f, 1.0f);
        l = l * lateG + eL * earlyG; r = r * lateG + eR * earlyG;
        outL = inL * (1.0f - 0.35f * mix) + l * mix * 1.6f;
        outR = inR * (1.0f - 0.35f * mix) + r * mix * 1.6f;
    }
private:
    struct Comb
    {
        std::vector<float> b; int i = 0; float store = 0;
        void init (int n) { b.assign ((size_t) std::max (n, 8), 0.0f); i = 0; store = 0; }
        void clear() { std::fill (b.begin(), b.end(), 0.0f); store = 0; }
        float run (float x, float fb, float damp)
        {
            const float y = b[(size_t) i];
            store = y * (1.0f - damp) + store * damp;
            b[(size_t) i] = x + store * fb;
            if (++i >= (int) b.size()) i = 0;
            return y;
        }
    };
    struct Allpass
    {
        std::vector<float> b; int i = 0;
        void init (int n) { b.assign ((size_t) std::max (n, 8), 0.0f); i = 0; }
        void clear() { std::fill (b.begin(), b.end(), 0.0f); }
        float run (float x)
        {
            const float bo = b[(size_t) i], y = bo - x;
            b[(size_t) i] = x + bo * 0.5f;
            if (++i >= (int) b.size()) i = 0;
            return y;
        }
    };
    Comb comb[2][8]; Allpass ap[2][4];
    std::vector<float> pre, early; int pw = 0, ew = 0; double fsr = 44100.0;
};

// ------------------------------------------------------------------ look-ahead limiter (1.5 ms)
class Limiter
{
public:
    static constexpr int kMaxLook = 512;
    int latency() const { return look; }

    void prepare (double sr)
    {
        look = std::clamp ((int) (0.0015 * sr), 16, kMaxLook - 1);
        dl.fill (0.0f); dr.fill (0.0f); tg.fill (1.0f); pos = 0; gain = 1.0f;
        fsl = (float) sr; lastRel = -1.0f;
        attack = 1.0f - std::exp (-1.0f / (0.0004f * (float) sr));
        release = 1.0f - std::exp (-1.0f / (0.080f * (float) sr));
    }
    void reset() { dl.fill (0.0f); dr.fill (0.0f); tg.fill (1.0f); gain = 1.0f; }

    // inGainDb pushes into the limiter, ceilingDb is the hard output ceiling
    void process (float inL, float inR, float inGainDb, float ceilingDb, bool on, float releaseMs, float& outL, float& outR)
    {
        if (releaseMs != lastRel) { lastRel = releaseMs; release = 1.0f - std::exp (-1.0f / (std::clamp (releaseMs, 5.0f, 1000.0f) * 0.001f * fsl)); }
        const float g = std::pow (10.0f, inGainDb / 20.0f), ceil = std::pow (10.0f, std::min (0.0f, ceilingDb) / 20.0f);
        inL *= g; inR *= g;

        dl[(size_t) pos] = inL; dr[(size_t) pos] = inR;
        const float pk = std::max (std::fabs (inL), std::fabs (inR));
        tg[(size_t) pos] = (on && pk > ceil) ? ceil / pk : 1.0f;

        // lowest gain needed anywhere in the look-ahead window
        float need = 1.0f;
        for (int k = 0; k <= look; ++k) need = std::min (need, tg[(size_t) ((pos - k + kMaxLook) % kMaxLook)]);
        gain += (need < gain) ? (need - gain) * attack * 4.0f : (need - gain) * release;
        gain = std::min (gain, need < 1.0f ? std::max (need, gain) : 1.0f);

        const int rp = (pos - look + kMaxLook) % kMaxLook;
        float l = dl[(size_t) rp] * gain, r = dr[(size_t) rp] * gain;
        if (on) { l = std::clamp (l, -ceil, ceil); r = std::clamp (r, -ceil, ceil); }      // final safety: nothing passes the ceiling
        outL = l; outR = r;
        pos = (pos + 1) % kMaxLook;
    }
private:
    std::array<float, kMaxLook> dl {}, dr {}, tg {};
    int look = 64, pos = 0; float gain = 1.0f, attack = 0.1f, release = 0.001f, fsl = 44100.0f, lastRel = -1.0f;
};
} // namespace psy
