// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Drum patterns: saving, loading and files. From Decu6000 (github.com/LexLongcoding/Decu6000, AGPL-3.0-or-later).
#include "PluginProcessor.h"

// Patterns: only slots that differ from empty; steps as hex pairs (velocity, probability), like Dzira.
juce::ValueTree MidnightZeroProcessor::patternsToTree() const
{
    juce::ValueTree seq ("Sequencer");
    seq.setProperty ("selected", sequencer.selectedSlot.load(), nullptr);
    {
        // song: entries as hex bytes (00-0f = pattern, fe = LOOP, ff = END), trailing ENDs left out
        const int end = sequencer.songEnd();
        juce::String song;
        for (int i = 0; i < juce::jmin (end + 1, decu::kSongLength); ++i)
            song << juce::String::toHexString (static_cast<int> (static_cast<uint8_t> (sequencer.song[static_cast<size_t> (i)].load()))).paddedLeft ('0', 2);
        seq.setProperty ("song", song, nullptr);
        seq.setProperty ("songMode", sequencer.songMode.load(), nullptr);
        seq.setProperty ("rollRate", sequencer.rollRate.load(), nullptr);
    }
    for (int slot = 0; slot < decu::kPatternSlots; ++slot)
    {
        const auto& p = sequencer.patterns[static_cast<size_t> (slot)];
        if (p.isEmpty())
            continue;

        juce::ValueTree pat ("Pattern");
        pat.setProperty ("slot", slot, nullptr);
        pat.setProperty ("swing", static_cast<int> (p.shuffle.load()), nullptr);
        juce::StringArray lengths;
        int swingMask = 0;
        for (int t = 0; t < decu::kSeqTracks; ++t)
        {
            lengths.add (juce::String (static_cast<int> (p.length[t].load())));
            if (p.swing[t].load()) swingMask |= 1 << t;

            juce::String steps;
            bool anyStep = false;
            for (int st = 0; st < decu::kSeqSteps; ++st)
            {
                anyStep = anyStep || p.velocity[t][st].load() != 0 || p.probability[t][st].load() != 100;
                steps << juce::String::toHexString (static_cast<int> (p.velocity[t][st].load())).paddedLeft ('0', 2)
                      << juce::String::toHexString (static_cast<int> (p.probability[t][st].load())).paddedLeft ('0', 2);
            }
            if (anyStep)
                pat.setProperty (trackKey (t), steps, nullptr);

            // roll + shift: one hex pair per step, (roll << 4) | (shift + 7); only if any is set
            juce::String timing;
            bool anyTiming = false;
            for (int st = 0; st < decu::kSeqSteps; ++st)
            {
                const int r = p.roll[t][st].load(), sh = p.shift[t][st].load();
                anyTiming = anyTiming || r != 0 || sh != 0;
                timing << juce::String::toHexString ((r << 4) | (sh + decu::kMaxShift)).paddedLeft ('0', 2);
            }
            if (anyTiming)
                pat.setProperty (juce::String (trackKey (t)) + "_timing", timing, nullptr);
        }
        pat.setProperty ("lengths", lengths.joinIntoString (","), nullptr);
        if (swingMask != (1 << decu::kSeqTracks) - 1)
            pat.setProperty ("swingTracks", swingMask, nullptr);   // only written when a track has swing off
        seq.appendChild (pat, nullptr);
    }
    return seq;
}

void MidnightZeroProcessor::patternsFromTree (const juce::ValueTree& seq)
{
    for (auto& p : sequencer.patterns)
        p.clear();
    sequencer.clearSong();
    sequencer.songMode = false;
    if (! seq.isValid())
        return;

    sequencer.selectedSlot = juce::jlimit (0, decu::kPatternSlots - 1, static_cast<int> (seq.getProperty ("selected", 0)));
    if (seq.hasProperty ("song"))
    {
        const auto song = seq.getProperty ("song").toString();
        for (int i = 0; i < decu::kSongLength; ++i)
        {
            int8_t e = decu::kSongEnd;
            if ((i + 1) * 2 <= song.length())
            {
                const int b = song.substring (i * 2, i * 2 + 2).getHexValue32();
                e = b < decu::kPatternSlots ? static_cast<int8_t> (b) : (b == 0xfe ? decu::kSongLoop : decu::kSongEnd);
            }
            sequencer.song[static_cast<size_t> (i)] = e;
        }
    }
    sequencer.songMode = static_cast<bool> (seq.getProperty ("songMode", false));
    sequencer.rollRate = juce::jlimit (0, decu::kLiveRollRates - 1, static_cast<int> (seq.getProperty ("rollRate", 5)));

    for (const auto& pat : seq)
    {
        if (! pat.hasType ("Pattern"))
            continue;
        const int slot = static_cast<int> (pat.getProperty ("slot", -1));
        if (slot >= 0 && slot < decu::kPatternSlots)
            patternFromTree (pat, sequencer.patterns[static_cast<size_t> (slot)]);
    }
}

