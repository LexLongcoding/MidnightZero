// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pages.h"
#include <complex>
using namespace Theme; using namespace mz;

static void crt (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (juce::Colour (0xff050a08).interpolatedWith (c, .03f)); g.fillRoundedRectangle (r, 6);
    g.setColour (c.withAlpha (.055f)); for (float y = r.getY() + 3; y < r.getBottom() - 2; y += 3) g.drawHorizontalLine ((int) y, r.getX() + 2, r.getRight() - 2);
    g.setColour (c.withAlpha (.09f)); for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (float) i / 8.f), r.getY() + 2, r.getBottom() - 2);
    g.setColour (line); g.drawRoundedRectangle (r.reduced (.5f), 6, 1);
}
static void beam (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w = 1.8f)
{ g.setColour (c.withAlpha (.16f)); g.strokePath (p, juce::PathStrokeType (w * 4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (c.interpolatedWith (juce::Colours::white, .25f)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }

//============================================================================== envelope graph
std::array<juce::Point<float>, 7> EnvGraph::points() const
{
    auto r = getLocalBounds().toFloat().reduced (14, 14); std::array<float, 4> w {}, l {}; float sum = 0;
    for (int i = 0; i < 4; ++i) { w[(size_t) i] = .06f + (1.f - ctx.proc.value (r1 + i) / 99.f); l[(size_t) i] = ctx.proc.value (l1 + i) / 99.f; sum += i < 3 ? w[(size_t) i] : 0; }
    const float unit = r.getWidth() * .235f; auto y = [&] (float v) { return r.getBottom() - v * r.getHeight(); }; std::array<juce::Point<float>, 7> p; float x = r.getX();
    p[0] = { x, y (l[3]) }; for (size_t i = 0; i < 3; ++i) { x += w[i] * unit * .85f; p[i + 1] = { x, y (l[i]) }; }
    p[4] = { x + r.getWidth() * .10f, y (l[2]) }; p[5] = { p[4].x + w[3] * unit * .85f, y (l[3]) }; p[6] = { r.getRight(), y (l[3]) }; return p;
}
void EnvGraph::poll() { float s = 0; for (int i = 0; i < 4; ++i) s = s * 101.3f + ctx.proc.value (r1 + i) * 1.7f + ctx.proc.value (l1 + i); if (s != sig) { sig = s; repaint(); } }
void EnvGraph::paint (juce::Graphics& g)
{
    crt (g, getLocalBounds().toFloat(), colour); const auto p = points(); if (pitch) { g.setColour (colour.withAlpha (.25f)); const auto r = getLocalBounds().toFloat().reduced (14); g.drawHorizontalLine ((int) (r.getBottom() - r.getHeight() * 50 / 99), r.getX(), r.getRight()); }
    juce::Path q; q.startNewSubPath (p[0]); for (size_t i = 1; i < 7; ++i) q.lineTo (p[i]);
    if (! pitch) { auto f = q; f.lineTo (p[6].x, (float) getHeight() - 14); f.lineTo (p[0].x, (float) getHeight() - 14); f.closeSubPath(); g.setGradientFill ({ colour.withAlpha (.20f), 0, 10, colour.withAlpha (.0f), 0, (float) getHeight() - 10, false }); g.fillPath (f); }
    beam (g, q, colour); const int idx[4] = { 1, 2, 3, 5 };
    for (int i = 0; i < 4; ++i) { const auto c = p[(size_t) idx[i]]; const bool h = hover == i || drag == i; if (h) glow (g, c, 18, colour, .6f); g.setColour (h ? juce::Colours::white : colour.interpolatedWith (juce::Colours::white, .4f)); g.fillEllipse (c.x - 4.5f, c.y - 4.5f, 9, 9); }
}
int EnvGraph::nearest (juce::Point<float> m) const { const auto p = points(); const int idx[4] = { 1, 2, 3, 5 }; int b = -1; float d = 22; for (int i = 0; i < 4; ++i) if (const float q = m.getDistanceFrom (p[(size_t) idx[i]]); q < d) { d = q; b = i; } return b; }
void EnvGraph::mouseMove (const juce::MouseEvent& e) { const int h = nearest (e.position); if (h != hover) { hover = h; repaint(); } }
void EnvGraph::mouseDown (const juce::MouseEvent& e) { drag = nearest (e.position); if (drag < 0) return; r0 = ctx.proc.value (r1 + drag); lv0 = ctx.proc.value (l1 + drag); ctx.proc.beginEdit (r1 + drag); ctx.proc.beginEdit (l1 + drag); }
void EnvGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (drag < 0) return; const float h = (float) getHeight() - 28, w = ((float) getWidth() - 28) * .2f;
    const float r = juce::jlimit (0.f, 99.f, r0 - (float) e.getDistanceFromDragStartX() / w * 99.f), l = juce::jlimit (0.f, 99.f, lv0 - (float) e.getDistanceFromDragStartY() / h * 99.f);
    ctx.proc.edit (r1 + drag, ctx.proc.param (r1 + drag)->convertTo0to1 (std::round (r))); ctx.proc.edit (l1 + drag, ctx.proc.param (l1 + drag)->convertTo0to1 (std::round (l)));
    ctx.setLcd ("RATE " + juce::String (drag + 1) + "  " + juce::String (juce::roundToInt (r)) + "    LEVEL " + juce::String (drag + 1) + "  " + juce::String (juce::roundToInt (l)), orange); repaint();
}
void EnvGraph::mouseUp (const juce::MouseEvent&) { if (drag >= 0) { ctx.proc.endEdit (r1 + drag); ctx.proc.endEdit (l1 + drag); drag = -1; repaint(); } }

//============================================================================== algorithm
AlgorithmGraph::AlgorithmGraph (UiContext& c) : ctx (c) { setTooltip ("Drag from one operator to another to connect or disconnect them. Click to edit, right-click for more."); }
void AlgorithmGraph::layout()
{
    int depth[8]; for (auto& d : depth) d = 0; const int car = v (S_CARRIERS);
    for (int pass = 0; pass < 8; ++pass) for (int t = 0; t < 8; ++t) for (int m = 0; m < 8; ++m) if (m != t && ((v (S_MOD1 + t) >> m) & 1)) depth[m] = juce::jmin (7, juce::jmax (depth[m], depth[t] + 1));
    bool used[8]; for (int o = 0; o < 8; ++o) { used[o] = (car >> o) & 1; for (int t = 0; t < 8; ++t) if ((v (S_MOD1 + t) >> o) & 1) used[o] = true; }
    int maxD = 1; for (int o = 0; o < 8; ++o) if (used[o]) maxD = juce::jmax (maxD, depth[o]);
    float x[8] {}; int n[8] {}; const float W = (float) getWidth(), H = (float) getHeight();
    for (int d = 0; d <= maxD; ++d)
    {
        std::vector<int> row; for (int o = 0; o < 8; ++o) if (used[o] && depth[o] == d) row.push_back (o);
        if (d > 0) { for (int o : row) { float s = 0; int k = 0; for (int t = 0; t < 8; ++t) if (((v (S_MOD1 + t) >> o) & 1) && depth[t] < d) { s += x[t]; ++k; } x[o] = k ? s / (float) k : W / 2; } std::stable_sort (row.begin(), row.end(), [&] (int a, int b) { return x[a] < x[b]; }); }
        const float gap = juce::jmin (100.f, (W - 60) / (float) juce::jmax (1, (int) row.size()));
        if (d == 0) for (size_t i = 0; i < row.size(); ++i) x[row[i]] = W / 2 + ((float) i - ((float) row.size() - 1) / 2) * juce::jmin (118.f, (W - 60) / (float) row.size());
        else { for (int it = 0; it < 24; ++it) for (size_t i = 1; i < row.size(); ++i) { const float over = gap * .72f - (x[row[i]] - x[row[i - 1]]); if (over > 0) { x[row[i]] += over / 2; x[row[i - 1]] -= over / 2; } } }
        for (int o : row) x[o] = juce::jlimit (32.f, W - 32, x[o]);
        n[d] = (int) row.size();
    }
    const float base = H - 88, stepY = juce::jmin (92.f, (base - 40) / (float) maxD), bottom = base - juce::jmax (0.f, (base - 40 - stepY * (float) maxD) * .35f); int spare = 0;
    for (int o = 0; o < 8; ++o) if (used[o]) pos[(size_t) o] = { x[o], bottom - stepY * (float) depth[o] }; else pos[(size_t) o] = { 34.f + 58.f * (float) spare++, H - 26 };
    (void) n;
}
void AlgorithmGraph::poll()
{
    juce::int64 s = selected; for (int i = 0; i < 13; ++i) s = s * 257 + v (S_ALGO + i); for (int o = 0; o < 8; ++o) s = s * 3 + v (op (o, O_ON)); bool m = false;
    for (int o = 0; o < 8; ++o) { const float l = ctx.proc.synth.opLevel (o); if (std::abs (l - meters[o]) > .012f) { meters[o] = l; m = true; } }
    if (s != sig) { sig = s; layout(); repaint(); } else if (m) repaint();
}
void AlgorithmGraph::paint (juce::Graphics& g)
{
    const int car = v (S_CARRIERS), fs = v (S_FBSRC), fd = v (S_FBDST); const bool fb = ctx.proc.value (S_FEEDBACK) > .05f; const float R = 21, H = (float) getHeight();
    g.setColour (orange.withAlpha (.35f)); g.drawHorizontalLine ((int) H - 52, 14, (float) getWidth() - 14); g.setFont (display (10.5f)); g.setColour (dim); g.drawText ("OUTPUT", 14, (int) H - 50, 80, 13, juce::Justification::centredLeft);
    auto cable = [&] (juce::Point<float> a, juce::Point<float> b, juce::Colour c, float lv) { juce::Path p; p.startNewSubPath (a); const float dy = juce::jmax (18.f, std::abs (b.y - a.y) * .5f); p.cubicTo (a.x, a.y + dy, b.x, b.y - dy, b.x, b.y); g.setColour (c.withAlpha (.10f + .35f * lv)); g.strokePath (p, juce::PathStrokeType (7, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (c.withAlpha (.75f + .25f * lv)); g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    for (int t = 0; t < 8; ++t) for (int m = 0; m < 8; ++m) if (m != t && ((v (S_MOD1 + t) >> m) & 1)) cable (pos[(size_t) m].translated (0, R), pos[(size_t) t].translated (0, -R), cyan, juce::jmin (1.f, meters[m] * 1.6f));
    for (int o = 0; o < 8; ++o) if ((car >> o) & 1) { const auto p = pos[(size_t) o]; g.setColour (orange.withAlpha (.5f + .5f * juce::jmin (1.f, meters[o]))); g.drawLine (p.x, p.y + R, p.x, H - 52, 2.f); }
    { const auto a = pos[(size_t) fs], b = pos[(size_t) fd]; juce::Path p; const float s = 15; if (fs == fd) { p.startNewSubPath (a.x + R - 6, a.y + 13); p.cubicTo (a.x + R + s + 6, a.y + 16, a.x + R + s + 6, a.y - 16, a.x + R - 6, a.y - 13); } else { p.startNewSubPath (a.x + R - 3, a.y + 8); p.cubicTo (a.x + R + 34, a.y + 10, b.x + R + 34, b.y - 10, b.x + R - 3, b.y - 8); } g.setColour (pink.withAlpha (fb ? .9f : .3f)); g.strokePath (p, juce::PathStrokeType (1.7f)); }
    if (from >= 0 && moved) { g.setColour (juce::Colours::white.withAlpha (.7f)); g.drawLine ({ pos[(size_t) from], mouse }, 2); }
    for (int o = 0; o < 8; ++o)
    {
        const auto p = pos[(size_t) o]; const bool c = (car >> o) & 1, on = v (op (o, O_ON)) > 0; const auto col = c ? orange : cyan; const float m = juce::jmin (1.f, meters[o] * 1.5f);
        if (on) glow (g, p, R * 2.1f, col, .10f + .42f * m);
        juce::Rectangle<float> r (p.x - R, p.y - R, R * 2, R * 2); key (g, r, o == selected, hover == o, false, col); g.setColour (on ? (o == selected ? juce::Colours::white : col.interpolatedWith (juce::Colours::white, .35f)) : dim.withAlpha (.5f));
        g.setFont (display (18.f, true)); g.drawText (juce::String (o + 1), r, juce::Justification::centred);
    }
}
int AlgorithmGraph::opAt (juce::Point<float> p) const { for (int o = 0; o < 8; ++o) if (pos[(size_t) o].getDistanceFrom (p) < 25) return o; return -1; }
void AlgorithmGraph::mouseMove (const juce::MouseEvent& e) { const int h = opAt (e.position); if (h != hover) { hover = h; repaint(); } }
void AlgorithmGraph::mouseDown (const juce::MouseEvent& e) { const int o = opAt (e.position); from = -1; moved = false; if (o < 0) return; if (e.mods.isPopupMenu()) { menu (o); return; } from = o; if (onSelect) onSelect (o); }
void AlgorithmGraph::mouseDrag (const juce::MouseEvent& e) { if (from >= 0) { mouse = e.position; moved = e.getDistanceFromDragStart() > 6; hover = opAt (e.position); repaint(); } }
void AlgorithmGraph::mouseUp (const juce::MouseEvent& e)
{
    if (from >= 0 && moved) if (const int t = opAt (e.position); t >= 0 && t != from)
    {
        const int now = v (S_MOD1 + t) ^ (1 << from); ctx.proc.setValue (S_MOD1 + t, (float) now); const bool on = (now >> from) & 1;
        ctx.setLcd (juce::String (on ? "OP " : "OP ") + juce::String (from + 1) + (on ? " NOW MODULATES OP " : " DISCONNECTED FROM OP ") + juce::String (t + 1), orange);
    }
    from = -1; moved = false; repaint();
}
void AlgorithmGraph::menu (int o)
{
    juce::PopupMenu m; m.addSectionHeader ("OPERATOR " + juce::String (o + 1)); m.addItem (1, "Heard (carrier)", true, (v (S_CARRIERS) >> o) & 1); m.addItem (2, "On", true, v (op (o, O_ON)) > 0); m.addSeparator();
    m.addItem (3, "Feedback on itself", true, v (S_FBSRC) == o && v (S_FBDST) == o); m.addItem (4, "Feedback starts here", true, v (S_FBSRC) == o); m.addItem (5, "Feedback goes in here", true, v (S_FBDST) == o); m.addSeparator(); m.addItem (6, "Disconnect everything");
    juce::PopupMenu copy; for (int i = 0; i < 8; ++i) if (i != o) copy.addItem (10 + i, "Operator " + juce::String (i + 1)); m.addSubMenu ("Copy this operator's settings to", copy);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe = juce::Component::SafePointer<AlgorithmGraph> (this), o] (int r)
    {
        if (safe == nullptr || r == 0) return; auto& p = safe->ctx.proc;
        if (r == 1) p.setValue (S_CARRIERS, (float) (safe->v (S_CARRIERS) ^ (1 << o))); if (r == 2) p.setValue (op (o, O_ON), safe->v (op (o, O_ON)) ? 0.f : 1.f);
        if (r == 3 || r == 4) p.setValue (S_FBSRC, (float) o); if (r == 3 || r == 5) p.setValue (S_FBDST, (float) o);
        if (r == 6) { p.setValue (S_MOD1 + o, 0); for (int t = 0; t < 8; ++t) p.setValue (S_MOD1 + t, (float) (safe->v (S_MOD1 + t) & ~(1 << o))); }
        if (r >= 10) for (int f = 0; f < O_COUNT; ++f) p.setValue (op (r - 10, f), p.value (op (o, f)));
    });
}

//============================================================================== OPERATORS
OpsPage::OpsPage (UiContext& c) : WidgetPage (c), graph (c), env (c, op (0, O_R1), op (0, O_L1), false, green),
    prev ("<", orange, [this] { ctx.proc.applyRouting (((int) ctx.proc.value (S_ALGO) + (int) algorithms().size() - 1) % (int) algorithms().size()); }), next (">", orange, [this] { ctx.proc.applyRouting (((int) ctx.proc.value (S_ALGO) + 1) % (int) algorithms().size()); }),
    pick ("ALGORITHM", orange, [this]
    {
        juce::PopupMenu m, a, b; const int now = (int) ctx.proc.value (S_ALGO); for (int i = 0; i < (int) algorithms().size(); ++i) (i < 32 ? a : b).addItem (i + 1, (i < 32 ? "DX " : "Eight-op ") + juce::String (i + 1), true, i == now);
        m.addSubMenu ("Classic 6-operator (1-32)", a); m.addSubMenu ("Eight operators (33-" + juce::String ((int) algorithms().size()) + ")", b);
        const juce::Component::SafePointer<OpsPage> self (this);   // named first: MSVC mis-reads "this" in a nested capture
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&pick), [safe = self] (int r) { if (safe != nullptr && r > 0) safe->ctx.proc.applyRouting (r - 1); });
    }),
    link ("LINK", green, [this]
    {
        const bool on = ! ctx.proc.envLink.load(); ctx.proc.linkEnvelopes (on, sel);
        ctx.setLcd (on ? "ENVELOPES LINKED: ALL 8 FOLLOW OP " + juce::String (sel + 1) : juce::String ("ENVELOPES UNLINKED"), orange);
    })
{
    box (16, 6, 476, 606, "ALGORITHM", orange);
    graph.setBounds (24, 48, 460, 448); addAndMakeVisible (graph); graph.onSelect = [this] (int o) { select (o); };
    prev.setBounds (32, 540, 38, 38); pick.setBounds (74, 540, 176, 38); next.setBounds (254, 540, 38, 38); for (auto* k : { &prev, &pick, &next }) addAndMakeVisible (*k);
    current = pink; add<Knob> (S_FEEDBACK, 312, 520, 66, 80); current = cyan; add<Toggle> (S_OSCSYNC, 396, 542, 84, 34);
    box (504, 6, 920, 606, "", cyan); for (int o = 0; o < 8; ++o) { current = orange; auto& f = add<Fader> (op (o, O_LEVEL), tab (o).getRight() - 24, tab (o).getY() + 8, 16, 68, on (op (o, O_ON))); faders[(size_t) o] = &f; }
    auto per = [&] (ParamWidget& w, int f) { perOp.push_back ({ &w, f }); }; auto opOn = [this] { return ctx.proc.value (op (sel, O_ON)) > .5f; };
    current = cyan; per (add<Knob> (op (0, O_COARSE), 530, 118, 72, 88, opOn), O_COARSE); per (add<Knob> (op (0, O_FINE), 610, 118, 72, 88, opOn), O_FINE); per (add<Knob> (op (0, O_DETUNE), 690, 118, 72, 88, opOn), O_DETUNE);
    per (add<Toggle> (op (0, O_FIXED), 772, 126, 80, 32), O_FIXED); per (add<Toggle> (op (0, O_ON), 772, 164, 80, 32, {}, "OP ON"), O_ON); per (add<Choice> (op (0, O_WAVE), 866, 118, 130, 42, opOn), O_WAVE);
    current = orange; per (add<Knob> (op (0, O_LEVEL), 1118, 112, 84, 98, opOn), O_LEVEL); per (add<Knob> (op (0, O_PAN), 1206, 118, 68, 88, opOn), O_PAN); per (add<Knob> (op (0, O_VEL), 1276, 118, 68, 88, opOn), O_VEL); per (add<Knob> (op (0, O_AMS), 1346, 118, 68, 88, opOn), O_AMS);
    env.setBounds (520, 222, 560, 206); addAndMakeVisible (env); link.setBounds (1000, 226, 76, 28); link.fontSize = 12.5f; link.chain = true; link.setTooltip ("One envelope for all eight operators. Linking copies this operator's envelope to the others, and from then on they move together."); addAndMakeVisible (link); current = green;
    for (int i = 0; i < 4; ++i) { per (add<Knob> (op (0, O_R1 + i), 1098 + i * 80, 222, 74, 96, opOn, "RATE " + juce::String (i + 1)), O_R1 + i); per (add<Knob> (op (0, O_L1 + i), 1098 + i * 80, 328, 74, 96, opOn, "LEVEL " + juce::String (i + 1)), O_L1 + i); }
    current = violet; per (add<Choice> (op (0, O_LC), 536, 508, 116, 42, opOn), O_LC); per (add<Knob> (op (0, O_LD), 664, 486, 76, 92, opOn), O_LD); per (add<Knob> (op (0, O_BP), 756, 480, 84, 100, opOn), O_BP); per (add<Knob> (op (0, O_RD), 856, 486, 76, 92, opOn), O_RD); per (add<Choice> (op (0, O_RC), 944, 508, 116, 42, opOn), O_RC);
    per (add<Knob> (op (0, O_RS), 1098, 486, 76, 92, opOn), O_RS); current = pink; add<Knob> (S_TIMBRE, 1192, 486, 76, 92); add<Knob> (S_BLOOM, 1272, 486, 76, 92);
    select (juce::jlimit (0, 7, c.proc.uiOp));
}
void OpsPage::select (int o) { sel = o; ctx.proc.uiOp = o; graph.selected = o; for (auto& [w, f] : perOp) w->setParam (op (o, f)); env.setBase (op (o, O_R1), op (o, O_L1)); repaint(); }
void OpsPage::mouseDown (const juce::MouseEvent& e) { for (int o = 0; o < 8; ++o) if (tab (o).contains (e.getPosition())) select (o); }
void OpsPage::tick()
{
    WidgetPage::tick(); graph.poll(); env.poll(); link.setLit (ctx.proc.envLink.load()); for (int o = 0; o < 8; ++o) faders[(size_t) o]->meter (ctx.proc.synth.opLevel (o));
    for (int o = 0; o < 8; ++o)
    {
        const int c = (int) ctx.proc.value (op (o, O_COARSE)), f = (int) ctx.proc.value (op (o, O_FINE)), d = (int) ctx.proc.value (op (o, O_DETUNE)); juce::String t;
        if (ctx.proc.value (op (o, O_FIXED)) > .5f) { const float hz = std::pow (10.f, (float) (c & 3) + (float) f * .01f); t = juce::String (hz, hz < 100 ? 1 : 0) + " Hz"; } else t = "x " + juce::String (dxt::ratio (c, f), 2);
        if (d) t << (d > 0 ? " +" : " ") << d; if (t != freq[o]) { freq[o] = t; repaint (tab (o)); }
    }
    const int a = (int) ctx.proc.value (S_ALGO); bool edited = false; { const auto& r = algorithms()[(size_t) juce::jlimit (0, (int) algorithms().size() - 1, a)]; edited = (int) ctx.proc.value (S_CARRIERS) != r.carriers; for (int o = 0; o < 8; ++o) edited |= (int) ctx.proc.value (S_MOD1 + o) != r.mods[(size_t) o]; }
    pick.setLabel ("ALGORITHM " + juce::String (a + 1).paddedLeft ('0', 2) + (edited ? " *" : "")); if (const int w = (int) ctx.proc.value (op (sel, O_WAVE)); w != waveShown) { waveShown = w; repaint (1000, 112, 110, 100); }
}
void OpsPage::paint (juce::Graphics& g)
{
    WidgetPage::paint (g);
    for (int o = 0; o < 8; ++o)
    {
        const auto r = tab (o).toFloat(); const bool car = ((int) ctx.proc.value (S_CARRIERS) >> o) & 1, live = ctx.proc.value (op (o, O_ON)) > .5f; const auto c = car ? orange : cyan; key (g, r, o == sel, false, false, c);
        g.setColour (live ? (o == sel ? juce::Colours::white : c.interpolatedWith (juce::Colours::white, .3f)) : dim.withAlpha (.5f)); g.setFont (display (25.f, true)); g.drawText (juce::String (o + 1), r.withTrimmedLeft (12).withHeight (40), juce::Justification::centredLeft);
        g.setFont (mono (13.f)); g.setColour (text.withAlpha (live ? .85f : .35f)); g.drawText (freq[o], r.withTrimmedLeft (12).withTrimmedTop (38).withHeight (18), juce::Justification::centredLeft); g.setColour (dim); g.setFont (display (10.f)); g.drawText (car ? "CARRIER" : "MODULATOR", r.withTrimmedLeft (12).withTrimmedTop (58).withHeight (14), juce::Justification::centredLeft);
    }
    const juce::Rectangle<float> w (1006, 120, 96, 82); crt (g, w, cyan); juce::Path p; const float* t = waves().t[juce::jlimit (0, 7, (int) ctx.proc.value (op (sel, O_WAVE)))];
    for (int i = 0; i <= 80; ++i) { const float y = w.getCentreY() - t[(i * WaveTables::size) / 80] * 26.f, x = w.getX() + 8 + (float) i; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); } beam (g, p, cyan, 1.5f);
    g.setColour (line); g.drawHorizontalLine (444, 520, 1408); g.setFont (display (11.5f, true)); g.setColour (dim); g.drawText ("KEY SCALING: HOW LEVEL FOLLOWS THE KEYBOARD, BELOW AND ABOVE THE BREAK POINT", 524, 452, 560, 18, juce::Justification::centredLeft); g.drawText ("RATES BY KEY", 1090, 452, 100, 18, juce::Justification::centredLeft); g.drawText ("WHOLE PATCH", 1206, 452, 140, 18, juce::Justification::centredLeft);
}

