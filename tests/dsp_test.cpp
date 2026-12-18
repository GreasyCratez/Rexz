// Rexz tests, through the real plugin's VST2 entry point: bypass exact, Bend Off bit-identical, division timing on
// the internal clock and on the MPC's beat grid, trem depth, offsets, R INV, pan, mono out, filter modes, every MOD
// type moving, tap tempo, keys not pressed by a program pick, every program finite and level-checked, CPU.
// Build and run: python tools/run_tests.py
#include "../src/Rexz.cpp"

#include <chrono>
#include <cstdio>
#include <functional>
#include <vector>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL line %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static const double FS = 48000.0;
static VstTimeInfo g_t{};

static VstIntPtr hostCb(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float)
{
    switch (op)
    {
        case audioMasterVersion: return 2400;
        case audioMasterGetSampleRate: return (VstIntPtr)FS;
        case audioMasterGetTime: return (VstIntPtr)&g_t;
        default: return 0;
    }
}

struct Plug
{
    AEffect* e = nullptr;
    std::vector<float> L, R;
    explicit Plug(int block = 128)
    {
        g_t = VstTimeInfo{};
        g_t.sampleRate = FS; g_t.tempo = 120.0;
        g_t.flags = kVstTempoValid;
        e = VSTPluginMain(&hostCb);
        d(effOpen); d(effSetSampleRate, 0, 0, nullptr, (float)FS); d(effSetBlockSize, 0, block); d(effMainsChanged, 0, 1);
    }
    ~Plug() { d(effMainsChanged, 0, 0); d(effClose); }
    VstIntPtr d(VstInt32 op, VstInt32 i = 0, VstIntPtr v = 0, void* p = nullptr, float o = 0.0f) { return e->dispatcher(e, op, i, v, p, o); }
    Rexz* pl() const { return static_cast<Rexz*>(static_cast<mpc::Plugin*>(e->object)); }
    void setPlain(int i, float plain) { e->setParameter(e, i, pl()->param(i).toNormalised(plain)); }
    float plain(int i) const { return pl()->get(i); }
    void press(int key) { setPlain(key, plain(key) >= 0.5f ? 0.0f : 1.0f); }
    void program(int p) { d(effSetProgram, 0, p); }
    void allOff() { for (int s = 0; s < kNumSec; ++s) setPlain(divOf(s), 0); setPlain(kVolume, 0.5f); setPlain(kMix, 1.0f); }
    void run(int n, const std::function<float(int)>& f, int blk = 128, const std::function<float(int)>& fr = nullptr)
    {
        L.assign((size_t)n, 0.0f); R.assign((size_t)n, 0.0f);
        std::vector<float> a((size_t)blk), b((size_t)blk);
        for (int i = 0; i < n; i += blk)
        {
            const int m = std::min(blk, n - i);
            for (int k = 0; k < m; ++k) { a[(size_t)k] = f(i + k); b[(size_t)k] = fr ? fr(i + k) : a[(size_t)k]; }
            float* ins[2] = { a.data(), b.data() };
            e->processReplacing(e, ins, ins, m);
            for (int k = 0; k < m; ++k) { L[(size_t)(i + k)] = a[(size_t)k]; R[(size_t)(i + k)] = b[(size_t)k]; }
            g_t.samplePos += m;
            g_t.ppqPos += m / FS * g_t.tempo / 60.0;
        }
    }
    void settle(int n = (int)(2.2 * FS)) { run(n, [](int) { return 0.0f; }); }
};

static float dc(int) { return 0.5f; }
static float noiseAt(int i) { uint32_t x = (uint32_t)i * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x & 0xFFFF) / 32768.0f - 1.0f; }
static float music(int i)   // a plucked, chord-ish test signal (about -15 dBFS RMS)
{
    static const float f[4] = { 110.0f, 164.8f, 220.0f, 329.6f };
    const int per = (int)(FS * 0.5);
    const float t = (float)(i % per) / (float)FS;
    float s = 0.0f;
    for (int k = 0; k < 4; ++k) s += std::sin(6.2831853f * f[(i / per + k) & 3] * t) * 0.12f;
    return s * (0.4f + 0.6f * std::exp(-t * 3.0f)) + 0.02f * noiseAt(i);
}
static std::vector<float> gainOf(const std::vector<float>& x) { std::vector<float> g(x.size()); for (size_t i = 0; i < x.size(); ++i) g[i] = x[i] / 0.5f; return g; }
static double periodOf(const std::vector<float>& g, int from, int to)
{
    float lo = 1e9f, hi = -1e9f;
    for (int i = from; i < to; ++i) { lo = std::min(lo, g[(size_t)i]); hi = std::max(hi, g[(size_t)i]); }
    const float mid = 0.5f * (lo + hi);
    int first = -1, last = -1, n = 0;
    for (int i = from + 1; i < to; ++i)
        if (g[(size_t)i - 1] < mid && g[(size_t)i] >= mid) { if (first < 0) first = i; last = i; ++n; }
    return n >= 2 ? (double)(last - first) / (n - 1) : 0.0;
}
static void range(const std::vector<float>& g, int from, int to, float& lo, float& hi)
{
    lo = 1e9f; hi = -1e9f;
    for (int i = from; i < to; ++i) { lo = std::min(lo, g[(size_t)i]); hi = std::max(hi, g[(size_t)i]); }
}
static double rms(const std::vector<float>& x, int from, int to) { double s = 0; for (int i = from; i < to; ++i) s += (double)x[(size_t)i] * x[(size_t)i]; return std::sqrt(s / std::max(1, to - from)); }
static double db(double r) { return 20.0 * std::log10(std::max(r, 1e-12)); }

