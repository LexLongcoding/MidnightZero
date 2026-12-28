// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Uses the finished VST3 the way a DAW does: load, open the window, play, close, unload, quit.
//   MidnightZeroHostTest <plugin.vst3> [keep]     keep: quit with the plug-in still loaded, as some hosts do
// The program must end by itself. If it hangs, a DAW would too: run it with a time limit.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#if JUCE_WINDOWS
 #include <windows.h>
#endif

static void say (const juce::String& s) { std::cout << s << std::endl; }
static void pump (int ms) { const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms; while (juce::Time::getMillisecondCounter() < end) { juce::MessageManager::getInstance()->runDispatchLoopUntil (10); } }

int main (int argc, char** argv)
{
    if (argc < 2) return 2;
    const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[1])); const bool keep = argc > 2;
    int result = 0;
    {
        juce::ScopedJuceInitialiser_GUI gui; juce::VST3PluginFormat format; juce::OwnedArray<juce::PluginDescription> types; format.findAllTypesForFile (types, file.getFullPathName());
        if (types.isEmpty()) { say ("FAIL  not a plug-in: " + file.getFullPathName()); return 1; }
        for (int round = 0; round < 3; ++round)
        {
            juce::String error; auto a = format.createInstanceFromDescription (*types[0], 48000, 512, error), b = format.createInstanceFromDescription (*types[0], 48000, 512, error);
            if (a == nullptr || b == nullptr) { say ("FAIL  " + error); return 1; }
            juce::AudioBuffer<float> buffer (2, 512); a->prepareToPlay (48000, 512);
            for (auto* p : { a.get(), b.get() })
            {
                std::unique_ptr<juce::AudioProcessorEditor> e (p->createEditorIfNeeded()); if (e == nullptr) { result = 1; say ("FAIL  no window"); continue; }
                juce::DocumentWindow w ("Host", juce::Colours::black, 0, true); w.setUsingNativeTitleBar (true); w.setContentNonOwned (e.get(), true); w.setVisible (true); pump (600);
                for (int i = 0; i < 40; ++i) { juce::MidiBuffer m; if (i == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, .8f), 0); a->processBlock (buffer, m); }
                pump (300); w.clearContentComponent(); p->editorBeingDeleted (e.get()); e.reset();
            }
            a->releaseResources(); say ("ok    round " + juce::String (round + 1));
        }
       #if JUCE_WINDOWS
        if (keep) LoadLibraryW (file.getChildFile ("Contents/x86_64-win").getChildFile (file.getFileName()).getFullPathName().toWideCharPointer());
       #endif
        say (keep ? "quitting with it loaded" : "unloading");
    }
    say ("done"); return result;
}