//============================================================================== TONE
TonePage::TonePage (UiContext& c) : WidgetPage (c)
{
    box (16, 6, 860, 340, "ANALOG FILTER", orange); auto f = on (S_FILT_ON); add<Toggle> (S_FILT_ON, 180, 12, 90, 30, {}, "ON"); add<Choice> (S_FILT_TYPE, 36, 60, 150, 42, f);
    add<Knob> (S_CUTOFF, 200, 52, 116, 132, f); add<Knob> (S_RESO, 326, 66, 86, 104, f); add<Knob> (S_FDRIVE, 418, 66, 86, 104, f); add<Knob> (S_FENV, 40, 212, 86, 104, f, "ENV AMOUNT"); add<Knob> (S_FKEY, 132, 212, 86, 104, f); add<Knob> (S_FVEL, 224, 212, 86, 104, f);
    current = green; for (int i = 0; i < 4; ++i) add<Knob> (S_FA + i, 338 + i * 84, 212, 78, 104, f);
    box (888, 6, 536, 340, "MACROS", pink); add<Knob> (S_TIMBRE, 916, 62, 112, 128); add<Knob> (S_BLOOM, 1040, 62, 112, 128); add<Knob> (S_DRIFT, 1164, 62, 112, 128); add<Knob> (S_LEVEL, 1288, 62, 112, 128, {}, "PATCH LEVEL");
    box (16, 356, 860, 256, "VOICES", cyan); add<Choice> (S_VOICEMODE, 40, 420, 130, 42); add<Knob> (S_GLIDE, 188, 404, 84, 102); add<Knob> (S_BEND, 280, 404, 84, 102); add<Knob> (S_TRANSPOSE, 372, 404, 84, 102); add<Toggle> (S_OSCSYNC, 40, 476, 130, 32, {}, "OSC KEY SYNC");
    auto u = [this] { return ctx.proc.value (S_UNISON) > 1.5f; }; current = violet; add<Knob> (S_UNISON, 506, 404, 96, 114); add<Knob> (S_UNIDETUNE, 616, 412, 84, 102, u); add<Knob> (S_UNISPREAD, 708, 412, 84, 102);
    box (888, 356, 536, 256, "INSTRUMENT", dim); add<Knob> (G_TUNE, 916, 420, 90, 108, {}, "MASTER TUNE"); add<Toggle> (G_HQ, 1030, 440, 150, 34, {}, "HIGH QUALITY"); add<Toggle> (G_SYNC, 1030, 482, 150, 34, {}, "FOLLOW DAW TEMPO"); add<Knob> (G_TEMPO, 1206, 420, 90, 108);
}
void TonePage::tick() { WidgetPage::tick(); float s = 0; for (int i = S_FILT_ON; i <= S_FR; ++i) s = s * 1.37f + ctx.proc.value (i); if (s != sig) { sig = s; repaint (520, 48, 344, 150); } }
void TonePage::paint (juce::Graphics& g)
{
    WidgetPage::paint (g); const juce::Rectangle<float> r (526, 52, 332, 144); crt (g, r, orange); const bool live = ctx.proc.value (S_FILT_ON) > .5f; const int ty = (int) ctx.proc.value (S_FILT_TYPE); const float fc = ctx.proc.value (S_CUTOFF), q = ctx.proc.value (S_RESO); juce::Path p;
    for (int i = 0; i <= 160; ++i)
    {
        const float hz = 20 * std::pow (1000.f, (float) i / 160.f), x = hz / fc; const std::complex<float> s (0, x); std::complex<float> h;
        if (ty < 2) { const auto one = 1.f / (1.f + s); const auto l4 = one * one * one * one; const float k = q * 3.85f; h = (ty == 0 ? l4 : one * one) * (1 + k * .45f) / (1.f + k * l4); } else { const float k = 2 - 1.94f * q; const auto d = 1.f + s * k + s * s; h = ty == 2 ? 1.f / d : ty == 3 ? s * k * 1.4f / d : ty == 4 ? s * s / d : (1.f + s * s) / d; }
        const float db = juce::jlimit (-42.f, 24.f, 20 * std::log10 (std::abs (h) + 1e-5f)), y = r.getY() + 12 + (24 - db) / 66 * (r.getHeight() - 20), px = r.getX() + 6 + (float) i * 2; if (i == 0) p.startNewSubPath (px, y); else p.lineTo (px, y);
    }
    beam (g, p, live ? orange : dim.withAlpha (.5f)); g.setFont (mono (13.f)); g.setColour (dim);
    g.drawFittedText ("Timbre brightens or darkens every modulator at once.\nBloom slows the attacks and lets releases hang.\nDrift adds the small pitch wander of old hardware.", 916, 212, 480, 90, juce::Justification::topLeft, 4);
    g.drawFittedText ("High Quality runs the synth at twice the sample rate for cleaner highs.", 1030, 540, 376, 40, juce::Justification::topLeft, 2); g.drawFittedText ("Stack up to four detuned copies of every note.", 500, 526, 340, 24, juce::Justification::topLeft, 1);
}