void MidnightZeroProcessor::patternFromTree (const juce::ValueTree& pat, decu::Pattern& p)
{
    p.clear();
    p.shuffle = static_cast<uint8_t> (juce::jlimit (0, 127, static_cast<int> (pat.getProperty ("swing", 0))));
    const int swingMask = static_cast<int> (pat.getProperty ("swingTracks", (1 << decu::kSeqTracks) - 1));
    const auto lengths = juce::StringArray::fromTokens (pat.getProperty ("lengths").toString(), ",", "");
    for (int t = 0; t < decu::kSeqTracks; ++t)
    {
        p.swing[t] = ((swingMask >> t) & 1) != 0;
        if (t < lengths.size())
            p.length[t] = static_cast<uint8_t> (juce::jlimit (1, decu::kSeqSteps, lengths[t].getIntValue()));
        const auto steps = pat.getProperty (trackKey (t)).toString();
        for (int st = 0; st < decu::kSeqSteps && (st + 1) * 4 <= steps.length(); ++st)
        {
            p.velocity[t][st] = static_cast<uint8_t> (juce::jlimit (0, 127, steps.substring (st * 4, st * 4 + 2).getHexValue32()));
            p.probability[t][st] = static_cast<uint8_t> (juce::jlimit (0, 100, steps.substring (st * 4 + 2, st * 4 + 4).getHexValue32()));
        }
        const auto timing = pat.getProperty (juce::String (trackKey (t)) + "_timing").toString();
        for (int st = 0; st < decu::kSeqSteps && (st + 1) * 2 <= timing.length(); ++st)
        {
            const int b = timing.substring (st * 2, st * 2 + 2).getHexValue32();
            p.roll[t][st] = static_cast<uint8_t> (juce::jlimit (0, decu::kRollOptions - 1, b >> 4));
            p.shift[t][st] = static_cast<int8_t> (juce::jlimit (-decu::kMaxShift, decu::kMaxShift, (b & 15) - decu::kMaxShift));
        }
    }
}

juce::File MidnightZeroProcessor::getPatternFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Midnight Zero").getChildFile ("Patterns");
}

std::vector<MidnightZeroProcessor::PatternFileInfo> MidnightZeroProcessor::listPatternFiles()
{
    std::vector<PatternFileInfo> out;
    auto files = getPatternFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + patternFileExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    for (const auto& f : files)
    {
        // a single pattern says so in its root tag; read just enough of the file to find out
        const auto head = f.loadFileAsString().substring (0, 300);
        out.push_back ({ f, f.getFileNameWithoutExtension().toUpperCase(), head.contains ("kind=\"pattern\"") });
    }
    return out;
}

juce::String MidnightZeroProcessor::patternContent() const
{
    auto tree = patternsToTree();
    tree.removeProperty ("selected", nullptr);   // picking a slot isn't a change to the patterns
    return tree.toXmlString();
}

bool MidnightZeroProcessor::patternsModified() const
{
    return patternsForcedModified || patternContent() != patternSnapshot;
}

void MidnightZeroProcessor::markPatternsSaved()
{
    patternSnapshot = patternContent();
    patternsForcedModified = false;
}

bool MidnightZeroProcessor::savePatternSet (const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    auto xml = patternsToTree().createXml();
    if (xml == nullptr || ! xml->writeTo (file))
        return false;
    patternSetName = file.getFileNameWithoutExtension().toUpperCase();
    markPatternsSaved();
    return true;
}

bool MidnightZeroProcessor::saveSinglePattern (int slot, const juce::File& file)
{
    if (slot < 0 || slot >= decu::kPatternSlots)
        return false;
    // the set format with one pattern in it, marked as a single pattern
    auto full = patternsToTree();
    juce::ValueTree one ("Sequencer");
    one.setProperty ("kind", "pattern", nullptr);
    for (const auto& pat : full)
        if (static_cast<int> (pat.getProperty ("slot", -1)) == slot)
            one.appendChild (pat.createCopy(), nullptr);
    file.getParentDirectory().createDirectory();
    auto xml = one.createXml();
    return xml != nullptr && xml->writeTo (file);
}

MidnightZeroProcessor::PatternLoad MidnightZeroProcessor::loadPatternFile (const juce::File& file, int slotForSingle)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("Sequencer"))
        return PatternLoad::Failed;
    const auto tree = juce::ValueTree::fromXml (*xml);

    if (tree.getProperty ("kind").toString() == "pattern")
    {
        // one pattern: into the chosen slot, the rest stays
        if (slotForSingle < 0 || slotForSingle >= decu::kPatternSlots)
            return PatternLoad::Failed;
        static decu::Pattern loaded;   // decoded off to the side (large; message thread only), then copied in
        loaded.clear();
        if (tree.getNumChildren() > 0)
            patternFromTree (tree.getChild (0), loaded);
        sequencer.patterns[static_cast<size_t> (slotForSingle)].copyFrom (loaded);
        return PatternLoad::Single;
    }

    const int keepSelected = sequencer.selectedSlot.load();
    patternsFromTree (tree);
    sequencer.selectedSlot = keepSelected;
    patternSetName = file.getFileNameWithoutExtension().toUpperCase();
    markPatternsSaved();
    return PatternLoad::Set;
}

void MidnightZeroProcessor::newPatternSet()
{
    const int keepSelected = sequencer.selectedSlot.load();
    patternsFromTree ({});
    sequencer.selectedSlot = keepSelected;
    patternSetName.clear();
    markPatternsSaved();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MidnightZeroProcessor();
}
