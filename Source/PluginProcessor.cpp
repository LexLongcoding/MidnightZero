// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mz;

namespace
{
    juce::String valueText (const Spec& s, float v)
    {
        switch (s.unit)
        {
            case Unit::Percent: return juce::String (juce::roundToInt (v * 100)) + "%";
            case Unit::Bipolar: { const int p = juce::roundToInt (v * 100); return (p > 0 ? "+" : "") + juce::String (p) + "%"; }
            case Unit::Hz:      return v >= 1000 ? juce::String (v / 1000, 2) + " kHz" : v >= 20 ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v, 2) + " Hz";
            case Unit::Seconds: return v < 1 ? juce::String (juce::roundToInt (v * 1000)) + " ms" : juce::String (v, 2) + " s";
            case Unit::Semis:   return (v > 0.004f ? "+" : "") + juce::String (v, std::abs (v - std::round (v)) < .01f ? 0 : 2) + " st";
            case Unit::Toggle:  return v > .5f ? "ON" : "OFF";
            case Unit::Integer: return juce::String (juce::roundToInt (v));
            case Unit::Choice:  return (*s.choices)[(size_t) juce::jlimit (0, (int) s.choices->size() - 1, juce::roundToInt (v))];
            case Unit::Pan:     { const int p = juce::roundToInt (v * 100); return p == 0 ? juce::String ("C") : (p < 0 ? "L" : "R") + juce::String (std::abs (p)); }
            case Unit::Plain:   break;
        }
        return juce::String (v, 2);
    }
    float textValue (const Spec& s, const juce::String& t)
    {
        const auto x = t.trim(); const float v = x.getFloatValue();
        switch (s.unit)
        {
            case Unit::Percent: case Unit::Bipolar: return v / 100;
            case Unit::Hz:      return x.containsIgnoreCase ("k") ? v * 1000 : v;
            case Unit::Seconds: return x.containsIgnoreCase ("ms") ? v / 1000 : v;
            case Unit::Toggle:  return x.equalsIgnoreCase ("on") || v > .5f ? 1.f : 0.f;
            case Unit::Choice:  for (size_t i = 0; i < s.choices->size(); ++i) if (x.equalsIgnoreCase ((*s.choices)[i])) return (float) i; return v;
            case Unit::Pan:     return x.startsWithIgnoreCase ("L") ? -x.substring (1).getFloatValue() / 100 : x.startsWithIgnoreCase ("R") ? x.substring (1).getFloatValue() / 100 : v / 100;
            default: return v;
        }
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout MidnightZeroProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& s : specs())
    {
        juce::NormalisableRange<float> r (s.min, s.max);
        if (s.centre > s.min) r.setSkewForCentre (s.centre);
        if (s.unit == Unit::Integer || s.unit == Unit::Toggle || s.unit == Unit::Choice) r.interval = 1;
        const auto* sp = &s;
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { s.id, 1 }, s.name, r, s.def,
            juce::AudioParameterFloatAttributes().withAutomatable (s.automatable)
                .withStringFromValueFunction ([sp] (float v, int) { return valueText (*sp, v); })
                .withValueFromStringFunction ([sp] (const juce::String& t) { return textValue (*sp, t); })));
    }
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { seqSourceId, 1 }, "Seq Source", juce::StringArray { "Internal", "MIDI", "Both" }, 2));
    for (int t = 0; t < kPads; ++t)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { seqMuteId (t), 1 }, juce::String ("Seq Mute ") + padName (t), false));
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { seqSoloId (t), 1 }, juce::String ("Seq Solo ") + padName (t), false));
    }
    return l;
}

MidnightZeroProcessor::MidnightZeroProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MidnightZero", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& s = specs()[(size_t) i];
        params[(size_t) i] = apvts.getParameter (s.id); raw[(size_t) i] = apvts.getRawParameterValue (s.id);
        glides[(size_t) i] = ! (s.unit == Unit::Integer || s.unit == Unit::Toggle || s.unit == Unit::Choice);
    }
    seqSource = apvts.getRawParameterValue (seqSourceId);
    for (int t = 0; t < kPads; ++t) { mutes[(size_t) t] = apvts.getRawParameterValue (seqMuteId (t)); solos[(size_t) t] = apvts.getRawParameterValue (seqSoloId (t)); }
    for (int s = 0; s < decu::kPatternSlots; ++s) slotKeys[(size_t) s].store (firstSlotKey + s);
    for (auto& c : ccMap) c.store (-1);
    noteHolds.fill (-1);
    markPatternsSaved();
    loadItem (Library::Kit, 0); loadItem (Library::Synth, 0);
    smooth (true);
}

