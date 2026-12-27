// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Every parameter of the instrument, in one table. No JUCE here: the plugin builds its host parameters from this
// list and the offline tools (preset builder, tests) use it directly. The engine reads values by index.
#pragma once
#include <string>
#include <vector>
#include <cstring>
#include <cmath>

namespace mz
{
constexpr int kOps = 8;
constexpr int kPads = 16;
constexpr int kMatrixSlots = 6;
constexpr int kArpSteps = 16;

// ---- per-operator fields (same meaning and ranges as a DX7 operator, plus WAVE and PAN)
enum OpField { O_ON, O_COARSE, O_FINE, O_DETUNE, O_FIXED, O_WAVE, O_LEVEL, O_PAN,
               O_R1, O_R2, O_R3, O_R4, O_L1, O_L2, O_L3, O_L4,
               O_VEL, O_AMS, O_RS, O_BP, O_LD, O_RD, O_LC, O_RC, O_COUNT };

enum SynthField {
    S_BASE = kOps * O_COUNT,
    S_ALGO = S_BASE, S_CARRIERS, S_MOD1, S_MOD2, S_MOD3, S_MOD4, S_MOD5, S_MOD6, S_MOD7, S_MOD8, S_FBSRC, S_FBDST, S_FEEDBACK,
    S_TRANSPOSE, S_OSCSYNC,
    S_PR1, S_PR2, S_PR3, S_PR4, S_PL1, S_PL2, S_PL3, S_PL4,
    S_LFO_RATE, S_LFO_DELAY, S_LFO_PMD, S_LFO_AMD, S_LFO_SYNC, S_LFO_WAVE, S_LFO_PMS,
    S_LFO2_RATE, S_LFO2_WAVE,
    S_VOICEMODE, S_GLIDE, S_BEND, S_UNISON, S_UNIDETUNE, S_UNISPREAD,
    S_TIMBRE, S_BLOOM, S_DRIFT, S_LEVEL,
    S_FILT_ON, S_FILT_TYPE, S_CUTOFF, S_RESO, S_FDRIVE, S_FENV, S_FKEY, S_FVEL, S_FA, S_FD, S_FS, S_FR,
    S_MATRIX, // src, dst, amount per slot
    S_ARP_ON = S_MATRIX + kMatrixSlots * 3, S_ARP_TYPE, S_ARP_RANGE, S_ARP_GATE, S_ARP_RATE, S_ARP_LATCH, S_ARP_LEN, S_ARP_SWING,
    S_ARP_S1, S_END = S_ARP_S1 + kArpSteps
};

// ---- effects, once for the synth and once for the drums
enum FxField { F_LOWEQ, F_HIGHEQ, F_VINTAGE,
               F_CH_ON, F_CH_TYPE, F_CH_RATE, F_CH_DEPTH, F_CH_MIX,
               F_PH_ON, F_PH_RATE, F_PH_DEPTH, F_PH_FB, F_PH_MIX,
               F_DL_ON, F_DL_TYPE, F_DL_SYNC, F_DL_TIME, F_DL_DIV, F_DL_FB, F_DL_TONE, F_DL_MIX,
               F_RV_ON, F_RV_SIZE, F_RV_DECAY, F_RV_DAMP, F_RV_SHIMMER, F_RV_MOD, F_RV_MIX, F_COUNT };
constexpr int kSynthFx = S_END;
constexpr int kDrumFx = kSynthFx + F_COUNT;

// ---- drum pads
enum DrumField { D_MODEL, D_TUNE, D_DECAY, D_SWEEP, D_STIME, D_FM, D_RATIO, D_NOISE, D_TONE, D_DRIVE, D_LEVEL, D_PAN, D_SEND, D_COUNT };
constexpr int kDrums = kDrumFx + F_COUNT;
constexpr int kDrumLevel = kDrums + kPads * D_COUNT;

// ---- globals: saved with the project, never part of a patch or kit
enum Globals { G_MODE = kDrumLevel + 1, G_VOLUME, G_TEMPO, G_SYNC, G_HQ, G_TUNE, kNumParams };

constexpr int op (int o, int f) { return o * O_COUNT + f; }
constexpr int pad (int p, int f) { return kDrums + p * D_COUNT + f; }

inline const std::vector<const char*>& waveNames()   { static const std::vector<const char*> v { "Sine", "Sine Sq", "Half", "Full", "Camel", "Soft Saw", "Soft Square", "Glass" }; return v; }
inline const std::vector<const char*>& filterNames() { static const std::vector<const char*> v { "Ladder 24", "Ladder 12", "Low-Pass", "Band-Pass", "High-Pass", "Notch" }; return v; }
inline const std::vector<const char*>& lfoNames()    { static const std::vector<const char*> v { "Triangle", "Saw Down", "Saw Up", "Square", "Sine", "S&H" }; return v; }
inline const std::vector<const char*>& srcNames()    { static const std::vector<const char*> v { "Off", "LFO 1", "LFO 2", "Filter EG", "Velocity", "Key", "Mod Wheel", "Pressure", "Random", "Pitch EG" }; return v; }
inline const std::vector<const char*>& dstNames()    { static const std::vector<const char*> v { "Off", "Pitch", "FM Amount", "Cutoff", "Resonance", "Volume", "Pan", "Feedback", "LFO 1 Rate", "Odd Ops", "Even Ops", "Unison Detune" }; return v; }
inline const std::vector<const char*>& arpNames()    { static const std::vector<const char*> v { "Up", "Down", "Alt 1", "Alt 2", "Random", "Trigger" }; return v; }
inline const std::vector<const char*>& arpRateNames(){ static const std::vector<const char*> v { "1/24", "1/16", "1/12", "1/8", "1/6", "1/4" }; return v; }
inline const std::vector<const char*>& divNames()    { static const std::vector<const char*> v { "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" }; return v; }
inline const std::vector<const char*>& modeNames()   { static const std::vector<const char*> v { "Poly", "Mono", "Legato" }; return v; }
inline const std::vector<const char*>& chorusNames() { static const std::vector<const char*> v { "Chorus", "Ensemble", "Flanger" }; return v; }
inline const std::vector<const char*>& delayNames()  { static const std::vector<const char*> v { "Stereo", "Ping-Pong", "Tape" }; return v; }
inline const std::vector<const char*>& curveNames()  { static const std::vector<const char*> v { "-Lin", "-Exp", "+Exp", "+Lin" }; return v; }
inline const std::vector<const char*>& modelNames()  { static const std::vector<const char*> v { "Kick", "Snare", "Clap", "Hat", "Cymbal", "Tom", "Block", "Bell", "Shaker", "Zap", "Glass" }; return v; }
inline const char* padName (int p)
{
    static const char* n[kPads] = { "Kick", "Rim", "Snare", "Clap", "Closed Hat", "Open Hat", "Low Tom", "Mid Tom",
                                    "High Tom", "Crash", "Ride", "Cowbell", "Conga", "Shaker", "Clave", "Zap" };
    return n[p];
}
inline const char* padKey (int p)
{
    static const char* n[kPads] = { "kick", "rim", "snare", "clap", "chh", "ohh", "ltom", "mtom", "htom", "crash", "ride", "cowbell", "conga", "shaker", "clave", "zap" };
    return n[p];
}

enum class Unit { Plain, Percent, Bipolar, Hz, Seconds, Semis, Toggle, Integer, Choice, Pan };

struct Spec
{
    std::string id, name, label;   // label: the short text under the knob
    float min = 0, max = 1, def = 0, centre = 0;
    Unit unit = Unit::Plain;
    const std::vector<const char*>* choices = nullptr;
    bool automatable = true;
};

inline const std::vector<Spec>& specs()
{
    static const std::vector<Spec> all = []
    {
        std::vector<Spec> v;
        auto add = [&v] (std::string id, std::string name, std::string label, float lo, float hi, float d, Unit u = Unit::Percent, float centre = 0)
        { v.push_back ({ id, name, label, lo, hi, d, centre, u, nullptr, true }); };
        auto integer = [&] (std::string id, std::string name, std::string label, int lo, int hi, int d, bool automate = true)
        { add (id, name, label, (float) lo, (float) hi, (float) d, Unit::Integer); v.back().automatable = automate; };
        auto toggle = [&] (std::string id, std::string name, std::string label, bool d) { add (id, name, label, 0, 1, d ? 1.f : 0.f, Unit::Toggle); };
        auto choice = [&] (std::string id, std::string name, std::string label, const std::vector<const char*>& c, int d)
        { add (id, name, label, 0, (float) c.size() - 1, (float) d, Unit::Choice); v.back().choices = &c; };

        for (int o = 0; o < kOps; ++o)
        {
            const std::string i = "o" + std::to_string (o + 1) + "_", n = "Op " + std::to_string (o + 1) + " ";
            toggle (i + "on", n + "On", "ON", true);
            integer (i + "coarse", n + "Coarse", "COARSE", 0, 31, 1);
            integer (i + "fine", n + "Fine", "FINE", 0, 99, 0);
            integer (i + "det", n + "Detune", "DETUNE", -7, 7, 0);
            toggle (i + "fixed", n + "Fixed Freq", "FIXED", false);
            choice (i + "wave", n + "Wave", "WAVE", waveNames(), 0);
            integer (i + "level", n + "Level", "LEVEL", 0, 99, o == 0 ? 99 : 0);
            add (i + "pan", n + "Pan", "PAN", -1, 1, 0, Unit::Pan);
            const int r[4] = { 99, 99, 99, 60 }, l[4] = { 99, 99, 99, 0 };
            for (int k = 0; k < 4; ++k) integer (i + "r" + std::to_string (k + 1), n + "Rate " + std::to_string (k + 1), "R" + std::to_string (k + 1), 0, 99, r[k]);
            for (int k = 0; k < 4; ++k) integer (i + "l" + std::to_string (k + 1), n + "Env Level " + std::to_string (k + 1), "L" + std::to_string (k + 1), 0, 99, l[k]);
            integer (i + "vel", n + "Velocity Sens", "VELOCITY", 0, 7, 0);
            integer (i + "ams", n + "Amp Mod Sens", "AMP MOD", 0, 3, 0);
            integer (i + "rs", n + "Rate Scaling", "RATE SC", 0, 7, 0);
            integer (i + "bp", n + "Break Point", "BREAK PT", 0, 99, 39);
            integer (i + "ld", n + "Left Depth", "L DEPTH", 0, 99, 0);
            integer (i + "rd", n + "Right Depth", "R DEPTH", 0, 99, 0);
            choice (i + "lc", n + "Left Curve", "L CURVE", curveNames(), 0);
            choice (i + "rc", n + "Right Curve", "R CURVE", curveNames(), 0);
        }
        integer ("algo", "Algorithm", "ALGORITHM", 0, 63, 0, false);
        integer ("carriers", "Carriers", "CARRIERS", 0, 255, 1, false);
        for (int o = 0; o < kOps; ++o) integer ("mod" + std::to_string (o + 1), "Op " + std::to_string (o + 1) + " Modulators", "MOD", 0, 255, 0, false);
        integer ("fbsrc", "Feedback Source", "FB FROM", 0, 7, 5, false);
        integer ("fbdst", "Feedback Target", "FB TO", 0, 7, 5, false);
        add ("feedback", "Feedback", "FEEDBACK", 0, 7, 0, Unit::Plain);
        integer ("transpose", "Transpose", "TRANSPOSE", -24, 24, 0);
        toggle ("oscsync", "Osc Key Sync", "KEY SYNC", true);
        for (int k = 0; k < 4; ++k) integer ("pr" + std::to_string (k + 1), "Pitch Rate " + std::to_string (k + 1), "R" + std::to_string (k + 1), 0, 99, 99);
        for (int k = 0; k < 4; ++k) integer ("pl" + std::to_string (k + 1), "Pitch Level " + std::to_string (k + 1), "L" + std::to_string (k + 1), 0, 99, 50);
        integer ("lfo_rate", "LFO 1 Rate", "RATE", 0, 99, 35);
        integer ("lfo_delay", "LFO 1 Delay", "DELAY", 0, 99, 0);
        integer ("lfo_pmd", "LFO 1 Pitch Depth", "PITCH", 0, 99, 0);
        integer ("lfo_amd", "LFO 1 Amp Depth", "AMP", 0, 99, 0);
        toggle ("lfo_sync", "LFO 1 Key Sync", "KEY SYNC", false);
        choice ("lfo_wave", "LFO 1 Wave", "WAVE", lfoNames(), 0);
        integer ("lfo_pms", "Pitch Mod Sens", "SENS", 0, 7, 3);
        add ("lfo2_rate", "LFO 2 Rate", "RATE", 0.02f, 20, 0.3f, Unit::Hz, 1);
        choice ("lfo2_wave", "LFO 2 Wave", "WAVE", lfoNames(), 4);
        choice ("voicemode", "Voice Mode", "MODE", modeNames(), 0);
        add ("glide", "Glide", "GLIDE", 0, 2, 0, Unit::Seconds, 0.2f);
        integer ("bend", "Bend Range", "BEND", 0, 24, 2);
        integer ("unison", "Unison", "UNISON", 1, 4, 1);
        add ("unidetune", "Unison Detune", "DETUNE", 0, 1, 0.25f);
        add ("unispread", "Unison Spread", "WIDTH", 0, 1, 0.7f);
        add ("timbre", "Timbre", "TIMBRE", -1, 1, 0, Unit::Bipolar);
        add ("bloom", "Bloom", "BLOOM", -1, 1, 0, Unit::Bipolar);
        add ("drift", "Drift", "DRIFT", 0, 1, 0.12f);
        add ("level", "Patch Level", "LEVEL", 0, 1, 0.5f);
        toggle ("filt_on", "Filter On", "FILTER", false);
        choice ("filt_type", "Filter Type", "TYPE", filterNames(), 0);
        add ("cutoff", "Cutoff", "CUTOFF", 20, 20000, 12000, Unit::Hz, 900);
        add ("reso", "Resonance", "RESONANCE", 0, 1, 0.1f);
        add ("fdrive", "Filter Drive", "DRIVE", 0, 1, 0.1f);
        add ("fenv", "Filter Env Amount", "ENV", -1, 1, 0, Unit::Bipolar);
        add ("fkey", "Filter Key Track", "KEY TRACK", 0, 1, 0.3f);
        add ("fvel", "Filter Velocity", "VELOCITY", 0, 1, 0);
        add ("fa", "Filter Attack", "ATTACK", 0.001f, 10, 0.005f, Unit::Seconds, 0.4f);
        add ("fd", "Filter Decay", "DECAY", 0.005f, 10, 0.6f, Unit::Seconds, 0.6f);
        add ("fs", "Filter Sustain", "SUSTAIN", 0, 1, 0.5f);
        add ("fr", "Filter Release", "RELEASE", 0.005f, 10, 0.6f, Unit::Seconds, 0.6f);
        for (int m = 0; m < kMatrixSlots; ++m)
        {
            const std::string i = "m" + std::to_string (m + 1), n = "Mod " + std::to_string (m + 1) + " ";
            choice (i + "_src", n + "Source", "SOURCE", srcNames(), m == 0 ? 6 : 0);
            choice (i + "_dst", n + "Target", "TARGET", dstNames(), m == 0 ? 2 : 0);
            add (i + "_amt", n + "Amount", "AMOUNT", -1, 1, m == 0 ? 0.35f : 0.f, Unit::Bipolar);
        }
        toggle ("arp_on", "Arp On", "ARP", false);
        choice ("arp_type", "Arp Type", "TYPE", arpNames(), 0);
        integer ("arp_range", "Arp Range", "RANGE", 1, 4, 1);
        add ("arp_gate", "Arp Gate", "GATE", 0.05f, 1, 0.5f);
        choice ("arp_rate", "Arp Resolution", "RATE", arpRateNames(), 1);
        toggle ("arp_latch", "Arp Latch", "LATCH", false);
        integer ("arp_len", "Arp Last Step", "STEPS", 1, 16, 16);
        add ("arp_swing", "Arp Swing", "SWING", 0, 1, 0);
        for (int k = 0; k < kArpSteps; ++k) add ("arp_s" + std::to_string (k + 1), "Arp Step " + std::to_string (k + 1), std::to_string (k + 1), 0, 1, 0.8f);

        for (int d = 0; d < 2; ++d)
        {
            const std::string i = d ? "dfx_" : "fx_", n = d ? "Drum " : "";
            add (i + "low", n + "Low EQ", "LOW", -1, 1, 0, Unit::Bipolar);
            add (i + "high", n + "High EQ", "HIGH", -1, 1, 0, Unit::Bipolar);
            add (i + "vintage", n + "Vintage DAC", "VINTAGE", 0, 1, 0);
            toggle (i + "ch_on", n + "Chorus On", "ON", false);
            choice (i + "ch_type", n + "Chorus Type", "TYPE", chorusNames(), d ? 0 : 1);
            add (i + "ch_rate", n + "Chorus Rate", "RATE", 0.02f, 8, 0.45f, Unit::Hz, 0.8f);
            add (i + "ch_depth", n + "Chorus Depth", "DEPTH", 0, 1, 0.5f);
            add (i + "ch_mix", n + "Chorus Mix", "MIX", 0, 1, 0.45f);
            toggle (i + "ph_on", n + "Phaser On", "ON", false);
            add (i + "ph_rate", n + "Phaser Rate", "RATE", 0.02f, 8, 0.15f, Unit::Hz, 0.8f);
            add (i + "ph_depth", n + "Phaser Depth", "DEPTH", 0, 1, 0.6f);
            add (i + "ph_fb", n + "Phaser Feedback", "FEEDBACK", 0, 0.95f, 0.3f);
            add (i + "ph_mix", n + "Phaser Mix", "MIX", 0, 1, 0.4f);
            toggle (i + "dl_on", n + "Delay On", "ON", false);
            choice (i + "dl_type", n + "Delay Type", "TYPE", delayNames(), 1);
            toggle (i + "dl_sync", n + "Delay Sync", "SYNC", true);
            add (i + "dl_time", n + "Delay Time", "TIME", 0.02f, 1.5f, 0.38f, Unit::Seconds, 0.35f);
            choice (i + "dl_div", n + "Delay Division", "DIVISION", divNames(), 3);
            add (i + "dl_fb", n + "Delay Feedback", "FEEDBACK", 0, 0.95f, 0.4f);
            add (i + "dl_tone", n + "Delay Tone", "TONE", 0, 1, 0.5f);
            add (i + "dl_mix", n + "Delay Mix", "MIX", 0, 1, 0.25f);
            toggle (i + "rv_on", n + "Reverb On", "ON", false);
            add (i + "rv_size", n + "Reverb Size", "SIZE", 0, 1, 0.65f);
            add (i + "rv_decay", n + "Reverb Decay", "DECAY", 0.2f, 20, 3.5f, Unit::Seconds, 3);
            add (i + "rv_damp", n + "Reverb Damping", "DAMPING", 0, 1, 0.4f);
            add (i + "rv_shim", n + "Reverb Shimmer", "SHIMMER", 0, 1, 0);
            add (i + "rv_mod", n + "Reverb Motion", "MOTION", 0, 1, 0.4f);
            add (i + "rv_mix", n + "Reverb Mix", "MIX", 0, 1, 0.3f);
        }
        const int model[kPads] = { 0, 6, 1, 2, 3, 3, 5, 5, 5, 4, 4, 7, 5, 8, 6, 9 };
        const float tune[kPads] = { 0, 0, 0, 0, 0, 0, -5, 0, 5, 0, 3, 0, 9, 0, 7, 0 };
        const float decay[kPads] = { .45f, .06f, .2f, .22f, .06f, .45f, .4f, .34f, .28f, 1.6f, 1.2f, .25f, .2f, .09f, .05f, .3f };
        for (int p = 0; p < kPads; ++p)
        {
            const std::string i = std::string (padKey (p)) + "_", n = std::string (padName (p)) + " ";
            choice (i + "model", n + "Model", "MODEL", modelNames(), model[p]);
            add (i + "tune", n + "Tune", "TUNE", -24, 24, tune[p], Unit::Semis);
            add (i + "decay", n + "Decay", "DECAY", 0.01f, 6, decay[p], Unit::Seconds, 0.4f);
            add (i + "sweep", n + "Pitch Sweep", "SWEEP", 0, 1, 0.4f);
            add (i + "stime", n + "Sweep Time", "SWP TIME", 0.002f, 0.6f, 0.04f, Unit::Seconds, 0.06f);
            add (i + "fm", n + "FM Amount", "FM", 0, 1, 0.3f);
            add (i + "ratio", n + "FM Ratio", "RATIO", 0.25f, 12, 1.5f, Unit::Plain, 2);
            add (i + "noise", n + "Noise", "NOISE", 0, 1, 0.3f);
            add (i + "tone", n + "Tone", "TONE", 0, 1, 0.5f);
            add (i + "drive", n + "Drive", "DRIVE", 0, 1, 0.1f);
            add (i + "level", n + "Level", "LEVEL", 0, 1, 0.7f);
            add (i + "pan", n + "Pan", "PAN", -1, 1, 0, Unit::Pan);
            add (i + "send", n + "FX Send", "SEND", 0, 1, 0.15f);
        }
        add ("kit_level", "Kit Level", "LEVEL", 0, 1, 0.6f);

        choice ("mode", "Instrument Mode", "MODE", [] () -> const std::vector<const char*>& { static const std::vector<const char*> m { "Synth", "Drums" }; return m; }(), 0);
        add ("volume", "Volume", "VOLUME", 0, 1, 0.75f);
        add ("tempo", "Tempo", "TEMPO", 40, 300, 104, Unit::Integer);
        toggle ("sync", "Host Sync", "SYNC", true);
        toggle ("hq", "High Quality", "HQ", true);
        add ("tune", "Master Tune", "TUNE", -100, 100, 0, Unit::Integer);
        return v;
    }();
    return all;
}

inline int paramIndex (const std::string& id)
{
    const auto& s = specs();
    for (size_t i = 0; i < s.size(); ++i) if (s[i].id == id) return (int) i;
    return -1;
}

inline bool isSynthPatchParam (int i) { return i < kSynthFx + F_COUNT; }
inline bool isKitParam (int i) { return i >= kDrumFx && i <= kDrumLevel; }
} // namespace mz
