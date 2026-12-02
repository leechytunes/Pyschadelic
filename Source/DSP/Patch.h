#pragma once
// Psychedelic - one plain struct holding every SOUND setting. Presets, the randomizer, the offline
// quality checker and the plugin's parameters all go through this, so they can never disagree.
// (Field order matters: the factory preset table fills it positionally.)
namespace psy
{
struct Patch
{
    int   wave = 0;                       // 0 saw, 1 square
    float tune = 0.0f, sub = 0.0f;
    float cutoff = 700.0f, res = 0.7f, envmod = 0.6f, decay = 0.4f, accent = 0.6f, slide = 0.06f;
    float level = -3.0f;                  // dB
    int   distModel = 0;                  // 0..19
    float drive = 0.2f, distTone = 0.8f, distMix = 1.0f;
    float eqLow = 0.0f, eqMid = 0.0f, eqMidHz = 1000.0f, eqHigh = 0.0f;       // dB / Hz
    float chRate = 0.8f, chDepth = 0.5f, chMix = 0.0f;
    int   dlySync = 0;                    // 0 free, 1 1/16, 2 1/8, 3 1/8., 4 1/4, 5 1/4., 6 1/2
    float dlyTime = 300.0f, dlyFb = 0.4f, dlyMix = 0.15f;
    float revSize = 0.6f, revDamp = 0.5f, revMix = 0.1f;
    int   limOn = 1;
    float limGain = 0.0f, limCeil = -1.0f;                                    // dB
    int   lfoShape = 0, lfoTarget = 0;    // target: 0 off, 1 cutoff, 2 reso, 3 pitch
    float lfoRate = 1.0f, lfoDepth = 0.0f;
    float tempo = 125.0f;                 // internal clock tempo (used when the host gives none)

    // ---- v3: second LFO, LFO tempo-sync and the 6-slot modulation matrix (appended so older preset tables still compile)
    int   lfo1Sync = 0;                   // 0 free (Hz) .. 7 (see kLfoSyncNames)
    int   lfo2Shape = 0, lfo2Sync = 0;
    float lfo2Rate = 0.5f;
    struct ModSlot { int src = 0, dst = 0; float amt = 0.0f; };   // src/dst index kModSrcNames / kModDstNames, amt -1..+1
    ModSlot mod[6];
    float distLowCut = 20.0f;             // Hz, high-pass ahead of the distortion (20 = off)

    // ---- v4: envelope attack, reverb pre-delay / early-late balance, limiter threshold / release, EQ and distortion on-off
    float attack = 0.003f;                // seconds (filter + amp envelope attack; 3 ms = the original box)
    float revPre = 0.0f, revEL = 0.5f;    // reverb pre-delay (ms) and early (0) .. late (1) balance
    float limThresh = 0.0f, limRel = 80.0f;   // limiter threshold (dB, 0 = none; negative pushes harder) and release (ms)
    int   eqOn = 1, distOn = 1;
};
} // namespace psy
