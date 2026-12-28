// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Widgets.h"
using namespace Theme;

ParamWidget::ParamWidget (UiContext& c, int p, juce::Colour col) : colour (col), ctx (c), index (p) { refreshTip(); setRepaintsOnMouseActivity (false); }
void ParamWidget::refreshTip() { const auto& s = spec(); setTooltip (juce::String (s.name)); }
void ParamWidget::poll()
{
    const float v = prm()->getValue(); const bool a = active();
    if (std::abs (v - last) > 1e-5f || a != lastActive) { last = v; lastActive = a; repaint(); }
}
void ParamWidget::announce() { if (ctx.setLcd) ctx.setLcd (juce::String (spec().name).toUpperCase() + "  " + valueString(), orange); }
void ParamWidget::set01 (float v) { v = juce::jlimit (0.f, 1.f, v); const float q = prm()->convertTo0to1 (prm()->convertFrom0to1 (v)); ctx.proc.edit (index, q); last = -1e9f; repaint(); announce(); }
void ParamWidget::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    dragging = true; dragStart = prm()->getValue(); ctx.proc.beginEdit (index); e.source.enableUnboundedMouseMovement (true); announce(); repaint();
}
void ParamWidget::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()); set01 (dragStart + d / (e.mods.isShiftDown() ? 1400.f : 210.f));
}
void ParamWidget::mouseUp (const juce::MouseEvent&) { if (dragging) { dragging = false; ctx.proc.endEdit (index); repaint(); } }
void ParamWidget::mouseDoubleClick (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; ctx.proc.beginEdit (index); set01 (prm()->getDefaultValue()); ctx.proc.endEdit (index); }
void ParamWidget::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto& s = spec(); const bool stepped = s.unit == mz::Unit::Integer || s.unit == mz::Unit::Choice || s.unit == mz::Unit::Toggle;
    const float dir = (w.deltaY >= 0 ? 1.f : -1.f) * (w.isReversed ? -1.f : 1.f);
    ctx.proc.beginEdit (index); set01 (stepped ? prm()->convertTo0to1 (juce::jlimit (s.min, s.max, prm()->convertFrom0to1 (prm()->getValue()) + dir)) : prm()->getValue() + dir * (e.mods.isShiftDown() ? .002f : .02f)); ctx.proc.endEdit (index);
}
void ParamWidget::showMenu()
{
    juce::PopupMenu m; m.addSectionHeader (juce::String (spec().name).toUpperCase() + ": " + valueString());
    m.addItem (1, "Type a value..."); m.addItem (2, "Reset to default"); m.addSeparator();
    const int cc = ctx.proc.ccForParam (index); m.addItem (3, "Learn MIDI controller"); m.addItem (4, cc >= 0 ? "Clear CC " + juce::String (cc) : juce::String ("No controller assigned"), cc >= 0);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = juce::Component::SafePointer<ParamWidget> (this)] (int r)
    {
        if (safe == nullptr) return; auto& c = safe->ctx; const int p = safe->index;
        if (r == 2) { safe->ctx.proc.beginEdit (safe->index); safe->set01 (safe->prm()->getDefaultValue()); safe->ctx.proc.endEdit (safe->index); }
        if (r == 3) { c.proc.armCcLearn (p); c.setLcd ("MOVE A KNOB ON YOUR CONTROLLER", learn); }
        if (r == 4) c.proc.clearCcForParam (p);
        if (r == 1)
        {
            auto* w = new juce::AlertWindow (safe->spec().name, "New value:", juce::MessageBoxIconType::NoIcon, safe->getTopLevelComponent()); w->addTextEditor ("v", safe->valueString());
            w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int ok) { if (ok == 1 && safe != nullptr) { auto* q = safe->prm(); safe->ctx.proc.beginEdit (safe->index); safe->set01 (q->getValueForText (w->getTextEditorContents ("v"))); safe->ctx.proc.endEdit (safe->index); } }), true);
        }
    });
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); const float lh = juce::jmin (17.f, r.getHeight() * .24f); auto lab = r.removeFromBottom (lh); const auto& s = spec(); const bool a = active();
    const float origin = s.min < 0 && s.max > 0 ? prm()->convertTo0to1 (0.f) : 0.f;
    Theme::knob (g, r.reduced (1.f), prm()->getValue(), origin, colour, a, hot || dragging);
    g.setFont (display (lh * .70f, dragging || hot)); g.setColour (dragging || hot ? colour.interpolatedWith (juce::Colours::white, .5f) : a ? text.withAlpha (.82f) : dim.withAlpha (.7f));
    g.drawFittedText (dragging || hot ? valueString() : labelText.isNotEmpty() ? labelText : juce::String (s.label), lab.expanded (10, 0).toNearestInt(), juce::Justification::centred, 1, .75f);
}
void Toggle::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.f); const bool v = prm()->getValue() > .5f; Theme::key (g, r, v, hot, false, colour);
    g.setColour (v ? juce::Colours::white : text.withAlpha (.75f)); g.setFont (display (juce::jmin (13.f, r.getHeight() * .5f), true)); g.drawFittedText (labelText.isNotEmpty() ? labelText : juce::String (spec().label), r.toNearestInt().reduced (3, 0), juce::Justification::centred, 1, .7f);
}
void Toggle::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { showMenu(); return; } ctx.proc.beginEdit (index); set01 (prm()->getValue() > .5f ? 0.f : 1.f); ctx.proc.endEdit (index); }
void Choice::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); if (r.getHeight() > 34) { auto lab = r.removeFromTop (15); g.setColour (text.withAlpha (.7f)); g.setFont (display (11.f)); g.drawText (labelText.isNotEmpty() ? labelText : juce::String (spec().label), lab, juce::Justification::centredLeft); }
    r = r.reduced (1.f); g.setColour (lcdBg); g.fillRoundedRectangle (r, 4); g.setColour (hot ? colour.withAlpha (.7f) : line.brighter (.15f)); g.drawRoundedRectangle (r.reduced (.5f), 4, 1);
    juce::Path t; const float x = r.getRight() - 13, y = r.getCentreY(); t.addTriangle (x - 4, y - 2.5f, x + 4, y - 2.5f, x, y + 3); g.setColour (colour.withAlpha (active() ? .9f : .4f)); g.fillPath (t);
    g.setColour (active() ? colour.interpolatedWith (juce::Colours::white, .45f) : dim); g.setFont (mono (15.f)); g.drawFittedText (valueString(), r.toNearestInt().withTrimmedLeft (9).withTrimmedRight (22), juce::Justification::centredLeft, 1, .75f);
}
void Choice::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    juce::PopupMenu m; const auto& c = *spec().choices; const int now = juce::roundToInt (prm()->convertFrom0to1 (prm()->getValue()));
    for (size_t i = 0; i < c.size(); ++i) m.addItem ((int) i + 1, c[i], true, (int) i == now);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()), [safe = juce::Component::SafePointer<Choice> (this)] (int r) { if (safe != nullptr && r > 0) { safe->ctx.proc.beginEdit (safe->index); safe->set01 (safe->prm()->convertTo0to1 ((float) (r - 1))); safe->ctx.proc.endEdit (safe->index); } });
}
void Fader::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); const float v = prm()->getValue(); auto t = r.reduced (2.f); g.setColour (lcdBg); g.fillRoundedRectangle (t, 4);
    auto f = t.reduced (3); const float h = f.getHeight() * v; const bool a = active();
    g.setGradientFill ({ (a ? colour : dim).withAlpha (.85f), 0, f.getBottom() - h, (a ? colour : dim).withAlpha (.22f), 0, f.getBottom(), false }); g.fillRoundedRectangle (f.withTop (f.getBottom() - h), 2.5f);
    if (level > .01f) { const float l = f.getHeight() * juce::jmin (1.f, level); g.setColour (juce::Colours::white.withAlpha (.25f)); g.fillRoundedRectangle (f.withTop (f.getBottom() - l).withWidth (3), 1.5f); }
    g.setColour (juce::Colours::white.withAlpha (hot ? .9f : .6f)); g.fillRect (f.getX(), f.getBottom() - h - 1, f.getWidth(), 2.f); g.setColour (line); g.drawRoundedRectangle (t.reduced (.5f), 4, 1);
}
void Fader::fromY (float y) { set01 (1.f - (y - 5.f) / ((float) getHeight() - 10.f)); }
void Fader::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { showMenu(); return; } dragging = true; ctx.proc.beginEdit (index); fromY (e.position.y); }
void Fader::mouseDrag (const juce::MouseEvent& e) { if (dragging) fromY (e.position.y); }
void PushKey::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.f); key (g, r, lit, hot, down, colour); g.setColour (lit ? juce::Colours::white : hot ? text : text.withAlpha (.8f));
    if (big.isNotEmpty()) { g.setFont (display (17.f, true)); g.drawText (big, r.withTrimmedBottom (r.getHeight() * .36f), juce::Justification::centredBottom); g.setFont (display (10.5f, true)); g.setColour ((lit ? juce::Colours::white : dim).withAlpha (.95f)); g.drawText (label, r.withTrimmedTop (r.getHeight() * .60f), juce::Justification::centredTop); }
    else if (chain)
    {
        const auto c = juce::Point<float> (r.getX() + 19, r.getCentreY()); juce::Path p; for (float x : { -4.4f, 4.4f }) p.addRoundedRectangle (x - 5.6f, -3.3f, 11.2f, 6.6f, 3.3f);
        g.strokePath (p, juce::PathStrokeType (1.7f), juce::AffineTransform::rotation (-.6f).translated (c)); g.setFont (display (fontSize, true)); g.drawFittedText (label, r.toNearestInt().withTrimmedLeft (33).withTrimmedRight (4), juce::Justification::centredLeft, 1, .7f);
    }
    else { g.setFont (display (fontSize, true)); g.drawFittedText (label, r.toNearestInt().reduced (4, 0), juce::Justification::centred, 1, .7f); }
}

juce::String noteName (int note)
{
    return juce::MidiMessage::getMidiNoteName (note, true, true, 3) + " (" + juce::String (note) + ")";
}

juce::String padNoteText (const NoteMap& map, int pad, bool withName)
{
    const auto n = map.notesForPad (pad);
    if (n.count == 0)
        return "--";
    juce::String t (n.firstNote);
    if (withName)
        t << "  " << juce::MidiMessage::getMidiNoteName (n.firstNote, true, true, 3);
    if (n.count > 1)
        t << " +" << (n.count - 1);
    return t;
}
