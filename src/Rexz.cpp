// Rexz.cpp - Rexz: a polyrhythmic modulator for standalone MPCs. Four modulation sections (MOD: vibrato, flanger,
// chorus or phaser; TREM; PAN; FILTER: low, high or band pass) on one master tempo, each with its own note division
// and LFO shape, so they lock into cross-rhythms. Modelled on the Mod Rex Polyrhythmic Modulator.
//
// SPDX-License-Identifier: MIT
//
// Files: src/rexz_engine.h (the audio; signal flow at its top), src/rexz_params.h (the parameter list),
// src/rexz_programs.h (defaults + factory programs).
//
// This file reads the parameters, keeps the beat and turns the TAP / SYNC keys into actions:
//   * Clock = MPC: the MPC's song tempo; while the MPC plays, every LFO is read straight from the song position, so
//     bar 1 beat 1 puts all four sections at the start of their cycle (the pedal's MIDI Start hard reset). Stopped,
//     the LFOs run on at the song tempo. Clock = Internal: the TEMPO knob (10-500 BPM) and TAP.
//   * TAP (quarter notes, 3-tap average, 100 ms .. 6 s apart) sets TEMPO and, like the pedal, shifts the LFOs to the
//     nearest quarter instead of restarting them. SYNC restarts them (the pedal's TAP held over a second).
//   * EXP warps the tempo (x4 at toe in Speed Up; /4 at heel in Slow Down). Away from its rest position it unhooks
//     the LFOs from the song grid; back at rest they lock again.
//   * Keys are toggle parameters: any flip is one press. A program pick, a state load or a resume takes the current
//     values as the new baseline, so a load never presses a key.
//   * What the plugin writes itself (TEMPO from a tap, the two display lamps) is reported with audioMasterAutomate
//     from process(): a few a block, the lamps at most 12 a second, nothing in the 2 s after a load / resume.
//   * No threads, no allocation, no locks or I/O in process(). prepare() / reset() only raise flags.

#include "mpc_plugin.h"
#include "gc_preset_report.h"   // the MPC's knobs follow a preset pick
#include "rexz_engine.h"
#include "rexz_params.h"
#include "rexz_programs.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace rxp;