//============================================================================== MOTION
MotionPage::MotionPage (UiContext& c) : WidgetPage (c), peg (c, S_PR1, S_PL1, true, green)
{
    box (16, 6, 700, 268, "LFO 1", cyan); add<Choice> (S_LFO_WAVE, 40, 58, 140, 42); add<Toggle> (S_LFO_SYNC, 40, 112, 140, 32); add<Knob> (S_LFO_RATE, 200, 50, 96, 114); add<Knob> (S_LFO_DELAY, 304, 50, 96, 114); add<Knob> (S_LFO_PMD, 418, 50, 86, 104, {}, "VIBRATO"); add<Knob> (S_LFO_PMS, 510, 50, 86, 104, {}, "PITCH SENS"); add<Knob> (S_LFO_AMD, 602, 50, 86, 104, {}, "TREMOLO");
    box (728, 6, 696, 268, "LFO 2", violet); add<Choice> (S_LFO2_WAVE, 752, 58, 140, 42); add<Knob> (S_LFO2_RATE, 912, 50, 96, 114);
    box (16, 284, 700, 328, "PITCH ENVELOPE", green); peg.setBounds (32, 326, 668, 150); addAndMakeVisible (peg); for (int i = 0; i < 4; ++i) { add<Knob> (S_PR1 + i, 36 + i * 82, 488, 76, 96, {}, "RATE " + juce::String (i + 1)); add<Knob> (S_PL1 + i, 372 + i * 82, 488, 76, 96, {}, "LEVEL " + juce::String (i + 1)); }
    box (728, 284, 696, 328, "MODULATION", orange); for (int m = 0; m < kMatrixSlots; ++m) { const int b = S_MATRIX + m * 3, y = 330 + m * 45; auto used = [this, b] { return ctx.proc.value (b) > .5f && ctx.proc.value (b + 1) > .5f; }; add<Choice> (b, 776, y + 4, 190, 30); add<Choice> (b + 1, 1010, y + 4, 190, 30); add<Knob> (b + 2, 1228, y - 6, 60, 54, used, " "); }
}
void MotionPage::tick() { WidgetPage::tick(); peg.poll(); float s = 0; for (int i = 0; i < kMatrixSlots * 3; ++i) s = s * 1.37f + ctx.proc.value (S_MATRIX + i); if (s != sig) { sig = s; repaint (1300, 326, 110, 280); } }
void MotionPage::paint (juce::Graphics& g)
{
    WidgetPage::paint (g); g.setFont (mono (13.f)); g.setColour (dim); g.drawFittedText ("Tremolo needs AMP MOD turned up on the operators it should reach.", 200, 186, 480, 40, juce::Justification::topLeft, 2); g.drawFittedText ("Send LFO 2 anywhere from the modulation list below: the cutoff, the pan, the FM amount, or odd operators against even ones.", 752, 186, 640, 40, juce::Justification::topLeft, 2);
    for (int m = 0; m < kMatrixSlots; ++m) { const int b = S_MATRIX + m * 3; const float y = 330.f + (float) m * 45; g.setColour (dim); g.setFont (display (14.f, true)); g.drawText (juce::String (m + 1), 744, (int) y + 8, 22, 22, juce::Justification::centred); g.setColour (orange.withAlpha (.7f)); g.drawArrow ({ 974, y + 19, 1002, y + 19 }, 1.6f, 7, 7); g.setColour (text); g.setFont (mono (15.f)); if (ctx.proc.value (b) > .5f && ctx.proc.value (b + 1) > .5f) g.drawText (ctx.proc.param (b + 2)->getCurrentValueAsText(), 1300, (int) y + 8, 90, 22, juce::Justification::centredLeft); }
}

