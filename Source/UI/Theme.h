// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The look: a car stereo at 2 a.m. Black faceplate, amber LCD, small lights in teal, violet and magenta.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace Theme
{
    const juce::Colour bg      { 0xff08080c };
    const juce::Colour face    { 0xff15151b };
    const juce::Colour panel   { 0xff14141b };
    const juce::Colour panelLo { 0xff0d0d12 };
    const juce::Colour line    { 0xff2a2a38 };
    const juce::Colour text    { 0xffd6dce6 };
    const juce::Colour dim     { 0xff868ca2 };
    const juce::Colour orange  { 0xffff8a3c };   // amber lamps
    const juce::Colour pink    { 0xffe4509e };
    const juce::Colour cyan    { 0xff3fd3cb };   // teal
    const juce::Colour violet  { 0xff8a78f0 };
    const juce::Colour green   { 0xff58e08a };   // phosphor
    const juce::Colour lcdBg   { 0xff0a0a10 };
    const juce::Colour learn   { 0xffffd75a };
    const juce::Colour lcdInk  { 0xff2a0a04 };

    constexpr int designWidth = 1440, designHeight = 900, headerHeight = 178;

    struct Typefaces { Typefaces(); juce::Typeface::Ptr logo, medium, bold; };
    using FontKeeper = juce::SharedResourcePointer<Typefaces>;
    juce::Font logo (float height);
    juce::Font display (float height, bool strong = false);
    juce::Font mono (float height);
    void dotMatrix (juce::Graphics&, juce::Rectangle<float>, const juce::String&, juce::Colour ink);

    void glow (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, float alpha);
    void panelBox (juce::Graphics&, juce::Rectangle<float>, const juce::String& title, juce::Colour accent);
    void knob (juce::Graphics&, juce::Rectangle<float> area, float pos, float origin, juce::Colour accent, bool active, bool hot);
    void key (juce::Graphics&, juce::Rectangle<float>, bool lit, bool hot, bool down, juce::Colour);
    juce::Image skyline (int w, int h, int seed);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        juce::Font getPopupMenuFont() override { return mono (16.f); }
        juce::Font getAlertWindowTitleFont() override { return display (20.f, true); }
        juce::Font getAlertWindowMessageFont() override { return mono (16.f); }
        juce::Font getAlertWindowFont() override { return mono (15.f); }
        juce::Font getTextButtonFont (juce::TextButton&, int) override { return display (15.f, true); }
        void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override { g.fillAll (juce::Colour (0xff101017)); g.setColour (line.brighter (.2f)); g.drawRect (0, 0, w, h); }
        void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    };
}
