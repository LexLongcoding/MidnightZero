// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Library.h"

namespace
{
    struct Raw { const char* name; const char* category; const char* data; };
    const Raw synthRaw[] = {
#include "FactorySynth.inc"
    };
    const Raw kitRaw[] = {
#include "FactoryKits.inc"
    };
    const Raw voiceRaw[] = {
#include "FactoryVoices.inc"
    };
}

Library::Library() { refresh(); }

juce::File Library::root()   { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Midnight Zero"); }
juce::File Library::folder (Kind k) { return root().getChildFile (k == Synth ? "Patches" : k == Kit ? "Kits" : "Drum Voices"); }
juce::File Library::dxFolder() { return root().getChildFile ("DX7"); }
juce::String Library::cleanName (const juce::String& n) { return juce::File::createLegalFileName (n.trim()).trim().substring (0, 32); }
const char* Library::fieldName (int f)
{
    static const char* n[mz::D_COUNT] = { "model", "tune", "decay", "sweep", "stime", "fm", "ratio", "noise", "tone", "drive", "level", "pan", "send" };
    return n[f];
}

void Library::refresh()
{
    for (auto& l : lists) l.clear();
    for (auto& r : synthRaw) lists[Synth].push_back ({ r.name, r.category, r.data, {}, -1 });
    for (auto& r : kitRaw)   lists[Kit].push_back ({ r.name, r.category, r.data, {}, -1 });
    for (auto& r : voiceRaw) lists[Voice].push_back ({ r.name, r.category, r.data, {}, -1 });
    for (auto k : { Synth, Kit, Voice })
    {
        auto files = folder (k).findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension (k));
        files.sort();
        for (auto& f : files) lists[k].push_back ({ f.getFileNameWithoutExtension(), k == Synth ? userCategory : k == Kit ? userKits : userVoices, nullptr, f, -1 });
    }
    auto banks = dxFolder().findChildFiles (juce::File::findFiles, true, "*.syx;*.SYX;*.Syx");
    banks.sort();
    for (auto& f : banks)
    {
        if (f.getSize() > 4 * 1024 * 1024) continue;
        juce::MemoryBlock mb; if (! f.loadFileAsData (mb)) continue;
        const auto voices = mz::dx::parse (static_cast<const uint8_t*> (mb.getData()), mb.getSize());
        for (size_t i = 0; i < voices.size(); ++i)
            lists[Synth].push_back ({ juce::String (voices[i].name), "DX7: " + f.getFileNameWithoutExtension(), nullptr, f, (int) i });
    }
}

std::vector<juce::String> Library::categories (Kind k) const
{
    std::vector<juce::String> c;
    for (auto& i : lists[k]) if (std::find (c.begin(), c.end(), i.category) == c.end()) c.push_back (i.category);
    return c;
}

int Library::find (Kind k, const juce::String& name) const
{
    for (size_t i = lists[k].size(); i-- > 0;) if (lists[k][i].name.equalsIgnoreCase (name) && lists[k][i].dxIndex < 0) return (int) i;
    return -1;
}

bool Library::parse (const juce::String& text, std::map<int, float>& values)
{
    bool any = false;
    for (auto& t : juce::StringArray::fromTokens (text, " \r\n\t", ""))
        if (const int e = t.indexOfChar ('='); e > 0)
        {
            const auto id = t.substring (0, e).toStdString(); int i = mz::paramIndex (id);
            if (i < 0) for (int f = 0; f < mz::D_COUNT; ++f) if (id == fieldName (f)) i = -2 - f;   // drum voice field
            if (i != -1) { values[i] = t.substring (e + 1).getFloatValue(); any = true; }
        }
    return any;
}

bool Library::read (Kind k, const LibItem& item, std::map<int, float>& v) const
{
    v.clear();
    if (k != Voice) for (int i = 0; i < mz::kNumParams; ++i) if (k == Synth ? mz::isSynthPatchParam (i) : mz::isKitParam (i)) v[i] = mz::specs()[(size_t) i].def;
    if (item.factory != nullptr) return parse (item.factory, v);
    if (item.dxIndex >= 0)
    {
        juce::MemoryBlock mb; if (! item.file.loadFileAsData (mb)) return false;
        const auto voices = mz::dx::parse (static_cast<const uint8_t*> (mb.getData()), mb.getSize());
        if (item.dxIndex >= (int) voices.size()) return false;
        std::vector<float> p ((size_t) mz::kNumParams); mz::dx::toParams (voices[(size_t) item.dxIndex], p.data());
        for (auto& e : v) e.second = p[(size_t) e.first];
        return true;
    }
    const auto text = item.file.loadFileAsString();
    if (! text.startsWith ("MidnightZero")) return false;
    return parse (text, v);
}

juce::Result Library::save (Kind k, const juce::String& rawName, const std::map<int, float>& v)
{
    const auto name = cleanName (rawName);
    if (name.isEmpty()) return juce::Result::fail ("Please type a name.");
    const auto dir = folder (k); if (auto r = dir.createDirectory(); r.failed()) return r;
    juce::String t ("MidnightZero 1\n");
    for (auto& [i, x] : v)
    {
        const juce::String id = i <= -2 ? juce::String (fieldName (-2 - i)) : juce::String (mz::specs()[(size_t) i].id);
        t << id << "=" << juce::String (x, 5) << "\n";
    }
    if (! dir.getChildFile (name + extension (k)).replaceWithText (t)) return juce::Result::fail ("Couldn't write to " + dir.getFullPathName());
    refresh();
    return juce::Result::ok();
}

bool Library::remove (const LibItem& i)
{
    if (! i.isUser() || i.dxIndex >= 0) return false;
    const bool ok = i.file.moveToTrash() || i.file.deleteFile(); refresh(); return ok;
}

int Library::importSyx (const void* data, size_t size, const juce::String& name, juce::String& first)
{
    const auto voices = mz::dx::parse (static_cast<const uint8_t*> (data), size);
    if (voices.empty()) return 0;
    first = voices[0].name; dxFolder().createDirectory();
    auto f = dxFolder().getChildFile (cleanName (name.isEmpty() ? first : name) + ".syx");
    // Every bank is 4104 bytes, so compare what's inside: the same bank is reused, a different one gets its own file.
    const juce::MemoryBlock incoming (data, size); const auto same = [&incoming] (const juce::File& x) { juce::MemoryBlock b; return x.loadFileAsData (b) && b == incoming; };
    for (int i = 2; f.existsAsFile() && ! same (f); ++i) f = dxFolder().getChildFile (cleanName (name.isEmpty() ? first : name) + " " + juce::String (i) + ".syx");
    if (! f.replaceWithData (data, size)) return 0;
    lastImport = "DX7: " + f.getFileNameWithoutExtension();
    refresh();
    return (int) voices.size();
}

int Library::importSyx (const juce::File& f, juce::String& first)
{
    if (f.getSize() > 4 * 1024 * 1024) return 0;
    juce::MemoryBlock mb; if (! f.loadFileAsData (mb)) return 0;
    return importSyx (mb.getData(), mb.getSize(), f.getFileNameWithoutExtension(), first);
}