//============================================================================== ARP
ArpPage::ArpPage (UiContext& c) : WidgetPage (c)
{
    box (16, 6, 1408, 366, "STEPS", pink); box (16, 384, 1408, 228, "ARPEGGIATOR", orange); auto a = on (S_ARP_ON); add<Toggle> (S_ARP_ON, 44, 440, 120, 40, {}, "ARP ON"); add<Toggle> (S_ARP_LATCH, 44, 490, 120, 40); add<Choice> (S_ARP_TYPE, 192, 440, 150, 42, a); add<Choice> (S_ARP_RATE, 192, 490, 150, 42, a);
    add<Knob> (S_ARP_RANGE, 376, 432, 96, 114, a, "OCTAVES"); add<Knob> (S_ARP_GATE, 484, 432, 96, 114, a); add<Knob> (S_ARP_LEN, 592, 432, 96, 114, a, "LAST STEP"); add<Knob> (S_ARP_SWING, 700, 432, 96, 114, a); current = cyan; add<Knob> (G_TEMPO, 850, 432, 96, 114); add<Toggle> (G_SYNC, 964, 458, 150, 36, {}, "FOLLOW DAW TEMPO");
}
juce::Rectangle<float> ArpPage::step (int i) const { return { 44.f + (float) i * 84.5f + (float) (i / 4) * 6.f, 58, 76, 276 }; }
void ArpPage::tick() { WidgetPage::tick(); const int l = ctx.proc.synth.led().load(); float s = 0; for (int i = 0; i < 16; ++i) s = s * 1.31f + ctx.proc.value (S_ARP_S1 + i); s += ctx.proc.value (S_ARP_LEN) * 7 + ctx.proc.value (S_ARP_ON); if (l != led || s != sig) { led = l; sig = s; repaint (16, 6, 1408, 366); } }
void ArpPage::paint (juce::Graphics& g)
{
    WidgetPage::paint (g); g.setFont (mono (13.f)); g.setColour (dim); g.drawText ("Click a step to switch it on or off. Drag up and down to set how hard it plays.", 120, 14, 700, 22, juce::Justification::centredLeft); const int len = (int) ctx.proc.value (S_ARP_LEN); const bool on = ctx.proc.value (S_ARP_ON) > .5f;
    for (int i = 0; i < 16; ++i)
    {
        const auto r = step (i); const float v = ctx.proc.value (S_ARP_S1 + i); const bool in = i < len, now = i == led; g.setColour (lcdBg); g.fillRoundedRectangle (r, 6); g.setColour (now ? pink : line); g.drawRoundedRectangle (r.reduced (.5f), 6, now ? 2.f : 1.f); auto f = r.reduced (6); const float h = f.getHeight() * v; const auto c = (i % 4 == 0 ? orange : pink).withMultipliedAlpha (in ? (on ? 1.f : .55f) : .18f);
        if (v > .02f) { auto b = f.withTop (f.getBottom() - h); if (now) glow (g, b.getCentre(), 80, c, .4f); g.setGradientFill ({ c.withMultipliedAlpha (.95f), 0, b.getY(), c.withMultipliedAlpha (.22f), 0, f.getBottom(), false }); g.fillRoundedRectangle (b, 4); g.setColour (juce::Colours::white.withAlpha (in ? .7f : .2f)); g.fillRect (b.withHeight (2)); }
        g.setColour (in ? text : dim.withAlpha (.4f)); g.setFont (display (12.f, true)); g.drawText (juce::String (i + 1), juce::Rectangle<float> (r.getX(), r.getBottom() + 3, r.getWidth(), 16), juce::Justification::centred);
    }
}
void ArpPage::mouseDown (const juce::MouseEvent& e) { dragStep = -1; moved = false; for (int i = 0; i < 16; ++i) if (step (i).contains (e.position)) { dragStep = i; down = e.position; wasOn = ctx.proc.value (S_ARP_S1 + i) > .02f; } }
void ArpPage::mouseDrag (const juce::MouseEvent& e) { if (dragStep < 0) return; if (e.getDistanceFromDragStart() > 4) moved = true; if (moved) edit (e.position); }
void ArpPage::edit (juce::Point<float> p) { for (int i = 0; i < 16; ++i) { const auto r = step (i); if (p.x >= r.getX() - 4 && p.x < r.getRight() + 5) { const float v = juce::jlimit (0.f, 1.f, (r.getBottom() - 6 - p.y) / (r.getHeight() - 12)); ctx.proc.setValue (S_ARP_S1 + i, v < .04f ? 0 : v); ctx.setLcd ("STEP " + juce::String (i + 1) + "  " + juce::String (juce::roundToInt (v * 100)) + "%", orange); } } }
void ArpPage::mouseUp (const juce::MouseEvent&) { if (dragStep >= 0 && ! moved) ctx.proc.setValue (S_ARP_S1 + dragStep, wasOn ? 0.f : .8f); dragStep = -1; }

