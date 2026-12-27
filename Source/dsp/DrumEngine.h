// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Sixteen FM drum pads. Every pad has the same thirteen controls and can run any of eleven models, so a voice made on
// one pad works on any other.
#pragma once
#include "Effects.h"

namespace mz
{
class DrumPad
{
public:
    enum { Kick, Snare, Clap, Hat, Cymbal, Tom, Block, Bell, Shaker, Zap, Glass };
    void prepare (double rate, uint32_t seed) { sr = (float) rate; rng.s = seed * 2654435761u + 77u; on = false; amp = 0; }
    void trigger (const float* q, float velocity, float noteOffset)
    {
        vel = velocity; off = noteOffset; t = 0; on = true; choke = 1; chokeRate = 0; declick = amp > 0.001f ? last : 0;
        for (auto& o : ph) o = 0; model = std::clamp ((int) std::lround (q[D_MODEL]), 0, 10);
        if (model == Hat || model == Cymbal) for (auto& o : ph) o = rng.next();
        fb = 0; for (auto& f : nf) f.reset(); jitter = 1.f + rng.bi() * .004f; grainAmp = 0; grainCount = 0;
    }
    void chokeNow() { chokeRate = 1.f / (sr * .012f); }
    bool playing() const { return on; }
    float level() const { return amp; }

