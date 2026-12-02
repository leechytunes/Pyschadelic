#pragma once
#include <cmath>
#include <algorithm>
#include "Oscillator.h"
#include "Filter.h"
#include "Envelope.h"
#include "Effects.h"
#include "Distortion.h"

namespace psy
{
// Everything the voice needs for one sample.
struct VoiceParams
{
    int   waveform   = 0;        // 0 saw, 1 square
    float sub        = 0.0f;
    float tuneSemis  = 0.0f;
    float cutoffHz   = 800.0f;
    float resonance  = 0.5f;     // 0..1
    float envMod     = 0.5f;     // 0..1
    float decaySec   = 0.4f;
    float accentAmt  = 0.5f;
    float slideSec   = 0.06f;
    float level      = 0.7f;     // linear
    int   distModel  = 0;
    float distLowCut = 20.0f;
    float attackSec  = 0.003f;
    float distDrive  = 0.0f, distTone = 0.8f, distMix = 1.0f;
    // modulation (already scaled)
    float lfoCutoffOct = 0.0f, lfoResonance = 0.0f, lfoPitchSemis = 0.0f;
};

// Monophonic acid voice: osc (+sub) -> ladder filter -> VCA -> distortion, all at 2x oversampling.
class AcidEngine
{
public:
    static constexpr int kOversample = 2;
    static constexpr float kOutputGain = 1.80f;     // calibrated by Tests/level_test.cpp

    void prepare (double hostSr)
    {
        hostFs = (float) hostSr;
        const double os = hostSr * kOversample;
        osc.setSampleRate (os); sub.setSampleRate (os); filter.setSampleRate (os);
        fenv.setSampleRate (os); aenv.setSampleRate (os);
        dist.prepare (os); decim.prepare (os);
        cutoffSmooth.setTime (0.004f, hostSr); resSmooth.setTime (0.004f, hostSr);
        levelSmooth.setTime (0.008f, hostSr);  driveSmooth.setTime (0.008f, hostSr);
        reset();
    }

    void reset()
    {
        osc.reset(); sub.reset(); filter.reset(); fenv.reset(); aenv.reset(); decim.reset(); dist.reset();
        gate = false; accentEnv = 0.0f; lastFenv = 0.0f; firstBlock = true; glide = false; triggerEnv = false;
    }

    void noteOn (int midiNote, bool accent, bool slide)
    {
        targetFreq = 440.0f * std::pow (2.0f, ((float) midiNote - 69.0f) / 12.0f);
        const bool legato = slide && gate;
        if (! legato) currentFreq = targetFreq;
        glide = legato;
        accentOn = accent;
        if (! legato) triggerEnv = true;
        gate = true;
    }
    void noteOff()           { gate = false; }
    bool isGateOpen() const  { return gate; }
    float accentLevel() const    { return accentEnv; }          // 0..1, rises on accented notes (mod source)
    float filterEnvLevel() const { return lastFenv; }           // 0..1 filter envelope (mod source)

    float process (const VoiceParams& p)
    {
        if (firstBlock)
        {
            cutoffSmooth.snap (std::log2 (std::max (p.cutoffHz, 10.0f)));
            resSmooth.snap (p.resonance); levelSmooth.snap (p.level); driveSmooth.snap (p.distDrive);
            firstBlock = false;
        }
        const float cutLog = cutoffSmooth.next (std::log2 (std::max (p.cutoffHz, 10.0f)));
        const float res    = resSmooth.next (p.resonance);
        const float level  = levelSmooth.next (p.level);
        const float drv    = driveSmooth.next (p.distDrive);

        if (glide)
        {
            const float a = 1.0f - std::exp (-1.0f / (std::max (p.slideSec, 0.002f) * hostFs));
            currentFreq += (targetFreq - currentFreq) * a;
        }
        if (triggerEnv)
        {
            const float acc = accentOn ? p.accentAmt : 0.0f;
            fenv.setDecay (p.decaySec * (1.0f - 0.55f * acc));
            fenv.trigger (1.0f);
            triggerEnv = false;
        }
        accentEnv += ((accentOn ? 1.0f : 0.0f) - accentEnv) * (accentOn ? 0.01f : 0.004f);
        const float acc    = accentEnv * p.accentAmt;
        const float envOct = (p.envMod * 4.5f) * (1.0f + 0.9f * acc);
        const float resEff = std::clamp (res + p.lfoResonance + 0.10f * acc, 0.0f, 1.0f);
        const float ampGain = 1.0f + 0.5f * acc;

        const float f = currentFreq * std::exp2 ((p.tuneSemis + p.lfoPitchSemis) / 12.0f);
        fenv.setAttack (p.attackSec);
        aenv.setAttack (p.attackSec * 0.5f);
        dist.setTone (p.distTone);
        dist.setLowCut (p.distLowCut);

        float buf[kOversample];
        for (int i = 0; i < kOversample; ++i)
        {
            osc.setFrequency (f);
            sub.setFrequency (f * 0.5f);
            float o = osc.next (p.waveform) + p.sub * sub.next (Oscillator::Square);
            o *= 0.5f;

            const float e = fenv.next();
            lastFenv = e;
            filter.setParams (std::exp2 (cutLog + envOct * e + p.lfoCutoffOct), resEff);

            float y = filter.process (o) * aenv.next (gate) * ampGain;
            y = dist.process (y, p.distModel, drv, p.distMix);
            buf[i] = y * level * kOutputGain;
        }
        return decim.push (buf[0], buf[1]);
    }

private:
    Oscillator osc, sub;
    LadderFilter filter;
    DecayEnvelope fenv;
    GateEnvelope aenv;
    Distortion dist;
    Decimator2x decim;
    Smooth cutoffSmooth, resSmooth, levelSmooth, driveSmooth;

    float hostFs = 44100.0f, targetFreq = 65.4f, currentFreq = 65.4f, accentEnv = 0.0f, lastFenv = 0.0f;
    bool gate = false, glide = false, accentOn = false, triggerEnv = false, firstBlock = true;
};
} // namespace psy
