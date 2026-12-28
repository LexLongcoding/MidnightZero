// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "Library.h"
#include "dsp/DrumEngine.h"
#include "seq/PadMap.h"
#include "seq/NoteMap.h"
#include "seq/Sequencer.h"

namespace PatchManager { inline juce::String sanitiseName (const juce::String& n) { return Library::cleanName (n).toUpperCase(); } }

/** A .mid file reduced to its drum hits, in quarter notes. */
struct MidiSong
{
    struct Hit { double beat; uint8_t note, vel; };
    std::vector<Hit> hits; double beats = 4, bpm = 120; juce::String name;
};

class MidnightZeroProcessor : public juce::AudioProcessor
{
public:
    MidnightZeroProcessor();
    ~MidnightZeroProcessor() override = default;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Midnight Zero"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }             // patches are chosen in the plugin; some hosts re-send program 0
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Midnight Zero"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter* param (int i) const { return params[(size_t) i]; }
    float value (int i) const { return raw[(size_t) i]->load (std::memory_order_relaxed); }
    void setValue (int i, float plain, bool gesture = true);

    // ---- edits made by hand. With the envelopes linked, an envelope rate or level moves on all eight operators together.
    std::atomic<bool> envLink { false };
    void beginEdit (int i) { linked (i, [this] (int k) { params[(size_t) k]->beginChangeGesture(); }); }
    void edit (int i, float v01) { linked (i, [this, v01] (int k) { params[(size_t) k]->setValueNotifyingHost (v01); }); }
    void endEdit (int i) { linked (i, [this] (int k) { params[(size_t) k]->endChangeGesture(); }); }
    void linkEnvelopes (bool on, int fromOp);                // on: every operator takes fromOp's envelope
    bool envelopesMatch() const;

    // ---- library (message thread)
    Library library;
    void loadItem (Library::Kind, int index, int pad = 0);
    void stepItem (Library::Kind, int delta);
    juce::Result saveItem (Library::Kind, const juce::String& name, int pad = 0);
    void initItem (Library::Kind);
    juce::String synthName { "Midnight Tines" }, kitName { "Midnight Standard" }, synthCategory { "E-Pianos" }, kitCategory { "Vintage" };
    std::array<juce::String, PadMap::numPads> voiceName;     // last voice loaded on each pad (display only)
    bool isDrums() const { return value (mz::G_MODE) > .5f; }
    bool modified (Library::Kind) const;
    std::atomic<int> libraryChanged { 0 };                   // bumped whenever names or lists change
    void applyRouting (int algorithm);

    // ---- pads: notes, learning
    NoteMap noteMap;
    void armLearn (int pad) { cancelAllLearning(); learnPad.store (pad); }
    int getArmedPad() const { return learnPad.load(); }
    int getLearnCount() const { return learnCount.load(); }
    int getLastLearnedNote() const { return lastLearnedNote.load(); }
    int getHitCount (int pad) const { return hitCount[(size_t) pad].load (std::memory_order_relaxed); }
    void auditionPad (int pad, float vel = .85f) { pendingAudition[(size_t) pad].store (vel); }
    // knobs: MIDI controllers
    void armCcLearn (int p) { cancelAllLearning(); learnCc.store (p); }
    int getArmedCc() const { return learnCc.load(); }
    int ccForParam (int p) const { for (int c = 0; c < 120; ++c) if (ccMap[(size_t) c].load() == p) return c; return -1; }
    void clearCcForParam (int p) { for (auto& c : ccMap) if (c.load() == p) c.store (-1); }
    void cancelAllLearning() { learnPad.store (-1); learnSlot.store (-1); learnCc.store (-1); }

