// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
using namespace Theme; using namespace mz;

//============================================================================== LCD
void Lcd::show (const juce::String& m, bool s) { message = m; hold = 55; sticky = s; repaint(); }
void Lcd::tick()
{
    auto& p = ctx.proc; const bool d = p.isDrums(); const auto k = d ? Library::Kit : Library::Synth; static int slow = 0; static bool mod = false; if (++slow % 10 == 0) mod = p.modified (k);
    const auto n = (d ? p.kitName : p.synthName).toUpperCase(), t = (d ? p.kitCategory : p.synthCategory).toUpperCase() + (mod ? "  EDITED" : ""); juce::String i = juce::String (juce::roundToInt (p.uiTempo.load())) + " BPM";
    i << (d ? "   DRUMS" : "   " + juce::String (p.synth.activeVoices()).paddedLeft ('0', 2) + " VOICES"); if (! d && p.value (S_ARP_ON) > .5f) i << "   ARP"; if (! d && p.value (S_FILT_ON) > .5f) i << "   FILTER"; if (d && p.uiFreeRunning.load()) i << "   PLAY";
    if (n != name || t != top || i != info) { name = n; top = t; info = i; repaint(); }
    if (hold > 0 && ! sticky && --hold == 0) { message.clear(); repaint(); }
}
void Lcd::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); g.setColour (juce::Colours::black); g.fillRoundedRectangle (r, 6); r = r.reduced (3);
    juce::ColourGradient b (juce::Colour (0xffff7a34), r.getCentreX(), r.getCentreY(), juce::Colour (0xffc93a12), r.getX(), r.getBottom(), true); b.addColour (.55, juce::Colour (0xfff25f24)); g.setGradientFill (b); g.fillRoundedRectangle (r, 4);
    g.setColour (juce::Colours::white.withAlpha (.07f)); juce::Path sh; sh.addTriangle (r.getX(), r.getY(), r.getX() + r.getWidth() * .42f, r.getY(), r.getX(), r.getBottom()); g.fillPath (sh);
    auto in = r.reduced (16, 9); g.setColour (lcdInk.withAlpha (.88f)); g.setFont (display (13.f, true)); g.drawText (top, in.removeFromTop (17), juce::Justification::centredLeft); auto bot = in.removeFromBottom (18); g.setFont (display (13.f, true)); g.drawFittedText (message.isNotEmpty() ? message : info, bot.toNearestInt(), juce::Justification::centredLeft, 1, .7f);
    dotMatrix (g, in.withSizeKeepingCentre (in.getWidth(), 28.f), name, lcdInk);
    g.setColour (juce::Colours::black.withAlpha (.28f)); g.drawRoundedRectangle (r.reduced (.8f), 4, 1.6f);
}
void Lcd::mouseDown (const juce::MouseEvent&)
{
    auto& p = ctx.proc; const auto k = p.isDrums() ? Library::Kit : Library::Synth; juce::PopupMenu m; const auto& it = p.library.items (k); const auto& now = k == Library::Kit ? p.kitName : p.synthName;
    for (auto& c : p.library.categories (k)) { juce::PopupMenu s; bool has = false; for (size_t i = 0; i < it.size(); ++i) if (it[i].category == c) { const bool on = it[i].name == now; s.addItem ((int) i + 1, it[i].name, true, on); has |= on; } m.addSubMenu (c, s, true, nullptr, has); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = juce::Component::SafePointer<Lcd> (this), k] (int r) { if (safe != nullptr && r > 0) safe->ctx.proc.loadItem (k, r - 1); });
}