//============================================================================== EFFECTS
FxPage::FxPage (UiContext& c, int b) : WidgetPage (c)
{
    box (16, 6, 330, 296, "TONE", orange); add<Knob> (b + F_LOWEQ, 40, 62, 110, 128); add<Knob> (b + F_HIGHEQ, 166, 62, 110, 128); add<Knob> (b + F_VINTAGE, 116, 194, 90, 100, {}, "VINTAGE DAC");
    box (358, 6, 526, 296, "CHORUS", cyan); auto ch = on (b + F_CH_ON); add<Toggle> (b + F_CH_ON, 470, 12, 76, 30); add<Choice> (b + F_CH_TYPE, 384, 90, 130, 42, ch); add<Knob> (b + F_CH_RATE, 536, 72, 100, 118, ch); add<Knob> (b + F_CH_DEPTH, 646, 72, 100, 118, ch); add<Knob> (b + F_CH_MIX, 756, 72, 100, 118, ch);
    box (896, 6, 528, 296, "PHASER", violet); auto ph = on (b + F_PH_ON); add<Toggle> (b + F_PH_ON, 1006, 12, 76, 30); for (int i = 0; i < 4; ++i) add<Knob> (b + F_PH_RATE + i, 926 + i * 120, 72, 100, 118, ph);
    box (16, 314, 640, 298, "DELAY", pink); auto dl = on (b + F_DL_ON); auto free = [this, b] { return ctx.proc.value (b + F_DL_ON) > .5f && ctx.proc.value (b + F_DL_SYNC) < .5f; }; auto synced = [this, b] { return ctx.proc.value (b + F_DL_ON) > .5f && ctx.proc.value (b + F_DL_SYNC) > .5f; };
    add<Toggle> (b + F_DL_ON, 116, 320, 76, 30); add<Choice> (b + F_DL_TYPE, 40, 376, 130, 42, dl); add<Choice> (b + F_DL_DIV, 40, 430, 130, 42, synced); add<Toggle> (b + F_DL_SYNC, 40, 484, 130, 32, {}, "TEMPO SYNC"); add<Knob> (b + F_DL_TIME, 192, 384, 100, 118, free); add<Knob> (b + F_DL_FB, 306, 384, 100, 118, dl); add<Knob> (b + F_DL_TONE, 420, 384, 100, 118, dl); add<Knob> (b + F_DL_MIX, 534, 384, 100, 118, dl);
    box (668, 314, 756, 298, "REVERB", green); auto rv = on (b + F_RV_ON); add<Toggle> (b + F_RV_ON, 780, 320, 76, 30); for (int i = 0; i < 6; ++i) add<Knob> (b + F_RV_SIZE + i, 690 + i * 121, 384, 104, 122, rv);
}