    // ---- step sequencer, from Decu6000
    decu::Sequencer sequencer;
    static constexpr const char* seqSourceId = "seq_source";
    static constexpr const char* seqTempoId = "tempo";
    static constexpr const char* seqSyncId = "sync";
    static juce::String seqMuteId (int t) { return juce::String ("seq_mute_") + mz::padKey (t); }
    static juce::String seqSoloId (int t) { return juce::String ("seq_solo_") + mz::padKey (t); }
    static const char* trackKey (int t) { return mz::padKey (t); }
    static constexpr int firstSlotKey = 84;
    int getSlotKey (int s) const { return slotKeys[(size_t) s].load(); }
    int slotForNote (int note) const noexcept;
    void assignSlotKey (int slot, int note);
    void resetSlotKeys();
    void armSlotLearn (int s) { cancelAllLearning(); learnSlot.store (s); }
    int getArmedSlot() const { return learnSlot.load(); }
    void assignPadNote (int pad, int note) { for (auto& k : slotKeys) if (k.load() == note) k.store (-1); noteMap.learn (note, pad); }
    std::atomic<bool> playRequested { false }, uiFreeRunning { false }, uiHostTempoKnown { false }, recEnabled { false };
    std::atomic<double> uiTempo { 120.0 };
    std::atomic<int> recordedHits { 0 };
    std::atomic<uint32_t> rollShots { 0 };
    void markStateChanged() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }
    juce::ValueTree patternsToTree() const;
    void patternsFromTree (const juce::ValueTree&);
    static juce::File getPatternFolder();
    static constexpr const char* patternFileExtension = ".mzpattern";
    struct PatternFileInfo { juce::File file; juce::String name; bool single = false; };
    static std::vector<PatternFileInfo> listPatternFiles();
    static juce::File patternFileFor (const juce::String& name) { return getPatternFolder().getChildFile (name).withFileExtension (patternFileExtension); }
    bool savePatternSet (const juce::File&);
    bool saveSinglePattern (int slot, const juce::File&);
    enum class PatternLoad { Failed, Set, Single };
    PatternLoad loadPatternFile (const juce::File&, int slotForSingle);
    void newPatternSet();
    juce::String getPatternSetName() const { return patternSetName; }
    bool patternsModified() const;
    void markPatternsSaved();

    // ---- MIDI files
    juce::Result loadMidiFile (const juce::File&);
    int songToPatterns();                                    // returns how many pattern slots it filled
    std::shared_ptr<const MidiSong> midiSong() const { return song; }
    std::atomic<bool> songPlaying { false }; std::atomic<double> songBeat { 0 };

    // ---- for the editor
    std::atomic<float> meterL { 0 }, meterR { 0 };
    static constexpr int kScope = 1024; std::array<std::atomic<float>, kScope> scope {}; std::atomic<int> scopePos { 0 };
    juce::MidiKeyboardState keyboard;
    mz::FmEngine synth;
    bool takeSysex (juce::MemoryBlock& out);                 // a DX7 dump that came in over MIDI
    int uiPage[2] { 0, 0 }, uiBar = 0, uiOp = 0, uiPad = 0; float uiScale = .8f;

private:
    template <typename F> void linked (int i, F&& f)
    {
        const int size = mz::op (1, 0) - mz::op (0, 0), at = i - mz::op (0, 0), field = at >= 0 && at < 8 * size ? at % size : -1;
        const bool envelope = (field >= mz::O_R1 && field < mz::O_R1 + 4) || (field >= mz::O_L1 && field < mz::O_L1 + 4);
        if (envelope && envLink.load()) for (int o = 0; o < 8; ++o) f (mz::op (o, field)); else f (i);
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void smooth (bool snap);
    void apply (const std::map<int, float>&, int pad = -1);
    void handleMidi (const juce::MidiMessage&, int pos, bool drums);
    template <typename F> void drumNote (const juce::MidiMessage&, int pos, decu::Sequencer::Source, F&);
    void hit (int pad, float vel, float semis = 0);
    std::map<int, float> collect (Library::Kind, int pad = 0) const;
    juce::String patternContent() const;
    static void patternFromTree (const juce::ValueTree&, decu::Pattern&);

    std::array<juce::RangedAudioParameter*, mz::kNumParams> params {};
    std::array<std::atomic<float>*, mz::kNumParams> raw {};
    std::array<float, mz::kNumParams> live {}; std::array<uint8_t, mz::kNumParams> glides {};
    std::atomic<bool> snapNext { true }, killNext { false };
    mz::DrumEngine drums; mz::FxRack fxSynth, fxDrums;
    juce::AudioBuffer<float> send, dry; double rate = 48000; bool wasDrums = false;

    std::map<int, float> synthSnapshot, kitSnapshot;

    std::array<std::atomic<int>, decu::kPatternSlots> slotKeys; std::array<int8_t, 128> noteHolds {};
    std::atomic<int> learnPad { -1 }, learnSlot { -1 }, learnCc { -1 }, learnCount { 0 }, lastLearnedNote { -1 };
    std::array<std::atomic<int>, 120> ccMap;
    std::array<std::atomic<int>, PadMap::numPads> hitCount {}; std::array<std::atomic<float>, PadMap::numPads> pendingAudition {};
    std::atomic<float>* seqSource = nullptr; std::array<std::atomic<float>*, decu::kSeqTracks> mutes {}, solos {};
    double hostBpm = 120, freePpq = 0; bool hostTempoKnown = false, wasHostPlaying = false, freeRunning = false;
    juce::String patternSetName, patternSnapshot; bool patternsForcedModified = false;

    juce::SpinLock songLock; std::shared_ptr<const MidiSong> song; double songPos = 0; bool songWas = false;
    std::array<uint8_t, 8192> sysex {}; std::atomic<int> sysexSize { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidnightZeroProcessor)
};