//============================================================================== window
void Window::tick()
{
    auto& p = ctx.proc; const int at = p.scopePos.load(); int start = (at - 700 + MidnightZeroProcessor::kScope) % MidnightZeroProcessor::kScope; auto s = [&] (int i) { return p.scope[(size_t) ((start + i) % MidnightZeroProcessor::kScope)].load (std::memory_order_relaxed); };
    int trig = 0; for (int i = 1; i < 180; ++i) if (s (i - 1) <= 0 && s (i) > 0) { trig = i; break; }
    float pk = 0; for (int i = 0; i < 256; ++i) { wave[(size_t) i] = s (trig + i * 2); pk = juce::jmax (pk, std::abs (wave[(size_t) i])); } const bool q = pk < 1e-4f; if (! q || ! quiet) repaint(); quiet = q;
}
void Window::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat(); const float sc = g.getInternalContext().getPhysicalPixelScaleFactor(); if (! art.isValid() || std::abs (sc - artScale) > .01f) { artScale = sc; art = skyline (juce::roundToInt (r.getWidth() * sc), juce::roundToInt (r.getHeight() * sc), 1984); }
    juce::Path clip; clip.addRoundedRectangle (r, 6); { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (clip); g.setOpacity (1.f); g.drawImage (art, r);
        g.setGradientFill ({ juce::Colour (0xaa06060c), 0, 0, juce::Colour (0x3006060c), 0, r.getBottom(), false }); g.fillRect (r);
        juce::Path w; const float y0 = r.getBottom() - 34; for (int i = 0; i < 256; ++i) { const float x = r.getX() + (float) i * r.getWidth() / 255.f, e = std::sin ((float) i / 255.f * juce::MathConstants<float>::pi), y = y0 - juce::jlimit (-1.f, 1.f, wave[(size_t) i] * 1.7f) * 30 * e; if (i == 0) w.startNewSubPath (x, y); else w.lineTo (x, y); }
        g.setColour (cyan.withAlpha (.20f)); g.strokePath (w, juce::PathStrokeType (6)); g.setColour (juce::Colour (0xffbff7f0)); g.strokePath (w, juce::PathStrokeType (1.6f));
        g.setFont (logo (27.f)); const auto t = r.withTrimmedLeft (20).withTrimmedTop (13).withHeight (34); g.setColour (pink.withAlpha (.45f)); g.drawText ("MIDNIGHT ZERO", t.translated (0, 1.5f), juce::Justification::centredLeft); g.setColour (juce::Colour (0xfff6ecf6)); g.drawText ("MIDNIGHT ZERO", t, juce::Justification::centredLeft);
        g.setFont (display (11.5f, true)); g.setColour (juce::Colours::white.withAlpha (.72f)); g.drawText ("EIGHT-OPERATOR FM", t.translated (1, 27).withHeight (16), juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (.045f)); juce::Path sh; sh.addQuadrilateral (r.getWidth() * .52f, 0, r.getWidth() * .68f, 0, r.getWidth() * .48f, r.getBottom(), r.getWidth() * .32f, r.getBottom()); g.fillPath (sh); }
    g.setColour (juce::Colours::black); g.drawRoundedRectangle (r.reduced (.5f), 6, 2); g.setColour (juce::Colours::white.withAlpha (.10f)); g.drawRoundedRectangle (r.reduced (1.8f), 5, 1);
}
void ModeSwitch::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1); g.setColour (juce::Colours::black); g.fillRoundedRectangle (r, 6); auto a = r.reduced (3), b = a.removeFromRight (a.getWidth() / 2); const bool d = ctx.proc.isDrums(); key (g, a.reduced (1, 0), ! d, false, ! d, cyan); key (g, b.reduced (1, 0), d, false, d, pink);
    g.setFont (display (16.f, true)); g.setColour (d ? dim : juce::Colours::white); g.drawText ("SYNTH", a, juce::Justification::centred); g.setColour (d ? juce::Colours::white : dim); g.drawText ("DRUMS", b, juce::Justification::centred);
}
void ModeSwitch::mouseDown (const juce::MouseEvent& e) { ctx.proc.setValue (G_MODE, e.x > getWidth() / 2 ? 1.f : 0.f); }

