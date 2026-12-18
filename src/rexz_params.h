// rexz_params.h - Rexz parameter list.
//
// SPDX-License-Identifier: MIT
//
// PARAMETER ORDER IS FROZEN once released (saved projects, the skin, the Q-Links and the MPC Sample Knob FX mapping
// depend on it). Only ever append.

#pragma once

namespace rxp {

enum P
{
    kVolume,                        // VOL (50 % = unity, +12 dB at full; the wet never ends up louder than the input). Param 0: nudged by the host on load
    kTempo,                         // TEMPO 10..500 BPM (Internal clock; the MPC's song tempo when Clock = MPC)
    // --- MOD section ----------------------------------------------------------------------------------------------
    kModDiv,                        // DIVISION 0 off, 1 whole .. 9 sixteenth
    kModType,                       // TYPE: Vibrato, Flanger, Chorus, Phaser
    kModShape,                      // SHAPE: Rise, Tri, Fall, Square
    kModDepth,                      // DEPTH: pitch amount / flange-chorus depth / phaser sweep size
    kModFb,                         // FEEDBACK (flanger, phaser)
    kModRInv,                       // R INV: the right channel's LFO upside down
    // --- TREM section -----------------------------------------------------------------------------------------------
    kTremDiv, kTremShape, kTremDepth,
    // --- PAN section ------------------------------------------------------------------------------------------------
    kPanDiv, kPanShape, kPanDepth,
    // --- FILTER section ---------------------------------------------------------------------------------------------
    kFiltDiv,
    kFiltMode,                      // MODE: LPF, HPF, BPF
    kFiltShape,
    kFiltDepth,                     // DEPTH: the high point of the cutoff sweep
    kFiltRes,                       // RES
    kFiltRInv,
    // --- footswitches and keys ----------------------------------------------------------------------------------------
    kEngage,                        // BYPASS footswitch (on = effect)
    kTap,                           // TAP (key: each flip = one tap, quarter notes)
    kSync,                          // key: hard reset of every LFO (the pedal's hold-TAP)
    // --- clock / expression (the pedal's TEMPO, EXP and MIDI clock) --------------------------------------------------
    kClock,                         // MPC (song tempo, locked to the beat grid) / Internal (TEMPO + TAP)
    kExp,                           // EXP: the expression pedal, heel .. toe
    kExpMode,                       // E--1 Speed Up (heel = tempo) / E--2 Slow Down (toe = tempo)
    // --- ours (MORE page) ------------------------------------------------------------------------------------------
    kInput,                         // Stereo / Mono (L + R summed)
    kOutput,                        // Stereo / Mono (the pedal's mono out: PAN becomes an inverted trem)
    kMix,                           // dry / wet of the whole box
    kSmooth,                        // edge softening of square edges and saw resets
    kFiltLow,                       // the filter sweep's low point (the pedal's is fixed)
    kModOff, kTremOff, kPanOff, kFiltOff,   // where in its cycle each LFO starts (0..1 of a cycle)
    // --- display only (written by the plugin; a host write is ignored) ------------------------------------------
    kDBeat,                         // the TAP LED: on for the first fifth of every quarter
    kDLfo,                          // bit per section (0 mod .. 3 filter): its LFO in the top half
    // --- BENT page: the DSP board after a circuit bender; inert while Bend is off -----------------------------------
    kBClock, kBBits, kBJitter, kBCross, kBRing, kBSkip, kBCore, kBend,
    kNumParams
};

enum Section { kSecMod, kSecTrem, kSecPan, kSecFilt, kNumSec };

inline bool isKey(int i) { return i == kTap || i == kSync; }
inline bool isDisplay(int i) { return i == kDBeat || i == kDLfo; }

// the parameter numbers of each section's division / shape / depth / offset
inline int divOf(int s) { static const int t[kNumSec] = { kModDiv, kTremDiv, kPanDiv, kFiltDiv }; return t[s]; }
inline int shapeOf(int s) { static const int t[kNumSec] = { kModShape, kTremShape, kPanShape, kFiltShape }; return t[s]; }
inline int depthOf(int s) { static const int t[kNumSec] = { kModDepth, kTremDepth, kPanDepth, kFiltDepth }; return t[s]; }
inline int offOf(int s) { static const int t[kNumSec] = { kModOff, kTremOff, kPanOff, kFiltOff }; return t[s]; }

}  // namespace rxp