void MidnightZeroProcessor::prepareToPlay (double sr, int block)
{
    rate = sr > 0 ? sr : 48000; smooth (true);
    synth.prepare (rate, live.data()); drums.prepare (rate, live.data()); fxSynth.prepare (rate); fxDrums.prepare (rate);
    send.setSize (2, juce::jmax (16, block)); songPos = 0;
}

void MidnightZeroProcessor::smooth (bool snap)
{
    for (size_t i = 0; i < (size_t) kNumParams; ++i)
    {
        const float t = raw[i]->load (std::memory_order_relaxed);
        live[i] = snap || ! glides[i] ? t : live[i] + (t - live[i]) * .35f;
    }
}

void MidnightZeroProcessor::setValue (int i, float v, bool gesture)
{
    auto* p = params[(size_t) i];
    if (gesture) p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (v));
    if (gesture) p->endChangeGesture();
}

//============================================================================== library
void MidnightZeroProcessor::apply (const std::map<int, float>& v, int padIndex)
{
    for (auto& [i, x] : v)
    {
        const int target = i <= -2 ? (padIndex >= 0 ? pad (padIndex, -2 - i) : -1) : i;
        if (target < 0) continue;
        auto* p = params[(size_t) target]; const float n = p->convertTo0to1 (x);
        if (std::abs (p->getValue() - n) > 1e-6f) p->setValueNotifyingHost (n);
    }
    snapNext = true;
}

std::map<int, float> MidnightZeroProcessor::collect (Library::Kind k, int p) const
{
    std::map<int, float> v;
    if (k == Library::Voice) { for (int f = 0; f < D_LEVEL; ++f) v[-2 - f] = value (pad (p, f)); return v; }   // level, pan and send stay with the pad
    for (int i = 0; i < kNumParams; ++i) if (k == Library::Synth ? isSynthPatchParam (i) : isKitParam (i)) v[i] = value (i);
    return v;
}

bool MidnightZeroProcessor::envelopesMatch() const
{
    for (int o = 1; o < 8; ++o) for (int i = 0; i < 4; ++i) if (std::abs (value (op (o, O_R1 + i)) - value (op (0, O_R1 + i))) > .4f || std::abs (value (op (o, O_L1 + i)) - value (op (0, O_L1 + i))) > .4f) return false;
    return true;
}
void MidnightZeroProcessor::linkEnvelopes (bool on, int from)
{
    if (on) for (int o = 0; o < 8; ++o) if (o != from) for (int i = 0; i < 4; ++i) for (int f : { O_R1 + i, O_L1 + i }) if (const float v = value (op (from, f)); v != value (op (o, f))) setValue (op (o, f), v);
    envLink = on; markStateChanged();
}

void MidnightZeroProcessor::loadItem (Library::Kind k, int index, int p)
{
    const auto& list = library.items (k);
    if (index < 0 || index >= (int) list.size()) return;
    const auto item = list[(size_t) index]; std::map<int, float> v;
    if (! library.read (k, item, v)) return;
    if (k == Library::Voice)
    {
        std::map<int, float> sound; for (auto& e : v) if (e.first <= -2 && -2 - e.first < D_LEVEL) sound.insert (e);
        apply (sound, p); voiceName[(size_t) p] = item.name;
    }
    else
    {
        if (k == Library::Synth) killNext = true;
        apply (v);
        if (k == Library::Synth) { envLink = envLink && envelopesMatch(); synthName = item.name; synthCategory = item.category; synthSnapshot = collect (k); }
        else { kitName = item.name; kitCategory = item.category; kitSnapshot = collect (k); for (auto& n : voiceName) n.clear(); }
    }
    ++libraryChanged; markStateChanged();
}

void MidnightZeroProcessor::stepItem (Library::Kind k, int delta)
{
    const auto& list = library.items (k); if (list.empty()) return;
    const auto& name = k == Library::Synth ? synthName : kitName; const auto& cat = k == Library::Synth ? synthCategory : kitCategory;
    int at = -1; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == name && list[i].category == cat) { at = (int) i; break; }
    const int n = (int) list.size(); loadItem (k, at < 0 ? (delta > 0 ? 0 : n - 1) : ((at + delta) % n + n) % n);
}