//============================================================================== keyboard
Keys::Keys (juce::MidiKeyboardState& s) : juce::MidiKeyboardComponent (s, horizontalKeyboard) { setAvailableRange (24, 108); setKeyWidth (26.2f); setScrollButtonsVisible (false); setLowestVisibleKey (24); setBlackNoteLengthProportion (.62f); setOctaveForMiddleC (3); }
void Keys::drawWhiteNote (int n, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour, juce::Colour)
{
    auto r = a.reduced (.8f, 0); g.setGradientFill ({ down ? cyan.darker (.5f) : juce::Colour (0xff9a9ca8), 0, r.getY(), down ? cyan.brighter (.5f) : juce::Colour (over ? 0xfff2f3f8 : 0xffd9dae2), 0, r.getBottom(), false }); g.fillRoundedRectangle (r.withTrimmedTop (-4), 3); if (down) glow (g, r.getCentre().translated (0, 14), 26, cyan, .5f);
    if (n % 12 == 0) { g.setColour (juce::Colour (0xff55586a)); g.setFont (mono (11.f)); g.drawText ("C" + juce::String (n / 12 - 2), r.withTrimmedTop (r.getHeight() - 17), juce::Justification::centred); }
}
void Keys::drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour) { g.setColour (juce::Colours::black); g.fillRoundedRectangle (a.withTrimmedTop (-3), 3); g.setGradientFill ({ down ? cyan.darker (1.f) : juce::Colour (over ? 0xff3a3a46 : 0xff2a2a33), 0, 0, down ? cyan : juce::Colour (0xff0c0c10), 0, a.getBottom(), false }); g.fillRoundedRectangle (a.reduced (1.6f, 0).withTrimmedBottom (3).withTrimmedTop (-3), 2.5f); }
void Wheel::paint (juce::Graphics& g) { auto r = getLocalBounds().toFloat().reduced (2); g.setColour (lcdBg); g.fillRoundedRectangle (r, 6); g.setGradientFill ({ juce::Colour (0xff0c0c10), 0, r.getY(), juce::Colour (0xff0c0c10), 0, r.getBottom(), false }); g.fillRoundedRectangle (r.reduced (4, 3), 4); for (int i = 0; i < 9; ++i) { g.setColour (juce::Colours::white.withAlpha (.05f)); g.drawHorizontalLine ((int) (r.getY() + 7 + (float) i * (r.getHeight() - 14) / 8), r.getX() + 5, r.getRight() - 5); } const float y = r.getBottom() - 7 - v * (r.getHeight() - 14); glow (g, { r.getCentreX(), y }, 18, spring ? cyan : pink, .45f); g.setColour ((spring ? cyan : pink).brighter (.3f)); g.fillRoundedRectangle (r.getX() + 5, y - 2, r.getWidth() - 10, 4, 2); g.setColour (line); g.drawRoundedRectangle (r.reduced (.5f), 6, 1); }

//============================================================================== editor
void MidnightZeroEditor::Canvas::paint (juce::Graphics& g)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); if (! face.isValid() || std::abs (s - scale) > .01f)
    {
        scale = s; face = juce::Image (juce::Image::RGB, juce::roundToInt ((float) designWidth * s), juce::roundToInt ((float) designHeight * s), true); juce::Graphics q (face); q.addTransform (juce::AffineTransform::scale (s));
        q.setGradientFill ({ juce::Colour (0xff0e0d16), 0, 0, bg, 0, 420, false }); q.fillAll(); glow (q, { 1130, 120 }, 560, violet, .10f); glow (q, { 420, 100 }, 420, orange, .05f);
        juce::Rectangle<float> f (10, 8, 1420, 164); q.setColour (juce::Colours::black.withAlpha (.7f)); q.fillRoundedRectangle (f.translated (0, 3), 14); q.setGradientFill ({ juce::Colour (0xff26262e), 0, f.getY(), juce::Colour (0xff101014), 0, f.getBottom(), false }); q.fillRoundedRectangle (f, 13);
        juce::Random rnd (7); { juce::Graphics::ScopedSaveState ss (q); juce::Path cp; cp.addRoundedRectangle (f, 13); q.reduceClipRegion (cp); for (int i = 0; i < 9000; ++i) { q.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * .035f)); q.fillRect (rnd.nextFloat() * 1440, rnd.nextFloat() * 178, 1.1f, 1.1f); } }
        q.setColour (juce::Colours::white.withAlpha (.13f)); q.drawRoundedRectangle (f.reduced (.6f), 13, 1.1f); q.setColour (juce::Colours::black.withAlpha (.55f)); q.drawRoundedRectangle (f.reduced (7), 9, 1.4f); q.setColour (juce::Colours::white.withAlpha (.05f)); q.drawRoundedRectangle (f.reduced (8.4f), 8, 1);
        q.setColour (dim); q.setFont (display (11.f, true)); q.drawText ("TUNING", 712, 24, 92, 14, juce::Justification::centred);
    }
    g.drawImage (face, getLocalBounds().toFloat());
}

