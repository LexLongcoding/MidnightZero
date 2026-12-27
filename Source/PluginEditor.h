// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "UI/Pages.h"
#include "UI/SeqView.h"

/** The orange window: patch name in dot matrix, and whatever you're turning. */
class Lcd : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Lcd (UiContext& c) : ctx (c) { setTooltip ("Click to choose a patch or kit"); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void show (const juce::String&, bool hold); void tick();
private: UiContext& ctx; juce::String name, top, info, message; int hold = 0; bool sticky = false;
};
/** The cassette door: the city outside, and the sound drawn across it. */
class Window : public juce::Component { public: explicit Window (UiContext& c) : ctx (c) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; void tick(); private: UiContext& ctx; juce::Image art; float artScale = 0; std::array<float, 256> wave {}; bool quiet = false; };
class ModeSwitch : public juce::Component, public juce::SettableTooltipClient { public: explicit ModeSwitch (UiContext& c) : ctx (c) { setTooltip ("Switch between the synthesizer and the drum machine"); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void tick() { if (const bool d = ctx.proc.isDrums(); d != was) { was = d; repaint(); } } private: UiContext& ctx; bool was = false; };
class Keys : public juce::MidiKeyboardComponent
{
public:
    explicit Keys (juce::MidiKeyboardState&);
    void drawWhiteNote (int, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour, juce::Colour) override; void drawBlackNote (int, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour) override;
};
class Wheel : public juce::Component { public: Wheel (bool springs, std::function<void (float)> f) : spring (springs), fn (std::move (f)) { v = spring ? .5f : 0; } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); } void mouseDrag (const juce::MouseEvent& e) override { v = juce::jlimit (0.f, 1.f, 1.f - (e.position.y - 6) / ((float) getHeight() - 12)); fn (v); repaint(); } void mouseUp (const juce::MouseEvent&) override { if (spring) { v = .5f; fn (v); repaint(); } } private: bool spring; std::function<void (float)> fn; float v; };

class MidnightZeroEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit MidnightZeroEditor (MidnightZeroProcessor&); ~MidnightZeroEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (Theme::bg); } void resized() override; bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override;
    void showPage (int page); void refresh() { timerCallback(); } OpsPage* opsPage() { return ops.get(); } BrowserPage* browser() { return patches.get(); }
private:
    struct Canvas : juce::Component { juce::Image face; float scale = 0; void paint (juce::Graphics&) override; };
    void timerCallback() override; void updatePages(); DecuView* current();
    MidnightZeroProcessor& proc; Theme::FontKeeper fonts; Theme::LookAndFeel lnf; UiContext ctx; Canvas canvas;
    Lcd lcd; Window window; ModeSwitch mode; std::vector<std::unique_ptr<ParamWidget>> front; std::array<std::unique_ptr<PushKey>, 6> pageKeys; PushKey prev, next, save, panic;
    std::unique_ptr<OpsPage> ops; std::unique_ptr<TonePage> tone; std::unique_ptr<MotionPage> motion; std::unique_ptr<ArpPage> arp; std::unique_ptr<FxPage> fx, dfx; std::unique_ptr<BrowserPage> patches, kits; std::unique_ptr<PadsPage> pads; std::unique_ptr<RackPage> rack; std::unique_ptr<SeqView> seq;
    Keys keys; Wheel bend, wheel; bool drums = false; std::array<int, 16> hits {}; int learned = 0; juce::TooltipWindow tips { this, 800 }; juce::MemoryBlock autosave; int ticks = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidnightZeroEditor)
};