juce::Result MidnightZeroProcessor::saveItem (Library::Kind k, const juce::String& name, int p)
{
    const auto v = collect (k, p); auto r = library.save (k, name, v);
    if (r.wasOk())
    {
        const auto n = Library::cleanName (name);
        if (k == Library::Synth) { synthName = n; synthCategory = Library::userCategory; synthSnapshot = v; }
        else if (k == Library::Kit) { kitName = n; kitCategory = Library::userKits; kitSnapshot = v; }
        else voiceName[(size_t) p] = n;
        ++libraryChanged; markStateChanged();
    }
    return r;
}

void MidnightZeroProcessor::initItem (Library::Kind k)
{
    std::map<int, float> v; for (int i = 0; i < kNumParams; ++i) if (k == Library::Synth ? isSynthPatchParam (i) : isKitParam (i)) v[i] = specs()[(size_t) i].def;
    apply (v); if (k == Library::Synth) envLink = envLink && envelopesMatch();
    (k == Library::Synth ? synthName : kitName) = k == Library::Synth ? "Init Patch" : "Init Kit"; (k == Library::Synth ? synthCategory : kitCategory) = "Init";
    (k == Library::Synth ? synthSnapshot : kitSnapshot) = collect (k); ++libraryChanged;
}

bool MidnightZeroProcessor::modified (Library::Kind k) const
{
    for (auto& [i, x] : k == Library::Synth ? synthSnapshot : kitSnapshot)
    { const auto& s = specs()[(size_t) i]; if (std::abs (value (i) - x) > (s.max - s.min) * 1e-4f) return true; }
    return false;
}

void MidnightZeroProcessor::applyRouting (int a)
{
    a = juce::jlimit (0, (int) algorithms().size() - 1, a); const auto& r = algorithms()[(size_t) a];
    setValue (S_ALGO, (float) a); setValue (S_CARRIERS, r.carriers); for (int o = 0; o < 8; ++o) setValue (S_MOD1 + o, r.mods[(size_t) o]);
    setValue (S_FBSRC, (float) r.fbSrc); setValue (S_FBDST, (float) r.fbDst);
}

//============================================================================== MIDI
int MidnightZeroProcessor::slotForNote (int note) const noexcept
{
    for (int s = 0; s < decu::kPatternSlots; ++s) if (note >= 0 && slotKeys[(size_t) s].load (std::memory_order_relaxed) == note) return s;
    return -1;
}
void MidnightZeroProcessor::assignSlotKey (int slot, int note)
{
    if (slot < 0 || slot >= decu::kPatternSlots) return;
    note = juce::jlimit (-1, 127, note); const int old = slotKeys[(size_t) slot].load();
    for (int s = 0; s < decu::kPatternSlots; ++s) if (s != slot && note >= 0 && slotKeys[(size_t) s].load() == note) slotKeys[(size_t) s].store (old);
    slotKeys[(size_t) slot].store (note); noteMap.clearNote (note);
}
void MidnightZeroProcessor::resetSlotKeys()
{
    for (auto& k : slotKeys) k.store (-1);
    for (int s = 0; s < decu::kPatternSlots; ++s) assignSlotKey (s, firstSlotKey + s);
}

void MidnightZeroProcessor::hit (int p, float vel, float semis)
{
    if (p < 0 || p >= kPads) return;
    hitCount[(size_t) p].fetch_add (1, std::memory_order_relaxed); drums.trigger (p, vel, semis);
}

template <typename F> void MidnightZeroProcessor::drumNote (const juce::MidiMessage& m, int pos, decu::Sequencer::Source source, F& fire)
{
    const int note = m.getNoteNumber();
    if (m.isNoteOff())
    {
        auto& h = noteHolds[(size_t) note]; if (h >= 0) sequencer.keyUp (h); h = -1; return;
    }
    if (! m.isNoteOn()) return;
    if (const int s = learnSlot.exchange (-1); s >= 0) { assignSlotKey (s, note); lastLearnedNote = note; ++learnCount; return; }
    const int armed = learnPad.exchange (-1);
    if (armed >= 0) { assignPadNote (armed, note); lastLearnedNote = note; ++learnCount; }
    if (const int s = slotForNote (note); s >= 0) { noteHolds[(size_t) note] = (int8_t) s; sequencer.keyDown (s, pos, rate, fire); playRequested = false; return; }
    const int p = noteMap.padForNote (note);
    if (p < 0 || (source == decu::Sequencer::SourceInternal && armed < 0)) return;
    float semis = 0; DrumEngine::gmOffset (note, semis);
    hit (p, m.getFloatVelocity(), semis);
    if (recEnabled.load() && sequencer.recordHit (p, pos, (uint8_t) m.getVelocity())) ++recordedHits;
}