class Rexz : public mpc::Plugin
{
public:
    Rexz() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        const float* d = rxz::defaults().v;
        auto knob = [&](const char* id, const char* name, int i) { addParam(floatParam(id, name, 0.0f, 1.0f, d[i], "", 3)); };
        auto sw = [&](const char* id, const char* name, int i) { addParam(boolParam(id, name, d[i] >= 0.5f)); };
        auto key = [&](const char* id, const char* name) { addParam(boolParam(id, name, false)); };
        const std::vector<std::string> divs = { "Off", "1/1", "1/2", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T", "1/16" };
        const std::vector<std::string> shapes = { "Rise", "Tri", "Fall", "Square" };
        knob("volume", "Volume", kVolume);
        addParam(floatParam("tempo", "Tempo", rxz::kMinBpm, rxz::kMaxBpm, d[kTempo], "", 1));
        // MOD
        addParam(choiceParam("mod_div", "Mod Div", divs, (int)d[kModDiv]));
        addParam(choiceParam("mod_type", "Mod Type", { "Vibrato", "Flanger", "Chorus", "Phaser" }, (int)d[kModType]));
        addParam(choiceParam("mod_shape", "Mod Shape", shapes, (int)d[kModShape]));
        knob("mod_depth", "Mod Depth", kModDepth);
        knob("mod_fb", "Feedback", kModFb);
        sw("mod_rinv", "Mod R Inv", kModRInv);
        // TREM
        addParam(choiceParam("trem_div", "Trem Div", divs, (int)d[kTremDiv]));
        addParam(choiceParam("trem_shape", "Trem Shape", shapes, (int)d[kTremShape]));
        knob("trem_depth", "Trem Depth", kTremDepth);
        // PAN
        addParam(choiceParam("pan_div", "Pan Div", divs, (int)d[kPanDiv]));
        addParam(choiceParam("pan_shape", "Pan Shape", shapes, (int)d[kPanShape]));
        knob("pan_depth", "Pan Depth", kPanDepth);
        // FILTER
        addParam(choiceParam("filt_div", "Filter Div", divs, (int)d[kFiltDiv]));
        addParam(choiceParam("filt_mode", "Filter Mode", { "LPF", "HPF", "BPF" }, (int)d[kFiltMode]));
        addParam(choiceParam("filt_shape", "Filter Shape", shapes, (int)d[kFiltShape]));
        knob("filt_depth", "Filter Depth", kFiltDepth);
        knob("filt_res", "Resonance", kFiltRes);
        sw("filt_rinv", "Filter R Inv", kFiltRInv);
        // footswitches and keys
        sw("engage", "Engage", kEngage);
        key("tap", "Tap");
        key("sync", "Sync");
        // clock and expression
        addParam(choiceParam("clock", "Clock", { "MPC", "Internal" }, (int)d[kClock]));
        knob("exp", "Exp", kExp);
        addParam(choiceParam("exp_mode", "Exp Mode", { "Speed Up", "Slow Down" }, (int)d[kExpMode]));
        // ours
        addParam(choiceParam("input", "Input", { "Stereo", "Mono" }, (int)d[kInput]));
        addParam(choiceParam("output", "Output", { "Stereo", "Mono" }, (int)d[kOutput]));
        knob("mix", "Mix", kMix);
        knob("smooth", "Smooth", kSmooth);
        knob("filt_low", "Low", kFiltLow);
        knob("mod_off", "Mod Offset", kModOff);
        knob("trem_off", "Trem Offset", kTremOff);
        knob("pan_off", "Pan Offset", kPanOff);
        knob("filt_off", "Filter Offset", kFiltOff);
        auto disp = [&](const char* id, const char* name, int mx) { Param p = intParam(id, name, 0, mx, 0); p.automatable = false; addParam(p); };
        disp("d_beat", "Beat Lamp", 1);
        disp("d_lfo", "LFO Lamps", 15);
        // BENT page: the DSP board after a circuit bender got to it. Plugin-only; inert while Bend is off.
        knob("b_clock", "Clock Pot", kBClock);   // codec clock pot: the sample rate drops, aliasing
        knob("b_bits", "Bits", kBBits);          // codec data lines lifted: fewer bits
        knob("b_jitter", "Jitter", kBJitter);    // MCU timer cap: every LFO wanders off the grid
        knob("b_cross", "Cross", kBCross);       // the section LFOs leak into each other's rates
        knob("b_ring", "Ring", kBRing);          // the display's multiplex line in the audio: an LFO-swept buzz
        knob("b_skip", "Skip", kBSkip);          // SRAM address line: slices repeat
        addParam(choiceParam("b_core", "Core", { "Stock", "Overclk", "Brownout" }, 0));
        addParam(boolParam("b_bend", "Bend", false));   // the master toggle: off = stock, bit for bit
        if (numParams() != kNumParams) mpc::log("Rexz: parameter count mismatch");
        addPrograms();
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        pendingFs_.store(sampleRate > 1000.0 ? sampleRate : 48000.0, std::memory_order_release);
        resetPending_.store(true, std::memory_order_release);
    }
    void reset() override { resetPending_.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override
    {
        const double newFs = pendingFs_.exchange(0.0, std::memory_order_acq_rel);
        if (newFs > 0.0) { fs_ = (float)newFs; engine_.prepare(fs_); }
        float v[kNumParams];
        for (int i = 0; i < kNumParams; ++i) v[i] = get(i);
        if (resetPending_.exchange(false, std::memory_order_acq_rel) || first_) resync(v);

        // ---- the beat ----
        const auto& t = ctx.transport;
        const bool mpcClock = (int)std::lround(v[kClock]) == 0;
        float bpm = std::clamp(v[kTempo], rxz::kMinBpm, rxz::kMaxBpm);
        if (mpcClock && t.valid && t.tempoValid && t.bpm > 1.0) bpm = (float)std::clamp(t.bpm, (double)rxz::kMinBpm, (double)rxz::kMaxBpm);
        const float e = rxz::u01(v[kExp]);
        const bool slowMode = (int)std::lround(v[kExpMode]) == 1;
        const float mul = slowMode ? std::exp2(-2.0f * (1.0f - e)) : std::exp2(2.0f * e);
        const bool locked = mpcClock && t.valid && t.playing && t.ppqValid && std::fabs(mul - 1.0f) < 1e-4f;
        if (locked) beat_ = t.ppqPos;

        // ---- keys ----
        auto flipped = [&](int i) { return std::fabs(v[i] - last_[i]) > 0.25f; };
        if (flipped(kTap)) tap(locked);
        if (flipped(kSync) && !locked) beat_ = 0.0;
        for (int i = 0; i < kNumParams; ++i) last_[i] = v[i];

        // ---- settings ----
        rxz::Settings s;
        s.engaged = v[kEngage] >= 0.5f;
        s.vol = rxz::volGain(v[kVolume]);
        s.mix = rxz::u01(v[kMix]);
        s.smoothMs = rxz::smoothMs(v[kSmooth]);
        s.inMono = (int)std::lround(v[kInput]) == 1;
        s.outMono = (int)std::lround(v[kOutput]) == 1;
        for (int k = 0; k < kNumSec; ++k)
        {
            s.div[k] = std::clamp((int)std::lround(v[divOf(k)]), 0, rxz::kNumDivs - 1);
            s.shape[k] = std::clamp((int)std::lround(v[shapeOf(k)]), 0, rxz::kNumShapes - 1);
            s.depth[k] = rxz::u01(v[depthOf(k)]);
            s.off[k] = rxz::u01(v[offOf(k)]);
        }
        s.modType = std::clamp((int)std::lround(v[kModType]), 0, rxz::kNumModTypes - 1);
        s.filtMode = std::clamp((int)std::lround(v[kFiltMode]), 0, rxz::kNumFiltModes - 1);
        s.fb = rxz::u01(v[kModFb]);
        s.res = rxz::u01(v[kFiltRes]);
        s.lowHz = rxz::lowHz(v[kFiltLow]);
        s.modRInv = v[kModRInv] >= 0.5f;
        s.filtRInv = v[kFiltRInv] >= 0.5f;
        s.bend = v[kBend] >= 0.5f;
        s.bClock = rxz::u01(v[kBClock]); s.bBits = rxz::u01(v[kBBits]); s.bJitter = rxz::u01(v[kBJitter]);
        s.bCross = rxz::u01(v[kBCross]); s.bRing = rxz::u01(v[kBRing]); s.bSkip = rxz::u01(v[kBSkip]);
        s.bCore = std::clamp((int)std::lround(v[kBCore]), 0, 2);
        engine_.set(s);

        // ---- run ----
        const int n = ctx.numFrames;
        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        const double inc = (double)bpm / 60.0 / (double)fs_ * (double)mul;
        engine_.render(inL, inR, outL, outR, n, beat_, inc);
        beat_ += inc * n;
        if (beat_ > 1.0e7) beat_ -= std::floor(beat_ / 48.0) * 48.0;   // 48 beats: a whole number of every cycle
        clock_ += (uint64_t)n;

        lamps(s, n);
        reportSome();
    }

    bool formatValue(int index, float v, std::string& out) override
    {
        char buf[48];
        auto pct = [&](float x) { std::snprintf(buf, sizeof buf, "%d %%", (int)std::lround(rxz::u01(x) * 100.0f)); return std::string(buf); };
        switch (index)
        {
            case kVolume:
            {
                const float g = rxz::volGain(v);
                if (g <= 0.0f) { out = "Off"; return true; }
                const float db = 20.0f * std::log10(g);
                if (std::fabs(db) < 0.05f) { out = "Unity"; return true; }
                std::snprintf(buf, sizeof buf, "%+.1f dB", (double)db); out = buf; return true;
            }
            case kTempo: std::snprintf(buf, sizeof buf, "%d BPM", (int)std::lround(v)); out = buf; return true;
            case kExp:
                if (v <= 0.005f) { out = "Heel"; return true; }
                if (v >= 0.995f) { out = "Toe"; return true; }
                out = pct(v); return true;
            case kSmooth: std::snprintf(buf, sizeof buf, "%.1f ms", (double)rxz::smoothMs(v)); out = buf; return true;
            case kFiltLow:
            {
                const float hz = rxz::lowHz(v);
                if (hz >= 1000.0f) std::snprintf(buf, sizeof buf, "%.2f kHz", (double)hz / 1000.0);
                else std::snprintf(buf, sizeof buf, "%d Hz", (int)std::lround(hz));
                out = buf; return true;
            }
            case kModOff: case kTremOff: case kPanOff: case kFiltOff:
                std::snprintf(buf, sizeof buf, "%d deg", (int)std::lround(rxz::u01(v) * 360.0f)); out = buf; return true;
            case kBClock: case kBBits: case kBJitter: case kBCross: case kBRing: case kBSkip:
                out = v <= 0.004f ? "Off" : pct(v); return true;
            default: break;
        }
        if (isKey(index)) { out = "Press"; return true; }
        if (index < kNumParams && param(index).kind == mpc::Param::Kind::Float) { out = pct(v); return true; }
        return false;
    }

private:
    static constexpr int kPerBlock = 8;

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Rexz";
        i.vendor = "GreasyCratez";
        i.uniqueId = MPC_FOURCC('R', 'e', 'x', 'z');   // == "uid" in plugin.json
        i.version = 1001;                               // 0.1.1
        i.isInstrument = false;
        i.numInputs = 2;
        i.numOutputs = 2;
        i.sendsMidi = false;
        i.wantsMidi = false;
        i.tailSamples = 0;
        return i;
    }

