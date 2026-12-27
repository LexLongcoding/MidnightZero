// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Patches, drum kits, drum voices and DX7 banks: the factory ones and the user's files. Message thread only.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "dsp/DxSysex.h"

struct LibItem
{
    juce::String name, category;
    const char* factory = nullptr;   // "id=value id=value ..."
    juce::File file;                 // user file, or the .syx a DX voice came from
    int dxIndex = -1;
    bool isUser() const { return factory == nullptr; }
};

class Library
{
public:
    enum Kind { Synth, Kit, Voice };
    Library();
    void refresh();

    const std::vector<LibItem>& items (Kind k) const { return lists[k]; }
    std::vector<juce::String> categories (Kind) const;
    int find (Kind, const juce::String& name) const;

    /** Writes an item's values over `values`. Missing parameters take their defaults; Voice items only name their fields. */
    bool read (Kind, const LibItem&, std::map<int, float>& values) const;
    static bool parse (const juce::String& text, std::map<int, float>& values);

    juce::Result save (Kind, const juce::String& name, const std::map<int, float>& values);
    bool remove (const LibItem&);

    /** Copies a .syx file into the DX7 folder and returns how many voices it holds (0: not a DX7 file). */
    juce::String lastImport;   // category of the bank importSyx added last
    int importSyx (const juce::File&, juce::String& firstVoice);
    int importSyx (const void* data, size_t size, const juce::String& name, juce::String& firstVoice);

    static juce::File folder (Kind);
    static juce::File dxFolder();
    static juce::File root();
    static juce::String cleanName (const juce::String&);
    static const char* extension (Kind k) { return k == Synth ? ".mzpatch" : k == Kit ? ".mzkit" : ".mzvoice"; }
    static const char* fieldName (int drumField);

    static constexpr const char* userCategory = "My Patches";
    static constexpr const char* userKits = "My Kits";
    static constexpr const char* userVoices = "My Voices";

private:
    std::vector<LibItem> lists[3];
};