void MidnightZeroProcessor::handleMidi (const juce::MidiMessage& m, int, bool drum)
{
    if (m.isSysEx() && m.getRawDataSize() <= (int) sysex.size() && sysexSize.load() == 0)
    {
        std::copy (m.getRawData(), m.getRawData() + m.getRawDataSize(), sysex.begin()); sysexSize.store (m.getRawDataSize()); return;
    }
    if (m.isController())
    {
        const int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc < 120)
        {
            if (const int a = learnCc.exchange (-1); a >= 0) { clearCcForParam (a); ccMap[(size_t) cc].store (a); ++learnCount; }
            if (const int p = ccMap[(size_t) cc].load(); p >= 0) { edit (p, (float) v / 127.f); return; }
        }
        if (cc == 1) synth.setWheel ((float) v / 127.f);
        if (cc == 64) synth.setSustain (v >= 64);
    }
    if (m.isAllNotesOff() || m.isAllSoundOff()) { synth.allNotesOff(); sequencer.allKeysUp(); noteHolds.fill (-1); }
    if (drum) return;
    if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel()) synth.setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.f);
    else if (m.isChannelPressure()) synth.setPressure ((float) m.getChannelPressureValue() / 127.f);
    else if (m.isAftertouch()) synth.setPressure ((float) m.getAfterTouchValue() / 127.f);
}

bool MidnightZeroProcessor::takeSysex (juce::MemoryBlock& out)
{
    const int n = sysexSize.load(); if (n <= 0) return false;
    out.replaceAll (sysex.data(), (size_t) n); sysexSize.store (0); return true;
}