//============================================================================== BROWSER
void askName (juce::Component* parent, const juce::String& title, const juce::String& initial, std::function<void (juce::String)> done)
{
    auto* w = new juce::AlertWindow (title, "Name:", juce::MessageBoxIconType::NoIcon, parent); w->addTextEditor ("n", initial); w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w, done] (int r) { if (r == 1) done (w->getTextEditorContents ("n")); }), true);
}
static void saveNamed (UiContext& c, Library::Kind k, int pad, juce::Component* parent, const juce::String& initial)
{
    juce::Component::SafePointer<juce::Component> safe (parent);
    askName (parent, k == Library::Synth ? "SAVE PATCH" : k == Library::Kit ? "SAVE DRUM KIT" : "SAVE DRUM VOICE", initial, [&c, k, pad, safe] (juce::String n)
    {
        if (safe == nullptr) return; auto go = [&c, k, pad, n] { const auto r = c.proc.saveItem (k, n, pad); c.setLcd (r.wasOk() ? "SAVED: " + Library::cleanName (n).toUpperCase() : r.getErrorMessage().toUpperCase(), r.wasOk() ? orange : pink); };
        if (Library::folder (k).getChildFile (Library::cleanName (n) + Library::extension (k)).existsAsFile())
            juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon).withTitle ("REPLACE IT?").withMessage ("\"" + n + "\" already exists.").withButton ("REPLACE").withButton ("CANCEL").withAssociatedComponent (safe.getComponent()), [safe, go] (int r) { if (safe != nullptr && r == 1) go(); });
        else go();
    });
}
BrowserPage::BrowserPage (UiContext& c, Library::Kind k) : ctx (c), kind (k), list (*this), cats (*this)
{
    view.setViewedComponent (&list, false); view.setScrollBarsShown (true, false); addAndMakeVisible (view); catView.setViewedComponent (&cats, false); catView.setScrollBarsShown (true, false); addAndMakeVisible (catView);
    search.setTextToShowWhenEmpty ("Search", dim); search.setFont (mono (16.f)); search.addListener (this); addAndMakeVisible (search);
    auto key = [&] (juce::String t, juce::Colour col, std::function<void()> f) { keys.push_back (std::make_unique<PushKey> (t, col, std::move (f))); addAndMakeVisible (*keys.back()); };
    key ("SAVE AS...", orange, [this] { save(); }); key (k == Library::Synth ? "NEW PATCH" : "NEW KIT", cyan, [this] { ctx.proc.initItem (kind); });
    if (k == Library::Synth) key ("LOAD DX7 .SYX", pink, [this] { loadDx(); });
    key ("OPEN FOLDER", dim, [this] { Library::root().createDirectory(); Library::root().revealToUser(); });
}
void BrowserPage::save() { saveNamed (ctx, kind, 0, this, kind == Library::Synth ? ctx.proc.synthName : ctx.proc.kitName); }
void BrowserPage::loadDx()
{
    chooser = std::make_unique<juce::FileChooser> ("Load DX7 patches (.syx)", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.syx;*.SYX");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [safe = juce::Component::SafePointer<BrowserPage> (this)] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return; int n = 0; juce::String first; for (auto& f : fc.getResults()) n += safe->ctx.proc.library.importSyx (f, first); if (fc.getResults().isEmpty()) return;
        if (n > 0) { ++safe->ctx.proc.libraryChanged; safe->ctx.setLcd (juce::String (n) + " DX7 VOICES LOADED", orange); const auto& it = safe->ctx.proc.library.items (Library::Synth); const auto nm = safe->ctx.proc.library.lastImport; for (size_t i = 0; i < it.size(); ++i) if (it[i].category == nm) { safe->ctx.proc.loadItem (Library::Synth, (int) i); break; } safe->showCategory (nm); }
        else safe->ctx.setLcd ("NO DX7 VOICES IN THAT FILE", pink);
    });
}
void BrowserPage::showCategory (const juce::String& c) { category = c; search.clear(); rebuild(); }
void BrowserPage::resized() { const int h = getHeight(); catView.setBounds (24, 48, 252, h - 62); search.setBounds (304, 14, 260, 32); int x = getWidth() - 24; for (size_t i = keys.size(); i-- > 0;) { const int w = 138; x -= w + 6; keys[i]->setBounds (x, 12, w, 36); } view.setBounds (300, 58, getWidth() - 324, h - 72); rebuild(); }
void BrowserPage::rebuild()
{
    catNames = ctx.proc.library.categories (kind); shown.clear(); const auto q = search.getText().trim(); const auto& it = ctx.proc.library.items (kind);
    for (size_t i = 0; i < it.size(); ++i) if (q.isNotEmpty() ? it[i].name.containsIgnoreCase (q) || it[i].category.containsIgnoreCase (q) : category.isEmpty() || it[i].category == category) shown.push_back ((int) i);
    const int rows = ((int) shown.size() + cols - 1) / cols; list.setSize (juce::jmax (100, view.getWidth() - 12), juce::jmax (view.getHeight(), rows * rowH + 4)); cats.setSize (240, juce::jmax (10, ((int) catNames.size() + 1) * 30)); list.repaint(); cats.repaint(); repaint();
}
void BrowserPage::tick() { if (const int s = ctx.proc.libraryChanged.load(); s != seen) { seen = s; rebuild(); } }
void BrowserPage::paint (juce::Graphics& g) { panelBox (g, { 16, 6, 268, (float) getHeight() - 12 }, kind == Library::Synth ? "PATCHES" : "DRUM KITS", orange); panelBox (g, { 292, 6, (float) getWidth() - 308, (float) getHeight() - 12 }, "", cyan); }
void BrowserPage::Cats::paint (juce::Graphics& g)
{
    for (int i = 0; i <= (int) o.catNames.size(); ++i) { const auto n = i == 0 ? juce::String ("Everything") : o.catNames[(size_t) i - 1]; const bool s = i == 0 ? o.category.isEmpty() : n == o.category; juce::Rectangle<float> r (0, (float) i * 30, 236, 28); if (s) { g.setColour (orange.withAlpha (.16f)); g.fillRoundedRectangle (r, 5); g.setColour (orange); g.fillRoundedRectangle (r.withWidth (3), 1.5f); } g.setColour (s ? orange.interpolatedWith (juce::Colours::white, .6f) : n.startsWith ("DX7") ? pink.interpolatedWith (juce::Colours::white, .3f) : text.withAlpha (.85f)); g.setFont (mono (16.f)); g.drawFittedText (n, r.toNearestInt().withTrimmedLeft (14).withTrimmedRight (4), juce::Justification::centredLeft, 1, .8f); }
}
void BrowserPage::Cats::mouseDown (const juce::MouseEvent& e) { const int i = e.y / 30; if (i >= 0 && i <= (int) o.catNames.size()) o.showCategory (i == 0 ? juce::String() : o.catNames[(size_t) i - 1]); }
int BrowserPage::rowAt (juce::Point<int> p) const { const int rows = juce::jmax (1, ((int) shown.size() + cols - 1) / cols), c = p.x / juce::jmax (1, list.getWidth() / cols), i = c * rows + p.y / rowH; return p.y / rowH < rows && c < cols && i < (int) shown.size() ? i : -1; }
void BrowserPage::List::paint (juce::Graphics& g)
{
    const auto& it = o.ctx.proc.library.items (o.kind); const int rows = juce::jmax (1, ((int) o.shown.size() + cols - 1) / cols), w = getWidth() / cols; const auto& now = o.kind == Library::Synth ? o.ctx.proc.synthName : o.ctx.proc.kitName; const auto& nowCat = o.kind == Library::Synth ? o.ctx.proc.synthCategory : o.ctx.proc.kitCategory;
    if (o.shown.empty()) { g.setColour (dim); g.setFont (mono (16.f)); g.drawText ("Nothing here yet.", getLocalBounds().withHeight (60), juce::Justification::centred); return; }
    for (size_t i = 0; i < o.shown.size(); ++i)
    {
        const auto& x = it[(size_t) o.shown[i]]; juce::Rectangle<int> r ((int) i / rows * w, (int) i % rows * rowH, w - 8, rowH - 3); if (! g.clipRegionIntersects (r)) continue; const bool sel = x.name == now && x.category == nowCat, hot = o.hover == (int) i;
        if (sel) { glow (g, r.toFloat().getCentre(), 120, orange, .22f); g.setColour (orange.withAlpha (.24f)); g.fillRoundedRectangle (r.toFloat(), 5); } else if (hot) { g.setColour (juce::Colours::white.withAlpha (.06f)); g.fillRoundedRectangle (r.toFloat(), 5); }
        g.setColour (sel ? juce::Colours::white : text.withAlpha (hot ? 1.f : .86f)); g.setFont (mono (16.f)); g.drawFittedText (x.name, r.withTrimmedLeft (12).withTrimmedRight (o.category.isEmpty() ? 96 : 6), juce::Justification::centredLeft, 1, .75f);
        if (o.category.isEmpty()) { g.setColour (dim.withAlpha (.8f)); g.setFont (mono (12.f)); g.drawFittedText (x.category, r.withTrimmedLeft (r.getWidth() - 94), juce::Justification::centredRight, 1, .7f); }
    }
}
void BrowserPage::List::mouseMove (const juce::MouseEvent& e) { const int h = o.rowAt (e.getPosition()); if (h != o.hover) { o.hover = h; repaint(); } }
void BrowserPage::List::mouseDown (const juce::MouseEvent& e)
{
    const int i = o.rowAt (e.getPosition()); if (i < 0) return; const int idx = o.shown[(size_t) i];
    if (e.mods.isPopupMenu()) { const auto x = o.ctx.proc.library.items (o.kind)[(size_t) idx]; juce::PopupMenu m; m.addSectionHeader (x.name); m.addItem (1, "Load"); m.addItem (2, "Delete", x.isUser() && x.dxIndex < 0); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe = juce::Component::SafePointer<List> (this), idx, x] (int r) { if (safe == nullptr) return; auto& p = safe->o.ctx.proc; if (r == 1) p.loadItem (safe->o.kind, idx); if (r == 2) { p.library.remove (x); ++p.libraryChanged; } }); return; }
    o.ctx.proc.loadItem (o.kind, idx);
}