    void render (const float* q, float* out, int n)
    {
        if (! on) return;
        const float dec = std::max (.008f, q[D_DECAY]), semis = q[D_TUNE] + off, pm = exp2fast (semis / 12.f) * jitter;
        const float sweep = q[D_SWEEP], st = q[D_STIME], fm = q[D_FM], ratio = q[D_RATIO], noise = q[D_NOISE], tone = q[D_TONE];
        const float drive = 1.f + q[D_DRIVE] * q[D_DRIVE] * 14.f, dn = 1.f / std::pow (drive, .62f), dt = 1.f / sr;
        const float vAmp = .25f + .75f * vel * vel, vFm = .55f + .45f * vel, k = 6.9f / dec;
        const float* sine = waves().t[0];
        const float brightHz = 700.f * std::pow (22.f, tone), nG = std::tan (3.14159f * std::min (brightHz, sr * .42f) / sr);
        auto osc = [&] (int i, float hz, float mod) { const float y = lookup (sine, ph[i] + toPhase (mod)); ph[i] += toPhase (std::min (hz / sr, .49f)); return y; };
        for (int i = 0; i < n; ++i, t += dt)
        {
            float y = 0; const float e = std::exp (-k * t);
            const float sw = std::exp (-t / st), white = rng.bi();
            switch (model)
            {
                case Kick:
                {
                    const float f = 48.f * pm * (1.f + sweep * sweep * 11.f * sw + sweep * .5f * std::exp (-t * 9.f));
                    const float m = osc (1, f * ratio, 0) * fm * 1.1f * vFm * std::exp (-t * (10.f + 20.f * (1.f - tone)));
                    y = osc (0, f, m + fb * .05f) * std::min (1.f, t * 900.f); fb = y;
                    const float body = std::exp (-std::max (0.f, t - dec * .16f) * k * 1.15f);   // a short hold, then the tail
                    y *= body;
                    y += (nf[0].process (white, 3, nG, .35f, 1.f) * noise * .9f + osc (2, 1800.f * (1 + tone), white * .1f) * noise * .35f) * std::exp (-t * 260.f);
                    break;
                }
                case Snare:
                {
                    const float f = 178.f * pm * (1.f + sweep * 1.6f * sw);
                    const float m = osc (2, f * ratio * 1.47f, 0) * fm * .7f * vFm * std::exp (-t * 28.f);
                    const float body = (osc (0, f, m) + .62f * osc (1, f * 1.83f, m * .7f)) * std::exp (-t * std::max (9.f, k * 1.25f));
                    const float wire = osc (3, 3300.f * (1 + tone), white * 1.7f) * .55f + white * .75f;
                    y = body * (1.05f - noise * .55f) * .8f + nf[0].process (nf[1].process (wire, 4, std::tan (3.14159f * 900.f / sr), .1f, 1.f), 2, nG * 1.4f, .2f, 1.f) * noise * 1.25f * (std::exp (-k * t) * .8f + .4f * std::exp (-t * 70.f));
                    break;
                }
                case Clap:
                {
                    const float gap = .0075f + st * .11f; float env = 0;
                    for (int h = 0; h < 4; ++h) { const float u = t - gap * (float) h; if (u >= 0) env = std::max (env, (h == 3 ? std::exp (-k * u) : std::exp (-u * (190.f + 160.f * (1.f - sweep)))) * (h == 3 ? 1.f : .85f)); }
                    const float c = osc (0, 1150.f * pm * ratio, white * (.4f + fm * 2.f));
                    y = nf[0].process (nf[1].process (white * (.35f + noise) + c * .7f, 3, std::tan (3.14159f * clampf (1100.f * pm, 200.f, sr * .4f) / sr), .32f, 1.f) * 1.7f, 2, nG * 1.5f, .1f, 1.f) * env * 1.5f;
                    break;
                }
                case Hat: case Cymbal:
                {
                    static const float r[6] = { 1.f, 1.342f, 1.231f, 1.664f, 1.982f, 2.727f };
                    const bool cy = model == Cymbal; const float b = (cy ? 318.f : 412.f) * pm; float s = 0;
                    const float idx = (.15f + fm * 1.5f) * vFm * (cy ? .55f + .45f * sw : 1.f);
                    for (int p = 0; p < 6; ++p) { const float m = osc (p + 6, b * r[p] * ratio * 1.379f, 0) * idx; s += osc (p, b * r[p] * (cy ? 2.7f : 3.3f), m) * (p & 1 ? .8f : 1.f); }
                    s = s * .3f * (1.f - noise * .6f) + white * noise * .8f;
                    const float hp = clampf ((cy ? 2300.f : 5200.f) * exp2fast ((tone - .5f) * 2.2f), 300.f, sr * .4f);
                    s = nf[0].process (nf[1].process (s, 4, std::tan (3.14159f * hp / sr), .25f, 1.f), 4, std::tan (3.14159f * hp * .7f / sr), .1f, 1.f);
                    y = s * (cy ? (.72f * e + .28f * std::exp (-t * 14.f) + sweep * .5f * std::exp (-t * 60.f)) : (e * (1.f - sweep * .4f) + sweep * .7f * std::exp (-t * 120.f))) * 1.9f;
                    break;
                }
                case Tom:
                {
                    const float f = 118.f * pm * (1.f + sweep * 1.5f * sw + sweep * .12f * std::exp (-t * 6.f));
                    const float m = osc (1, f * ratio, 0) * fm * .85f * vFm * std::exp (-t * (7.f + k * .8f));
                    y = osc (0, f, m) * e * std::min (1.f, t * 1500.f) + nf[0].process (white, 2, nG, .2f, 1.f) * noise * .55f * std::exp (-t * 55.f);
                    break;
                }
                case Block:
                {
                    const float f = 830.f * pm * (1.f + sweep * .8f * sw); const float m = osc (1, f * ratio * 1.41f, 0) * fm * .9f * vFm * std::exp (-t * 90.f);
                    y = (osc (0, f, m) + .5f * osc (2, f * 1.507f, m * .5f)) * .75f * e + nf[0].process (white, 3, nG, .3f, 1.f) * noise * .8f * std::exp (-t * 220.f);
                    y = y * (.5f + tone * .8f); break;
                }
                case Bell:
                {
                    const float f = 545.f * pm * (1.f + sweep * .4f * sw); const float m = osc (2, f * ratio * 1.414f, 0) * fm * .8f * vFm * (.3f + .7f * std::exp (-t * k * .7f));
                    y = (osc (0, f, m) + .8f * osc (1, f * 1.481f, m * .8f)) * .62f * (e * .75f + .35f * std::exp (-t * 45.f)); y = nf[0].process (y + white * noise * .25f * std::exp (-t * 90.f), 4, std::tan (3.14159f * (180.f + tone * 900.f) / sr), .1f, 1.f);
                    break;
                }
                case Shaker:
                {
                    if (--grainCount <= 0) { grainCount = 1 + (int) ((float) (rng.next() % 256u) * sr / 48000.f * (.05f + (1.f - fm) * .9f)); grainAmp = rng.uni(); }
                    grainAmp *= 1.f - 900.f / sr; const float atk = std::min (1.f, t / (.001f + st * .5f));
                    const float s = white * (noise * .8f + grainAmp * 1.6f) + osc (0, 6100.f * pm * ratio * .7f, white) * fm * .3f;
                    y = nf[0].process (nf[1].process (s, 3, std::tan (3.14159f * clampf (5200.f * pm * exp2fast ((tone - .5f) * 1.6f), 400.f, sr * .4f) / sr), .35f, 1.f), 4, std::tan (3.14159f * 2200.f / sr), .1f, 1.f) * e * atk * 2.6f;
                    break;
                }
                case Zap:
                {
                    const float f = 160.f * pm * (1.f + sweep * sweep * 34.f * std::exp (-t / (st * 1.4f)));
                    const float m = (osc (1, f * ratio, fb * .4f)) * fm * 2.2f * vFm * (.25f + .75f * e); y = osc (0, f, m); fb = y; y = (y + white * noise * .4f) * e;
                    y = nf[0].process (y, 2, nG * 1.6f, .1f, 1.f); break;
                }
                default:   // Glass
                {
                    const float f = 1046.5f * pm; const float m = osc (3, f * ratio * 3.53f, 0) * fm * .55f * vFm * std::exp (-t * 12.f);
                    y = (osc (0, f, m) * e + .5f * osc (1, f * 2.756f * (1.f + sweep * .06f), m) * std::exp (-t * k * 1.7f) + .3f * osc (2, f * 5.404f, m * .4f) * std::exp (-t * k * 2.8f)) * .62f + white * noise * .3f * std::exp (-t * 160.f);
                    y *= .6f + tone * .6f;
                }
            }
            y = fastTanh (y * drive) * dn * vAmp;
            if (declick != 0) { declick *= 1.f - 400.f / sr; y += declick; if (std::abs (declick) < 1e-4f) declick = 0; }
            if (chokeRate > 0) { choke -= chokeRate; if (choke <= 0) { on = false; amp = 0; return; } y *= choke; }
            last = y; out[i] += y;
            amp = std::max (std::abs (y), amp * (1.f - 60.f / sr));
        }
        if (t > dec * 2.2f + .25f && amp < .0004f) { on = false; amp = 0; }
    }
private:
    float sr = 96000, vel = 1, off = 0, t = 0, fb = 0, amp = 0, last = 0, declick = 0, choke = 1, chokeRate = 0, jitter = 1, grainAmp = 0; int grainCount = 0, model = 0; bool on = false;
    uint32_t ph[12] {}; AnalogFilter nf[2]; Rng rng;
};

class DrumEngine
{
public:
    void prepare (double rate, const float* params) { sr = rate; p = params; for (int i = 0; i < kPads; ++i) pads[i].prepare (rate * 2, (uint32_t) i + 1); fill = 0; for (auto& d : dec) d.reset(); }
    void reset() { for (int i = 0; i < kPads; ++i) pads[i].prepare (sr * 2, (uint32_t) i + 1); }
    void trigger (int i, float vel, float semis = 0)
    {
        if (i < 0 || i >= kPads) return;
        if (i == 4) pads[5].chokeNow();   // closed hat stops the open one
        pads[i].trigger (p + pad (i, 0), vel, semis);
    }
    void render (float* L, float* R, float* sL, float* sR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (fill == 0) { tick(); fill = N; }
            const int k = N - fill--; L[i] += o[0][k]; R[i] += o[1][k]; sL[i] += o[2][k]; sR[i] += o[3][k];
        }
    }
    /** GM drum notes. Several notes share a pad; the extra ones are tuned so tom runs and congas keep their shape. */
    static void gmOffset (int note, float& semis)
    {
        switch (note) { case 35: semis = -1; break; case 41: semis = -3; break; case 45: semis = -2; break; case 47: semis = 1; break; case 48: semis = -1; break; case 50: semis = 2; break;
                        case 60: semis = 7; break; case 61: semis = 3; break; case 62: semis = 1; break; case 64: semis = -4; break; case 65: semis = 5; break; case 66: semis = -2; break;
                        case 57: semis = 1; break; case 55: semis = 5; break; case 52: semis = -4; break; case 59: semis = 1; break; case 53: semis = 6; break; case 67: semis = 7; break; case 68: semis = 2; break;
                        case 76: semis = 2; break; case 77: semis = -3; break; case 54: semis = 3; break; case 69: semis = 1; break; default: semis = 0; }
    }
private:
    static constexpr int N = 16;
    void tick()
    {
        float s[4][N * 2] {}, m[N * 2]; const float master = p[kDrumLevel] * p[kDrumLevel] * 2.2f;
        for (int i = 0; i < kPads; ++i)
        {
            if (! pads[i].playing()) continue;
            std::fill (m, m + N * 2, 0.f); const float* q = p + pad (i, 0); pads[i].render (q, m, N * 2);
            const float g = q[D_LEVEL] * q[D_LEVEL] * master, a = (q[D_PAN] + 1.f) * .7853982f, l = std::cos (a) * 1.4142f * g, r = std::sin (a) * 1.4142f * g, se = q[D_SEND];
            for (int k = 0; k < N * 2; ++k) { s[0][k] += m[k] * l; s[1][k] += m[k] * r; s[2][k] += m[k] * l * se; s[3][k] += m[k] * r * se; }
        }
        for (int c = 0; c < 4; ++c) for (int k = 0; k < N; ++k) o[c][k] = dec[c].process (s[c][2 * k], s[c][2 * k + 1]);
    }
    double sr = 48000; const float* p = nullptr; DrumPad pads[kPads]; Decimator dec[4]; float o[4][N] {}; int fill = 0;
};
} // namespace mz
