#pragma once

#include <juce_core/juce_core.h>

namespace amek::pid
{

//==============================================================================
// I/O & global
inline constexpr const char* input       = "input";      // dB trim into the strip
inline constexpr const char* output      = "output";     // dB trim out of the strip
inline constexpr const char* phaseInvert = "phase";      // polarity flip
inline constexpr const char* drive       = "drive";      // console (line-amp) saturation 0..100
inline constexpr const char* quality     = "quality";    // Eco / Natural / Studio oversampling
inline constexpr const char* bypass      = "bypass";     // true bypass

// Tolerance Modeling Technology
inline constexpr const char* tmtChannel  = "tmtchan";    // 1..AMEK_TMT_CHANNELS
inline constexpr const char* tmtStereo   = "tmtstereo";  // L/R use neighbouring channel slots
inline constexpr const char* tmtAmount   = "tmtamount";  // 0..100 % depth of the tolerances

//==============================================================================
// Filters (always before the EQ in the strip, switchable into the SC)
inline constexpr const char* hpfFreq = "hpffreq"; // 16..400 Hz
inline constexpr const char* hpfOn   = "hpfon";
inline constexpr const char* lpfFreq = "lpffreq"; // 3k..35k Hz
inline constexpr const char* lpfOn   = "lpfon";

//==============================================================================
// 4-band EQ
inline constexpr const char* eqIn = "eqin"; // EQ section in/out

// LF shelf (with "Glow" smooth-shelf mode + bell option)
inline constexpr const char* lfGain = "lfgain"; // -16..16 dB
inline constexpr const char* lfFreq = "lffreq"; // 20..600 Hz
inline constexpr const char* lfGlow = "lfglow"; // smoother resonant shelf
inline constexpr const char* lfBell = "lfbell"; // shelf -> bell

// LMF parametric (with "Notch" mode)
inline constexpr const char* lmfGain  = "lmfgain";  // -16..16 dB
inline constexpr const char* lmfFreq  = "lmffreq";  // 60..2k Hz
inline constexpr const char* lmfQ     = "lmfq";     // 0.4..8
inline constexpr const char* lmfNotch = "lmfnotch"; // surgical cut mode

// HMF parametric (with "Notch" mode)
inline constexpr const char* hmfGain  = "hmfgain";  // -16..16 dB
inline constexpr const char* hmfFreq  = "hmffreq";  // 400..16k Hz
inline constexpr const char* hmfQ     = "hmfq";     // 0.4..8
inline constexpr const char* hmfNotch = "hmfnotch";

// HF shelf (with "Sheen" smooth-shelf mode + bell option)
inline constexpr const char* hfGain  = "hfgain";  // -16..16 dB
inline constexpr const char* hfFreq  = "hffreq";  // 1.5k..18k Hz
inline constexpr const char* hfSheen = "hfsheen"; // airy smooth shelf
inline constexpr const char* hfBell  = "hfbell";  // shelf -> bell

//==============================================================================
// Dynamics section
inline constexpr const char* dynIn      = "dynin";   // dynamics section in/out
inline constexpr const char* dynScFromEq = "dynsceq"; // key comp/gate from the EQ'd signal

// Expander / Gate
inline constexpr const char* gateOn        = "gateon";
inline constexpr const char* gateMode      = "gatemode";  // Expander / Gate
inline constexpr const char* gateThreshold = "gatethr";   // dB
inline constexpr const char* gateRange     = "gaterange"; // dB of attenuation depth
inline constexpr const char* gateAttack    = "gateatk";   // ms
inline constexpr const char* gateRelease   = "gaterel";   // ms
inline constexpr const char* gateHpf       = "gatehpf";   // SC HPF Hz (0 = off)
inline constexpr const char* gateListen    = "gatekey";   // key-listen solo

// Compressor
inline constexpr const char* compOn       = "compon";
inline constexpr const char* compThreshold = "compthr";  // dB
inline constexpr const char* compRatio    = "compratio"; // 1..20
inline constexpr const char* compAttack   = "compatk";   // ms
inline constexpr const char* compRelease  = "comprel";   // ms
inline constexpr const char* compMakeup   = "compmk";    // dB
inline constexpr const char* compKnee     = "compknee";  // dB soft knee
inline constexpr const char* compAuto     = "compauto";  // auto makeup
inline constexpr const char* compAmbience = "compamb";   // invert -> hear what the comp removes
inline constexpr const char* compHpf      = "comphpf";   // SC HPF Hz (0 = off)

// Limiter
inline constexpr const char* limOn        = "limon";
inline constexpr const char* limThreshold = "limthr"; // dBFS ceiling
inline constexpr const char* limRelease   = "limrel"; // ms
inline constexpr const char* limClip      = "limclip"; // fast soft-clip stage

//==============================================================================
// Output stage
inline constexpr const char* monoMaker  = "monomaker"; // collapse below this Hz to mono (0 = off)
inline constexpr const char* stereoWidth = "width";    // 0..200 %
inline constexpr const char* autoListen = "autolisten"; // solo the band being touched (editor-driven)

} // namespace amek::pid