//============================================================================== drum voices
void stepVoice (UiContext& c, int pad, int d)
{
    const auto& it = c.proc.library.items (Library::Voice); int at = -1; for (size_t i = 0; i < it.size(); ++i) if (it[i].name == c.proc.voiceName[(size_t) pad]) at = (int) i;
    if (at < 0) { static const char* first[16] = { "Kicks", "Rims & Wood", "Snares", "Claps", "Closed Hats", "Open Hats", "Toms", "Toms", "Toms", "Cymbals", "Cymbals", "Bells & Metal", "Percussion", "Shakers", "Rims & Wood", "Zaps & FX" }; for (size_t i = 0; i < it.size() && at < 0; ++i) if (it[i].category == first[pad]) at = (int) i; d = 0; }
    const int n = (int) it.size(); c.proc.loadItem (Library::Voice, ((at + d) % n + n) % n, pad); c.proc.auditionPad (pad);
}
void saveVoice (UiContext& c, int pad, juce::Component* parent) { saveNamed (c, Library::Voice, pad, parent, c.proc.voiceName[(size_t) pad].isNotEmpty() ? c.proc.voiceName[(size_t) pad] : juce::String ("My ") + padName (pad)); }
void showVoiceMenu (UiContext& c, int pad, juce::Component* target)
{
    juce::PopupMenu m; m.addSectionHeader (juce::String (padName (pad)).toUpperCase() + ": LOAD A VOICE"); const auto& it = c.proc.library.items (Library::Voice);
    for (auto& cat : c.proc.library.categories (Library::Voice)) { juce::PopupMenu s; bool has = false; for (size_t i = 0; i < it.size(); ++i) if (it[i].category == cat) { const bool on = it[i].name == c.proc.voiceName[(size_t) pad]; s.addItem ((int) i + 10, it[i].name, true, on); has |= on; } m.addSubMenu (cat, s, true, nullptr, has); }
    m.addSeparator(); m.addItem (1, "Save this voice..."); juce::PopupMenu del; bool any = false; for (size_t i = 0; i < it.size(); ++i) if (it[i].isUser()) { del.addItem ((int) i + 10000, it[i].name); any = true; } m.addSubMenu ("Delete a saved voice", del, any);
    juce::PopupMenu copy; for (int p = 0; p < 16; ++p) if (p != pad) copy.addItem (5000 + p, padName (p)); m.addSubMenu ("Copy this sound to", copy);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target).withMousePosition(), [&c, pad, safe = juce::Component::SafePointer<juce::Component> (target)] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 1) saveVoice (c, pad, safe.getComponent());
        else if (r >= 10000) { c.proc.library.remove (c.proc.library.items (Library::Voice)[(size_t) (r - 10000)]); ++c.proc.libraryChanged; }
        else if (r >= 5000) { for (int f = 0; f < D_LEVEL; ++f) c.proc.setValue (mz::pad (r - 5000, f), c.proc.value (mz::pad (pad, f))); c.proc.voiceName[(size_t) (r - 5000)] = c.proc.voiceName[(size_t) pad]; ++c.proc.libraryChanged; }
        else { c.proc.loadItem (Library::Voice, r - 10, pad); c.proc.auditionPad (pad); }
    });
}

//============================================================================== MIDI file bar
MidiBar::MidiBar (UiContext& c) : ctx (c), load ("LOAD .MID", cyan, [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load a drum MIDI file", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.mid;*.midi;*.MID");
        const juce::Component::SafePointer<MidiBar> self (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = self] (const juce::FileChooser& fc) { if (safe == nullptr || fc.getResult() == juce::File()) return; const auto r = safe->ctx.proc.loadMidiFile (fc.getResult()); safe->ctx.setLcd (r.wasOk() ? "MIDI FILE: " + fc.getResult().getFileNameWithoutExtension().toUpperCase() : r.getErrorMessage().toUpperCase(), r.wasOk() ? orange : pink); });
    }), play ("PLAY", orange, [this] { if (ctx.proc.midiSong()) ctx.proc.songPlaying = ! ctx.proc.songPlaying.load(); else ctx.setLcd ("LOAD A .MID FILE FIRST, OR DROP ONE ON THE WINDOW", pink); }),
    copy ("SEND TO SEQUENCER", violet, [this] { const int n = ctx.proc.songToPatterns(); ctx.setLcd (n ? juce::String (n) + " PATTERN" + (n > 1 ? "S" : "") + " WRITTEN - SEE THE SEQUENCER PAGE" : juce::String ("LOAD A .MID FILE FIRST"), n ? orange : pink); }) { for (auto* k : { &load, &play, &copy }) addAndMakeVisible (*k); }
void MidiBar::resized() { load.setBounds (14, 12, 120, 36); play.setBounds (140, 12, 90, 36); copy.setBounds (getWidth() - 194, 12, 180, 36); }
void MidiBar::tick() { const bool p = ctx.proc.songPlaying.load(); play.setLit (p); play.setLabel (p ? "STOP" : "PLAY"); const double b = p ? ctx.proc.songBeat.load() : 0; if (std::abs (b - shown) > .02 || seen != ctx.proc.libraryChanged.load()) { shown = b; seen = ctx.proc.libraryChanged.load(); repaint(); } }
void MidiBar::paint (juce::Graphics& g)
{
    panelBox (g, getLocalBounds().toFloat().reduced (.5f), "", cyan); const juce::Rectangle<float> r (242, 13, (float) getWidth() - 448, 34); crt (g, r, orange); const auto s = ctx.proc.midiSong();
    if (s) { g.setColour (orange.withAlpha (.55f)); for (auto& h : s->hits) { const float x = r.getX() + 4 + (float) (h.beat / s->beats) * (r.getWidth() - 8); const int p = ctx.proc.noteMap.padForNote (h.note); if (p >= 0) g.fillRect (x, r.getBottom() - 4 - (float) p * 1.7f, 1.4f, 1.6f); } if (ctx.proc.songPlaying.load()) { g.setColour (juce::Colours::white); g.fillRect (r.getX() + 4 + (float) (shown / s->beats) * (r.getWidth() - 8), r.getY() + 3, 1.6f, r.getHeight() - 6); } }
    g.setColour (s ? text : dim); g.setFont (mono (14.f)); g.drawFittedText (s ? s->name : juce::String ("Drop a General MIDI drum file anywhere on the window"), r.toNearestInt().withTrimmedLeft (12), s ? juce::Justification::topLeft : juce::Justification::centredLeft, 1, .8f);
}