//============================================================================== audio
void MidnightZeroProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(); buffer.clear(); if (n == 0) return;
    if (send.getNumSamples() < n) send.setSize (2, n, false, false, true);
    send.clear();
    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0); float* sL = send.getWritePointer (0); float* sR = send.getWritePointer (1);
    keyboard.processNextMidiBuffer (midi, 0, n, true);

    decu::Sequencer::Transport tr;
    if (auto* h = getPlayHead()) if (auto pos = h->getPosition())
    {
        if (auto b = pos->getBpm(); b && *b > 0) { hostBpm = *b; hostTempoKnown = true; }
        tr.playing = pos->getIsPlaying();
        if (auto q = pos->getPpqPosition()) tr.ppq = *q; else tr.playing = false;
        tr.looping = pos->getIsLooping(); if (auto l = pos->getLoopPoints()) { tr.loopStart = l->ppqStart; tr.loopEnd = l->ppqEnd; }
    }
    const bool host = tr.playing, sync = value (G_SYNC) > .5f;
    const double bpm = host || (sync && hostTempoKnown) ? hostBpm : (double) value (G_TEMPO);
    tr.ppqPerSample = bpm / 60.0 / rate; uiTempo = bpm; uiHostTempoKnown = hostTempoKnown;

    const bool drum = isDrums();
    if (drum != wasDrums) { synth.reset(); drums.reset(); fxSynth.clear(); fxDrums.clear(); sequencer.allKeysUp(); playRequested = false; songPlaying = false; noteHolds.fill (-1); wasDrums = drum; }
    if (killNext.exchange (false)) synth.allNotesOff();
    if (snapNext.exchange (false)) smooth (true);
    synth.setHq (value (G_HQ) > .5f); synth.setTuning (value (G_TUNE));

    if (! drum)
    {
        const double ppq = host && sync ? tr.ppq : -1.0;
        auto render = [&] (int from, int to)
        {
            for (int i = from; i < to; i += 64)
            { const int c = juce::jmin (64, to - i); smooth (false); synth.render (L + i, R + i, c, bpm, ppq < 0 ? -1.0 : ppq + i * tr.ppqPerSample); fxSynth.process (L + i, R + i, L + i, R + i, c, live.data() + kSynthFx, bpm); }
        };
        int at = 0;
        for (const auto meta : midi) { const int p = juce::jlimit (0, n - 1, meta.samplePosition); if (p > at) { render (at, p); at = p; } handleMidi (meta.getMessage(), p, false); }
        render (at, n);
    }
    else
    {
        for (int p = 0; p < kPads; ++p) if (const float v = pendingAudition[(size_t) p].exchange (0); v > 0) hit (p, v);
        if (host != wasHostPlaying) { if (! host) { sequencer.allKeysUp(); noteHolds.fill (-1); } playRequested = false; }
        wasHostPlaying = host;
        bool freeRun = false;
        if (! host && (playRequested.load() || sequencer.hasHeldKeys()))
        {
            if (! freeRunning) freePpq = 0;
            freeRun = true; tr.playing = true; tr.ppq = freePpq; tr.looping = false; tr.freeRunning = true; tr.playSelected = playRequested.load(); freePpq += n * tr.ppqPerSample;
        }
        freeRunning = freeRun; uiFreeRunning = freeRun;
        const auto source = (decu::Sequencer::Source) juce::jlimit (0, 2, juce::roundToInt (seqSource->load()));
        uint32_t mute = 0, solo = 0; for (int t = 0; t < kPads; ++t) { if (mutes[(size_t) t]->load() > .5f) mute |= 1u << t; if (solos[(size_t) t]->load() > .5f) solo |= 1u << t; }
        if (solo) mute |= ~solo;
        sequencer.beginBlock (tr, n, source, mute);

        // everything that can hit a pad reports here with its sample; audio is rendered up to each hit first
        int at = 0;
        auto render = [&] (int to) { while (at < to) { const int c = juce::jmin (64, to - at); smooth (false); drums.render (L + at, R + at, sL + at, sR + at, c); fxDrums.process (L + at, R + at, sL + at, sR + at, c, live.data() + kDrumFx, bpm); at += c; } };
        auto fire = [&] (int s, int track, uint8_t vel) { render (juce::jlimit (at, n, s)); hit (track, (float) vel / 127.f); };
        if (const auto shots = rollShots.exchange (0); shots && ! tr.playing) for (int t = 0; t < kPads; ++t) if ((shots >> t) & 1u) hit (t, .8f);

        // MIDI file: hits due in this block, merged with the sequencer in time order
        std::array<std::pair<int, MidiSong::Hit>, 256> due; int numDue = 0;
        {
            const juce::SpinLock::ScopedTryLockType lock (songLock); const bool play = songPlaying.load();
            if (lock.isLocked() && song && play)
            {
                if (! songWas) songPos = 0;
                const double end = songPos + n * tr.ppqPerSample; const double len = song->beats;
                for (int pass = 0; pass < 2; ++pass)
                {
                    const double off = pass * len; auto it = std::lower_bound (song->hits.begin(), song->hits.end(), songPos - off, [] (const MidiSong::Hit& h, double b) { return h.beat < b; });
                    for (; it != song->hits.end() && it->beat + off < end && numDue < 256; ++it) due[(size_t) numDue++] = { juce::jlimit (0, n - 1, (int) ((it->beat + off - songPos) / tr.ppqPerSample)), *it };
                }
                songPos = end >= len ? end - len : end; songBeat = songPos;
            }
            songWas = play;
        }
        int d = 0, seqAt = 0;
        auto advance = [&] (int to)
        {
            for (; d < numDue && due[(size_t) d].first <= to; ++d)
            {
                const int s = due[(size_t) d].first; if (s > seqAt) { sequencer.run (seqAt, s, fire); seqAt = s; }
                render (juce::jmax (at, s)); const int nt = due[(size_t) d].second.note; float semi = 0; DrumEngine::gmOffset (nt, semi); hit (noteMap.padForNote (nt), (float) due[(size_t) d].second.vel / 127.f, semi);
            }
            if (to > seqAt) { sequencer.run (seqAt, to, fire); seqAt = to; }
        };
        for (const auto meta : midi)
        {
            const int p = juce::jlimit (0, n - 1, meta.samplePosition); advance (p); render (juce::jmax (at, p));
            const auto m = meta.getMessage(); if (m.isNoteOnOrOff()) drumNote (m, p, source, fire); else handleMidi (m, p, true);
        }
        advance (n); render (n);
        if (sequencer.songFinished.exchange (false) && freeRun) playRequested = false;
    }

    const float vol = live[G_VOLUME] * live[G_VOLUME] * 1.78f; float pl = 0, pr = 0; int sp = scopePos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        L[i] = softClip (L[i] * vol); if (R != L) R[i] = softClip (R[i] * vol);
        pl = juce::jmax (pl, std::abs (L[i])); pr = juce::jmax (pr, std::abs (R[i]));
        if ((i & 1) == 0) { scope[(size_t) sp].store ((L[i] + R[i]) * .5f, std::memory_order_relaxed); sp = (sp + 1) % kScope; }
    }
    scopePos.store (sp, std::memory_order_relaxed); meterL.store (juce::jmax (pl, meterL.load() * .9f)); meterR.store (juce::jmax (pr, meterR.load() * .9f));
}

