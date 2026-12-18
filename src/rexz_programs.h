// rexz_programs.h - Rexz defaults and factory programs (shared with the tests).
//
// SPDX-License-Identifier: MIT
//
// Programs 1-20 carry the numbers of the pedal's 20 factory presets as printed in its owner's manual (page 17-18:
// volume, tempo, the four divisions, shapes, depths, feedback, resonance, MOD / FILTER type and R INV). The numbers
// are facts about the pedal; the names are ours. VOL is the manual's except Pump Phase (60 -> 72) and Banquet (55 -> 68),
// raised to pass the house level match (a rising-saw trem ducks every pluck). Program 0 is "Rex Init": all four sections running, so every Knob FX
// knob on the MPC Sample is heard. Then a few of ours that use what the pedal cannot (offsets, mix, mono out), then
// the "Bent:" programs.

#pragma once

#include "rexz_engine.h"
#include "rexz_params.h"

#include <vector>

namespace rxz {

using namespace rxp;

struct KV { int p; float v; };
struct ProgDef { const char* name; std::vector<KV> kv; };

struct Defaults
{
    float v[kNumParams];
    Defaults()
    {
        for (float& x : v) x = 0.0f;
        v[kVolume] = 0.66f; v[kTempo] = 120.0f;
        v[kModDiv] = 2; v[kModType] = kPhaser; v[kModShape] = kTri; v[kModDepth] = 0.6f; v[kModFb] = 0.5f; v[kModRInv] = 1;
        v[kTremDiv] = 7; v[kTremShape] = kTri; v[kTremDepth] = 0.5f;
        v[kPanDiv] = 1; v[kPanShape] = kTri; v[kPanDepth] = 0.6f;
        v[kFiltDiv] = 4; v[kFiltMode] = kLpf; v[kFiltShape] = kTri; v[kFiltDepth] = 0.6f; v[kFiltRes] = 0.4f; v[kFiltRInv] = 0;
        v[kEngage] = 1;
        v[kClock] = 0; v[kExp] = 0.0f; v[kExpMode] = 0;
        v[kInput] = 0; v[kOutput] = 0; v[kMix] = 1.0f; v[kSmooth] = 0.35f; v[kFiltLow] = 0.5f;
        v[kBCore] = kStock; v[kBend] = 0;
    }
};
inline const Defaults& defaults() { static const Defaults d; return d; }

// One row of the pedal's preset table. Shapes: R rise, T tri, F fall, S square. Types: VIB FLN CHR PHS. Filter: L H B.
struct Row
{
    const char* name;
    int vol, tempo;
    int mDiv; char mType; char mShape; int mDepth, fb; bool mInv;
    int tDiv; char tShape; int tDepth;
    int pDiv; char pShape; int pDepth;
    int fDiv; char fMode; char fShape; int fDepth, res; bool fInv;
};

inline int shapeOfChar(char c) { return c == 'R' ? kRise : c == 'F' ? kFall : c == 'S' ? kSquare : kTri; }
inline int typeOfChar(char c) { return c == 'F' ? kFlanger : c == 'C' ? kChorus : c == 'P' ? kPhaser : kVib; }
inline int modeOfChar(char c) { return c == 'H' ? kHpf : c == 'B' ? kBpf : kLpf; }

inline ProgDef fromRow(const Row& r)
{
    ProgDef p{ r.name, {} };
    auto pc = [](int x) { return (float)x / 100.0f; };
    p.kv = { { kVolume, pc(r.vol) }, { kTempo, (float)r.tempo },
             { kModDiv, (float)r.mDiv }, { kModType, (float)typeOfChar(r.mType) }, { kModShape, (float)shapeOfChar(r.mShape) },
             { kModDepth, pc(r.mDepth) }, { kModFb, pc(r.fb) }, { kModRInv, r.mInv ? 1.0f : 0.0f },
             { kTremDiv, (float)r.tDiv }, { kTremShape, (float)shapeOfChar(r.tShape) }, { kTremDepth, pc(r.tDepth) },
             { kPanDiv, (float)r.pDiv }, { kPanShape, (float)shapeOfChar(r.pShape) }, { kPanDepth, pc(r.pDepth) },
             { kFiltDiv, (float)r.fDiv }, { kFiltMode, (float)modeOfChar(r.fMode) }, { kFiltShape, (float)shapeOfChar(r.fShape) },
             { kFiltDepth, pc(r.fDepth) }, { kFiltRes, pc(r.res) }, { kFiltRInv, r.fInv ? 1.0f : 0.0f } };
    return p;
}

inline const std::vector<ProgDef>& programs()
{
    static const std::vector<ProgDef> p = [] {
        std::vector<ProgDef> v;
        v.push_back({ "Rex Init", {} });
        // the pedal's factory table (owner's manual p.17-18), our names
        static const Row rows[20] = {
            //  name                vol tmp  mDiv T  S  dep fb inv   tDiv S dep  pDiv S dep  fDiv M  S dep res inv
            { "Royal Phase Chop",   60, 120, 1, 'P','T', 85, 60, false, 9, 'S', 90, 1, 'T', 50, 0, 'L','T', 50, 50, false },
            { "Falling Crown",      65, 130, 1, 'F','F', 70, 65, false, 4, 'R', 70, 0, 'T', 50, 8, 'L','T', 40, 55, false },
            { "Eighth Vibe",        50, 110, 7, 'V','T', 20, 50, true,  4, 'T', 50, 0, 'T', 50, 0, 'L','T', 50, 50, false },
            { "Square Court",       55, 100, 7, 'P','S', 50, 10, false, 0, 'T', 50, 2, 'S', 60, 1, 'L','T',100, 40, true  },
            { "Throne Room",        50, 100, 1, 'P','T', 80, 60, true,  0, 'T', 50, 4, 'T',100, 7, 'L','F',100, 55, false },
            { "Gallop",             65, 100, 2, 'P','F',100, 60, false, 5, 'T',100, 0, 'T', 50, 2, 'H','R', 50, 60, false },
            { "Band Wobble",        55,  95, 7, 'V','T', 25, 50, false, 6, 'T', 50, 0, 'T', 50, 1, 'B','T', 50,  0, true  },
            { "Court Chorus",       55, 110, 2, 'C','T', 30, 50, true,  7, 'T', 50, 3, 'T', 50, 0, 'L','T', 50, 50, false },
            { "Sixteen Jesters",    60, 130, 9, 'V','T', 20, 50, false, 5, 'F',100, 0, 'T', 50, 4, 'L','F',100, 60, false },
            { "Pump Phase",         72,  96, 1, 'P','F',100, 50, false, 4, 'R',100, 0, 'T', 50, 0, 'L','T', 50, 50, false },
            { "Herald",             52, 100, 2, 'P','T', 80, 55, true,  9, 'T', 85, 0, 'T', 50, 6, 'B','T', 40, 30, false },
            { "Lute Sweep",         60, 120, 4, 'C','T', 20, 50, false, 7, 'F', 80, 0, 'T', 50, 2, 'H','R', 25, 75, false },
            { "Clockwork Flange",   60, 105, 4, 'F','S', 50, 25, false, 9, 'F', 50, 4, 'T', 70, 9, 'L','F',100, 50, false },
            { "Polyglot",           55,  94, 1, 'F','T', 45, 60, false, 3, 'T',100, 7, 'T',100, 4, 'L','T',100, 25, false },
            { "Coronation",         60, 120, 7, 'V','T', 25, 50, true,  4, 'R', 75, 2, 'S', 55, 1, 'L','R',100, 70, false },
            { "Slow Procession",    60,  40, 1, 'F','T', 15, 65, false, 0, 'T', 50, 2, 'T', 75, 1, 'H','T', 15, 25, true  },
            { "Velvet Trem",        66, 120, 6, 'V','T', 15, 50, false, 4, 'T', 50, 1, 'T', 25, 4, 'H','T', 10, 10, false },
            { "Banquet",            68, 122, 9, 'P','T', 60, 25, false, 4, 'T', 50, 0, 'T', 50, 3, 'H','R', 20, 50, false },
            { "Joust",              70, 120, 3, 'C','S', 35, 50, false, 9, 'F',100, 1, 'T', 60, 6, 'L','F', 40, 50, false },
            { "Dive Vibe",          65, 120, 1, 'V','T', 50, 50, false, 7, 'F', 70, 0, 'T', 50, 4, 'H','F', 50, 50, false },
        };
        for (const Row& r : rows) v.push_back(fromRow(r));
        // ours: what the pedal cannot do
        v.push_back({ "Off-Beat Pump", { { kModDiv, 0 }, { kTremDiv, 4 }, { kTremShape, kRise }, { kTremDepth, 1.0f }, { kTremOff, 0.0f },
                                         { kPanDiv, 0 }, { kFiltDiv, 4 }, { kFiltShape, kRise }, { kFiltDepth, 0.55f }, { kFiltRes, 0.3f },
                                         { kFiltOff, 0.5f }, { kVolume, 0.74f } } });
        v.push_back({ "Triplet Swirl", { { kModDiv, 5 }, { kModType, kChorus }, { kModDepth, 0.55f }, { kModRInv, 1 },
                                         { kTremDiv, 8 }, { kTremDepth, 0.35f }, { kPanDiv, 3 }, { kPanDepth, 0.8f },
                                         { kFiltDiv, 1 }, { kFiltMode, kBpf }, { kFiltDepth, 0.7f }, { kFiltRes, 0.35f }, { kFiltLow, 0.45f } } });
        v.push_back({ "Helicopter", { { kModDiv, 0 }, { kTremDiv, 9 }, { kTremShape, kSquare }, { kTremDepth, 0.95f },
                                      { kPanDiv, 4 }, { kPanShape, kTri }, { kPanDepth, 1.0f }, { kFiltDiv, 0 }, { kSmooth, 0.2f },
                                      { kVolume, 0.55f } } });
        v.push_back({ "Wide Phase Halo", { { kModDiv, 1 }, { kModType, kPhaser }, { kModDepth, 0.75f }, { kModFb, 0.65f }, { kModRInv, 1 },
                                           { kTremDiv, 0 }, { kPanDiv, 2 }, { kPanDepth, 0.45f }, { kFiltDiv, 0 } } });
        v.push_back({ "Mono Twin Trem", { { kOutput, 1 }, { kModDiv, 0 }, { kTremDiv, 4 }, { kTremShape, kTri }, { kTremDepth, 0.6f },
                                          { kPanDiv, 5 }, { kPanShape, kTri }, { kPanDepth, 0.6f }, { kFiltDiv, 0 }, { kVolume, 0.68f } } });
        v.push_back({ "Half Wet Shimmer", { { kMix, 0.5f }, { kModDiv, 7 }, { kModType, kVib }, { kModDepth, 0.45f }, { kModRInv, 1 },
                                            { kTremDiv, 0 }, { kPanDiv, 2 }, { kPanDepth, 0.5f }, { kFiltDiv, 9 }, { kFiltMode, kHpf },
                                            { kFiltDepth, 0.35f }, { kFiltRes, 0.25f } } });
        // Bent
        v.push_back({ "Bent: Jitter Court", { { kBend, 1 }, { kBJitter, 0.6f }, { kBCross, 0.25f } } });
        v.push_back({ "Bent: Cross Talk", { { kBend, 1 }, { kBCross, 0.8f }, { kModDiv, 7 }, { kModType, kFlanger }, { kTremDiv, 5 } } });
        v.push_back({ "Bent: Brownout", { { kBend, 1 }, { kBCore, kBrownout }, { kBSkip, 0.35f }, { kBBits, 0.3f } } });
        v.push_back({ "Bent: Lo-Fi King", { { kBend, 1 }, { kBClock, 0.45f }, { kBBits, 0.55f }, { kBRing, 0.2f }, { kVolume, 0.68f } } });
        return v;
    }();
    return p;
}

}  // namespace rxz
