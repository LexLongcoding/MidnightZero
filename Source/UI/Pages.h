// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Widgets.h"

/** Four rates and four levels, drawn on green phosphor. Drag a point: across for its rate, up and down for its level. */
class EnvGraph : public juce::Component, public juce::SettableTooltipClient
{
public:
    EnvGraph (UiContext& c, int rate1, int level1, bool centred, juce::Colour col) : ctx (c), r1 (rate1), l1 (level1), pitch (centred), colour (col) { setTooltip ("Drag a point: left / right for its rate, up / down for its level"); }
    void setBase (int r, int l) { r1 = r; l1 = l; repaint(); }
    void paint (juce::Graphics&) override; void poll();
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    std::array<juce::Point<float>, 7> points() const; int nearest (juce::Point<float>) const;
    UiContext& ctx; int r1, l1; bool pitch; juce::Colour colour; int hover = -1, drag = -1; float r0 = 0, lv0 = 0, sig = -1;
};

/** The operator patch bay: glowing keys joined by cables. Drag from one operator to another to connect or disconnect. */
class AlgorithmGraph : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit AlgorithmGraph (UiContext&); void paint (juce::Graphics&) override; void poll();
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    std::function<void (int)> onSelect; int selected = 0;
private:
    int v (int i) const { return juce::roundToInt (ctx.proc.value (i)); } void layout(); int opAt (juce::Point<float>) const; void menu (int op);
    UiContext& ctx; std::array<juce::Point<float>, 8> pos {}; juce::int64 sig = -1; int from = -1, hover = -1; juce::Point<float> mouse; bool moved = false; float meters[8] {};
};

class OpsPage : public WidgetPage
{
public:
    explicit OpsPage (UiContext&); void paint (juce::Graphics&) override; void tick() override; void select (int op); void mouseDown (const juce::MouseEvent&) override;
private:
    juce::Rectangle<int> tab (int o) const { return { 514 + o * 112, 14, 106, 84 }; }
    AlgorithmGraph graph; EnvGraph env; std::vector<std::pair<ParamWidget*, int>> perOp; std::array<Fader*, 8> faders {}; int sel = 0; juce::String freq[8]; PushKey prev, next, pick, link; juce::String algoText; int waveShown = -1;
};
class TonePage : public WidgetPage { public: explicit TonePage (UiContext&); void paint (juce::Graphics&) override; void tick() override; private: float sig = 0; };
class MotionPage : public WidgetPage { public: explicit MotionPage (UiContext&); void paint (juce::Graphics&) override; void tick() override; private: EnvGraph peg; float sig = -1; };
class ArpPage : public WidgetPage { public: explicit ArpPage (UiContext&); void paint (juce::Graphics&) override; void tick() override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    private: juce::Rectangle<float> step (int) const; void edit (juce::Point<float>); int led = -2, dragStep = -1; float dragVal = 0, sig = 0; juce::Point<float> down; bool wasOn = false, moved = false; };
class FxPage : public WidgetPage { public: FxPage (UiContext&, int base); };

class BrowserPage : public DecuView, private juce::TextEditor::Listener
{
public:
    BrowserPage (UiContext&, Library::Kind); void paint (juce::Graphics&) override; void resized() override; void tick() override; void showCategory (const juce::String&);
private:
    struct List : juce::Component { BrowserPage& o; explicit List (BrowserPage& p) : o (p) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent& e) override; void mouseExit (const juce::MouseEvent&) override { o.hover = -1; repaint(); } };
    struct Cats : juce::Component { BrowserPage& o; explicit Cats (BrowserPage& p) : o (p) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; };
    void rebuild(); void textEditorTextChanged (juce::TextEditor&) override { rebuild(); } void save(); void loadDx(); int rowAt (juce::Point<int>) const;
    UiContext& ctx; Library::Kind kind; juce::Viewport view, catView; List list; Cats cats; juce::TextEditor search; std::vector<int> shown; std::vector<juce::String> catNames; juce::String category; int hover = -1, seen = -1;
    std::vector<std::unique_ptr<PushKey>> keys; std::unique_ptr<juce::FileChooser> chooser;
    static constexpr int cols = 4, rowH = 30;
};

/** Load, step and save the sound on one pad. */
void showVoiceMenu (UiContext&, int pad, juce::Component* target);
void stepVoice (UiContext&, int pad, int delta);
void saveVoice (UiContext&, int pad, juce::Component* parent);
void askName (juce::Component* parent, const juce::String& title, const juce::String& initial, std::function<void (juce::String)>);

class MidiBar : public juce::Component
{
public:
    explicit MidiBar (UiContext&); void paint (juce::Graphics&) override; void resized() override; void tick();
private: UiContext& ctx; PushKey load, play, copy; std::unique_ptr<juce::FileChooser> chooser; double shown = -1; int seen = -1;
};
class PadsPage : public WidgetPage
{
public:
    explicit PadsPage (UiContext&); void paint (juce::Graphics&) override; void tick() override; void mouseDown (const juce::MouseEvent&) override; void flashPad (int p) override { flash[(size_t) p] = 1.f; } void refreshNotes() override { repaint(); } void select (int);
private: juce::Rectangle<float> tile (int) const; std::array<float, 16> flash {}; std::vector<std::pair<ParamWidget*, int>> perPad; int sel = 0, seen = -1; PushKey prev, next, browse, save; MidiBar midi;
};
class RackPage : public WidgetPage
{
public:
    explicit RackPage (UiContext&); void paint (juce::Graphics&) override; void tick() override; void mouseDown (const juce::MouseEvent&) override; void flashPad (int p) override { flash[(size_t) p] = 1.f; }
private: juce::Rectangle<int> strip (int p) const { return { 16 + (p % 8) * 177, 4 + (p / 8) * 322, 170, 316 }; } std::array<float, 16> flash {}; int seen = -1; MidiBar midi;
};