//============================================================================== MIDI files
juce::Result MidnightZeroProcessor::loadMidiFile (const juce::File& f)
{
    juce::FileInputStream in (f); juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in)) return juce::Result::fail ("That isn't a MIDI file I can read.");
    const double tpq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 480; auto s = std::make_shared<MidiSong>(); s->name = f.getFileNameWithoutExtension();
    bool haveTempo = false, haveTen = false;
    for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* e : *mf.getTrack (t)) { if (! haveTempo && e->message.isTempoMetaEvent()) { s->bpm = 60.0 / e->message.getTempoSecondsPerQuarterNote(); haveTempo = true; } if (e->message.isNoteOn() && e->message.getChannel() == 10) haveTen = true; }
    for (int t = 0; t < mf.getNumTracks(); ++t) for (auto* e : *mf.getTrack (t))
        if (e->message.isNoteOn() && (! haveTen || e->message.getChannel() == 10)) s->hits.push_back ({ e->message.getTimeStamp() / tpq, (uint8_t) e->message.getNoteNumber(), e->message.getVelocity() });
    if (s->hits.empty()) return juce::Result::fail ("No notes in that MIDI file.");
    std::stable_sort (s->hits.begin(), s->hits.end(), [] (auto& a, auto& b) { return a.beat < b.beat; });
    s->beats = juce::jmax (4.0, std::ceil ((s->hits.back().beat + .01) / 4.0) * 4.0);
    songPlaying = false;
    { const juce::SpinLock::ScopedLockType lock (songLock); song = s; }
    if (haveTempo) setValue (G_TEMPO, (float) juce::jlimit (40.0, 300.0, s->bpm));
    ++libraryChanged; return juce::Result::ok();
}

int MidnightZeroProcessor::songToPatterns()
{
    const auto s = song; if (! s) return 0;
    const int slots = juce::jlimit (1, decu::kPatternSlots, (int) std::ceil (s->beats / 16.0));
    for (int i = 0; i < slots; ++i)
    {
        auto& p = sequencer.patterns[(size_t) i]; p.clear();
        const double left = s->beats - i * 16.0; const int len = juce::jlimit (16, 64, (int) std::ceil (left / 4.0) * 16);
        for (int t = 0; t < kPads; ++t) p.length[t] = (uint8_t) len;
    }
    for (auto& h : s->hits)
    {
        const int pd = noteMap.padForNote (h.note); if (pd < 0) continue;
        const double pos = h.beat * 4.0; int step = (int) std::floor (pos + .5); int shift = juce::jlimit (-7, 7, juce::roundToInt ((pos - step) * 8.0));
        const int slot = step / 64; if (slot >= slots) continue;
        auto& p = sequencer.patterns[(size_t) slot]; if (p.velocity[pd][step % 64].load() < h.vel) { p.velocity[pd][step % 64] = (uint8_t) juce::jmax (1, (int) h.vel); p.shift[pd][step % 64] = (int8_t) shift; }
    }
    sequencer.clearSong(); for (int i = 0; i < slots; ++i) sequencer.song[(size_t) i] = (int8_t) i;
    if (slots < decu::kSongLength) sequencer.song[(size_t) slots] = decu::kSongLoop;
    sequencer.songMode = slots > 1; sequencer.selectedSlot = 0; songPlaying = false; markStateChanged(); return slots;
}

