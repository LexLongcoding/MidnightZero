// Midnight Zero - Copyright (C) 2026 LexLongcoding. SPDX-License-Identifier: AGPL-3.0-or-later
// Offline renderer used by the preset builder. stdin lines: kind|name|notes|seconds held|total|id=value ...
// prints one line of measurements per preset; with an output folder argument also writes 24-bit wave files.
#include "../Source/dsp/DrumEngine.h"
#include <cstdio>
#include <iostream>
#include <memory>
#include <sstream>
using namespace mz;
static void wav (const std::string& f, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    FILE* o = fopen (f.c_str(), "wb"); if (! o) return; uint32_t n = (uint32_t) l.size() * 6; auto u32 = [&] (uint32_t v) { fwrite (&v, 4, 1, o); }; auto u16 = [&] (uint16_t v) { fwrite (&v, 2, 1, o); };
    fwrite ("RIFF", 4, 1, o); u32 (36 + n); fwrite ("WAVEfmt ", 8, 1, o); u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 6); u16 (6); u16 (24); fwrite ("data", 4, 1, o); u32 (n);
    for (size_t i = 0; i < l.size(); ++i) for (float v : { l[i], r[i] }) { const int s = (int) (clampf (v, -1, 1) * 8388607.f); fwrite (&s, 3, 1, o); }
    fclose (o);
}
int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ""; const int sr = 48000; std::string line; static float p[kNumParams];
    while (std::getline (std::cin, line))
    {
        std::vector<std::string> f; { std::stringstream s (line); std::string t; while (std::getline (s, t, '|')) f.push_back (t); }
        if (f.size() < 6) continue;
        for (int i = 0; i < kNumParams; ++i) p[i] = specs()[(size_t) i].def;
        { std::stringstream s (f[5]); std::string t; while (s >> t) { const auto e = t.find ('='); const int i = paramIndex (t.substr (0, e)); if (i < 0) { fprintf (stderr, "unknown %s in %s\n", t.c_str(), f[1].c_str()); return 1; }
              const float v = std::stof (t.substr (e + 1)); const auto& sp = specs()[(size_t) i]; if (v < sp.min - 1e-4f || v > sp.max + 1e-4f) fprintf (stderr, "range %s=%g in %s\n", t.c_str(), v, f[1].c_str()); p[i] = clampf (v, sp.min, sp.max); } }
        const double held = std::stod (f[3]), total = std::stod (f[4]); const int n = (int) (total * sr), off = (int) (held * sr); const bool drum = f[0] == "D";
        std::vector<float> l ((size_t) n), r ((size_t) n), sl ((size_t) n), sr2 ((size_t) n); std::vector<int> notes; { std::stringstream s (f[2]); int k; while (s >> k) notes.push_back (k); }
        auto fxr = std::make_unique<FxRack>(); fxr->prepare (sr); const double bpm = 104;
        if (! drum)
        {
            auto e = std::make_unique<FmEngine>(); e->prepare (sr, p); for (int k : notes) e->noteOn (k, 100);
            for (int i = 0; i < n; i += 64) { const int c = std::min (64, n - i); if (i <= off && off < i + 64) for (int k : notes) e->noteOff (k); e->render (&l[(size_t) i], &r[(size_t) i], c, bpm, -1); fxr->process (&l[(size_t) i], &r[(size_t) i], &l[(size_t) i], &r[(size_t) i], c, p + kSynthFx, bpm); }
        }
        else
        {
            auto e = std::make_unique<DrumEngine>(); e->prepare (sr, p); const int gap = notes.size() > 1 ? (int) (.145 * sr) : n;
            for (int i = 0, k = 0; i < n; i += 64) { const int c = std::min (64, n - i); if (k < (int) notes.size() && i >= k * gap) e->trigger (notes[(size_t) k++], .85f); e->render (&l[(size_t) i], &r[(size_t) i], &sl[(size_t) i], &sr2[(size_t) i], c); fxr->process (&l[(size_t) i], &r[(size_t) i], &sl[(size_t) i], &sr2[(size_t) i], c, p + kDrumFx, bpm); }
        }
        // loudness: louder ear-weighted 300 ms window; plus peak, brightness, tail and DC
        double peak = 0, best = 0, dc = 0; bool bad = false; std::vector<double> w ((size_t) n); double hz1 = 0, hs = 0; const double a1 = 1 - std::exp (-2 * M_PI * 60 / sr), a2 = 1 - std::exp (-2 * M_PI * 1500 / sr);
        double zc = 0, en = 0, de = 0, px = 0;
        for (int i = 0; i < n; ++i) { const double x = .5 * (l[(size_t) i] + r[(size_t) i]), s = .5 * (l[(size_t) i] - r[(size_t) i]); if (! std::isfinite (x)) bad = true; peak = std::max ({ peak, (double) std::abs (l[(size_t) i]), (double) std::abs (r[(size_t) i]) }); dc += x;
            hz1 += a1 * (x - hz1); const double h = x - hz1; hs += a2 * (h - hs); const double y = h + .58 * (h - hs); w[(size_t) i] = y * y + s * s; en += x * x; de += (x - px) * (x - px); px = x; }
        (void) zc; const int win = drum ? sr / 10 : sr * 3 / 10; double run = 0; for (int i = 0; i < n; ++i) { run += w[(size_t) i]; if (i >= win) run -= w[(size_t) (i - win)]; best = std::max (best, run / win); }
        double tail = 0; for (int i = n - sr / 5; i < n; ++i) tail += w[(size_t) i]; tail /= sr / 5.0;
        printf ("%s|%.2f|%.2f|%.0f|%.2f|%.4f|%d\n", f[1].c_str(), 10 * std::log10 (best + 1e-12), 20 * std::log10 (peak + 1e-9), std::asin (std::min (1.0, std::sqrt (de / (en + 1e-15)) / 2)) * sr / M_PI, 10 * std::log10 (tail + 1e-12), dc / n, bad ? 1 : 0);
        if (! dir.empty()) { std::string nm = f[1]; for (auto& c : nm) if (c == ' ' || c == '/') c = '_'; wav (dir + "/" + nm + ".wav", l, r, sr); }
    }
}
