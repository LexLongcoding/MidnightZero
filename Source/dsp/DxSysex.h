// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// DX7 patches: single voices (155 bytes) and 32-voice banks (4096 bytes), with or without the SysEx wrapper.
#pragma once
#include "../Params.h"
#include "Algorithms.h"
#include <cstdint>

namespace mz
{
struct DxVoice { std::string name; std::array<uint8_t, 155> d {}; };

namespace dx
{
inline int clamp (int v, int hi) { return v < 0 ? 0 : v > hi ? hi : v; }

inline std::string cleanName (const uint8_t* p)
{
    std::string s;
    for (int i = 0; i < 10; ++i) { const int c = p[i] & 127; s += (c >= 32 && c < 127) ? (char) c : ' '; }
    while (! s.empty() && s.back() == ' ') s.pop_back();
    while (! s.empty() && s.front() == ' ') s.erase (s.begin());
    return s.empty() ? "DX VOICE" : s;
}

inline DxVoice unpack (const uint8_t* b)   // one voice of a bank (128 bytes, packed)
{
    DxVoice v; auto& d = v.d;
    for (int o = 0; o < 6; ++o)
    {
        const uint8_t* s = b + o * 17; uint8_t* t = d.data() + o * 21;
        for (int i = 0; i < 11; ++i) t[i] = s[i] & 127;
        t[11] = s[11] & 3;          t[12] = (s[11] >> 2) & 3;
        t[13] = s[12] & 7;          t[20] = (s[12] >> 3) & 15;
        t[14] = s[13] & 3;          t[15] = (s[13] >> 2) & 7;
        t[16] = s[14] & 127;
        t[17] = s[15] & 1;          t[18] = (s[15] >> 1) & 31;
        t[19] = s[16] & 127;
    }
    for (int i = 0; i < 8; ++i) d[(size_t) (126 + i)] = b[102 + i] & 127;
    d[134] = b[110] & 31;
    d[135] = b[111] & 7;            d[136] = (b[111] >> 3) & 1;
    for (int i = 0; i < 4; ++i) d[(size_t) (137 + i)] = b[112 + i] & 127;
    d[141] = b[116] & 1;            d[142] = (b[116] >> 1) & 7;   d[143] = (b[116] >> 4) & 7;
    d[144] = b[117] & 127;
    for (int i = 0; i < 10; ++i) d[(size_t) (145 + i)] = b[118 + i] & 127;
    v.name = cleanName (d.data() + 145);
    return v;
}

inline DxVoice single (const uint8_t* b) { DxVoice v; for (size_t i = 0; i < 155; ++i) v.d[i] = b[i] & 127; v.name = cleanName (b + 145); return v; }

/** Finds every voice in a file or MIDI SysEx message. Checksums are not enforced: plenty of old files have bad ones. */
inline std::vector<DxVoice> parse (const uint8_t* data, size_t n)
{
    std::vector<DxVoice> out;
    for (size_t i = 0; i + 6 <= n; ++i)
    {
        if (data[i] != 0xf0 || data[i + 1] != 0x43 || (data[i + 2] & 0xf0) != 0) continue;
        const int count = (data[i + 4] & 127) * 128 + (data[i + 5] & 127);
        if (data[i + 3] == 9 && count == 4096 && i + 6 + 4096 <= n)
        { for (size_t v = 0; v < 32; ++v) out.push_back (unpack (data + i + 6 + v * 128)); i += 4096 + 6; }
        else if (data[i + 3] == 0 && count == 155 && i + 6 + 155 <= n)
        { out.push_back (single (data + i + 6)); i += 155 + 6; }
    }
    if (out.empty() && (n == 4096 || n == 4104 || n == 4097))   // raw bank without a wrapper
        for (size_t v = 0; v < 32; ++v) out.push_back (unpack (data + v * 128));
    if (out.empty() && (n == 155 || n == 156)) out.push_back (single (data));
    return out;
}

/** Writes a DX7 voice into a parameter array. Everything beyond the DX7 (filter, effects, ops 7-8) goes to neutral. */
inline void toParams (const DxVoice& v, float* p)
{
    const auto& sp = specs();
    for (int i = 0; i < kNumParams; ++i) if (isSynthPatchParam (i)) p[i] = sp[(size_t) i].def;
    const auto& d = v.d;
    for (int k = 0; k < 6; ++k)
    {
        const int o = 5 - k;   // SysEx stores operator 6 first
        const uint8_t* s = d.data() + k * 21;
        for (int i = 0; i < 4; ++i) { p[op (o, O_R1 + i)] = (float) clamp (s[i], 99); p[op (o, O_L1 + i)] = (float) clamp (s[4 + i], 99); }
        p[op (o, O_BP)] = (float) clamp (s[8], 99); p[op (o, O_LD)] = (float) clamp (s[9], 99); p[op (o, O_RD)] = (float) clamp (s[10], 99);
        p[op (o, O_LC)] = (float) (s[11] & 3); p[op (o, O_RC)] = (float) (s[12] & 3);
        p[op (o, O_RS)] = (float) (s[13] & 7); p[op (o, O_AMS)] = (float) (s[14] & 3); p[op (o, O_VEL)] = (float) (s[15] & 7);
        p[op (o, O_LEVEL)] = (float) clamp (s[16], 99);
        p[op (o, O_FIXED)] = (float) (s[17] & 1); p[op (o, O_COARSE)] = (float) (s[18] & 31); p[op (o, O_FINE)] = (float) clamp (s[19], 99);
        p[op (o, O_DETUNE)] = (float) (clamp (s[20], 14) - 7);
        p[op (o, O_WAVE)] = 0; p[op (o, O_PAN)] = 0; p[op (o, O_ON)] = 1;
    }
    for (int o = 6; o < 8; ++o) p[op (o, O_LEVEL)] = 0;
    const int a = d[134] & 31;
    const auto& r = algorithms()[(size_t) a];
    p[S_ALGO] = (float) a; p[S_CARRIERS] = r.carriers;
    for (int o = 0; o < 8; ++o) p[S_MOD1 + o] = r.mods[(size_t) o];
    p[S_FBSRC] = (float) r.fbSrc; p[S_FBDST] = (float) r.fbDst; p[S_FEEDBACK] = (float) (d[135] & 7);
    p[S_OSCSYNC] = (float) (d[136] & 1);
    for (int i = 0; i < 4; ++i) { p[S_PR1 + i] = (float) clamp (d[(size_t) (126 + i)], 99); p[S_PL1 + i] = (float) clamp (d[(size_t) (130 + i)], 99); }
    p[S_LFO_RATE] = (float) clamp (d[137], 99); p[S_LFO_DELAY] = (float) clamp (d[138], 99);
    p[S_LFO_PMD] = (float) clamp (d[139], 99);  p[S_LFO_AMD] = (float) clamp (d[140], 99);
    p[S_LFO_SYNC] = (float) (d[141] & 1); p[S_LFO_WAVE] = (float) clamp (d[142], 5); p[S_LFO_PMS] = (float) (d[143] & 7);
    p[S_TRANSPOSE] = (float) (clamp (d[144], 48) - 24);
    p[S_DRIFT] = 0; p[S_FILT_ON] = 0; p[S_LEVEL] = 0.5f;
}
} // namespace dx
} // namespace mz