//============================================================================== PADS
PadsPage::PadsPage (UiContext& c) : WidgetPage (c), prev ("<", orange, [this] { stepVoice (ctx, sel, -1); }), next (">", orange, [this] { stepVoice (ctx, sel, 1); }), browse ("LOAD VOICE...", orange, [this] { showVoiceMenu (ctx, sel, &browse); }), save ("SAVE VOICE", cyan, [this] { saveVoice (ctx, sel, this); }), midi (c)
{
    box (16, 4, 640, 640, "", orange); box (668, 4, 756, 640, "", cyan); auto per = [&] (ParamWidget& w, int f) { perPad.push_back ({ &w, f }); };
    current = cyan; per (add<Choice> (pad (0, D_MODEL), 696, 142, 190, 42), D_MODEL); current = orange; const int row1[4] = { D_TUNE, D_DECAY, D_SWEEP, D_STIME }; for (int i = 0; i < 4; ++i) per (add<Knob> (pad (0, row1[i]), 700 + i * 176, 200, 116, 132), row1[i]);
    current = pink; const int row2[5] = { D_FM, D_RATIO, D_NOISE, D_TONE, D_DRIVE }; for (int i = 0; i < 5; ++i) per (add<Knob> (pad (0, row2[i]), 696 + i * 143, 350, 104, 120), row2[i]);
    current = green; const int row3[3] = { D_LEVEL, D_PAN, D_SEND }; for (int i = 0; i < 3; ++i) per (add<Knob> (pad (0, row3[i]), 696 + i * 143, 498, 104, 120, {}, i == 2 ? "FX SEND" : ""), row3[i]); add<Knob> (kDrumLevel, 1268, 498, 104, 120, {}, "KIT LEVEL");
    prev.setBounds (906, 144, 42, 40); next.setBounds (952, 144, 42, 40); browse.setBounds (1002, 144, 200, 40); save.setBounds (1210, 144, 160, 40); for (auto* k : { &prev, &next, &browse, &save }) addAndMakeVisible (*k); midi.setBounds (16, 652, 1408, 60); addAndMakeVisible (midi); select (juce::jlimit (0, 15, c.proc.uiPad));
}
juce::Rectangle<float> PadsPage::tile (int p) const { return { 32.f + (float) (p % 4) * 153.5f, 20.f + (float) (3 - p / 4) * 153.5f, 146, 146 }; }
void PadsPage::select (int p) { sel = p; ctx.proc.uiPad = p; for (auto& [w, f] : perPad) w->setParam (mz::pad (p, f)); repaint(); }
void PadsPage::mouseDown (const juce::MouseEvent& e)
{
    for (int p = 0; p < 16; ++p) if (const auto r = tile (p); r.contains (e.position))
    {
        select (p); if (e.mods.isPopupMenu()) { juce::PopupMenu m; m.addSectionHeader (juce::String (padName (p)).toUpperCase()); m.addItem (1, "Learn its MIDI note (play it next)"); m.addItem (2, "Load a voice..."); m.addSeparator(); m.addItem (3, "All pads: General MIDI drum map"); m.addItem (4, "All pads: notes 36-51 (4x4 controllers)"); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe = juce::Component::SafePointer<PadsPage> (this), p] (int r2) { if (safe == nullptr) return; auto& c = safe->ctx; if (r2 == 1) { c.proc.armLearn (p); c.setLcd (juce::String ("HIT A KEY OR PAD FOR ") + juce::String (padName (p)).toUpperCase(), learn); } if (r2 == 2) showVoiceMenu (c, p, safe.getComponent()); if (r2 == 3) c.proc.noteMap.applyLayout (NoteMap::Layout::GeneralMidi); if (r2 == 4) c.proc.noteMap.applyLayout (NoteMap::Layout::PadsFrom36); safe->repaint(); }); return; }
        ctx.proc.auditionPad (p, juce::jlimit (.25f, 1.f, 1.05f - .7f * (e.position.y - r.getY()) / r.getHeight()));
    }
}
void PadsPage::tick() { WidgetPage::tick(); midi.tick(); for (int p = 0; p < 16; ++p) if (flash[(size_t) p] > 0) { flash[(size_t) p] = flash[(size_t) p] < .05f ? 0 : flash[(size_t) p] * .8f; repaint (tile (p).expanded (3).toNearestInt()); } if (const int s = ctx.proc.libraryChanged.load(); s != seen) { seen = s; repaint(); } }
void PadsPage::paint (juce::Graphics& g)
{
    WidgetPage::paint (g); static const juce::Colour rowC[4] = { orange, pink, violet, cyan };
    for (int p = 0; p < 16; ++p)
    {
        const auto r = tile (p); const auto c = rowC[p / 4]; const float f = flash[(size_t) p]; g.setGradientFill ({ juce::Colour (0xff24242d).interpolatedWith (c, f * .55f), r.getX(), r.getY(), juce::Colour (0xff101015).interpolatedWith (c, f * .3f), r.getX(), r.getBottom(), false }); g.fillRoundedRectangle (r, 9); if (f > 0) glow (g, r.getCentre(), 70, c, f * .5f);
        g.setColour (p == sel ? c : juce::Colours::white.withAlpha (.09f)); g.drawRoundedRectangle (r.reduced (1), 9, p == sel ? 2.2f : 1.f); g.setColour (c.withAlpha (.85f)); g.fillRoundedRectangle (r.getX() + 12, r.getY() + 12, 26, 3, 1.5f);
        g.setColour (text); g.setFont (display (17.f, true)); g.drawFittedText (juce::String (padName (p)).toUpperCase(), r.toNearestInt().reduced (12, 0).withTrimmedTop (24).withHeight (24), juce::Justification::centredLeft, 1, .8f); g.setColour (c.interpolatedWith (juce::Colours::white, .4f)); g.setFont (mono (13.f)); g.drawFittedText (ctx.proc.voiceName[(size_t) p], r.toNearestInt().reduced (12, 0).withTrimmedTop (48).withHeight (20), juce::Justification::centredLeft, 1, .8f);
        const auto n = ctx.proc.noteMap.notesForPad (p); g.setColour (dim); g.setFont (mono (12.f)); g.drawText (n.count ? "NOTE " + juce::String (n.firstNote) + (n.count > 1 ? " +" + juce::String (n.count - 1) : "") : juce::String ("NO NOTE"), r.reduced (12, 10), juce::Justification::bottomLeft);
    }
    g.setColour (rowC[sel / 4].interpolatedWith (juce::Colours::white, .3f)); g.setFont (logo (24.f)); g.drawText (juce::String (padName (sel)).toUpperCase(), 696, 30, 500, 34, juce::Justification::centredLeft); g.setColour (text); g.setFont (mono (17.f)); const auto& vn = ctx.proc.voiceName[(size_t) sel]; g.drawText (vn.isEmpty() ? "Voice from the kit " + ctx.proc.kitName : "Voice: " + vn, 696, 68, 600, 24, juce::Justification::centredLeft); g.setColour (dim); g.setFont (mono (13.f)); g.drawText ("Any voice works on any pad. Loading one keeps this pad's level, pan and send.", 696, 94, 700, 20, juce::Justification::centredLeft);
}

//============================================================================== RACK
RackPage::RackPage (UiContext& c) : WidgetPage (c), midi (c)
{
    static const juce::Colour rc[4] = { orange, pink, violet, cyan }; const int f[12] = { D_TUNE, D_DECAY, D_SWEEP, D_FM, D_RATIO, D_NOISE, D_TONE, D_DRIVE, D_LEVEL, D_STIME, D_PAN, D_SEND };
    for (int p = 0; p < 16; ++p) { const auto s = strip (p); panels.push_back ({ s, "", rc[p / 4] }); current = rc[p / 4]; for (int i = 0; i < 12; ++i) add<Knob> (mz::pad (p, f[i]), s.getX() + 8 + (i % 3) * 52, s.getY() + 62 + (i / 3) * 51, 50, 50); }
    midi.setBounds (16, 652, 1408, 60); addAndMakeVisible (midi);
}
void RackPage::paint (juce::Graphics& g)
{
    WidgetPage::paint (g);
    for (int p = 0; p < 16; ++p)
    {
        const auto s = strip (p).toFloat(); const auto c = panels[(size_t) p].colour; const float f = flash[(size_t) p]; g.setColour (c); g.fillRoundedRectangle (s.getX() + 10, s.getY() + 1, s.getWidth() - 20, 2, 1); g.setColour (text); g.setFont (display (15.f, true)); g.drawText (juce::String (padName (p)).toUpperCase(), s.withHeight (30).withTrimmedLeft (12), juce::Justification::centredLeft);
        juce::Rectangle<float> v (s.getX() + 8, s.getY() + 30, s.getWidth() - 16, 25); g.setColour (lcdBg); g.fillRoundedRectangle (v, 4); g.setColour (line.brighter (.15f)); g.drawRoundedRectangle (v.reduced (.5f), 4, 1); g.setColour (c.interpolatedWith (juce::Colours::white, .45f)); g.setFont (mono (13.5f)); g.drawFittedText (ctx.proc.voiceName[(size_t) p].isEmpty() ? "Kit voice" : ctx.proc.voiceName[(size_t) p], v.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, 1, .75f);
        juce::Rectangle<float> b (s.getX() + 8, s.getBottom() - 46, s.getWidth() - 16, 38); key (g, b, f > .1f, false, false, c); g.setColour (f > .1f ? juce::Colours::white : dim); g.setFont (display (12.f, true)); g.drawText ("HIT", b, juce::Justification::centred);
    }
}
void RackPage::mouseDown (const juce::MouseEvent& e) { for (int p = 0; p < 16; ++p) if (const auto s = strip (p); s.contains (e.getPosition())) { if (e.y > s.getBottom() - 48) ctx.proc.auditionPad (p); else if (e.y < s.getY() + 58 && e.y > s.getY() + 28) showVoiceMenu (ctx, p, this); } }
void RackPage::tick() { WidgetPage::tick(); midi.tick(); for (int p = 0; p < 16; ++p) if (flash[(size_t) p] > 0) { flash[(size_t) p] = flash[(size_t) p] < .05f ? 0 : flash[(size_t) p] * .78f; repaint (strip (p).removeFromBottom (54)); } if (const int s = ctx.proc.libraryChanged.load(); s != seen) { seen = s; repaint(); } }
