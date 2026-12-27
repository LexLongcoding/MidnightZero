// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The effects: EQ, vintage DAC, chorus / ensemble / flanger, phaser, delay and a modulated shimmer reverb.
#pragma once
#include "FmEngine.h"

namespace mz
{
struct DelayLine
{
    std::vector<float> b; int w = 0, mask = 0;
    void prepare (int n) { int s = 1; while (s < n + 4) s <<= 1; b.assign ((size_t) s, 0.f); mask = s - 1; w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.f); }
    void push (float v) { b[(size_t) w] = v; w = (w + 1) & mask; }
    float at (int d) const { return b[(size_t) ((w - 1 - d) & mask)]; }
    float read (float d) const
    {
        const int i = (int) d; const float f = d - (float) i;
        const float a = at (i - 1 < 0 ? 0 : i - 1), x = at (i), y = at (i + 1), z = at (i + 2);   // cubic
        const float c1 = 0.5f * (y - a), c2 = a - 2.5f * x + 2.f * y - 0.5f * z, c3 = 0.5f * (z - a) + 1.5f * (x - y);
        return ((c3 * f + c2) * f + c1) * f + x;
    }
};
struct OnePole { float z = 0; float lp (float x, float a) { z += a * (x - z); return z; } float hp (float x, float a) { z += a * (x - z); return x - z; } };
inline float poleFor (float hz, float sr) { return 1.f - std::exp (-6.2831853f * std::min (hz, sr * 0.45f) / sr); }

class Reverb
{
public:
    void prepare (double rate)
    {
        sr = (float) rate; const float k = sr / 48000.f;
        static const int len[8] = { 1931, 2213, 2539, 2861, 3253, 3709, 4229, 4817 };
        static const int ap[2][4] = { { 211, 337, 523, 797 }, { 229, 359, 547, 829 } };
        for (int i = 0; i < 8; ++i) { base[i] = (float) len[i] * k; line[i].prepare ((int) (base[i] * 2.f) + 400); phase[i] = (float) i / 8.f; }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i) { apLen[c][i] = (int) ((float) ap[c][i] * k); diff[c][i].prepare (apLen[c][i] + 8); }
        pre[0].prepare ((int) (sr * 0.12f)); pre[1].prepare ((int) (sr * 0.12f)); shift.prepare ((int) (sr * 0.2f)); size = 1;
    }
    void clear() { for (auto& l : line) l.clear(); for (auto& c : diff) for (auto& d : c) d.clear(); pre[0].clear(); pre[1].clear(); shift.clear(); for (auto& d : damp) d.z = 0; for (auto& d : low) d.z = 0; }
    void set (const float* f)
    {
        sizeT = 0.45f + f[F_RV_SIZE] * 1.45f; shimmer = f[F_RV_SHIMMER]; motion = f[F_RV_MOD];
        const float dec = f[F_RV_DECAY];
        for (int i = 0; i < 8; ++i) fb[i] = std::pow (10.f, -3.f * base[i] * sizeT / sr / dec);
        da = poleFor (900.f * std::pow (18.f, 1.f - f[F_RV_DAMP]), sr); la = poleFor (95.f, sr); preD = sr * (0.008f + f[F_RV_SIZE] * 0.03f);
    }
    void process (float inL, float inR, float& oL, float& oR)
    {
        size += (sizeT - size) * 0.0002f;
        pre[0].push (inL); pre[1].push (inR);
        float x[2] = { pre[0].read (preD), pre[1].read (preD * 1.07f) };
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i)
        { auto& d = diff[c][i]; const float z = d.at (apLen[c][i] - 1), g = 0.62f, v = x[c] - g * z; d.push (v); x[c] = z + g * v; }
        // octave-up grains, fed back softly: the shimmer
        float sh = 0;
        if (shimmer > 0.001f)
        {
            const float win = sr * 0.085f; grain += 1.f / win; if (grain >= 1.f) grain -= 1.f;
            for (int k = 0; k < 2; ++k) { float g = grain + 0.5f * (float) k; if (g >= 1.f) g -= 1.f; const float w = std::sin (3.14159265f * g); sh += shift.read ((1.f - g) * win + 2.f) * w * w; }
            sh = shLp.lp (shHp.hp (sh, la * 3.f), 0.45f);
        }
        float y[8], sum = 0;
        for (int i = 0; i < 8; ++i)
        {
            phase[i] += (0.11f + 0.067f * (float) i) / sr; if (phase[i] >= 1.f) phase[i] -= 1.f;
            const float m = (phase[i] < .5f ? 4.f * phase[i] - 1.f : 3.f - 4.f * phase[i]); const float s = m * (1.5f - 0.5f * m * m);
            y[i] = line[i].read (std::max (4.f, base[i] * size + s * motion * sr * 0.0011f + 20.f));
            y[i] = damp[i].lp (y[i], da); y[i] = low[i].hp (y[i], la * 0.35f); sum += y[i];
        }
        sum *= 0.25f;   // Householder mixing
        shift.push ((y[0] + y[3] + y[5] - y[6]) * 0.5f);
        for (int i = 0; i < 8; ++i)
        {
            const float in = ((i & 1) ? x[1] : x[0]) * ((i & 2) ? -0.35f : 0.35f);
            line[i].push (fastTanhSoft (in + (y[i] - sum) * fb[i] + sh * shimmer * ((i & 1) ? 0.30f : -0.30f)));
        }
        oL = (y[0] - y[2] + y[4] - y[6] + 0.4f * (y[1] - y[5])) * 0.62f; oR = (y[1] - y[3] + y[5] - y[7] + 0.4f * (y[2] - y[4])) * 0.62f;
    }
