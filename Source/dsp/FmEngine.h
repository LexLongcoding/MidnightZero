// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The eight-operator FM synthesizer: voices, envelopes, LFOs, filters, unison and arpeggiator. No JUCE, no allocation
// after prepare(). Envelope rates, level tables, velocity and key scaling follow the DX7 as documented by Google's
// music-synthesizer-for-android (Apache License 2.0, Copyright 2012-2013 Google Inc.), re-written for floating point.
#pragma once
#include "../Params.h"
#include "Algorithms.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace mz
{
// ===================================================================== helpers
inline float clampf (float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float fastTanh (float x) { x = clampf (x, -3.f, 3.f); const float q = x * x; return x * (27.f + q) / (27.f + 9.f * q); }
inline float exp2fast (float x)   // 2^x, about 0.01% error
{
    x = clampf (x, -60.f, 60.f);
    const float f = std::floor (x); const float r = x - f;
    union { float v; int32_t i; } u; u.i = ((int32_t) f + 127) << 23;
    return u.v * (1.f + r * (0.693147f + r * (0.240227f + r * (0.0555041f + r * 0.00961813f + r * r * 0.00133336f))));
}
struct Rng { uint32_t s = 0x1234567u; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
             float uni() { return (float) (next() >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2.f - 1.f; } };

struct WaveTables
{
    static constexpr int bits = 11, size = 1 << bits;
    float t[8][size + 1];
    WaveTables()
    {
        for (int i = 0; i <= size; ++i)
        {
            const double p = 2.0 * 3.14159265358979323846 * i / size, s = std::sin (p);
            t[0][i] = (float) s;
            t[1][i] = (float) (s * std::abs (s));
            t[2][i] = (float) ((s > 0 ? s : 0) * 1.3 - 0.4138);
            t[3][i] = (float) (std::abs (s) * 1.5 - 0.9549);
            t[4][i] = (float) (i < size / 2 || i == size ? std::sin (2 * p) : 0.0);
            double saw = 0, sq = 0;
            for (int h = 1; h <= 9; ++h) saw += std::sin (p * h) / h * std::exp (-0.16 * (h - 1));
            for (int h = 1; h <= 9; h += 2) sq += std::sin (p * h) / h * std::exp (-0.10 * (h - 1));
            t[5][i] = (float) (saw * 0.72);
            t[6][i] = (float) (sq * 1.12);
            t[7][i] = (float) (0.72 * s + 0.2 * std::sin (5 * p) + 0.11 * std::sin (9 * p) + 0.06 * std::sin (14 * p));
        }
    }
};
inline const WaveTables& waves() { static const WaveTables w; return w; }
inline float lookup (const float* t, uint32_t phase)
{
    const uint32_t i = phase >> (32 - WaveTables::bits);
    const float f = (float) (phase & ((1u << (32 - WaveTables::bits)) - 1)) * (1.f / (float) (1u << (32 - WaveTables::bits)));
    return t[i] + (t[i + 1] - t[i]) * f;
}
inline uint32_t toPhase (float cycles) { return (uint32_t) (int64_t) (cycles * 4294967296.f); }

/** Half-band low-pass, 2x -> 1x. */
struct Decimator
{
    static constexpr int N = 47;
    float c[N], z[N * 2]; int pos = 0;
    Decimator()
    {
        double sum = 0;
        for (int i = 0; i < N; ++i)
        {
            const double x = i - (N - 1) / 2.0, a = 3.14159265358979 * x * 0.5;
            const double w = 0.42 - 0.5 * std::cos (2 * 3.14159265358979 * (i + .5) / N) + 0.08 * std::cos (4 * 3.14159265358979 * (i + .5) / N);
            c[i] = (float) ((x == 0 ? 1.0 : std::sin (a) / a) * w); sum += c[i];
        }
        for (auto& v : c) v = (float) (v / sum);
        reset();
    }
    void reset() { std::fill (z, z + N * 2, 0.f); pos = 0; }
    float process (float a, float b)
    {
        push (a); push (b);
        const float* p = z + pos; float s = 0;
        for (int i = 0; i < N; ++i) s += c[i] * p[i];
        return s;
    }
private:
    void push (float v) { z[pos] = z[pos + N] = v; if (++pos >= N) pos = 0; }
};

// ===================================================================== DX tables
namespace dxt
{
inline int scaleOut (int l)
{
    static const int lut[20] = { 0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46 };
    return l >= 20 ? 28 + l : lut[l < 0 ? 0 : l];
}
inline int velocity (int vel, int sens)
{
    static const uint8_t t[64] = { 0, 70, 86, 97, 106, 114, 121, 126, 132, 138, 142, 148, 152, 156, 160, 163, 166, 170, 173, 174, 178, 181, 184, 186,
        189, 190, 194, 196, 198, 200, 202, 205, 206, 209, 211, 214, 216, 218, 220, 222, 224, 225, 227, 229, 230, 232, 233, 235, 237, 238, 240, 241,
        242, 243, 244, 246, 246, 248, 249, 250, 251, 252, 253, 254 };
    const int v = t[std::clamp (vel, 0, 127) >> 1] - 239;
    return ((sens * v + 7) >> 3) << 4;
}
inline int rateScale (int note, int s) { return (s * std::clamp (note / 3 - 7, 0, 31)) >> 3; }
inline int curve (int group, int depth, int c)
{
    static const uint8_t e[33] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 27, 33, 39, 47, 56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250 };
    const int s = (c == 0 || c == 3) ? (group * depth * 329) >> 12 : (e[std::min (group, 32)] * depth * 329) >> 15;
    return c < 2 ? -s : s;
}
inline int keyScale (int note, int bp, int ld, int rd, int lc, int rc)
{
    const int o = note - bp - 17;
    return o >= 0 ? curve (o / 3, rd, rc) : curve (-o / 3, ld, lc);
}
inline float pitchLevel (int l)   // octaves
{
    static const int8_t t[100] = { -128, -116, -104, -95, -85, -76, -68, -61, -56, -52, -49, -46, -43, -41, -39, -37, -35, -33, -32, -31, -30, -29, -28,
        -27, -26, -25, -24, -23, -22, -21, -20, -19, -18, -17, -16, -15, -14, -13, -12, -11, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6,
        7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 38, 40, 43, 46, 49, 53, 58, 65,
        73, 82, 92, 103, 115, 127 };
    return (float) t[std::clamp (l, 0, 99)] / 32.f;
}
inline float pitchRate (int r)   // octaves per second
{
    static const uint8_t t[100] = { 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 16, 16, 17, 18, 18, 19, 20, 21,
        22, 23, 24, 25, 26, 27, 28, 30, 31, 33, 34, 36, 37, 38, 39, 41, 42, 44, 46, 47, 49, 51, 53, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 79, 82, 85,
        88, 91, 94, 98, 102, 106, 110, 115, 120, 125, 130, 135, 141, 147, 153, 159, 165, 171, 178, 185, 193, 202, 211, 232, 243, 254, 255 };
    return (float) t[std::clamp (r, 0, 99)] / 21.3f;
}
inline float ratio (int coarse, int fine) { return (coarse == 0 ? 0.5f : (float) coarse) * (1.f + 0.01f * (float) fine); }
inline float lfoHz (int r)
{
    int s = r == 0 ? 1 : (165 * r) >> 6;
    s *= s < 160 ? 11 : 11 + ((s - 160) >> 4);
    return (float) s * 25190424.f / 4294967296.f;
}
inline const float* ampSens() { static const float t[4] = { 0.f, 0.2588f, 0.4274f, 1.f }; return t; }
inline const float* pitchSens() { static const float t[8] = { 0, 10 / 256.f, 20 / 256.f, 33 / 256.f, 55 / 256.f, 92 / 256.f, 153 / 256.f, 255 / 256.f }; return t; }
}

/** The DX7 four-rate, four-level envelope. The level is in octaves (6 dB each): 15 is full scale, 0 is silence. */
struct DxEnv
{
    float level = 0, target = 0, inc = 0; int stage = 4; bool down = false, rising = false;
    int r[4] {}, l[4] {}; int out = 0, scale = 0; float slow = 0;   // slow: BLOOM, octaves of rate to take away

    void set (const int* rr, const int* ll, int outLevel, int rateScaling, float bloom)
    {
        bool same = out == outLevel && scale == rateScaling && slow == bloom;
        for (int i = 0; i < 4; ++i) { same = same && r[i] == rr[i] && l[i] == ll[i]; r[i] = rr[i]; l[i] = ll[i]; }
        out = outLevel; scale = rateScaling; slow = bloom;
        if (! same && stage < 4) aim (stage);
        if (! same && stage == 3 && down) aim (2), stage = 3;
    }
    void start (bool fromZero) { if (fromZero) level = 0; down = true; aim (0); }
    void release() { if (down) { down = false; aim (3); } }
    float targetFor (int s) const { return (float) std::max (16, ((dxt::scaleOut (l[s]) >> 1) << 6) + out - 4256) / 256.f; }
    void aim (int s)
    {
        stage = s; if (s > 3) return;
        target = targetFor (s); rising = target > level;
        const int q = std::min (63, ((r[s] * 41) >> 6) + scale);
        inc = (float) (4 + (q & 3)) * (float) (1u << (q >> 2)) * 0.0105147f;   // octaves per second
        if (slow != 0 && (s == 0 || s == 3)) inc *= exp2fast (s == 0 ? -slow * 5.f : -slow * 3.f);
    }
    float tick (float dt)
    {
        if (stage < 3 || (stage < 4 && ! down))
        {
            if (rising)
            {
                if (level < 6.703f) level = std::min (6.703f, target);
                level += std::max (0.5f, 16.5f - level) * inc * dt;
                if (level >= target) { level = target; next(); }
            }
            else { level -= inc * dt; if (level <= target) { level = target; next(); } }
        }
        else if (down && stage == 3) level += (target - level) * std::min (1.f, dt * 60.f);   // live edits while holding
        return level;
    }
    void next() { const int s = stage + 1; if (s == 3 && down) { stage = 3; return; } aim (s); if (s > 3) stage = 4; }
    bool finished() const { return ! down && stage > 3; }
};

struct Adsr
{
    float v = 0; int st = 0;   // 0 idle/release 1 attack 2 decay
    void on() { st = 1; } void off() { st = 0; }
    float tick (float dt, float a, float d, float s, float r)
    {
        if (st == 1) { v += (1.25f - v) * (1.f - std::exp (-dt * 1.6f / a)); if (v >= 1.f) { v = 1.f; st = 2; } }
        else if (st == 2) v += (s - v) * (1.f - std::exp (-dt * 4.f / d));
        else v += (0.f - v) * (1.f - std::exp (-dt * 4.f / r));
        return v;
    }
};

// ===================================================================== analog-style filter (zero-delay feedback)
struct AnalogFilter
{
    float s[4] {}; float ic1 = 0, ic2 = 0;
    void reset() { for (auto& v : s) v = 0; ic1 = ic2 = 0; }
    /** g = tan(pi fc / fs), res 0..1, drive = input gain */
    float process (float x, int type, float g, float res, float drive)
    {
        x = fastTanh (x * drive) / std::sqrt (drive);
        if (type < 2)   // transistor ladder
        {
            const float G = g / (1.f + g), k = res * 4.05f;
            const float S = G * G * G * s[0] + G * G * s[1] + G * s[2] + s[3];
            const float u = fastTanh ((x * (1.f + k * 0.45f) - k * S / (1.f + g)) / (1.f + k * G * G * G * G));
            float y = u;
            float taps[4];
            for (int i = 0; i < 4; ++i) { const float v = (y - s[i]) * G; y = v + s[i]; s[i] = y + v; taps[i] = y; }
            return type == 0 ? taps[3] : taps[1];
        }
        const float k = 2.f - 1.94f * res;   // state variable, with a soft-limited band-pass state
        const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 1.6f * fastTanh ((2.f * v1 - ic1) * 0.625f); ic2 = 2.f * v2 - ic2;
        switch (type) { case 2: return v2; case 3: return v1 * k * 1.4f; case 4: return x - k * v1 - v2; default: return x - k * v1; }
    }
};

inline float lfoShape (int wave, float ph, float held)
{
    switch (wave)
    {
        case 0: return ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph;
        case 1: return 1.f - 2.f * ph;
        case 2: return 2.f * ph - 1.f;
        case 3: return ph < 0.5f ? 1.f : -1.f;
        case 4: return std::sin (6.2831853f * ph);
        default: return held;
    }
}

// ===================================================================== the synth
class FmEngine
{
public:
    static constexpr int kVoices = 16, kMaxUni = 4, kTick = 16;

    void prepare (double rate, const float* params) { sr = rate; p = params; dcA = (float) (1.0 - std::exp (-6.2831853 * 7.0 / rate)); reset(); }
    void reset()
    {
        for (auto& v : voices) { v.active = false; v.envZero(); }
        heldCount = physDown = monoCount = 0; arpNotes = 0; arpLed.store (-1); sustain = false; decL.reset(); decR.reset(); fill = 0;
        lastNote = -1; arpPos = 0; lastStep = -1;
    }
    void setTuning (float cents) { tuneOct = cents / 1200.f; }
    void setHq (bool h) { if (h != hq) { hq = h; decL.reset(); decR.reset(); } }

    // ---- MIDI
    void noteOn (int note, int vel) { syncArpSwitch(); if (p[S_ARP_ON] > .5f) arpNoteOn (note, vel); else playNote (note, vel); }
    void noteOff (int note)         { syncArpSwitch(); if (p[S_ARP_ON] > .5f) arpNoteOff (note); else stopNote (note); }
    void setBend (float b) { bend = b; }
    void setWheel (float w) { wheel = w; }
    void setPressure (float a) { pressure = a; }
    void setSustain (bool s)
    {
        sustain = s;
        if (! s) for (auto& v : voices) if (v.active && v.sustained) { v.sustained = false; v.releaseAll(); }
    }
    void allNotesOff() { heldCount = physDown = monoCount = 0; sustain = false; for (auto& v : voices) if (v.active) { v.sustained = false; v.releaseAll(); } }
    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.active; return n; }
    float opLevel (int o) const { return opMeter[o]; }
    std::atomic<int>& led() { return arpLed; }

    /** Adds n samples. bpm drives the arpeggiator; ppq >= 0 locks it to the host's bars. */
    void render (float* L, float* R, int n, double bpm, double ppq)
    {
        const double beatsPerSample = bpm / 60.0 / sr;
        for (int i = 0; i < n; ++i)
        {
            if (fill == 0) { tick (bpm, ppq >= 0 ? ppq + i * beatsPerSample : -1.0); fill = kTick; }
            const float l = bufL[kTick - fill], r = bufR[kTick - fill]; --fill;   // AC-coupled output: FM can make DC
            dcL += dcA * (l - dcL); dcR += dcA * (r - dcR); L[i] += l - dcL; R[i] += r - dcR;
        }
    }

private:
    struct Voice
    {
        bool active = false, gate = false, sustained = false; int note = 60, vel = 100; uint32_t age = 0;
        uint32_t phase[kMaxUni][kOps] {}; float out[kMaxUni][kOps] {}, prev[kMaxUni][kOps] {};
        DxEnv env[kOps]; float gain[kOps] {}; float pitchLevelNow = 0; int pStage = 3;
        float pitch = 0, target = 0; Adsr filt; AnalogFilter fl, fr; float rnd = 0, drift = 0, driftTarget = 0, lfoTime = 0, panRnd = 0; float fade = 1; int driftCount = 0;
        void envZero() { for (auto& e : env) { e.level = 0; e.stage = 4; e.down = false; } for (auto& g : gain) g = 0; }
        void releaseAll() { gate = false; for (auto& e : env) e.release(); filt.off(); pStage = 3; }
    };

    const float* p = nullptr; double sr = 48000; bool hq = true;
    Voice voices[kVoices]; uint32_t clock = 0; Rng rng;
    Decimator decL, decR; float bufL[kTick] {}, bufR[kTick] {}; int fill = 0;
    float bend = 0, wheel = 0, pressure = 0, tuneOct = 0; bool sustain = false;
    float dcL = 0, dcR = 0, dcA = .001f;
    float lfoPh = 0, lfoHeld = 0, lfo2Ph = 0, lfo2Held = 0, lfo1Out = 0, lfo2Out = 0;
    int lastNote = -1; float lastPitch = 5.f;
    struct Held { int note, vel; };
    Held mono[32]; int monoCount = 0;
    float opMeter[kOps] {}; int order[kOps] {}; uint32_t routeKey = 0xffffffffu;

    int I (int i) const { return (int) std::lround (p[i]); }

    // ---- voice allocation
    void playNote (int note, int vel)
    {
        const int mode = I (S_VOICEMODE);
        if (mode == 0) { startVoice (pickVoice (note), note, vel, false); return; }
        for (int i = 0; i < monoCount; ++i) if (mono[i].note == note) { std::copy (mono + i + 1, mono + monoCount, mono + i); --monoCount; break; }
        if (monoCount < 32) mono[monoCount++] = { note, vel };
        for (int i = 1; i < kVoices; ++i) if (voices[i].active && voices[i].gate) voices[i].releaseAll();
        startVoice (0, note, vel, mode == 2 && voices[0].active && voices[0].gate);
    }
    void stopNote (int note)
    {
        if (I (S_VOICEMODE) != 0)
        {
            const bool top = monoCount > 0 && mono[monoCount - 1].note == note;
            for (int i = 0; i < monoCount; ++i) if (mono[i].note == note) { std::copy (mono + i + 1, mono + monoCount, mono + i); --monoCount; break; }
            if (top && monoCount > 0) { const auto h = mono[monoCount - 1]; startVoice (0, h.note, h.vel, I (S_VOICEMODE) == 2); return; }
        }
        for (auto& v : voices)
            if (v.active && v.gate && v.note == note) { if (sustain) v.sustained = true; else v.releaseAll(); }
    }
    int pickVoice (int note)
    {
        int best = 0; float bestScore = 1e9f;
        for (int i = 0; i < kVoices; ++i)
        {
            auto& v = voices[i];
            if (! v.active) return i;
            if (v.note == note && (v.sustained || ! v.gate)) return i;
            float loud = 0; for (int o = 0; o < kOps; ++o) if ((I (S_CARRIERS) >> o) & 1) loud = std::max (loud, v.env[o].level);
            const float s = (v.gate ? 100.f : 0.f) + loud - (float) (clock - v.age) * 0.01f;
            if (s < bestScore) { bestScore = s; best = i; }
        }
        return best;
    }
    void startVoice (int idx, int note, int vel, bool legato)
    {
        auto& v = voices[idx]; ++clock;
        const bool wasActive = v.active;
        v.active = true; v.gate = true; v.sustained = false; v.age = clock; v.note = note; v.fade = 1;
        v.target = ((float) (note + I (S_TRANSPOSE)) - 69.f) / 12.f;
        const float glide = p[S_GLIDE];
        if (glide < 0.001f || lastNote < 0) v.pitch = v.target; else if (! (legato || (wasActive && I (S_VOICEMODE) != 0))) v.pitch = lastPitch;
        lastPitch = v.target; lastNote = note;
        if (legato) { v.vel = vel; refresh (v); return; }
        v.vel = vel; v.rnd = rng.bi(); v.panRnd = rng.bi(); v.lfoTime = 0; v.drift = rng.bi(); v.driftTarget = rng.bi();
        const bool sync = p[S_OSCSYNC] > .5f;
        for (int u = 0; u < kMaxUni; ++u) for (int o = 0; o < kOps; ++o)
        {
            if (sync && ! wasActive) v.phase[u][o] = u == 0 ? 0u : (uint32_t) (rng.next()) >> 2;
            else if (! sync && ! wasActive) v.phase[u][o] = rng.next();
            if (! wasActive) v.out[u][o] = v.prev[u][o] = 0;
        }
        if (p[S_LFO_SYNC] > .5f) lfoPh = 0;
        if (! wasActive) { v.fl.reset(); v.fr.reset(); v.filt.v = 0; }
        refresh (v);
        for (auto& e : v.env) e.start (! wasActive);
        v.filt.on();
        v.pitchLevelNow = dxt::pitchLevel (I (S_PL4)); v.pStage = 0;
    }
    /** Re-reads the patch for a sounding voice, so edits are heard while a note is held. */
    void refresh (Voice& v)
    {
        const int n = std::clamp (v.note + I (S_TRANSPOSE), 0, 127); const int car = I (S_CARRIERS);
        for (int o = 0; o < kOps; ++o)
        {
            int r[4], l[4];
            for (int i = 0; i < 4; ++i) { r[i] = I (op (o, O_R1 + i)); l[i] = I (op (o, O_L1 + i)); }
            int out = p[op (o, O_ON)] > .5f ? dxt::scaleOut (I (op (o, O_LEVEL))) : -200;
            out += dxt::keyScale (n, I (op (o, O_BP)), I (op (o, O_LD)), I (op (o, O_RD)), I (op (o, O_LC)), I (op (o, O_RC)));
            out = std::min (127, out) << 5;
            out = std::max (0, out + dxt::velocity (v.vel, I (op (o, O_VEL))));
            v.env[o].set (r, l, out, dxt::rateScale (n, I (op (o, O_RS))), ((car >> o) & 1) ? p[S_BLOOM] : p[S_BLOOM] * 0.6f);
        }
    }
    void updateOrder()   // modulators before the operators they modulate; loops fall back to a one-sample delay
    {
        uint32_t k = 2166136261u; for (int o = 0; o < 8; ++o) k = (k ^ (uint32_t) I (S_MOD1 + o)) * 16777619u;
        if (k == routeKey) return; routeKey = k;
        int done = 0, n = 0;
        while (n < 8)
        {
            int pick = -1;
            for (int o = 7; o >= 0 && pick < 0; --o) if (! ((done >> o) & 1) && (I (S_MOD1 + o) & ~(1 << o) & ~done) == 0) pick = o;
            if (pick < 0) for (int o = 7; o >= 0 && pick < 0; --o) if (! ((done >> o) & 1)) pick = o;
            order[n++] = pick; done |= 1 << pick;
        }
    }

    // ---- arpeggiator (same behavior as Virtual Neon's, plus a level per step and swing)
    Held held[32]; int heldCount = 0, physDown = 0; int arpPlaying[32]; int arpNotes = 0; double arpPos = 0; long lastStep = -1; long patIdx = 0;
    double gateLeft = 0; std::atomic<int> arpLed { -1 }; bool arpWas = false, latchWas = false;

    void arpNoteOn (int note, int vel)
    {
        if (p[S_ARP_LATCH] > .5f && physDown == 0) heldCount = 0;
        ++physDown;
        for (int i = 0; i < heldCount; ++i) if (held[i].note == note) { held[i].vel = vel; return; }
        if (heldCount == 0) { arpRestart = true; patIdx = 0; }
        if (heldCount < 32) held[heldCount++] = { note, vel };
    }
    void arpNoteOff (int note)
    {
        physDown = std::max (0, physDown - 1);
        if (p[S_ARP_LATCH] > .5f) return;
        for (int i = 0; i < heldCount; ++i) if (held[i].note == note) { std::copy (held + i + 1, held + heldCount, held + i); --heldCount; break; }
    }
    void arpRelease() { for (int i = 0; i < arpNotes; ++i) stopNote (arpPlaying[i]); arpNotes = 0; }
    bool arpRestart = false;
    void syncArpSwitch()   // the arp was switched on or off: start clean
    {
        const bool on = p[S_ARP_ON] > .5f;
        if (on == arpWas) return;
        arpRelease(); heldCount = physDown = monoCount = 0; arpWas = on;
        for (auto& v : voices) if (v.active && v.gate) v.releaseAll();
    }

    void arpTick (double bpm, double ppq)
    {
        const bool on = p[S_ARP_ON] > .5f, latch = p[S_ARP_LATCH] > .5f;
        syncArpSwitch();
        if (latchWas && ! latch && physDown == 0) heldCount = 0;
        latchWas = latch;
        if (! on) { arpLed.store (-1, std::memory_order_relaxed); return; }
        static const double beats[6] = { 1.0 / 6, 0.25, 1.0 / 3, 0.5, 2.0 / 3, 1.0 };
        const double len = beats[std::clamp (I (S_ARP_RATE), 0, 5)], dBeats = kTick * bpm / 60.0 / sr;
        if (arpNotes > 0) { gateLeft -= dBeats; if (gateLeft <= 0) arpRelease(); }
        if (heldCount == 0) { arpLed.store (-1, std::memory_order_relaxed); lastStep = -1; arpPos = 0; if (arpNotes > 0) arpRelease(); return; }
        double pos;
        if (ppq >= 0) pos = ppq / len;
        else { if (arpRestart) { arpPos = 0; lastStep = -1; } pos = arpPos; arpPos += dBeats / len; }
        arpRestart = false;
        long step = (long) std::floor (pos + 1e-9);
        const double frac = pos - (double) step, swing = (step & 1) ? p[S_ARP_SWING] * 0.5 : 0.0;
        if (step == lastStep || frac < swing) return;
        lastStep = step;
        const int n = std::clamp (I (S_ARP_LEN), 1, 16), s = (int) (((step % n) + n) % n);
        arpLed.store (s, std::memory_order_relaxed);
        const float amt = p[S_ARP_S1 + s];
        const long idx = patIdx++;
        arpRelease();
        if (amt < 0.02f) return;
        Held sorted[32]; std::copy (held, held + heldCount, sorted);
        std::sort (sorted, sorted + heldCount, [] (const Held& a, const Held& b) { return a.note < b.note; });
        const int range = std::clamp (I (S_ARP_RANGE), 1, 4), total = heldCount * range;
        auto at = [&] (long i, int& note, int& vel) { const auto& h = sorted[i % heldCount]; note = h.note + 12 * (int) (i / heldCount); vel = h.vel; };
        auto fire = [&] (long i) { int nn, vv; at (i, nn, vv); if (nn > 127) return; playNote (nn, std::clamp ((int) (vv * (0.25f + 0.95f * amt)), 1, 127)); if (arpNotes < 32) arpPlaying[arpNotes++] = nn; };
        switch (I (S_ARP_TYPE))
        {
            case 0: fire (idx % total); break;
            case 1: fire (total - 1 - idx % total); break;
            case 2: { const long cyc = std::max (1, 2 * total - 2); const long k = idx % cyc; fire (k < total ? k : cyc - k); break; }          // up-down, ends once
            case 3: { const long cyc = 2 * total; const long k = idx % cyc; fire (k < total ? k : cyc - 1 - k); break; }                          // up-down, ends twice
            case 4: fire ((long) (rng.next() % (uint32_t) total)); break;
            default: for (int i = 0; i < heldCount; ++i) fire (i + heldCount * (idx % range)); break;                                            // whole chord
        }
        gateLeft = len * p[S_ARP_GATE] * (1.0 - swing);
        if (p[S_ARP_GATE] > .985f) gateLeft = len * 1.02;
    }

    // ---- one control tick: 16 output samples
    void tick (double bpm, double ppq)
    {
        const float dt = (float) (kTick / sr);
        arpTick (bpm, ppq);
        // LFOs
        float lfo1RateMod = 0;
        for (int m = 0; m < kMatrixSlots; ++m) if (I (S_MATRIX + m * 3 + 1) == 8) lfo1RateMod += sourceGlobal (I (S_MATRIX + m * 3)) * p[S_MATRIX + m * 3 + 2];
        lfoPh += dt * dxt::lfoHz (I (S_LFO_RATE)) * exp2fast (lfo1RateMod * 3.f);
        if (lfoPh >= 1.f) { lfoPh -= std::floor (lfoPh); lfoHeld = rng.bi(); }
        lfo2Ph += dt * p[S_LFO2_RATE];
        if (lfo2Ph >= 1.f) { lfo2Ph -= std::floor (lfo2Ph); lfo2Held = rng.bi(); }
        lfo1Out = lfoShape (I (S_LFO_WAVE), lfoPh, lfoHeld); lfo2Out = lfoShape (I (S_LFO2_WAVE), lfo2Ph, lfo2Held);

        const int os = hq ? 2 : 1, ns = kTick * os;
        float osL[kTick * 2] {}, osR[kTick * 2] {};
        updateOrder();
        float meter[kOps] {};
        for (auto& v : voices) if (v.active) voiceTick (v, osL, osR, ns, dt, (float) (sr * os), meter);
        for (int o = 0; o < kOps; ++o) opMeter[o] = std::max (meter[o], opMeter[o] * 0.985f);
        for (int i = 0; i < kTick; ++i)
        {
            bufL[i] = hq ? decL.process (osL[2 * i], osL[2 * i + 1]) : osL[i];
            bufR[i] = hq ? decR.process (osR[2 * i], osR[2 * i + 1]) : osR[i];
        }
    }
    float sourceGlobal (int s) const { switch (s) { case 1: return lfo1Out; case 2: return lfo2Out; case 6: return wheel; case 7: return pressure; default: return 0; } }

    void voiceTick (Voice& v, float* L, float* R, int n, float dt, float rate, float* meter)
    {
        refresh (v);
        const float fe = v.filt.tick (dt, p[S_FA], p[S_FD], p[S_FS], p[S_FR]);
        // pitch envelope
        {
            const float tgt = dxt::pitchLevel (I (S_PL1 + v.pStage)), step = dxt::pitchRate (I (S_PR1 + v.pStage)) * dt;
            if (std::abs (tgt - v.pitchLevelNow) <= step) { v.pitchLevelNow = tgt; if (v.pStage < 2) ++v.pStage; }
            else v.pitchLevelNow += tgt > v.pitchLevelNow ? step : -step;
        }
        // LFO 1 fades in per voice
        v.lfoTime += dt;
        const float dly = p[S_LFO_DELAY] / 99.f, dSec = dly * dly * 4.f, lfoAmt = dly <= 0 ? 1.f : clampf ((v.lfoTime - dSec * 0.6f) / (dSec * 0.6f + 0.001f), 0.f, 1.f);
        const float lfo1 = lfo1Out * lfoAmt;

        // modulation matrix
        float mod[12] {};
        for (int m = 0; m < kMatrixSlots; ++m)
        {
            const int src = I (S_MATRIX + m * 3), dst = I (S_MATRIX + m * 3 + 1);
            if (src == 0 || dst == 0) continue;
            float s = 0;
            switch (src) { case 1: s = lfo1; break; case 3: s = fe; break; case 4: s = (float) v.vel / 127.f; break; case 5: s = ((float) v.note - 60.f) / 36.f; break;
                           case 8: s = v.rnd; break; case 9: s = v.pitchLevelNow * 0.5f; break; default: s = sourceGlobal (src); }
            mod[dst] += s * p[S_MATRIX + m * 3 + 2];
        }
        // slow drift
        if (--v.driftCount <= 0) { v.driftTarget = rng.bi(); v.driftCount = 400 + (int) (rng.next() % 900u); }
        v.drift += (v.driftTarget - v.drift) * dt * 1.2f;

        const float glide = p[S_GLIDE];
        if (glide < 0.001f) v.pitch = v.target; else v.pitch += (v.target - v.pitch) * (1.f - std::exp (-dt * 4.f / glide));

        const float pmd = (float) ((I (S_LFO_PMD) * 165) >> 6) / 256.f * dxt::pitchSens()[std::clamp (I (S_LFO_PMS), 0, 7)];
        const float oct = v.pitch + tuneOct + bend * p[S_BEND] / 12.f + v.pitchLevelNow + lfo1 * pmd + mod[1] * std::abs (mod[1]) * 2.f + v.drift * p[S_DRIFT] * (9.f / 1200.f);

        // operator frequencies and gains
        const int car = I (S_CARRIERS), uni = std::clamp (I (S_UNISON), 1, kMaxUni);
        const float amd = (float) I (S_LFO_AMD) / 99.f * lfoAmt * (0.5f - 0.5f * lfo1Out);
        float inc[kMaxUni][kOps], g0[kOps], dg[kOps], panL[kMaxUni][kOps], panR[kMaxUni][kOps];
        const float timbre = p[S_TIMBRE] * 1.8f + mod[2] * 2.5f;
        float loud = 0; bool done = true; int nc = 0;
        const float detAmt = clampf (p[S_UNIDETUNE] + mod[11] * 0.5f, 0.f, 1.5f), cents = detAmt * detAmt * 30.f + detAmt * 8.f;
        for (int o = 0; o < kOps; ++o)
        {
            float lv = v.env[o].tick (dt);
            const bool c = (car >> o) & 1;
            if (c) { ++nc; loud = std::max (loud, v.env[o].level); if (! v.env[o].finished()) done = false; }
            else lv += timbre;
            lv += ((o & 1) ? mod[10] : mod[9]) * 4.f;
            lv -= amd * dxt::ampSens()[std::clamp (I (op (o, O_AMS)), 0, 3)] * 8.f;
            const float g = lv <= 0.12f || p[op (o, O_LEVEL)] < 0.5f || p[op (o, O_ON)] < .5f ? 0.f : exp2fast (std::min (lv, 15.4f) - 14.f);
            g0[o] = v.gain[o]; dg[o] = (g - v.gain[o]) / (float) n; v.gain[o] = g; meter[o] = std::max (meter[o], g * 0.5f);
            const int det = I (op (o, O_DETUNE)), crs = I (op (o, O_COARSE)), fine = I (op (o, O_FINE));
            float f, fo;
            if (p[op (o, O_FIXED)] > .5f) { f = std::pow (10.f, (float) (crs & 3) + (float) fine * 0.01f) * (1.f + (float) det * 0.0006f); fo = 0; }
            else { fo = oct + (float) det * (12606.f / 16777216.f); f = 440.f * dxt::ratio (crs, fine); }
            for (int u = 0; u < uni; ++u)
            {
                const float pos = uni == 1 ? 0.f : (float) u / (float) (uni - 1) * 2.f - 1.f;
                const float hz = f * (p[op (o, O_FIXED)] > .5f ? 1.f : exp2fast (fo + pos * cents / 1200.f));
                inc[u][o] = std::min (hz / rate, 0.49f);
                const float pan = clampf (p[op (o, O_PAN)] + pos * p[S_UNISPREAD] + mod[6] + v.panRnd * 0.08f * p[S_UNISPREAD], -1.f, 1.f);
                panL[u][o] = std::cos ((pan + 1.f) * 0.7853982f) * 1.4142f; panR[u][o] = std::sin ((pan + 1.f) * 0.7853982f) * 1.4142f;
            }
        }
        if (nc == 0) nc = 1;
        const float vol = p[S_LEVEL] * p[S_LEVEL] * 1.1f * exp2fast (mod[5] * 3.f) / std::sqrt ((float) (nc * uni));
        const float fbv = clampf (p[S_FEEDBACK] + mod[7] * 5.f, 0.f, 7.6f), fb = fbv < 0.02f ? 0.f : exp2fast (fbv - 9.f);
        const int fs = std::clamp (I (S_FBSRC), 0, 7), fd = std::clamp (I (S_FBDST), 0, 7);

        const float* tab[kOps]; int mods[kOps][8], nm[kOps];
        for (int o = 0; o < kOps; ++o)
        {
            tab[o] = waves().t[std::clamp (I (op (o, O_WAVE)), 0, 7)]; nm[o] = 0;
            const int m = I (S_MOD1 + o); for (int j = 0; j < 8; ++j) if ((m >> j) & 1 && (v.gain[j] > 0 || g0[j] > 0)) mods[o][nm[o]++] = j;
        }
        // operators that can be heard at all this tick
        int live[kOps], nl = 0;
        for (int k = 0; k < kOps; ++k) if (const int o = order[k]; v.gain[o] > 0 || g0[o] > 0) live[nl++] = o;

        const bool filtOn = p[S_FILT_ON] > .5f; const int ftype = std::clamp (I (S_FILT_TYPE), 0, 5);
        float fg = 0, res = 0, drv = 1;
        if (filtOn)
        {
            const float velo = 1.f - p[S_FVEL] * (1.f - (float) v.vel / 127.f);
            const float c = std::log2 (p[S_CUTOFF]) + (p[S_FENV] * fe * velo) * 7.f + p[S_FKEY] * ((float) v.note - 60.f) / 12.f + mod[3] * 5.f - (1.f - velo) * 1.5f;
            const float hz = clampf (exp2fast (clampf (c, 4.f, 14.5f)), 16.f, rate * 0.42f);
            fg = std::tan (3.14159265f * hz / rate); res = clampf (p[S_RESO] + mod[4], 0.f, 1.f); drv = 1.f + p[S_FDRIVE] * p[S_FDRIVE] * 9.f;
        }
        const float invN = 1.f / 1.f; (void) invN;
        for (int i = 0; i < n; ++i)
        {
            float l = 0, r = 0;
            for (int u = 0; u < uni; ++u)
            {
                float* out = v.out[u]; float* prev = v.prev[u];
                for (int k = 0; k < nl; ++k)
                {
                    const int o = live[k];
                    float m = 0;
                    for (int j = 0; j < nm[o]; ++j) m += out[mods[o][j]];
                    if (o == fd && fb > 0) m += (out[fs] + prev[fs]) * fb;
                    const float g = g0[o] + dg[o] * (float) i;
                    const float y = lookup (tab[o], v.phase[u][o] + toPhase (m)) * g;
                    v.phase[u][o] += toPhase (inc[u][o]);
                    prev[o] = out[o]; out[o] = y;
                    if ((car >> o) & 1) { l += y * panL[u][o]; r += y * panR[u][o]; }
                }
            }
            l *= vol; r *= vol;
            if (filtOn) { l = v.fl.process (l, ftype, fg, res, drv); r = v.fr.process (r, ftype, fg, res, drv); }
            L[i] += l * v.fade; R[i] += r * v.fade;
        }
        for (int o = 0; o < kOps; ++o) if (v.gain[o] <= 0) for (int u = 0; u < uni; ++u) v.out[u][o] = v.prev[u][o] = 0;
        // end of the voice: quiet after release, or a patch whose last level isn't zero (fades out over a few seconds)
        if (! v.gate) { if (done && loud > 2.5f) v.fade *= std::exp (-dt * 1.5f); if ((done && loud <= 2.5f) || loud < 2.f || v.fade < 0.001f) { v.active = false; v.envZero(); } }
    }
};
} // namespace mz