//============================================================================== state
void MidnightZeroProcessor::getStateInformation (juce::MemoryBlock& out)
{
    auto s = apvts.copyState();
    s.setProperty ("noteMap", juce::String (noteMap.toString()), nullptr);
    juce::StringArray keys, ccs, voices; for (int i = 0; i < decu::kPatternSlots; ++i) keys.add (juce::String (getSlotKey (i)));
    for (int c = 0; c < 120; ++c) if (const int p = ccMap[(size_t) c].load(); p >= 0) ccs.add (juce::String (c) + "=" + specs()[(size_t) p].id);
    for (auto& v : voiceName) voices.add (v);
    s.setProperty ("slotKeys", keys.joinIntoString (","), nullptr); s.setProperty ("ccMap", ccs.joinIntoString (","), nullptr); s.setProperty ("voices", voices.joinIntoString ("|"), nullptr);
    s.setProperty ("synthName", synthName, nullptr); s.setProperty ("synthCat", synthCategory, nullptr); s.setProperty ("kitName", kitName, nullptr); s.setProperty ("kitCat", kitCategory, nullptr);
    s.setProperty ("synthMod", modified (Library::Synth), nullptr); s.setProperty ("kitMod", modified (Library::Kit), nullptr);
    s.setProperty ("patternSetName", patternSetName, nullptr); s.setProperty ("patternSetModified", patternsModified(), nullptr);
    s.setProperty ("envLink", envLink.load(), nullptr); s.setProperty ("page0", uiPage[0], nullptr); s.setProperty ("page1", uiPage[1], nullptr); s.setProperty ("uiBar", uiBar, nullptr); s.setProperty ("uiScale", uiScale, nullptr);
    s.appendChild (patternsToTree(), nullptr);
    if (auto x = s.createXml()) copyXmlToBinary (*x, out);
}

void MidnightZeroProcessor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (! x || ! x->hasTagName (apvts.state.getType())) return;
    auto s = juce::ValueTree::fromXml (*x);
    if (const auto m = s.getProperty ("noteMap").toString(); m.isNotEmpty()) noteMap.fromString (m.toStdString());
    const auto keys = juce::StringArray::fromTokens (s.getProperty ("slotKeys").toString(), ",", ""); for (int i = 0; i < juce::jmin (keys.size(), decu::kPatternSlots); ++i) slotKeys[(size_t) i].store (juce::jlimit (-1, 127, keys[i].getIntValue()));
    for (auto& c : ccMap) c.store (-1);
    for (auto& t : juce::StringArray::fromTokens (s.getProperty ("ccMap").toString(), ",", "")) { const int c = t.upToFirstOccurrenceOf ("=", false, false).getIntValue(), p = paramIndex (t.fromFirstOccurrenceOf ("=", false, false).toStdString()); if (c >= 0 && c < 120 && p >= 0) ccMap[(size_t) c].store (p); }
    const auto voices = juce::StringArray::fromTokens (s.getProperty ("voices").toString(), "|", ""); for (int i = 0; i < kPads; ++i) voiceName[(size_t) i] = voices[i];
    auto seq = s.getChildWithName ("Sequencer"); patternsFromTree (seq); if (seq.isValid()) s.removeChild (seq, nullptr);
    patternSetName = s.getProperty ("patternSetName").toString(); markPatternsSaved(); patternsForcedModified = (bool) s.getProperty ("patternSetModified", false);
    synthName = s.getProperty ("synthName", "Init Patch").toString(); synthCategory = s.getProperty ("synthCat").toString(); kitName = s.getProperty ("kitName", "Init Kit").toString(); kitCategory = s.getProperty ("kitCat").toString();
    envLink = (bool) s.getProperty ("envLink", false); uiPage[0] = juce::jlimit (0, 5, (int) s.getProperty ("page0", 0)); uiPage[1] = juce::jlimit (0, 4, (int) s.getProperty ("page1", 0)); uiBar = juce::jlimit (0, 3, (int) s.getProperty ("uiBar", 0)); uiScale = juce::jlimit (.5f, 1.5f, (float) s.getProperty ("uiScale", .8f));
    const bool sm = s.getProperty ("synthMod", false), km = s.getProperty ("kitMod", false);
    apvts.replaceState (s); snapNext = true;
    synthSnapshot = collect (Library::Synth); kitSnapshot = collect (Library::Kit);
    if (sm) synthSnapshot[S_LEVEL] = -1; if (km) kitSnapshot[kDrumLevel] = -1;   // still shown as edited
    ++libraryChanged;
}

juce::AudioProcessorEditor* MidnightZeroProcessor::createEditor() { return new MidnightZeroEditor (*this); }
