// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Theme.h"
#include "BinaryData.h"

namespace Theme
{
Typefaces::Typefaces()
{
    auto load = [] (const char* d, int n) { return juce::Typeface::createSystemTypefaceFor (d, (size_t) n); };
    logo = load (BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize);
    medium = load (BinaryData::BarlowSemiCondensedMedium_ttf, BinaryData::BarlowSemiCondensedMedium_ttfSize);
    bold = load (BinaryData::BarlowSemiCondensedSemiBold_ttf, BinaryData::BarlowSemiCondensedSemiBold_ttfSize);
}
static juce::Font make (juce::Typeface::Ptr t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
// Never keep these in a static: it would be destroyed while Windows unloads the plug-in, and releasing DirectWrite
// fonts at that point can lock up the host as it closes. The editor's FontKeeper holds them while it's open.
static Typefaces faces() { FontKeeper k; return *k; }
juce::Font logo (float h) { return make (faces().logo, h); }
juce::Font display (float h, bool strong) { return make (strong ? faces().bold : faces().medium, h * 1.16f).withExtraKerningFactor (.035f); }
juce::Font mono (float h) { return make (faces().medium, h * 1.1f); }

struct Dots { char c; unsigned char row[7]; };
static const Dots dotFont[] = {
    { 'A', { 14, 17, 17, 31, 17, 17, 17 } },
    { 'B', { 30, 17, 17, 30, 17, 17, 30 } },
    { 'C', { 14, 17, 16, 16, 16, 17, 14 } },
    { 'D', { 30, 17, 17, 17, 17, 17, 30 } },
    { 'E', { 31, 16, 16, 30, 16, 16, 31 } },
    { 'F', { 31, 16, 16, 30, 16, 16, 16 } },
    { 'G', { 14, 17, 16, 23, 17, 17, 14 } },
    { 'H', { 17, 17, 17, 31, 17, 17, 17 } },
    { 'I', { 14, 4, 4, 4, 4, 4, 14 } },
    { 'J', { 7, 2, 2, 2, 2, 18, 12 } },
    { 'K', { 17, 18, 20, 24, 20, 18, 17 } },
    { 'L', { 16, 16, 16, 16, 16, 16, 31 } },
    { 'M', { 17, 27, 21, 21, 17, 17, 17 } },
    { 'N', { 17, 25, 21, 19, 17, 17, 17 } },
    { 'O', { 14, 17, 17, 17, 17, 17, 14 } },
    { 'P', { 30, 17, 17, 30, 16, 16, 16 } },
    { 'Q', { 14, 17, 17, 17, 21, 18, 13 } },
    { 'R', { 30, 17, 17, 30, 20, 18, 17 } },
    { 'S', { 15, 16, 16, 14, 1, 1, 30 } },
    { 'T', { 31, 4, 4, 4, 4, 4, 4 } },
    { 'U', { 17, 17, 17, 17, 17, 17, 14 } },
    { 'V', { 17, 17, 17, 17, 17, 10, 4 } },
    { 'W', { 17, 17, 17, 21, 21, 27, 17 } },
    { 'X', { 17, 17, 10, 4, 10, 17, 17 } },
    { 'Y', { 17, 17, 10, 4, 4, 4, 4 } },
    { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },
    { '0', { 14, 17, 19, 21, 25, 17, 14 } },
    { '1', { 4, 12, 4, 4, 4, 4, 14 } },
    { '2', { 14, 17, 1, 6, 8, 16, 31 } },
    { '3', { 31, 2, 4, 2, 1, 17, 14 } },
    { '4', { 2, 6, 10, 18, 31, 2, 2 } },
    { '5', { 31, 16, 30, 1, 1, 17, 14 } },
    { '6', { 6, 8, 16, 30, 17, 17, 14 } },
    { '7', { 31, 1, 2, 4, 8, 8, 8 } },
    { '8', { 14, 17, 17, 14, 17, 17, 14 } },
    { '9', { 14, 17, 17, 15, 1, 2, 12 } },
    { ' ', { 0, 0, 0, 0, 0, 0, 0 } },
    { '-', { 0, 0, 0, 31, 0, 0, 0 } },
    { '.', { 0, 0, 0, 0, 0, 12, 12 } },
    { '\'', { 4, 4, 8, 0, 0, 0, 0 } },
    { '&', { 12, 18, 20, 8, 21, 18, 13 } },
    { '+', { 0, 4, 4, 31, 4, 4, 0 } },
    { '/', { 1, 1, 2, 4, 8, 16, 16 } },
    { '(', { 2, 4, 8, 8, 8, 4, 2 } },
    { ')', { 8, 4, 2, 2, 2, 4, 8 } },
    { ':', { 0, 12, 12, 0, 12, 12, 0 } },
    { '#', { 10, 10, 31, 10, 31, 10, 10 } },
    { '!', { 4, 4, 4, 4, 4, 0, 4 } },
    { '*', { 0, 4, 21, 14, 21, 4, 0 } },
    { '_', { 0, 0, 0, 0, 0, 0, 31 } },
    { '?', { 14, 17, 1, 2, 4, 0, 4 } },
};
void dotMatrix (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour ink)
{
    const auto s = t.toUpperCase(); const float step = juce::jmin (r.getHeight() / 7.f, r.getWidth() / (float) juce::jmax (1, s.length() * 6 - 1)), d = step * .88f, y0 = r.getCentreY() - step * 3.5f; const int cols = (int) (r.getWidth() / step);
    juce::Path on, off; auto dot = [&] (juce::Path& p, int x, int y) { p.addRoundedRectangle (r.getX() + (float) x * step, y0 + (float) y * step, d, d, d * .22f); };
    for (int x = 0; x < cols; ++x)
    {
        const int i = x / 6, k = x % 6; const Dots* f = nullptr; if (i < s.length()) for (auto& q : dotFont) if ((juce::juce_wchar) q.c == s[i]) f = &q;
        if (f == nullptr) f = &dotFont[36]; for (int y = 0; y < 7; ++y) dot (k < 5 && ((f->row[y] >> (4 - k)) & 1) ? on : off, x, y);
    }
    g.setColour (ink.withAlpha (.07f)); g.fillPath (off); g.setColour (ink); g.fillPath (on);
}

void glow (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, float a)
{
    juce::ColourGradient grad (col.withAlpha (a), c, col.withAlpha (0.f), { c.x + r, c.y }, true); grad.addColour (.45, col.withAlpha (a * .32f));
    g.setGradientFill (grad); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
}

void panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent)
{
    g.setGradientFill ({ juce::Colour (0xff171720), r.getX(), r.getY(), juce::Colour (0xff0f0f15), r.getX(), r.getBottom(), false });
    g.fillRoundedRectangle (r, 7.f);
    g.setColour (juce::Colours::white.withAlpha (.05f)); g.drawLine (r.getX() + 7, r.getY() + .7f, r.getRight() - 7, r.getY() + .7f, 1.f);
    g.setColour (line); g.drawRoundedRectangle (r.reduced (.5f), 7.f, 1.f);
    if (title.isNotEmpty())
    {
        glow (g, { r.getX() + 18, r.getY() + 19 }, 12.f, accent, .5f);
        g.setColour (accent.brighter (.35f)); g.fillEllipse (r.getX() + 15, r.getY() + 16, 6, 6);
        g.setColour (text); g.setFont (display (15.f, true)); g.drawText (title, r.withHeight (38).withTrimmedLeft (32), juce::Justification::centredLeft);
    }
}

void knob (juce::Graphics& g, juce::Rectangle<float> a, float pos, float origin, juce::Colour accent, bool on, bool hot)
{
    const float d = juce::jmin (a.getWidth(), a.getHeight()), r = d * .5f; const auto c = a.getCentre();
    const float a0 = -2.4f, a1 = 2.4f, av = a0 + (a1 - a0) * pos, ao = a0 + (a1 - a0) * origin;
    if (on) glow (g, c, r * 1.22f, accent, hot ? .34f : .20f);
    juce::Path back; back.addCentredArc (c.x, c.y, r * .9f, r * .9f, 0, a0, a1, true);
    g.setColour (juce::Colour (0xff23232e)); g.strokePath (back, juce::PathStrokeType (d * .055f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (av - ao) > .01f)
    {
        juce::Path arc; arc.addCentredArc (c.x, c.y, r * .9f, r * .9f, 0, juce::jmin (ao, av), juce::jmax (ao, av), true);
        g.setColour (on ? accent : dim.withAlpha (.45f)); g.strokePath (arc, juce::PathStrokeType (d * .055f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float kr = r * .72f;
    g.setGradientFill ({ juce::Colour (0xff3a3a44), c.x, c.y - kr, juce::Colour (0xff09090c), c.x, c.y + kr, false }); g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    const float ir = kr * .84f;
    g.setGradientFill ({ juce::Colour (0xff1b1b22), c.x - ir * .5f, c.y - ir, juce::Colour (0xff101015), c.x + ir * .4f, c.y + ir, false }); g.fillEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2);
    juce::Path p; p.addRoundedRectangle (-d * .018f, -kr * .96f, d * .036f, kr * .52f, d * .018f);
    g.setColour (on ? accent.interpolatedWith (juce::Colours::white, .55f) : dim); g.fillPath (p, juce::AffineTransform::rotation (av).translated (c));
}

void key (juce::Graphics& g, juce::Rectangle<float> r, bool lit, bool hot, bool down, juce::Colour c)
{
    const float cr = juce::jmin (6.f, r.getHeight() * .28f);
    if (lit) { juce::ColourGradient halo (c.withAlpha (.28f), r.getCentre(), c.withAlpha (0.f), { r.getRight() + 14, r.getCentreY() }, true); g.setGradientFill (halo); g.fillRoundedRectangle (r.expanded (5), cr + 4); }
    const auto top = lit ? c.withMultipliedSaturation (.85f).darker (.35f) : juce::Colour (hot ? 0xff30303c : 0xff26262f), bot = lit ? c.darker (1.5f) : juce::Colour (0xff131319);
    g.setGradientFill ({ down ? bot : top, r.getX(), r.getY(), down ? top : bot, r.getX(), r.getBottom(), false }); g.fillRoundedRectangle (r, cr);
    g.setColour (lit ? c.withAlpha (.85f) : juce::Colours::white.withAlpha (hot ? .16f : .08f)); g.drawRoundedRectangle (r.reduced (.5f), cr, 1.f);
}

/** An original night city: a teal-to-violet sky, a thin moon, towers with lit floors, and out-of-focus street light. */
juce::Image skyline (int w, int h, int seed)
{
    juce::Image img (juce::Image::ARGB, w, h, true); juce::Graphics g (img); juce::Random rnd (seed); const float W = (float) w, H = (float) h, u = H / 150.f;
    juce::ColourGradient sky (juce::Colour (0xff0b1030), 0, 0, juce::Colour (0xff6a2f78), 0, H, false); sky.addColour (.45, juce::Colour (0xff16365c)); sky.addColour (.74, juce::Colour (0xff2c5a78));
    g.setGradientFill (sky); g.fillAll();
    for (int i = 0; i < w / 7; ++i) { g.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * .5f + .08f)); const float s = (.5f + rnd.nextFloat() * .8f) * u; g.fillEllipse (rnd.nextFloat() * W, rnd.nextFloat() * H * .55f, s, s); }
    const juce::Point<float> m (W * .80f, H * .24f); const float mr = 15 * u; glow (g, m, mr * 4, juce::Colour (0xffffd9b0), .30f);
    juce::Path moon, cut; moon.addEllipse (m.x - mr, m.y - mr, mr * 2, mr * 2); cut.addEllipse (m.x - mr * .45f, m.y - mr * 1.25f, mr * 2, mr * 2);
    { juce::Graphics::ScopedSaveState ss (g); juce::Path inv; inv.addRectangle (0, 0, W, H); inv.addPath (cut); inv.setUsingNonZeroWinding (false); g.reduceClipRegion (inv); g.setColour (juce::Colour (0xffffe3c2)); g.fillPath (moon); }
    for (int layer = 0; layer < 2; ++layer)
    {
        float x = -10 * u;
        while (x < W + 10)
        {
            const float bw = (layer ? 24 + rnd.nextFloat() * 34 : 16 + rnd.nextFloat() * 24) * u, bh = (layer ? 28 + rnd.nextFloat() * 62 : 48 + rnd.nextFloat() * 52) * u, y = H - bh;
            const auto base = layer ? juce::Colour (0xff0c0d22) : juce::Colour (0xff24345e); g.setColour (base); g.fillRect (x, y, bw, bh + 2);
            if (rnd.nextInt (3) == 0) g.fillRect (x + bw * .45f, y - 9 * u, 1.5f * u, 9 * u);
            const bool rows = rnd.nextBool(); const juce::Colour lit = juce::Colour (rnd.nextInt (4) == 0 ? 0xffff9a5a : rnd.nextInt (2) ? 0xffa7e6dc : 0xfff0b7dc);
            for (float wy = y + 5 * u; wy < H - 3 * u; wy += (rows ? 5.f : 6.5f) * u)
            {
                if (rows) { if (rnd.nextInt (3)) { g.setColour (lit.withAlpha ((layer ? .5f : .26f) * (.4f + rnd.nextFloat() * .6f))); g.fillRect (x + 3 * u, wy, bw - 6 * u, 1.7f * u); } }
                else for (float wx = x + 3 * u; wx < x + bw - 4 * u; wx += 5 * u) if (rnd.nextInt (5) < 2) { g.setColour (lit.withAlpha ((layer ? .75f : .32f) * (.4f + rnd.nextFloat() * .6f))); g.fillRect (wx, wy, 2.2f * u, 3 * u); }
            }
            x += bw + (layer ? rnd.nextFloat() * 14 : rnd.nextFloat() * 5) * u;
        }
        if (! layer) { g.setGradientFill ({ juce::Colour (0x007a3a88), 0, H * .4f, juce::Colour (0x667a3a88), 0, H, false }); g.fillAll(); }
    }
    for (int i = 0; i < 11; ++i) { const float r = (5 + rnd.nextFloat() * 9) * u; const juce::Colour c (i % 3 == 0 ? 0xffff9a5a : i % 3 == 1 ? 0xfff07ab8 : 0xff6fe0d6); const juce::Point<float> p (rnd.nextFloat() * W, H - rnd.nextFloat() * 20 * u); g.setColour (c.withAlpha (.13f)); g.fillEllipse (p.x - r, p.y - r, r * 2, r * 2); g.setColour (c.withAlpha (.2f)); g.drawEllipse (p.x - r, p.y - r, r * 2, r * 2, .8f * u); }
    return img;
}

LookAndFeel::LookAndFeel()
{
    using C = juce::Colour; const C ink (0xff101017);
    setColour (juce::PopupMenu::backgroundColourId, ink); setColour (juce::PopupMenu::textColourId, text); setColour (juce::PopupMenu::headerTextColourId, orange);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, C (0xff2b2b3a)); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::AlertWindow::backgroundColourId, ink); setColour (juce::AlertWindow::textColourId, text); setColour (juce::AlertWindow::outlineColourId, line.brighter (.3f));
    setColour (juce::TextButton::buttonColourId, C (0xff24242f)); setColour (juce::TextButton::textColourOffId, text); setColour (juce::ComboBox::outlineColourId, line.brighter (.2f));
    setColour (juce::TextEditor::backgroundColourId, C (0xff08080c)); setColour (juce::TextEditor::textColourId, text); setColour (juce::TextEditor::outlineColourId, line.brighter (.2f)); setColour (juce::TextEditor::focusedOutlineColourId, orange.withAlpha (.7f)); setColour (juce::TextEditor::highlightColourId, orange.withAlpha (.35f)); setColour (juce::CaretComponent::caretColourId, orange);
    setColour (juce::ScrollBar::thumbColourId, C (0xff3a3a4c)); setColour (juce::ResizableWindow::backgroundColourId, bg); setColour (juce::DocumentWindow::textColourId, text);
    setColour (juce::ListBox::backgroundColourId, C (0xff14141b)); setColour (juce::ComboBox::backgroundColourId, C (0xff101017)); setColour (juce::ComboBox::textColourId, text); setColour (juce::Label::textColourId, text); setColour (juce::ToggleButton::textColourId, text);
}
void LookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.setColour (juce::Colour (0xf0101017)); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 4); g.setColour (line.brighter (.4f)); g.drawRoundedRectangle (.5f, .5f, (float) w - 1, (float) h - 1, 4, 1);
    g.setColour (text); g.setFont (mono (14.f)); g.drawFittedText (t, 6, 2, w - 12, h - 4, juce::Justification::centredLeft, 6);
}
}