    void addPrograms()
    {
        for (const rxz::ProgDef& pd : rxz::programs())
        {
            std::vector<float> pv((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) pv[(size_t)i] = param(i).def;
            for (const rxz::KV& x : pd.kv) pv[(size_t)x.p] = x.v;
            addProgram(pd.name, pv);
        }
    }

    // After a resume, a state load or a program pick: every parameter is the new baseline (keys are not pressed).
    void resync(const float* v)
    {
        if (first_) engine_.prepare(fs_);
        engine_.reset();
        for (int i = 0; i < kNumParams; ++i) last_[i] = v[i];
        for (int i = 0; i < kNumParams; ++i) report_[i] = false;
        reportCount_ = 0;
        quietUntil_ = clock_ + (uint64_t)(2.0f * fs_);
        lastTap_ = 0; taps_ = 0; dispWait_ = 0;
        shown_[0] = shown_[1] = -1;
        first_ = false;
    }

    // ---- tap tempo: quarter notes, 0.1 .. 6 s apart (10 BPM), average of the last three ----
    void tap(bool locked)
    {
        const uint64_t now = clock_;
        if (lastTap_ != 0)
        {
            const double dt = (double)(now - lastTap_) / (double)fs_;
            if (dt >= 0.1 && dt <= 6.0)
            {
                for (int i = 2; i > 0; --i) iv_[i] = iv_[i - 1];
                iv_[0] = dt;
                taps_ = std::min(taps_ + 1, 3);
                double sum = 0.0;
                for (int i = 0; i < taps_; ++i) sum += iv_[i];
                const float bpm = (float)std::clamp(60.0 * taps_ / sum, (double)rxz::kMinBpm, (double)rxz::kMaxBpm);
                setOwn(kTempo, std::round(bpm * 10.0f) / 10.0f);
            }
            else taps_ = 0;
        }
        lastTap_ = now == 0 ? 1 : now;
        if (!locked) beat_ = std::round(beat_);   // the LFOs shift to the nearest quarter, they do not restart
    }

    // ---- lamps (display-only parameters), at most 12 reports a second, none while loading ----
    void lamps(const rxz::Settings& s, int frames)
    {
        int want[2];
        const double fr = beat_ - std::floor(beat_);
        want[0] = fr < 0.2 ? 1 : 0;
        want[1] = 0;
        for (int k = 0; k < kNumSec; ++k)
            if (s.div[k] > 0 && engine_.lfo(k) >= 0.5f) want[1] |= 1 << k;
        dispWait_ -= frames;
        if (dispWait_ > 0 || clock_ < quietUntil_) return;
        for (int i = 0; i < 2; ++i)
        {
            const int p = i == 0 ? kDBeat : kDLfo;
            if (want[i] == shown_[i] && want[i] == getInt(p)) continue;
            shown_[i] = want[i];
            set(p, (float)want[i]);
            notifyHostParameterChanged(p);
            dispWait_ = (int)(fs_ / 12.0f);
            return;
        }
    }

    // ---- our own parameter writes, reported a few a block ----
    void setOwn(int i, float plain)
    {
        set(i, plain);
        if (!report_[i]) { report_[i] = true; ++reportCount_; }
    }
    void reportSome()
    {
        if (reportCount_ == 0 || clock_ < quietUntil_) return;
        int done = 0;
        for (int i = 0; i < kNumParams && done < kPerBlock; ++i)
            if (report_[i]) { report_[i] = false; --reportCount_; ++done; notifyHostParameterChanged(i); }
        if (reportCount_ == 0) requestDisplayUpdate();
    }

    rxz::Engine engine_;
    float fs_ = 48000.0f;
    double beat_ = 0.0;
    uint64_t clock_ = 0, quietUntil_ = 0, lastTap_ = 0;
    double iv_[3] = { 0.5, 0.5, 0.5 };
    int taps_ = 0, dispWait_ = 0;
    int shown_[2] = { -1, -1 };
    float last_[kNumParams] = {};
    bool report_[kNumParams] = {};
    int reportCount_ = 0;
    bool first_ = true;
    std::atomic<double> pendingFs_{ 0.0 };
    std::atomic<bool> resetPending_{ true };
};

GC_PLUGIN_ENTRY(Rexz)
