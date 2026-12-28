// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

struct UiContext
{
    explicit UiContext (MidnightZeroProcessor& p) : proc (p) {}
    MidnightZeroProcessor& proc; bool learnMode = false;
    std::function<void (const juce::String&, juce::Colour)> setLcd;
    std::function<void (int pad)> padClicked;
};
struct LearnTarget { juce::Component* comp = nullptr; int pad = -1, param = -1; };

/** A page. The step sequencer (from Decu6000) uses the same interface. */
class DecuView : public juce::Component
{
public:
    virtual void collectLearnTargets (std::vector<LearnTarget>&) {}
    virtual void refreshNotes() {}
    virtual void flashPad (int) {}
    virtual void tick() {}
};

/** Anything that shows and edits one parameter. Values are polled, so automation and patch changes just appear. */
class ParamWidget : public juce::Component, public juce::SettableTooltipClient
{
public:
    ParamWidget (UiContext&, int param, juce::Colour);
    virtual void poll();
    void setParam (int p) { index = p; last = -1e9f; refreshTip(); repaint(); }
    int param() const { return index; }
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); } void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    std::function<bool()> activeWhen; juce::String labelText; juce::Colour colour;
protected:
    const mz::Spec& spec() const { return mz::specs()[(size_t) index]; }
    juce::RangedAudioParameter* prm() const { return ctx.proc.param (index); }
    bool active() const { return ! activeWhen || activeWhen(); }
    juce::String valueString() const { return prm()->getCurrentValueAsText(); }
    void announce(); void showMenu(); void refreshTip(); void set01 (float);
    UiContext& ctx; int index; float last = -1e9f, dragStart = 0; bool hot = false, dragging = false, lastActive = true;
};

class Knob : public ParamWidget { public: using ParamWidget::ParamWidget; void paint (juce::Graphics&) override; };
class Toggle : public ParamWidget { public: using ParamWidget::ParamWidget; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override {} void mouseUp (const juce::MouseEvent&) override {} void mouseDoubleClick (const juce::MouseEvent&) override {} };
class Choice : public ParamWidget { public: using ParamWidget::ParamWidget; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override {} void mouseUp (const juce::MouseEvent&) override {} void mouseDoubleClick (const juce::MouseEvent&) override {} };
class Fader : public ParamWidget { public: using ParamWidget::ParamWidget; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void meter (float v) { if (std::abs (v - level) > .01f) { level = v; repaint(); } } private: float level = 0; void fromY (float); };

/** A plain faceplate key that does something when pressed. */
class PushKey : public juce::Component, public juce::SettableTooltipClient
{
public:
    PushKey (juce::String t, juce::Colour c, std::function<void()> f) : label (std::move (t)), colour (c), action (std::move (f)) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { down = false; repaint(); if (action && getLocalBounds().contains (e.getPosition())) action(); }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); } void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    void setLit (bool l) { if (l != lit) { lit = l; repaint(); } } void setLabel (const juce::String& t) { if (t != label) { label = t; repaint(); } }
    juce::String label, big; juce::Colour colour; std::function<void()> action; float fontSize = 14.f; bool chain = false;
private: bool lit = false, hot = false, down = false;
};

/** A page made of widgets on titled panels. */
class WidgetPage : public DecuView
{
public:
    explicit WidgetPage (UiContext& c) : ctx (c) {}
    void paint (juce::Graphics& g) override { for (auto& p : panels) Theme::panelBox (g, p.r.toFloat(), p.title, p.colour); }
    void tick() override { for (auto& w : widgets) w->poll(); }
    void collectLearnTargets (std::vector<LearnTarget>& v) override { for (auto& w : widgets) if (w->isVisible()) v.push_back ({ w.get(), -1, w->param() }); }
protected:
    struct Panel { juce::Rectangle<int> r; juce::String title; juce::Colour colour; };
    void box (int x, int y, int w, int h, const juce::String& t, juce::Colour c) { panels.push_back ({ { x, y, w, h }, t, c }); current = c; }
    template <typename W> W& add (int param, int x, int y, int w, int h, std::function<bool()> when = {}, juce::String label = {})
    { auto p = std::make_unique<W> (ctx, param, current); p->activeWhen = std::move (when); p->labelText = label; p->setBounds (x, y, w, h); addAndMakeVisible (*p); auto& r = *p; widgets.push_back (std::move (p)); return r; }
    std::function<bool()> on (int param) { return [this, param] { return ctx.proc.value (param) > .5f; }; }
    UiContext& ctx; std::vector<Panel> panels; std::vector<std::unique_ptr<ParamWidget>> widgets; juce::Colour current { Theme::orange };
};

juce::String padNoteText (const NoteMap&, int pad, bool withName);
juce::String noteName (int note);   // "C1 (36)" style, middle C = C3