private:
    static float fastTanhSoft (float x) { return std::abs (x) < 0.8f ? x : (x > 0 ? 0.8f + 0.8f * fastTanh ((x - 0.8f) / 0.8f) : -0.8f + 0.8f * fastTanh ((x + 0.8f) / 0.8f)); }
    float sr = 48000, base[8] {}, phase[8] {}, fb[8] {}, size = 1, sizeT = 1, da = .3f, la = .01f, preD = 500, shimmer = 0, motion = 0, grain = 0;
    DelayLine line[8], diff[2][4], pre[2], shift; int apLen[2][4] {}; OnePole damp[8], low[8], shLp, shHp;
};

/** One effects rack. dry: what is heard directly; send: what feeds the delay and reverb. */
class FxRack
{
public:
    void prepare (double rate)
    {
        sr = (float) rate; rv.prepare (rate);
        for (auto& c : ch) c.prepare ((int) (sr * 0.06f)); for (auto& d : dl) d.prepare ((int) (sr * 2.3f)); clear();
    }
    void clear() { rv.clear(); for (auto& c : ch) c.clear(); for (auto& d : dl) d.clear(); for (auto& c : ap) for (auto& v : c) v = 0; fbk[0] = fbk[1] = phf[0] = phf[1] = 0; rvOn = dlOn = 0; }
    void process (float* L, float* R, float* sL, float* sR, int n, const float* f, double bpm)
    {
        rv.set (f);
        const bool sameSend = sL == L;
        const float lowG = std::pow (10.f, f[F_LOWEQ] * 0.6f) - 1.f, highG = std::pow (10.f, f[F_HIGHEQ] * 0.6f) - 1.f, eqL = poleFor (220.f, sr), eqH = poleFor (3800.f, sr);
        const float vint = f[F_VINTAGE], vLp = poleFor (18000.f - 9500.f * vint, sr);
        const int ct = std::clamp ((int) std::lround (f[F_CH_TYPE]), 0, 2);
        const float cMix = f[F_CH_ON] > .5f ? f[F_CH_MIX] : 0.f, pMix = f[F_PH_ON] > .5f ? f[F_PH_MIX] : 0.f;
        static const double div[8] = { .25, 1. / 3, .5, .75, 2. / 3, 1, 1.5, 2 };
        const float dt = f[F_DL_SYNC] > .5f ? (float) std::min (2.2, div[std::clamp ((int) std::lround (f[F_DL_DIV]), 0, 7)] * 60.0 / bpm) : f[F_DL_TIME];
        const int dtype = std::clamp ((int) std::lround (f[F_DL_TYPE]), 0, 2);
        const float toneLp = poleFor (900.f * std::pow (15.f, f[F_DL_TONE]), sr), toneHp = poleFor (140.f, sr), da = 6.2831853f / sr;
        const float dOnT = f[F_DL_ON] > .5f ? f[F_DL_MIX] : 0.f, rOnT = f[F_RV_ON] > .5f ? f[F_RV_MIX] : 0.f;
        if (time <= 0) time = dt * sr;
        for (int i = 0; i < n; ++i)
        {
            float x[2] = { L[i], R[i] };
            for (int c = 0; c < 2; ++c)
            {
                x[c] += lowG * eq[c][0].lp (x[c], eqL); x[c] += highG * eq[c][1].hp (x[c], eqH);
                if (vint > 0.001f)   // 12-bit converter with a floating exponent, as in the first FM keyboards
                {
                    float a = std::abs (x[c]), e = a > .5f ? 1.f : a > .25f ? .5f : a > .125f ? .25f : .125f;
                    const float q = (float) (1 << (int) (11.5f - vint * 5.f)) / e, y = std::floor (x[c] * q + .5f) / q;
                    x[c] = vz[c].lp (x[c] + (y - x[c]) * std::min (1.f, vint * 2.f), vLp);
                }
            }
            if (pMix > 0 || phWet > 1e-4f)
            {
                phWet += (pMix - phWet) * .002f; php += f[F_PH_RATE] / sr; if (php >= 1.f) php -= 1.f;
                for (int c = 0; c < 2; ++c)
                {
                    const float s = .5f + .5f * std::sin (6.2831853f * (php + (float) c * .22f)), hz = 220.f * exp2fast (s * f[F_PH_DEPTH] * 4.6f), t = hz * 3.14159265f / sr, a = (t - 1.f) / (t + 1.f);
                    float y = x[c] + phf[c] * f[F_PH_FB];
                    for (int k = 0; k < 6; ++k) { const float v = a * y + ap[c][k]; ap[c][k] = y - a * v; y = v; }
                    phf[c] = fastTanh (y); x[c] = x[c] * (1.f - phWet * .5f) + y * phWet * .75f;
                }
            }
            if (cMix > 0 || chWet > 1e-4f)
            {
                chWet += (cMix - chWet) * .002f; const float rate = f[F_CH_RATE], dep = f[F_CH_DEPTH];
                chp += rate / sr; if (chp >= 1.f) chp -= 1.f; chp2 += rate * 7.3f / sr; if (chp2 >= 1.f) chp2 -= 1.f;
                const float mid = x[0], sid = x[1];
                ch[0].push (mid + (ct == 2 ? chFb[0] * .62f : 0.f)); ch[1].push (sid + (ct == 2 ? chFb[1] * .62f : 0.f));
                float w[2] = { 0, 0 };
                if (ct == 2) for (int c = 0; c < 2; ++c) { w[c] = ch[c].read (sr * (.0006f + dep * .0045f * (1.f + std::sin (6.2831853f * (chp + .25f * (float) c))))); chFb[c] = fastTanh (w[c]); w[c] *= 1.1f; }
                else
                {
                    const int nv = ct == 1 ? 3 : 2;
                    for (int k = 0; k < nv; ++k)
                    {
                        const float ph = (float) k / (float) nv; float m = std::sin (6.2831853f * (chp + ph));
                        if (ct == 1) m = m * .82f + .18f * std::sin (6.2831853f * (chp2 + ph));
                        const float d = sr * ((ct == 1 ? .0085f : .0115f) + dep * (ct == 1 ? .0034f : .0048f) * m + .0022f * (float) k);
                        const float a = ch[0].read (d), b = ch[1].read (d + 11.f);
                        const float pan = nv == 2 ? (k ? 1.f : 0.f) : .5f * (float) k; w[0] += a * (1.f - pan * .85f); w[1] += b * (.15f + pan * .85f);
                    }
                    for (auto& v : w) v *= ct == 1 ? .72f : .9f;
                    w[0] = chl[0].lp (w[0], poleFor (9500.f, sr)); w[1] = chl[1].lp (w[1], .7f);
                }
                x[0] = x[0] * (1.f - chWet * .45f) + w[0] * chWet; x[1] = x[1] * (1.f - chWet * .45f) + w[1] * chWet;
            }
            float inL = sameSend ? x[0] : sL[i], inR = sameSend ? x[1] : sR[i];
            float outL = x[0], outR = x[1];
            dlOn += (dOnT - dlOn) * .001f;
            if (dlOn > 1e-4f || dOnT > 0)
            {
                time += (dt * sr - time) * (dtype == 2 ? .00012f : .0006f);
                wow += .7f * da; if (wow > 6.2831853f) wow -= 6.2831853f;
                const float wob = dtype == 2 ? (std::sin (wow) + .35f * std::sin (wow * 6.f)) * sr * .0009f : 0.f, d0 = clampf (time + wob, 2.f, sr * 2.25f);
                float a = dl[0].read (d0), b = dl[1].read (dtype == 0 ? std::min (d0 * 1.012f, sr * 2.26f) : d0);
                for (int c = 0; c < 2; ++c) { float& v = c ? b : a; v = dlp[c].lp (v, toneLp); v = dhp[c].hp (v, toneHp); if (dtype == 2) v = fastTanh (v * 1.25f) * .84f; }
                if (dtype == 1) { dl[0].push (fastTanh ((inL + inR) * .5f + b * f[F_DL_FB])); dl[1].push (a * (f[F_DL_FB] * .3f + .7f)); }
                else { dl[0].push (fastTanh (inL + a * f[F_DL_FB])); dl[1].push (fastTanh (inR + b * f[F_DL_FB])); }
                outL += a * dlOn * 1.1f; outR += b * dlOn * 1.1f; inL += a * dlOn * .7f; inR += b * dlOn * .7f;
            }
            rvOn += (rOnT - rvOn) * .001f;
            if (rvOn > 1e-4f || rOnT > 0)
            { float a, b; rv.process (inL, inR, a, b); const float dg = sameSend ? 1.f - rvOn * .45f : 1.f; outL = outL * dg + a * rvOn * 1.5f; outR = outR * dg + b * rvOn * 1.5f; }
            L[i] = outL; R[i] = outR;
        }
    }
private:
    float sr = 48000; Reverb rv; DelayLine ch[2], dl[2]; OnePole eq[2][2], vz[2], chl[2], dlp[2], dhp[2];
    float ap[2][6] {}, phf[2] {}, chFb[2] {}, fbk[2] {}; float php = 0, chp = 0, chp2 = 0, wow = 0, time = 0, phWet = 0, chWet = 0, dlOn = 0, rvOn = 0;
};

inline float softClip (float x) { const float a = std::abs (x); if (a < .7f) return x; const float y = .7f + .3f * fastTanh ((a - .7f) / .3f); return x < 0 ? -y : y; }
} // namespace mz
