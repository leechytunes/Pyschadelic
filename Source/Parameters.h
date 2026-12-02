#pragma once
#include <JuceHeader.h>

// All automatable parameter IDs in one place.
namespace PID
{
    inline constexpr auto tempo     = "tempo";       // internal clock tempo (used when the host gives none)
    inline constexpr auto wave      = "wave";
    inline constexpr auto tune      = "tune";
    inline constexpr auto sub       = "sub";
    inline constexpr auto cutoff    = "cutoff";
    inline constexpr auto res       = "res";
    inline constexpr auto envmod    = "envmod";
    inline constexpr auto decay     = "decay";
    inline constexpr auto accent    = "accent";
    inline constexpr auto slide     = "slide";
    inline constexpr auto level     = "level";
    // distortion (20 models)
    inline constexpr auto driveMode = "driveMode";
    inline constexpr auto drive     = "drive";
    inline constexpr auto distTone  = "distTone";
    inline constexpr auto distMix   = "distMix";
    inline constexpr auto distLowCut = "distLowCut";
    // eq
    inline constexpr auto eqLow     = "eqLow";
    inline constexpr auto eqMid     = "eqMid";
    inline constexpr auto eqMidHz   = "eqMidHz";
    inline constexpr auto eqHigh    = "eqHigh";
    // chorus
    inline constexpr auto chRate    = "chRate";
    inline constexpr auto chDepth   = "chDepth";
    inline constexpr auto chMix     = "chMix";
    // delay
    inline constexpr auto dlySync   = "dlySync";
    inline constexpr auto dlyTime   = "dlyTime";
    inline constexpr auto dlyFb     = "dlyFb";
    inline constexpr auto dlyMix    = "dlyMix";
    // reverb
    inline constexpr auto revSize   = "revSize";
    inline constexpr auto revDamp   = "revDamp";
    inline constexpr auto revMix    = "revMix";
    inline constexpr auto revPre    = "revPre";
    inline constexpr auto revEL     = "revEL";
    // v4 additions
    inline constexpr auto attack    = "attack";
    inline constexpr auto limThresh = "limThresh";
    inline constexpr auto limRel    = "limRel";
    inline constexpr auto eqOn      = "eqOn";
    inline constexpr auto distOn    = "distOn";
    // limiter
    inline constexpr auto limOn     = "limOn";
    inline constexpr auto limGain   = "limGain";
    inline constexpr auto limCeil   = "limCeil";
    // lfo
    inline constexpr auto lfoShape  = "lfoShape";
    inline constexpr auto lfoTarget = "lfoTarget";
    inline constexpr auto lfoRate   = "lfoRate";
    inline constexpr auto lfoDepth  = "lfoDepth";
    inline constexpr auto lfo1Sync  = "lfo1Sync";
    inline constexpr auto lfo2Shape = "lfo2Shape";
    inline constexpr auto lfo2Sync  = "lfo2Sync";
    inline constexpr auto lfo2Rate  = "lfo2Rate";
    // modulation matrix: 6 slots, each source -> destination x amount
    inline constexpr const char* modSrc[6] = { "mod1Src", "mod2Src", "mod3Src", "mod4Src", "mod5Src", "mod6Src" };
    inline constexpr const char* modDst[6] = { "mod1Dst", "mod2Dst", "mod3Dst", "mod4Dst", "mod5Dst", "mod6Dst" };
    inline constexpr const char* modAmt[6] = { "mod1Amt", "mod2Amt", "mod3Amt", "mod4Amt", "mod5Amt", "mod6Amt" };
    // arpeggiator (performance settings - not part of a sound preset)
    inline constexpr auto playMode  = "playMode";   // 0 EXT (keys play notes), 1 SEQ (keys play the pattern), 2 ARP
    inline constexpr auto arpMode   = "arpMode";
    inline constexpr auto arpRate   = "arpRate";
    inline constexpr auto arpOct    = "arpOct";
    inline constexpr auto arpGate   = "arpGate";
    inline constexpr auto arpAccent = "arpAccent";
    inline constexpr auto arpSlide  = "arpSlide";
    inline constexpr auto arpLatch  = "arpLatch";
    // sequencer (pattern preview)
    inline constexpr auto seqLen    = "seqLen";
    inline constexpr auto swing     = "swing";
    inline constexpr auto gate      = "gate";
    inline constexpr auto transpose = "transpose";
    inline constexpr auto tempoSync = "tempoSync";   // follow the host project tempo (on) or use the TEMPO slider (off)
}
