// rexz_engine.h - Rexz audio: four tempo-locked modulation sections in the Mod Rex order.
//
// SPDX-License-Identifier: MIT
//
// Signal flow (one sample, stereo):
//
//   in L/R --(Input: Stereo | Mono sum)--> FILTER --> MOD --> TREM --> PAN --(Output: Stereo | Mono)-->
//     [BENT: Ring, Clock, Bits, Skip, only while Bend is on] --> VOL --> governor --> MIX with dry --> BYPASS --> knee
//
//   Governor (house rule 2026-12-14): the wet leg's 400 ms power never stays more than +0.5 dB over the input's
//   (held over 4 s, so a trem's troughs and the tails do not pump it). Knee: transparent to 0.8, never past 0.95.
//
//   Every section has its own LFO. Its phase is read from the master beat position (quarter notes):
//     phase = beat / cycleBeats(division) + offset          (cycleBeats: whole 4, half 2, dotted quarter 1.5, ...)
//   so all four stay locked to each other and to the MPC's bar grid. Shapes: rising saw, triangle, falling saw,
//   square, each 0..1, then a one-pole "Smooth" (0.5-20 ms) that rounds square edges and saw resets (no clicks).
//
//   FILTER  zero-delay-feedback state variable filter (LPF / HPF / BPF). Cutoff swept exponentially from LOW (ours,
//           40 Hz - 2 kHz) up to the point DEPTH sets (up to 16 kHz). RES Q 0.67 .. 8.3: emphasis, never oscillation.
//           R INV: the right channel sweeps the other way.
//   MOD     Vibrato  one delay tap swept so that DEPTH is a pitch amount (up to about +-1.7 semitones), whatever the
//                    division: the sweep width is worked out from the LFO's frequency (capped at 55 ms).
//           Flanger  0.25 .. 10 ms exponential sweep, FEEDBACK up to 0.9 through a soft clip, 50 / 50 with dry.
//           Chorus   two voices (the second on the upside-down LFO), 9 / 15 ms, a little wider on the right, 50 / 50.
//           Phaser   six first-order all-passes swept 150 Hz .. 5.6 kHz (DEPTH = sweep size), FEEDBACK up to 0.8.
//           R INV: the right channel's LFO upside down (stereo vibrato, flange and phase).
//   TREM    gain = 1 - depth * (1 - lfo): at full depth the trough is silence. Rise = a side-chain pump. Half the
//           level a trem takes away (in dB) comes back as make-up, so a deep trem does not sound like a level drop.
//   PAN     the stereo image travels to -depth .. +depth (equal power, the image stays whole at the centre).
//           With Output = Mono the PAN section is a second trem on the upside-down shape, as on the pedal.
//
// Sections switched on or off fade over 10 ms; a section that is off costs nothing but its delay-line write.
// Controls are smoothed at the 16-sample tick; filter and phaser coefficients are worked out every 4 samples.
// No allocation, locks or I/O: every buffer is a fixed member array (96 kHz ready).

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace rxz {

constexpr int kTick = 16;
constexpr float kMinBpm = 10.0f, kMaxBpm = 500.0f;
constexpr int kNumDivs = 10;
inline const double kDivBeats[kNumDivs] = { 0.0, 4.0, 2.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.25 };

enum Shape { kRise, kTri, kFall, kSquare, kNumShapes };
enum ModType { kVib, kFlanger, kChorus, kPhaser, kNumModTypes };
enum FiltMode { kLpf, kHpf, kBpf, kNumFiltModes };
enum Core { kStock, kOverclk, kBrownout };

constexpr float kPi = 3.14159265358979f;

// ---- knob laws (shared with formatValue and the tests) ----
inline float u01(float x) { return std::clamp(x, 0.0f, 1.0f); }
inline float volGain(float v)   // 50 % = unity, 100 % = +12 dB (the governor still caps the wet at the input level)
{
    v = u01(v);
    if (v <= 0.0f) return 0.0f;
    if (v < 0.5f) { const float t = v / 0.5f; return t * t; }
    return std::pow(10.0f, ((v - 0.5f) / 0.5f * 12.0f) / 20.0f);
}
inline float lowHz(float x) { return 40.0f * std::pow(50.0f, u01(x)); }           // 40 Hz .. 2 kHz
inline float smoothMs(float x) { return 0.5f * std::pow(40.0f, u01(x)); }        // 0.5 .. 20 ms
inline float lfoShape(int shape, float ph)
{
    switch (shape)
    {
        case kRise: return ph;
        case kFall: return 1.0f - ph;
        case kSquare: return ph < 0.5f ? 1.0f : 0.0f;
        default: return ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph;   // triangle, starts at its low point
    }
}
inline float softClip(float x) { return x / (1.0f + std::fabs(x)); }             // |y| < 1, cheap
inline float tanhA(float x)                                                       // a rational tanh, |err| < 0.003
{
    if (x > 4.0f) return 1.0f;
    if (x < -4.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
inline float knee(float x)   // transparent up to 0.8, then a soft shoulder that never passes 0.95
{
    const float a = std::fabs(x);
    if (a <= 0.8f) return x;
    const float y = 0.8f + 0.15f * tanhA((a - 0.8f) / 0.15f);
    return x < 0.0f ? -y : y;
}

struct Settings
{
    bool engaged = true;
    float vol = 1.0f, mix = 1.0f, smoothMs = 1.8f;
    bool inMono = false, outMono = false;
    int div[4] = { 0, 0, 0, 0 }, shape[4] = { 1, 1, 1, 1 };
    float depth[4] = { 0.5f, 0.5f, 0.5f, 0.5f }, off[4] = { 0, 0, 0, 0 };
    int modType = kVib, filtMode = kLpf;
    float fb = 0.5f, res = 0.5f, lowHz = 160.0f;
    bool modRInv = false, filtRInv = false;
    // BENT
    bool bend = false;
    float bClock = 0, bBits = 0, bJitter = 0, bCross = 0, bRing = 0, bSkip = 0;
    int bCore = kStock;
};

class Engine
{
public:
    void prepare(float fs)
    {
        fs_ = fs > 1000.0f ? fs : 48000.0f;
        reset();
        first_ = true;
    }

    void reset()
    {
        std::memset(dl_, 0, sizeof dl_);
        std::memset(sk_, 0, sizeof sk_);
        w_ = 0; skW_ = 0;
        for (int c = 0; c < 2; ++c)
        {
            ic1_[c] = ic2_[c] = 0.0f; fbState_[c] = 0.0f; phFb_[c] = 0.0f;
            for (int k = 0; k < kStages; ++k) ap_[c][k] = 0.0f;
        }
        for (int s = 0; s < 4; ++s) { uL_[s] = uR_[s] = lfoShape(set_.shape[s], 0.0f); bentPh_[s] = 0.0; jit_[s] = 0.0f; }
        xfade_ = set_.engaged ? 1.0f : 0.0f;
        holdN_ = 0; holdL_ = holdR_ = 0.0f;
        inP_ = wetP_ = held_ = 0.0f; gov_ = 1.0f;
        skipOff_ = 0; skipLeft_ = 0; ringPh_ = 0.0f;
        first_ = true;
    }

    void set(const Settings& s) { set_ = s; }
    bool bentActive() const { return set_.bend; }

    // Section LFO value of the last sample (for the lamps and tests): left channel, 0..1.
    float lfo(int s) const { return uL_[s]; }
    float on(int s) const { return on_[s]; }

    // Render n frames. beat0 = master beat (quarter notes) at the first frame, inc = beats per frame (already
    // carrying the expression warp). In place is fine (out may alias in).
    void render(const float* inL, const float* inR, float* outL, float* outR, int n, double beat0, double inc)
    {
        if (first_) { snapControls(); first_ = false; }
        int pos = 0;
        while (pos < n)
        {
            const int m = std::min(kTick, n - pos);
            tick(beat0 + inc * pos, inc, m);
            for (int i = 0; i < m; ++i) sample(inL[pos + i], inR[pos + i], outL[pos + i], outR[pos + i]);
            pos += m;
        }
    }

private:
    static constexpr int kDl = 16384, kDlMask = kDl - 1;          // 341 ms at 48 kHz, 170 ms at 96 kHz
    static constexpr int kSk = 16384, kSkMask = kSk - 1;
    static constexpr int kStages = 6;

    // ---- control rate ------------------------------------------------------------------------------------------------
    struct Ctl { float depth[4], fb, res, low, vol, mix, vibA, chA; };

    void snapControls()
    {
        for (int s = 0; s < 4; ++s) { cur_.depth[s] = set_.depth[s]; on_[s] = set_.div[s] > 0 ? 1.0f : 0.0f; }
        cur_.fb = set_.fb; cur_.res = set_.res; cur_.low = std::log(set_.lowHz); cur_.vol = set_.vol; cur_.mix = set_.mix;
        cur_.vibA = -1.0f; cur_.chA = -1.0f;
        xfade_ = set_.engaged ? 1.0f : 0.0f;
        for (int s = 0; s < 4; ++s) { uL_[s] = uR_[s] = lfoShape(set_.shape[s], 0.0f); }
    }

    void tick(double beat, double inc, int m)
    {
        const float a = 1.0f - std::exp(-(float)kTick / (0.02f * fs_));    // 20 ms control glide
        for (int s = 0; s < 4; ++s) cur_.depth[s] += (set_.depth[s] - cur_.depth[s]) * a;
        cur_.fb += (set_.fb - cur_.fb) * a;
        cur_.res += (set_.res - cur_.res) * a;
        cur_.low += (std::log(set_.lowHz) - cur_.low) * a;
        cur_.vol += (set_.vol - cur_.vol) * a;
        cur_.mix += (set_.mix - cur_.mix) * a;
        slewA_ = 1.0f - std::exp(-1.0f / (std::max(0.5f, set_.smoothMs) * 0.001f * fs_));
        gA_ = 1.0f - std::exp(-1.0f / (0.4f * fs_));          // 400 ms power
        gHold_ = std::exp(-1.0f / (4.0f * fs_));              // the input's level is held, decaying over 4 s
        gAtk_ = 1.0f - std::exp(-1.0f / (0.06f * fs_));
        gRel_ = 1.0f - std::exp(-1.0f / (0.8f * fs_));

        const bool bend = set_.bend;
        const double clockMul = bend && set_.bCore == kOverclk ? 2.0 : 1.0;
        for (int s = 0; s < 4; ++s)
        {
            const int d = std::clamp(set_.div[s], 0, kNumDivs - 1);
            onTarget_[s] = d > 0 ? 1.0f : 0.0f;
            const double len = kDivBeats[d > 0 ? d : 4];
            double ph = beat * clockMul / len + (double)set_.off[s];
            if (bend) ph += bentPh_[s] + (double)jit_[s];
            ph -= std::floor(ph);
            ph_[s] = (float)ph;
            phInc_[s] = (float)(inc * clockMul / len);
            hz_[s] = phInc_[s] * fs_;
        }
        if (bend) bendTick(m, inc);

        // MOD sweep widths that follow the LFO's frequency (DEPTH = a pitch amount for vibrato and chorus)
        const float f = std::max(0.05f, hz_[0]);
        const float dmod = u01(cur_.depth[0]);
        const float vibDev = 0.10f * std::pow(dmod, 1.6f);
        const float vibA = std::min(vibDev / (2.0f * f), 0.055f) * fs_;
        const float chA = std::min(0.012f * std::pow(dmod, 1.2f) / (2.0f * f), 0.0075f) * fs_;
        if (cur_.vibA < 0.0f) { cur_.vibA = vibA; cur_.chA = chA; }
        cur_.vibA += (vibA - cur_.vibA) * a;
        cur_.chA += (chA - cur_.chA) * a;
        // TREM (and PAN in mono): half of the level the trem takes away comes back (mean square of the gain law)
        tremMake_ = makeup(set_.shape[1], u01(cur_.depth[1]) * on_[1]);
        panMake_ = makeup(set_.shape[2], u01(cur_.depth[2]) * on_[2]);
        sub_ = 0;
    }

    static float makeup(int shape, float d)
    {
        const float msq = shape == kSquare ? 0.5f * (1.0f + (1.0f - d) * (1.0f - d)) : 1.0f - d + d * d / 3.0f;
        return 1.0f / std::sqrt(std::sqrt(std::max(msq, 0.05f)));
    }

    // BENT, at control rate, its own random numbers (never the stock path's)
    void bendTick(int m, double inc)
    {
        const float tickBeats = (float)(inc * m);
        for (int s = 0; s < 4; ++s)
        {
            if (set_.bJitter > 0.0f)   // the MCU timer cap: every LFO wanders off the grid
            {
                jit_[s] += (rnd() * 2.0f - 1.0f) * set_.bJitter * 0.03f;
                jit_[s] *= 0.9985f;
            }
            if (set_.bCross > 0.0f)    // the LFOs leak into each other's rates
            {
                const int prev = (s + 3) & 3;
                const double len = kDivBeats[std::max(1, std::min(set_.div[s], kNumDivs - 1))];
                bentPh_[s] += (double)(set_.bCross * 3.0f * (uL_[prev] - 0.5f) * tickBeats) / len;
                if (bentPh_[s] > 1e6 || bentPh_[s] < -1e6) bentPh_[s] = 0.0;
            }
            if (set_.bCore == kBrownout && rnd() < 0.0012f)   // a brown-out reset: the LFO starts over
            {
                bentPh_[s] -= (double)ph_[s];
                brown_ = (int)(0.012f * fs_);
            }
        }
        if (set_.bSkip > 0.0f)   // SRAM address line: the output jumps back and repeats a slice
        {
            if (skipLeft_ <= 0 && rnd() < set_.bSkip * 0.06f)
            {
                skipOff_ = (int)((0.02f + rnd() * 0.12f) * fs_ * (0.3f + set_.bSkip));
                skipOff_ = std::clamp(skipOff_, 64, kSk - 64);
                skipLeft_ = (int)((0.03f + rnd() * 0.15f) * fs_);
                skipFade_ = 0;
            }
        }
    }

    float rnd() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return (float)(rng_ >> 8) * (1.0f / 16777216.0f); }

    // ---- helpers ------------------------------------------------------------------------------------------------------
    float readDl(int c, float d) const   // 4-point Hermite read, d samples back (d >= 2)
    {
        d = std::clamp(d, 2.0f, (float)(kDl - 4));
        const float rp = (float)w_ - d;
        int i = (int)std::floor(rp);
        const float t = rp - (float)i;
        const float* b = dl_[c];
        const float y0 = b[(i - 1) & kDlMask], y1 = b[i & kDlMask], y2 = b[(i + 1) & kDlMask], y3 = b[(i + 2) & kDlMask];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }

    void coeffs()
    {
        // FILTER: cutoff from LOW up to the DEPTH point, exponential in the LFO
        const float lo = std::exp(cur_.low);
        const float top = std::min(16000.0f, 0.45f * fs_);
        const float span = std::log(std::max(1.0f, top / lo)) * u01(cur_.depth[3]);
        const float q = 1.0f / (1.5f - 1.38f * u01(cur_.res));
        k_ = 1.0f / q;
        filtComp_ = set_.filtMode == kBpf ? 1.7f : 1.0f / (1.0f + 0.18f * (q - 0.67f));
        for (int c = 0; c < 2; ++c)
        {
            const float u = c == 0 ? uL_[3] : uR_[3];
            const float fc = std::min(lo * std::exp(span * u), 0.45f * fs_);
            const float g = std::tan(kPi * fc / fs_);
            a1_[c] = 1.0f / (1.0f + g * (g + k_));
            a2_[c] = g * a1_[c];
            a3_[c] = g * a2_[c];
        }
        // PHASER: six all-passes swept from 150 Hz over DEPTH * 5.2 octaves
        if (set_.modType == kPhaser)
        {
            const float oct = 0.8f + 5.2f * u01(cur_.depth[0]);
            for (int c = 0; c < 2; ++c)
            {
                const float u = c == 0 ? uL_[0] : uR_[0];
                const float fc = std::min(150.0f * std::exp2(oct * u), 0.42f * fs_);
                const float t = std::tan(kPi * fc / fs_);
                apA_[c] = (t - 1.0f) / (t + 1.0f);
            }
        }
    }

    // ---- one sample ---------------------------------------------------------------------------------------------------
    void sample(float xl, float xr, float& yl, float& yr)
    {
        if (!(std::fabs(xl) < 1.0e6f)) xl = 0.0f;   // a NaN / inf from upstream never gets into the filters or delay lines
        if (!(std::fabs(xr) < 1.0e6f)) xr = 0.0f;
        const float dryL = xl, dryR = xr;
        if (set_.inMono) { xl = xr = 0.5f * (xl + xr); }

        // LFOs
        for (int s = 0; s < 4; ++s)
        {
            float p = ph_[s];
            const float raw = lfoShape(set_.shape[s], p);
            const bool inv = (s == 0 && set_.modRInv) || (s == 3 && set_.filtRInv);
            uL_[s] += (raw - uL_[s]) * slewA_;
            uR_[s] += ((inv ? 1.0f - raw : raw) - uR_[s]) * slewA_;
            p += phInc_[s];
            if (p >= 1.0f) p -= std::floor(p);
            ph_[s] = p;
            const float step = 1.0f / (0.01f * fs_);
            on_[s] = on_[s] < onTarget_[s] ? std::min(onTarget_[s], on_[s] + step) : std::max(onTarget_[s], on_[s] - step);
        }
        if ((sub_++ & 3) == 0) coeffs();

        // FILTER
        if (on_[3] > 0.0f)
        {
            if (filtWasOff_) { ic1_[0] = ic1_[1] = ic2_[0] = ic2_[1] = 0.0f; filtWasOff_ = false; }
            float* io[2] = { &xl, &xr };
            for (int c = 0; c < 2; ++c)
            {
                const float v0 = *io[c];
                const float v3 = v0 - ic2_[c];
                const float v1 = a1_[c] * ic1_[c] + a2_[c] * v3;
                const float v2 = ic2_[c] + a2_[c] * ic1_[c] + a3_[c] * v3;
                ic1_[c] = 2.0f * v1 - ic1_[c] + 1e-20f;
                ic2_[c] = 2.0f * v2 - ic2_[c];
                float y;
                if (set_.filtMode == kLpf) y = v2;
                else if (set_.filtMode == kHpf) y = v0 - k_ * v1 - v2;
                else y = k_ * v1;
                y *= filtComp_;
                *io[c] = v0 + on_[3] * (y - v0);
            }
        }
        else filtWasOff_ = true;

        // MOD (the delay line is always written, so switching it on never plays stale sound)
        const int type = set_.modType;
        dl_[0][w_] = xl + (type == kFlanger ? fbState_[0] : 0.0f);
        dl_[1][w_] = xr + (type == kFlanger ? fbState_[1] : 0.0f);
        if (on_[0] > 0.0f)
        {
            float ml = xl, mr = xr;
            const float uL = uL_[0], uR = uR_[0];
            switch (type)
            {
                case kVib:
                    ml = readDl(0, 3.0f + cur_.vibA * uL);
                    mr = readDl(1, 3.0f + cur_.vibA * uR);
                    break;
                case kChorus:
                {
                    const float bL = 0.009f * fs_, bR = 0.0105f * fs_, b2 = 0.006f * fs_;
                    const float wl = 0.5f * (readDl(0, bL + cur_.chA * uL) + readDl(0, bL + b2 + cur_.chA * (1.0f - uL)));
                    const float wr = 0.5f * (readDl(1, bR + cur_.chA * uR) + readDl(1, bR + b2 + cur_.chA * (1.0f - uR)));
                    ml = 0.7f * (xl + wl);
                    mr = 0.7f * (xr + wr);
                    break;
                }
                case kFlanger:
                {
                    const float dd = u01(cur_.depth[0]) * 5.3f;
                    const float fb = 0.9f * u01(cur_.fb);
                    const float yl2 = readDl(0, 0.00025f * fs_ * std::exp2(dd * uL));
                    const float yr2 = readDl(1, 0.00025f * fs_ * std::exp2(dd * uR));
                    fbState_[0] = fb * tanhA(yl2);
                    fbState_[1] = fb * tanhA(yr2);
                    const float wg = 1.0f - 0.5f * fb;
                    ml = 0.62f * (xl + yl2 * wg);
                    mr = 0.62f * (xr + yr2 * wg);
                    break;
                }
                default:   // phaser
                {
                    const float fb = 0.8f * u01(cur_.fb);
                    float* io[2] = { &ml, &mr };
                    for (int c = 0; c < 2; ++c)
                    {
                        float v = *io[c] + fb * phFb_[c];
                        const float a = apA_[c];
                        for (int k = 0; k < kStages; ++k)
                        {
                            const float y = a * v + ap_[c][k];
                            ap_[c][k] = v - a * y + 1e-20f;
                            v = y;
                        }
                        phFb_[c] = tanhA(v);
                        *io[c] = 0.6f * (*io[c] + v * (1.0f - 0.35f * fb));
                    }
                    break;
                }
            }
            if (type != kFlanger) fbState_[0] = fbState_[1] = 0.0f;
            xl += on_[0] * (ml - xl);
            xr += on_[0] * (mr - xr);
        }
        else
        {
            fbState_[0] = fbState_[1] = 0.0f;
            phFb_[0] = phFb_[1] = 0.0f;
        }
        w_ = (w_ + 1) & kDlMask;

        // TREM
        if (on_[1] > 0.0f)
        {
            const float g = (1.0f - u01(cur_.depth[1]) * on_[1] * (1.0f - uL_[1])) * tremMake_;
            xl *= g; xr *= g;
        }

        // PAN
        if (set_.outMono)
        {
            const float mono = 0.5f * (xl + xr);
            const float g = on_[2] > 0.0f ? (1.0f - u01(cur_.depth[2]) * on_[2] * uL_[2]) * panMake_ : 1.0f;
            xl = xr = mono * g;
        }
        else if (on_[2] > 0.0f)
        {
            const float p = (2.0f * uL_[2] - 1.0f) * u01(cur_.depth[2]) * on_[2];   // -1 left .. +1 right
            const float ap = std::fabs(p);
            // each input channel's position moves with p (L from -1, R from +1); equal power, unity at the centre
            const float posL = -(1.0f - ap) + p, posR = (1.0f - ap) + p;
            const float aL = (posL + 1.0f) * 0.25f * kPi, aR = (posR + 1.0f) * 0.25f * kPi;
            const float cl = cosA(aL), sl = cosA(0.5f * kPi - aL), cr = cosA(aR), sr = cosA(0.5f * kPi - aR);
            const float norm = 1.0f / (1.0f + 0.41421356f * ap);
            const float nl = (xl * cl + xr * cr) * norm, nr = (xl * sl + xr * sr) * norm;
            xl = nl; xr = nr;
        }

        // BENT (only while Bend is on: the stock path is untouched)
        if (set_.bend) bentSample(xl, xr);

        // VOL, then the wet-level governor (house rule: the effect is never louder than what comes in), MIX, BYPASS
        xl *= cur_.vol; xr *= cur_.vol;
        {
            const float pin = 0.5f * (dryL * dryL + dryR * dryR), pw = 0.5f * (xl * xl + xr * xr);
            inP_ += (pin - inP_) * gA_;
            wetP_ += (pw - wetP_) * gA_;
            held_ = std::max(inP_, held_ * gHold_);
            float want = 1.0f;
            if (wetP_ > 1e-12f && held_ * 1.12f < wetP_) want = std::sqrt(held_ * 1.12f / wetP_);
            gov_ += (want - gov_) * (want < gov_ ? gAtk_ : gRel_);
            xl *= gov_; xr *= gov_;
        }
        const float mix = u01(cur_.mix);
        float ol = dryL + mix * (xl - dryL), orr = dryR + mix * (xr - dryR);
        const float tgt = set_.engaged ? 1.0f : 0.0f;
        if (xfade_ != tgt)
        {
            const float step = 1.0f / (0.01f * fs_);
            xfade_ = xfade_ < tgt ? std::min(tgt, xfade_ + step) : std::max(tgt, xfade_ - step);
        }
        if (xfade_ <= 0.0f) { yl = dryL; yr = dryR; return; }   // bypass: the dry signal, bit for bit
        if (xfade_ < 1.0f) { ol = dryL + xfade_ * (ol - dryL); orr = dryR + xfade_ * (orr - dryR); }
        yl = knee(ol);
        yr = knee(orr);
    }

    // cos on 0..pi/2 (a short polynomial: the panner runs every sample)
    static float cosA(float x)
    {
        const float x2 = x * x;
        return 1.0f + x2 * (-0.4999999f + x2 * (0.0416666f + x2 * (-0.0013888f + x2 * 0.0000247f)));
    }

    void bentSample(float& xl, float& xr)
    {
        if (set_.bRing > 0.0f)   // the display's multiplex line bleeds in: an LFO-swept ring buzz
        {
            const float f = 70.0f * std::exp2(4.0f * uL_[0] * set_.bRing + 1.5f * set_.bRing);
            ringPh_ += f / fs_;
            if (ringPh_ >= 1.0f) ringPh_ -= 1.0f;
            const float car = ringPh_ < 0.5f ? 1.0f : -1.0f;
            const float r = set_.bRing;
            xl *= (1.0f - r) + r * car;
            xr *= (1.0f - r) + r * car;
        }
        if (set_.bSkip > 0.0f)   // SRAM address line: repeat a slice from a moment ago
        {
            sk_[0][skW_] = xl; sk_[1][skW_] = xr;
            if (skipLeft_ > 0)
            {
                --skipLeft_;
                const float g = std::min(1.0f, (float)(++skipFade_) / 64.0f) * std::min(1.0f, (float)skipLeft_ / 64.0f);
                const int rp = (skW_ - skipOff_) & kSkMask;
                xl += g * (sk_[0][rp] - xl);
                xr += g * (sk_[1][rp] - xr);
            }
            skW_ = (skW_ + 1) & kSkMask;
        }
        if (set_.bClock > 0.0f)  // codec clock pot: the sample rate drops (sample and hold, aliasing)
        {
            const int hold = 1 + (int)(set_.bClock * set_.bClock * 23.0f);
            if (holdN_ <= 0) { holdL_ = xl; holdR_ = xr; holdN_ = hold; }
            --holdN_;
            xl = holdL_; xr = holdR_;
        }
        if (set_.bBits > 0.0f)   // codec data lines lifted
        {
            const float bits = 16.0f - 13.0f * set_.bBits;
            const float q = std::exp2(bits - 1.0f);
            xl = std::round(xl * q) / q;
            xr = std::round(xr * q) / q;
        }
        if (brown_ > 0) { --brown_; const float g = 0.25f; xl *= g; xr *= g; }
    }

    float fs_ = 48000.0f;
    Settings set_;
    Ctl cur_{};
    bool first_ = true, filtWasOff_ = true;
    float ph_[4] = {}, phInc_[4] = {}, hz_[4] = {}, uL_[4] = {}, uR_[4] = {}, on_[4] = {}, onTarget_[4] = {};
    float slewA_ = 0.5f, tremMake_ = 1.0f, panMake_ = 1.0f;
    int sub_ = 0;
    // filter
    float ic1_[2] = {}, ic2_[2] = {}, a1_[2] = {}, a2_[2] = {}, a3_[2] = {}, k_ = 1.5f, filtComp_ = 1.0f;
    // mod
    float dl_[2][kDl];
    int w_ = 0;
    float fbState_[2] = {}, apA_[2] = {}, ap_[2][kStages] = {}, phFb_[2] = {};
    // out
    float xfade_ = 1.0f;
    float inP_ = 0, wetP_ = 0, held_ = 0, gov_ = 1.0f, gA_ = 1e-4f, gHold_ = 0.99999f, gAtk_ = 1e-3f, gRel_ = 1e-4f;
    // bent
    double bentPh_[4] = {};
    float jit_[4] = {};
    uint32_t rng_ = 0x2545F491u;
    float sk_[2][kSk];
    int skW_ = 0, skipOff_ = 0, skipLeft_ = 0, skipFade_ = 0, holdN_ = 0, brown_ = 0;
    float holdL_ = 0, holdR_ = 0, ringPh_ = 0;
};

}  // namespace rxz