MidnightZeroEditor::MidnightZeroEditor (MidnightZeroProcessor& p) : AudioProcessorEditor (p), proc (p), ctx (p), lcd (ctx), window (ctx), mode (ctx),
    prev ("<", orange, [this] { proc.stepItem (proc.isDrums() ? Library::Kit : Library::Synth, -1); }), next (">", orange, [this] { proc.stepItem (proc.isDrums() ? Library::Kit : Library::Synth, 1); }),
    save ("SAVE", orange, [this] { const juce::Component::SafePointer<MidnightZeroEditor> me (this); const auto k = proc.isDrums() ? Library::Kit : Library::Synth; askName (this, k == Library::Kit ? "SAVE DRUM KIT" : "SAVE PATCH", k == Library::Kit ? proc.kitName : proc.synthName, [self = me, k] (juce::String n) { if (self == nullptr) return; auto& proc = self->proc; auto& ctx = self->ctx; const auto r = proc.saveItem (k, n); ctx.setLcd (r.wasOk() ? "SAVED" : r.getErrorMessage().toUpperCase(), orange); }); }),
    panic ("PANIC", dim, [this] { proc.synth.allNotesOff(); proc.keyboard.allNotesOff (0); proc.playRequested = false; proc.songPlaying = false; }),
    keys (p.keyboard), bend (true, [this] (float v) { proc.synth.setBend (v * 2 - 1); }), wheel (false, [this] (float v) { proc.synth.setWheel (v); })
{
    setLookAndFeel (&lnf); juce::LookAndFeel::setDefaultLookAndFeel (&lnf); ctx.setLcd = [this] (const juce::String& t, juce::Colour c) { lcd.show (t, c == learn); }; ctx.padClicked = [this] (int pd) { proc.auditionPad (pd); };
    addAndMakeVisible (canvas); canvas.setBounds (0, 0, designWidth, designHeight);
    auto knob = [&] (int prm, int x, int y, int w, int h, juce::Colour c) { auto k = std::make_unique<Knob> (ctx, prm, c); k->setBounds (x, y, w, h); canvas.addAndMakeVisible (*k); front.push_back (std::move (k)); };
    knob (G_VOLUME, 28, 26, 116, 130, orange); knob (S_TIMBRE, 156, 48, 82, 98, orange); knob (S_BLOOM, 242, 48, 82, 98, orange); knob (kDrumFx + F_LOWEQ, 156, 48, 82, 98, orange); knob (kDrumFx + F_HIGHEQ, 242, 48, 82, 98, orange); front[3]->labelText = "BASS"; front[4]->labelText = "TREBLE";
    lcd.setBounds (336, 24, 366, 98); canvas.addAndMakeVisible (lcd); prev.setBounds (712, 42, 45, 36); next.setBounds (759, 42, 45, 36); save.setBounds (712, 84, 92, 36); panic.setBounds (712, 124, 92, 30); for (auto* k : { &prev, &next, &save, &panic }) canvas.addAndMakeVisible (*k); save.fontSize = 13; panic.fontSize = 12;
    for (int i = 0; i < 6; ++i) { auto& k = pageKeys[(size_t) i]; k = std::make_unique<PushKey> ("", orange, [this, i] { showPage (i); }); k->big = juce::String (i + 1); k->setBounds (816 + (i % 3) * 78, 24 + (i / 3) * 67, 76, 64); canvas.addAndMakeVisible (*k); }
    window.setBounds (1058, 22, 356, 98); canvas.addAndMakeVisible (window); mode.setBounds (1058, 124, 356, 36); canvas.addAndMakeVisible (mode); mode.setBounds (1058, 123, 356, 36);
    ops = std::make_unique<OpsPage> (ctx); tone = std::make_unique<TonePage> (ctx); motion = std::make_unique<MotionPage> (ctx); arp = std::make_unique<ArpPage> (ctx); fx = std::make_unique<FxPage> (ctx, kSynthFx); dfx = std::make_unique<FxPage> (ctx, kDrumFx); patches = std::make_unique<BrowserPage> (ctx, Library::Synth); kits = std::make_unique<BrowserPage> (ctx, Library::Kit); pads = std::make_unique<PadsPage> (ctx); rack = std::make_unique<RackPage> (ctx); seq = std::make_unique<SeqView> (ctx);
    for (DecuView* v : std::initializer_list<DecuView*> { ops.get(), tone.get(), motion.get(), arp.get(), fx.get(), patches.get() }) { canvas.addChildComponent (v); v->setBounds (0, headerHeight, designWidth, 618); }
    for (DecuView* v : std::initializer_list<DecuView*> { dfx.get(), kits.get(), pads.get(), rack.get(), seq.get() }) { canvas.addChildComponent (v); v->setBounds (0, headerHeight, designWidth, 716); }
    seq->onEditPad = [this] (int pd) { pads->select (pd); showPage (0); };
    keys.setBounds (106, 804, 1318, 86); bend.setBounds (18, 804, 38, 86); wheel.setBounds (60, 804, 38, 86); canvas.addAndMakeVisible (keys); canvas.addAndMakeVisible (bend); canvas.addAndMakeVisible (wheel);
    for (int i = 0; i < 16; ++i) hits[(size_t) i] = p.getHitCount (i); learned = p.getLearnCount(); updatePages();
    const float opened = p.uiScale; setResizable (true, true); setResizeLimits (720, 450, 2160, 1350); getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight); setSize (juce::roundToInt ((float) designWidth * opened), juce::roundToInt ((float) designHeight * opened)); setWantsKeyboardFocus (true); startTimerHz (30);
}
MidnightZeroEditor::~MidnightZeroEditor()
{
    stopTimer(); proc.cancelAllLearning();
    // nothing of ours may outlive the window: open menus, and save / rename dialogs still waiting for an answer
    juce::PopupMenu::dismissAllActiveMenus();
    for (int i = juce::ModalComponentManager::getInstance()->getNumModalComponents(); --i >= 0;)
        if (auto* w = dynamic_cast<juce::AlertWindow*> (juce::ModalComponentManager::getInstance()->getModalComponent (i))) { w->setLookAndFeel (nullptr); w->setVisible (false); w->exitModalState (0); }
    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &lnf) juce::LookAndFeel::setDefaultLookAndFeel (nullptr);   // another open copy may own it now
    setLookAndFeel (nullptr);
}
void MidnightZeroEditor::resized() { const float s = (float) getWidth() / (float) designWidth; canvas.setTransform (juce::AffineTransform::scale (s)); proc.uiScale = s; }
DecuView* MidnightZeroEditor::current()
{
    if (! drums) { DecuView* v[6] = { ops.get(), tone.get(), motion.get(), arp.get(), fx.get(), patches.get() }; return v[juce::jlimit (0, 5, proc.uiPage[0])]; }
    DecuView* v[5] = { pads.get(), rack.get(), seq.get(), dfx.get(), kits.get() }; return v[juce::jlimit (0, 4, proc.uiPage[1])];
}
void MidnightZeroEditor::showPage (int i) { if (drums && i > 4) return; proc.uiPage[drums ? 1 : 0] = i; updatePages(); }
void MidnightZeroEditor::updatePages()
{
    drums = proc.isDrums(); static const char* a[6] = { "OPERATORS", "TONE", "MOTION", "ARP", "EFFECTS", "PATCHES" }; static const char* b[6] = { "PADS", "RACK", "SEQUENCER", "EFFECTS", "KITS", "" }; const auto* now = current();
    for (DecuView* v : std::initializer_list<DecuView*> { ops.get(), tone.get(), motion.get(), arp.get(), fx.get(), patches.get(), dfx.get(), kits.get(), pads.get(), rack.get(), seq.get() }) v->setVisible (v == now);
    for (int i = 0; i < 6; ++i) { auto& k = *pageKeys[(size_t) i]; k.setLabel (drums ? b[i] : a[i]); k.big = drums && i == 5 ? "" : juce::String (i + 1); k.setLit (i == proc.uiPage[drums ? 1 : 0]); k.setEnabled (! (drums && i == 5)); k.repaint(); }
    front[1]->setVisible (! drums); front[2]->setVisible (! drums); front[3]->setVisible (drums); front[4]->setVisible (drums); keys.setVisible (! drums); bend.setVisible (! drums); wheel.setVisible (! drums); canvas.repaint();
}
void MidnightZeroEditor::timerCallback()
{
    if (proc.isDrums() != drums) { proc.keyboard.allNotesOff (0); updatePages(); } for (auto& f : front) if (f->isVisible()) f->poll(); lcd.tick(); if (++ticks & 1) window.tick();   // 15 times a second is plenty, and leaves the host's own window room
    mode.tick(); auto* v = current(); v->tick();
    if (drums) for (int i = 0; i < 16; ++i) if (const int h = proc.getHitCount (i); h != hits[(size_t) i]) { hits[(size_t) i] = h; v->flashPad (i); }
    if (const int l = proc.getLearnCount(); l != learned) { learned = l; lcd.show ("LEARNED", false); v->refreshNotes(); }
    juce::MemoryBlock mb; if (proc.takeSysex (mb)) { juce::String first; const int n = proc.library.importSyx (mb.getData(), mb.getSize(), {}, first); if (n > 0) { ++proc.libraryChanged; lcd.show (juce::String (n) + " DX7 VOICE" + (n > 1 ? "S" : "") + " RECEIVED: " + first.toUpperCase(), false); const auto& it = proc.library.items (Library::Synth); for (size_t i = 0; i < it.size(); ++i) if (it[i].dxIndex == 0 && it[i].name == first) { proc.loadItem (Library::Synth, (int) i); break; } } }
}
bool MidnightZeroEditor::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { proc.cancelAllLearning(); lcd.show ("", false); return true; } if (drums && k == juce::KeyPress::spaceKey && juce::JUCEApplicationBase::isStandaloneApp()) { proc.playRequested = ! proc.playRequested.load(); return true; } return false; }
bool MidnightZeroEditor::isInterestedInFileDrag (const juce::StringArray& f) { for (auto& s : f) if (s.endsWithIgnoreCase (".syx") || s.endsWithIgnoreCase (".mid") || s.endsWithIgnoreCase (".midi") || s.endsWithIgnoreCase (".mzpatch") || s.endsWithIgnoreCase (".mzkit") || s.endsWithIgnoreCase (".mzvoice")) return true; return false; }
void MidnightZeroEditor::filesDropped (const juce::StringArray& files, int, int)
{
    int voices = 0; juce::String first, bank; bool own = false;
    for (auto& s : files)
    {
        const juce::File f (s);
        if (f.hasFileExtension ("syx")) { const int n = proc.library.importSyx (f, first); voices += n; bank = n > 0 ? proc.library.lastImport : bank.isEmpty() ? juce::String ("?") : bank; }
        else if (f.hasFileExtension ("mid;midi")) { const auto r = proc.loadMidiFile (f); if (r.wasOk()) { proc.setValue (G_MODE, 1); proc.uiPage[1] = juce::jmin (1, proc.uiPage[1]); updatePages(); } lcd.show (r.wasOk() ? "MIDI FILE: " + f.getFileNameWithoutExtension().toUpperCase() : r.getErrorMessage().toUpperCase(), false); }
        else for (auto k : { Library::Synth, Library::Kit, Library::Voice }) if (f.hasFileExtension (Library::extension (k))) { Library::folder (k).createDirectory(); own |= f.copyFileTo (Library::folder (k).getChildFile (f.getFileName())); }
    }
    if (own) { proc.library.refresh(); ++proc.libraryChanged; lcd.show ("ADDED TO YOUR LIBRARY", false); }
    if (voices > 0)
    {
        proc.setValue (G_MODE, 0); ++proc.libraryChanged; proc.uiPage[0] = 5; updatePages(); lcd.show (juce::String (voices) + " DX7 VOICES LOADED", false); patches->showCategory (bank);
        const auto& it = proc.library.items (Library::Synth); for (size_t i = 0; i < it.size(); ++i) if (it[i].category == bank) { proc.loadItem (Library::Synth, (int) i); break; }
    }
    else if (bank.isNotEmpty()) lcd.show ("NO DX7 VOICES IN THAT FILE", false);
}