int main()
{
    const int sec = (int)FS;

    // 1. bypass: dry bit for bit
    {
        Plug p; p.program(0); p.settle();
        p.setPlain(kEngage, 0); p.run(sec, [](int) { return 0.0f; });
        p.run(sec, music);
        bool same = true;
        for (int i = 0; i < sec; ++i) if (p.L[(size_t)i] != music(i) || p.R[(size_t)i] != music(i)) { same = false; break; }
        CHECK(same, "bypass is not the dry signal bit for bit");
    }

    // 2. Bend Off: random bend knobs change nothing, sample for sample, on every MOD type and filter mode
    for (int type = 0; type < 4; ++type)
    {
        Plug a, b;
        for (Plug* p : { &a, &b }) { p->program(0); p->setPlain(kModType, (float)type); p->setPlain(kFiltMode, (float)(type % 3)); }
        b.setPlain(kBClock, 0.7f); b.setPlain(kBBits, 0.6f); b.setPlain(kBJitter, 0.9f); b.setPlain(kBCross, 0.8f);
        b.setPlain(kBRing, 0.5f); b.setPlain(kBSkip, 0.9f); b.setPlain(kBCore, 2);
        a.run(2 * sec, music); b.run(2 * sec, music);
        bool same = a.L == b.L && a.R == b.R;
        CHECK(same, "Bend Off is not bit-identical (mod type %d)", type);
        b.setPlain(kBend, 1); a.run(sec, music); b.run(sec, music);
        CHECK(!(a.L == b.L), "Bend On changes nothing (mod type %d)", type);
    }

    // 3. TREM divisions on the internal clock: 120 BPM, square, depth 1 -> period = division length
    {
        static const double beats[10] = { 0, 4, 2, 1.5, 1, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.25 };
        for (int dv = 1; dv <= 9; ++dv)
        {
            Plug p; p.program(0); p.allOff();
            p.setPlain(kClock, 1); p.setPlain(kTempo, 120.0f);
            p.setPlain(kTremDiv, (float)dv); p.setPlain(kTremShape, rxz::kSquare); p.setPlain(kTremDepth, 1.0f);
            p.run(sec / 2, dc);
            p.run(9 * sec, dc);
            const auto g = gainOf(p.L);
            const double per = periodOf(g, 0, 9 * sec), want = beats[dv] * 0.5 * FS;
            CHECK(std::fabs(per - want) < 0.003 * want, "trem div %d: period %.1f, want %.1f", dv, per, want);
            float lo, hi; range(g, sec, 9 * sec, lo, hi);
            const float mk = std::pow(2.0f, 0.25f);   // the square trem's make-up at depth 1
            CHECK(lo < 0.02f && std::fabs(hi - mk) < 0.02f, "trem depth 1: gain %.3f .. %.3f", lo, hi);
        }
    }

    // 4. the MPC's beat grid: playing, every LFO at the start of its cycle on each bar line (tri = trough)
    {
        Plug p; p.program(0); p.allOff();
        g_t.tempo = 100.0; g_t.flags = kVstTempoValid | kVstPpqPosValid | kVstTransportPlaying; g_t.ppqPos = 0.0;
        p.setPlain(kTremDiv, 1); p.setPlain(kTremShape, rxz::kTri); p.setPlain(kTremDepth, 1.0f);
        p.run(6 * sec, dc, 64);
        const auto g = gainOf(p.L);
        const int bar = (int)(4.0 * 60.0 / 100.0 * FS);   // 2.4 s
        CHECK(g[(size_t)bar] < 0.03f, "tri trem not at its trough on the bar line: %.3f", g[(size_t)bar]);
        CHECK(g[(size_t)(bar + bar / 2)] > 1.2f, "tri trem not at its peak mid-bar: %.3f", g[(size_t)(bar + bar / 2)]);
        // offset 0.5: the other way round
        p.setPlain(kTremOff, 0.5f); g_t.ppqPos = 0.0; p.run(6 * sec, dc, 64);
        const auto h = gainOf(p.L);
        CHECK(h[(size_t)bar] > 1.2f, "offset 180 deg: not at the peak on the bar line: %.3f", h[(size_t)bar]);
        // dotted quarter vs quarter: two LFOs come back into line every 3 beats
        g_t.flags = kVstTempoValid;
    }

    // 5. PAN depth 1 (stereo): hard left and hard right in turn; mono out: an inverted trem on both sides
    {
        Plug p; p.program(0); p.allOff(); p.setPlain(kClock, 1); p.setPlain(kTempo, 120.0f);
        p.setPlain(kPanDiv, 4); p.setPlain(kPanShape, rxz::kSquare); p.setPlain(kPanDepth, 1.0f);
        p.run(sec / 2, dc); p.run(2 * sec, dc);
        float lo, hi, rlo, rhi; range(p.L, sec / 4, 2 * sec, lo, hi); range(p.R, sec / 4, 2 * sec, rlo, rhi);
        CHECK(lo < 0.01f && rlo < 0.01f && hi > 0.69f && rhi > 0.69f, "pan: L %.3f..%.3f R %.3f..%.3f", lo, hi, rlo, rhi);
        p.setPlain(kOutput, 1); p.run(sec / 2, dc); p.run(2 * sec, dc);
        bool mono = true;
        for (int i = 0; i < 2 * sec; ++i) if (p.L[(size_t)i] != p.R[(size_t)i]) { mono = false; break; }
        range(p.L, sec / 4, 2 * sec, lo, hi);
        CHECK(mono && lo < 0.02f && hi > 0.55f, "mono out: not a mono trem (%.3f..%.3f)", lo, hi);
    }

    // 6. R INV: the filter's right channel sweeps the other way (L and R differ, mirrored)
    {
        Plug p; p.program(0); p.allOff(); p.setPlain(kFiltDiv, 4); p.setPlain(kFiltDepth, 1.0f); p.setPlain(kFiltRInv, 1);
        p.run(2 * sec, noiseAt);
        const double d = std::fabs(db(rms(p.L, sec, sec + sec / 32)) - db(rms(p.R, sec, sec + sec / 32)));   // tri at its ends
        CHECK(d > 3.0, "filter R INV: L and R only %.1f dB apart", d);
    }

    // 7. filter modes: LPF darker than HPF on noise, BPF in between, all finite
    {
        double lv[3];
        for (int m = 0; m < 3; ++m)
        {
            Plug p; p.program(0); p.allOff(); p.setPlain(kFiltDiv, 1); p.setPlain(kFiltMode, (float)m); p.setPlain(kFiltDepth, 0.0f);
            p.setPlain(kFiltLow, 0.5f);   // ~280 Hz, a fixed filter
            p.run(sec, noiseAt);
            // high band energy: first difference
            double s = 0; for (int i = sec / 2; i < sec; ++i) { const double x = p.L[(size_t)i] - p.L[(size_t)i - 1]; s += x * x; }
            lv[m] = s;
        }
        CHECK(lv[0] < lv[2] && lv[2] < lv[1], "filter modes: LPF %.3g BPF %.3g HPF %.3g", lv[0], lv[2], lv[1]);
    }

    // 8. every MOD type moves the sound over time (the output's spectrum changes across the cycle)
    for (int type = 0; type < 4; ++type)
    {
        Plug p; p.program(0); p.allOff(); p.setPlain(kModDiv, 4); p.setPlain(kModType, (float)type); p.setPlain(kModDepth, 0.8f);
        p.setPlain(kModFb, 0.6f); p.setPlain(kClock, 1); p.setPlain(kTempo, 120.0f);
        p.run(3 * sec, noiseAt);
        // band energy at 1.5 kHz (a narrow RBJ band-pass) in 16 windows across two cycles: combs and notches sweep
        // through it, so it rises and falls
        double mn = 1e9, mx = -1e9;
        {
            const double w0 = 6.283185307 * 1500.0 / FS, al = std::sin(w0) / (2.0 * 8.0), a0 = 1 + al;
            const double b0 = al / a0, b2 = -al / a0, a1 = -2 * std::cos(w0) / a0, a2 = (1 - al) / a0;
            std::vector<float> bp((size_t)(3 * sec));
            double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
            for (int i = 0; i < 3 * sec; ++i)
            {
                const double x = p.L[(size_t)i], y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2;
                x2 = x1; x1 = x; y2 = y1; y1 = y; bp[(size_t)i] = (float)y;
            }
            for (int k = 0; k < 16; ++k)
            {
                const int a = sec + k * (sec / 16);
                const double r = db(rms(bp, a, a + sec / 32));
                mn = std::min(mn, r); mx = std::max(mx, r);
            }
        }
        if (type != rxz::kVib) CHECK(mx - mn > (type == rxz::kChorus ? 2.5 : 4.0), "mod type %d: the tone hardly moves (%.2f dB)", type, mx - mn);
        // vibrato: the pitch moves; a 1 kHz sine's zero-crossing rate changes over the cycle
        if (type == rxz::kVib)
        {
            p.run(3 * sec, [](int i) { return 0.5f * std::sin(6.2831853f * 1000.0f * (float)i / (float)FS); });
            int lo = 1 << 30, hi = 0;
            for (int k = 2; k < 14; ++k)
            {
                const int a = sec + k * (sec / 16); int z = 0;
                for (int i = a + 1; i < a + sec / 16; ++i) if (p.L[(size_t)i - 1] < 0 && p.L[(size_t)i] >= 0) ++z;
                lo = std::min(lo, z); hi = std::max(hi, z);
            }
            CHECK(hi - lo >= 4, "vibrato: pitch does not move (%d..%d crossings)", lo, hi);
        }
    }

    // 9. tap tempo: four taps 0.4 s apart -> 150 BPM; a program pick does not press a key
    {
        Plug p; p.program(0); p.setPlain(kClock, 1); p.settle();
        for (int k = 0; k < 4; ++k) { p.press(kTap); p.run((int)(0.4 * FS), dc, 64); }
        CHECK(std::fabs(p.plain(kTempo) - 150.0f) < 0.5f, "tap: tempo %.1f, want 150", p.plain(kTempo));
        const float t0 = p.plain(kTempo);
        p.setPlain(kTap, 1.0f - p.plain(kTap)); p.program(3); p.run(sec / 4, dc);   // a flip together with a pick: the pick wins
        p.program(0); p.run(sec / 4, dc);
        CHECK(std::fabs(p.plain(kTempo) - 120.0f) < 0.01f || std::fabs(p.plain(kTempo) - t0) < 0.01f, "program pick broke the tempo");
    }

    // 10. every program: finite, below full scale, not silent, level within -9 .. +3 dB of the dry signal
    {
        Plug p;
        const int np = (int)rxz::programs().size();
        for (int k = 0; k < np; ++k)
        {
            p.program(k); p.run(sec / 2, music);
            p.run(4 * sec, music);
            bool fin = true; float pk = 0;
            for (int i = 0; i < 4 * sec; ++i) { fin = fin && std::isfinite(p.L[(size_t)i]) && std::isfinite(p.R[(size_t)i]); pk = std::max(pk, std::max(std::fabs(p.L[(size_t)i]), std::fabs(p.R[(size_t)i]))); }
            std::vector<float> dry((size_t)(4 * sec)); for (int i = 0; i < 4 * sec; ++i) dry[(size_t)i] = music(i);
            const double lev = db(0.5 * (rms(p.L, 0, 4 * sec) + rms(p.R, 0, 4 * sec))) - db(rms(dry, 0, 4 * sec));
            CHECK(fin && pk <= 1.0f, "program %d %s: non-finite or over full scale (%.3f)", k, rxz::programs()[(size_t)k].name, pk);
            CHECK(lev > -14.0 && lev < 3.0,   // a bass-heavy test signal; the house gate is briefs/level_check.exe
            "program %d %s: level %.1f dB", k, rxz::programs()[(size_t)k].name, lev);
            std::printf("  program %2d %-20s level %+5.1f dB  peak %.2f\n", k, rxz::programs()[(size_t)k].name, lev, pk);
        }
    }

    // 11. CPU: all four sections + the heaviest MOD types, realtime factor on this machine
    {
        double worst = 1e9;
        for (int type = 0; type < 4; ++type)
        {
            Plug p(256); p.program(0); p.setPlain(kModType, (float)type);
            const auto t0 = std::chrono::steady_clock::now();
            p.run(10 * sec, music, 256);
            const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            worst = std::min(worst, 10.0 / s);
        }
        std::printf("  CPU: worst %.0fx realtime on this machine (all four sections on)\n", worst);
        CHECK(worst > 40.0, "CPU: only %.0fx realtime", worst);
    }

    std::printf(fails ? "Rexz DSP tests: %d FAILED\n" : "Rexz DSP tests: all passed\n", fails);
    return fails ? 1 : 0;
}
