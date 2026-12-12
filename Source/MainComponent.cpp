#include "MainComponent.h"

namespace sl
{
juce::String freqName (float f)
{
    if (f >= 1000.0f)
    {
        const float k = f / 1000.0f;
        juce::String s = std::abs (k - std::round (k)) < 0.01f ? juce::String ((int) std::round (k))
                                                               : juce::String (k, 2).trimCharactersAtEnd ("0").replaceCharacter ('.', ',');
        return s + "k";
    }
    if (f == 31.5f) return "31,5";
    return juce::String ((int) f);
}

juce::String hzName (float f)
{
    if (f >= 1000.0f) return freqName (f).dropLastCharacters (1) + " kHz";
    return freqName (f) + " Hz";
}

// ---------------- Look ----------------
Look::Look()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::ComboBox::backgroundColourId, col::panel2);
    setColour (juce::ComboBox::outlineColourId, col::edge);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::task);
    setColour (juce::PopupMenu::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::task.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, col::panel2);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::trackColourId, col::task);
    setColour (juce::AlertWindow::backgroundColourId, col::panel);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const bool solid = (bool) b.getProperties().getWithDefault ("solid", false);
    const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    const float rad = 4.0f;
    juce::Colour c = on || solid ? (solid && ! on ? base : accent) : col::panel2;
    if (! b.isEnabled()) c = solid ? col::panel2 : c.withMultipliedAlpha (0.5f);
    if (down) c = c.darker (0.15f); else if (over && b.isEnabled()) c = c.brighter (0.1f);
    if (on && b.isEnabled())
    {
        g.setColour (accent.withAlpha (0.18f));
        g.fillRoundedRectangle (r.expanded (3.0f), rad + 3.0f);
    }
    g.setColour (c);
    g.fillRoundedRectangle (r, rad);
    if (! on && ! (solid && b.isEnabled()))
    {
        g.setColour (col::edge);
        g.drawRoundedRectangle (r, rad, 1.0f);
    }
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState();
    const bool solid = (bool) b.getProperties().getWithDefault ("solid", false);
    juce::Colour tc = on || (solid && b.isEnabled()) ? col::bg : b.findColour (juce::TextButton::textColourOffId);
    if (! b.isEnabled()) tc = col::dim;
    g.setColour (tc);
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1);
}

juce::Font Look::getTextButtonFont (juce::TextButton& b, int h)
{
    const float sz = (float) b.getProperties().getWithDefault ("fontSize", juce::jmin (14.0f, h * 0.45f));
    return juce::Font (juce::FontOptions (sz, juce::Font::bold).withKerningFactor (0.06f));
}

void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::panel2);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.hasKeyboardFocus (false) ? col::task.withAlpha (0.6f) : col::edge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = h * 0.5f;
    arrow.addTriangle (ax - 4.5f, ay - 2.0f, ax + 4.5f, ay - 2.0f, ax, ay + 3.5f);
    g.setColour (col::task);
    g.fillPath (arrow);
}

void Look::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto sw = r.removeFromLeft (36.0f).withSizeKeepingCentre (32.0f, 18.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::task.withAlpha (0.85f) : col::panel2.brighter (over ? 0.1f : 0.0f));
    g.fillRoundedRectangle (sw, 9.0f);
    g.setColour (on ? col::task : col::edge);
    g.drawRoundedRectangle (sw, 9.0f, 1.0f);
    const float kx = on ? sw.getRight() - 16.0f : sw.getX() + 2.0f;
    g.setColour (on ? col::bg : col::muted);
    g.fillEllipse (kx, sw.getY() + 2.0f, 14.0f, 14.0f);
    r.removeFromLeft (6.0f);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (13.5f));
    g.drawText (b.getButtonText(), r, juce::Justification::centredLeft);
}

void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    auto track = juce::Rectangle<float> ((float) x, y + h * 0.5f - 2.5f, (float) w, 5.0f);
    g.setColour (col::panel2.brighter (0.1f));
    g.fillRoundedRectangle (track, 2.5f);
    g.setColour (col::task);
    g.fillRoundedRectangle (track.withRight (pos), 2.5f);
    g.setColour (col::text);
    g.fillEllipse (pos - 6.5f, track.getCentreY() - 6.5f, 13.0f, 13.0f);
    g.setColour (col::bg);
    g.drawEllipse (pos - 6.5f, track.getCentreY() - 6.5f, 13.0f, 13.0f, 1.5f);
}

// ---------------- ResponseView ----------------
static float xForFreq (double f, float w) { return w * (float) (std::log (f / 20.0) / std::log (1000.0)); }

void ResponseView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold).withKerningFactor (0.08f));
    g.drawText (T ("CHARAKTERYSTYKA"), r.reduced (14, 6).withHeight (16), juce::Justification::left);
    auto a = r.reduced (38.0f, 24.0f).withTrimmedTop (6.0f).withTrimmedBottom (-6.0f);
    const float range = 13.0f;
    auto yFor = [&] (double db) { return a.getCentreY() - (float) juce::jlimit (-range, range, (float) db) / range * a.getHeight() * 0.5f; };

    g.setFont (juce::FontOptions (11.0f));
    for (float f : { 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
    {
        const float x = a.getX() + xForFreq (f, a.getWidth());
        g.setColour (col::grid);
        g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        g.setColour (col::muted);
        g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x - 20, (int) a.getBottom() + 2, 40, 14, juce::Justification::centred);
    }
    for (int db : { -12, -9, -6, -3, 0, 3, 6, 9, 12 })
    {
        g.setColour (db == 0 ? col::gridStrong : col::grid);
        g.drawHorizontalLine ((int) yFor (db), a.getX(), a.getRight());
        g.setColour (col::muted);
        g.drawText ((db > 0 ? "+" : "") + juce::String (db), (int) a.getX() - 34, (int) yFor (db) - 7, 28, 14, juce::Justification::right);
    }
    for (float f : marks)
    {
        const float x = a.getX() + xForFreq (f, a.getWidth());
        g.setColour (col::muted.withAlpha (0.7f));
        g.fillEllipse (x - 2.5f, yFor (0) - 2.5f, 5, 5);
    }

    auto curve = [&] (const std::vector<EqMove>& mv, juce::Colour c)
    {
        Cascade cs; cs.set (48000.0, mv);
        juce::Path p;
        for (int i = 0; i <= (int) a.getWidth(); i += 2)
        {
            const double f = 20.0 * std::pow (1000.0, i / (double) a.getWidth());
            const float y = yFor (cs.magnitudeDb (48000.0, f));
            if (i == 0) p.startNewSubPath (a.getX() + i, y); else p.lineTo (a.getX() + i, y);
        }
        juce::Path fill (p);
        fill.lineTo (a.getRight(), yFor (0)); fill.lineTo (a.getX(), yFor (0)); fill.closeSubPath();
        g.setColour (c.withAlpha (0.07f));
        g.fillPath (fill);
        glowStroke (g, p, c, 2.0f, 0.9f);
    };
    if (sa) curve (am, col::answer);
    if (st) curve (tm, col::task);
    if (st)
        for (auto& m : tm)
        {
            const float x = a.getX() + xForFreq (m.freq, a.getWidth());
            const float y = yFor (m.type == Bell ? m.gainDb : m.gainDb * 0.5f);
            g.setColour (col::task);
            g.fillEllipse (x - 4.5f, y - 4.5f, 9, 9);
            g.setColour (col::bg);
            g.drawEllipse (x - 4.5f, y - 4.5f, 9, 9, 1.5f);
            g.setColour (col::task);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            const juce::String lab = (m.type == LowShelf ? "LS " : m.type == HighShelf ? "HS " : "") + hzName (m.freq);
            g.drawText (lab, (int) x - 50, (int) (m.gainDb > 0 ? y - 22 : y + 6), 100, 16, juce::Justification::centred);
        }

    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    if (sa || st)
    {
        g.setColour (col::task);   g.drawText (T ("━ EQ z zadania"), (int) a.getRight() - 250, (int) r.getY() + 6, 120, 16, juce::Justification::right);
        g.setColour (col::answer); g.drawText (T ("━ moja odpowiedź"), (int) a.getRight() - 125, (int) r.getY() + 6, 125, 16, juce::Justification::right);
    }
    else
    {
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (T ("Krzywe pojawią się po sprawdzeniu odpowiedzi"), a.withTrimmedBottom (a.getHeight() * 0.55f).toNearestInt(), juce::Justification::centred);
    }
}

// ---------------- BandBoard ----------------
juce::Rectangle<float> BandBoard::tileBounds (int i) const
{
    const int n = (int) freqs.size();
    if (n == 0) return {};
    auto r = getLocalBounds().toFloat();
    const float gap = n > 20 ? 3.0f : 5.0f;
    const float w = (r.getWidth() - gap * (n - 1)) / n;
    return { r.getX() + i * (w + gap), r.getY(), w, r.getHeight() };
}

int BandBoard::hitIndex (juce::Point<float> p) const
{
    for (int i = 0; i < (int) freqs.size(); ++i)
        if (tileBounds (i).contains (p)) return i;
    return -1;
}

void BandBoard::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitIndex (e.position);
    int d = 0;
    if (h >= 0) d = e.position.y < tileBounds (h).getCentreY() ? 1 : -1;
    if (h != hover || d != hoverDir) { hover = h; hoverDir = d; repaint(); }
}

void BandBoard::toggle (int idx, int dir)
{
    if (locked || idx < 0 || idx >= (int) sel.size()) return;
    if (dirMode == 1) dir = 1;
    if (dirMode == 2) dir = -1;
    if (sel[(size_t) idx] == dir && selType[(size_t) idx] == tool) sel[(size_t) idx] = 0;
    else if (sel[(size_t) idx] != 0) { sel[(size_t) idx] = dir; selType[(size_t) idx] = tool; }
    else
    {
        if (sel[(size_t) idx] == 0 && selectedCount() >= maxSel)
        {
            if (maxSel == 1) std::fill (sel.begin(), sel.end(), 0); // single point: just move the pick
            else { if (onTooMany) onTooMany(); return; }
        }
        sel[(size_t) idx] = dir;
        selType[(size_t) idx] = tool;
    }
    repaint();
    if (onChange) onChange();
}

void BandBoard::mouseDown (const juce::MouseEvent& e)
{
    const int i = hitIndex (e.position);
    if (i < 0) return;
    toggle (i, e.position.y < tileBounds (i).getCentreY() ? 1 : -1);
}

void BandBoard::paint (juce::Graphics& g)
{
    const int n = (int) freqs.size();
    for (int i = 0; i < n; ++i)
    {
        auto t = tileBounds (i);
        const int s = sel[(size_t) i], tr = truth[(size_t) i];
        const bool hov = hover == i && ! locked;
        const bool hit = tr != 0 && s == tr && selType[(size_t) i] == truthType[(size_t) i];

        auto labelArea = t.removeFromBottom (26.0f);
        auto upper = t.withHeight (t.getHeight() * 0.5f);
        auto lower = upper.withY (t.getCentreY());

        // slot
        g.setColour (col::panel);
        g.fillRoundedRectangle (t, 4.0f);
        if (hov)
        {
            g.setColour (col::answer.withAlpha (0.12f));
            g.fillRoundedRectangle (dirMode == 3 ? (hoverDir > 0 ? upper : lower) : (dirMode == 1 ? upper : lower), 4.0f);
        }

        auto fillHalf = [&] (int dir, juce::Colour c, float alpha)
        {
            auto h = dir > 0 ? upper : lower;
            juce::ColourGradient gr (c.withAlpha (alpha), h.getCentreX(), dir > 0 ? h.getBottom() : h.getY(),
                                     c.withAlpha (alpha * 0.25f), h.getCentreX(), dir > 0 ? h.getY() : h.getBottom(), false);
            g.setGradientFill (gr);
            g.fillRoundedRectangle (h.reduced (2.0f), 3.0f);
        };
        // centre line
        g.setColour (col::gridStrong);
        g.drawHorizontalLine ((int) t.getCentreY(), t.getX() + 4, t.getRight() - 4);

        if (hit) fillHalf (tr, col::good, 0.55f);
        else
        {
            if (tr != 0) fillHalf (tr, col::task, 0.55f);
            if (s != 0) fillHalf (s, col::answer, tr != 0 ? 0.35f : 0.55f);
        }

        auto arrow = [&] (int dir, juce::Colour c, float alpha)
        {
            auto h = dir > 0 ? upper : lower;
            const float aw = juce::jmin (h.getWidth() * 0.45f, 16.0f), ah = aw * 0.7f;
            const float cx = h.getCentreX(), cy = h.getCentreY();
            juce::Path p;
            if (dir > 0) p.addTriangle (cx - aw * 0.5f, cy + ah * 0.5f, cx + aw * 0.5f, cy + ah * 0.5f, cx, cy - ah * 0.5f);
            else         p.addTriangle (cx - aw * 0.5f, cy - ah * 0.5f, cx + aw * 0.5f, cy - ah * 0.5f, cx, cy + ah * 0.5f);
            g.setColour (c.withAlpha (alpha));
            g.fillPath (p);
        };
        if (! locked && s == 0)
        {
            if (dirMode != 2) arrow (1, col::muted, hov && (hoverDir > 0 || dirMode == 1) ? 0.8f : 0.22f);
            if (dirMode != 1) arrow (-1, col::muted, hov && (hoverDir < 0 || dirMode == 2) ? 0.8f : 0.22f);
        }
        if (s != 0) arrow (s, juce::Colours::white, 0.95f);
        if (tr != 0 && ! hit) arrow (tr, juce::Colours::white, 0.95f);

        // type tags
        auto typeTag = [&] (int ty, juce::Colour c, juce::Rectangle<float> area)
        {
            if (ty == Bell) return;
            g.setFont (juce::FontOptions (n > 20 ? 9.0f : 11.0f, juce::Font::bold));
            g.setColour (c);
            g.drawText (ty == LowShelf ? "LS" : "HS", area, juce::Justification::centred);
        };
        auto tagArea = juce::Rectangle<float> (t.getX(), t.getY() + 3, t.getWidth(), 14);
        if (tr != 0) typeTag (truthType[(size_t) i], hit ? col::good : col::task, tagArea);
        if (s != 0 && ! hit) typeTag (selType[(size_t) i], col::answer.brighter (0.3f), tr != 0 ? tagArea.translated (0, 14) : tagArea);

        // border
        juce::Colour border = hit ? col::good : tr != 0 ? col::task : s != 0 ? col::answer : (hov ? col::gridStrong.brighter (0.3f) : col::edge);
        g.setColour (border);
        g.drawRoundedRectangle (t.reduced (0.5f), 4.0f, (tr != 0 || s != 0) ? 1.6f : 1.0f);

        // label + points
        const float fsz = n > 24 ? 10.5f : n > 14 ? 12.0f : 14.0f;
        g.setFont (juce::FontOptions (fsz, juce::Font::bold));
        g.setColour (hit ? col::good : tr != 0 ? col::task : s != 0 ? col::answer.brighter (0.35f) : col::text);
        auto la = labelArea.withTrimmedTop (4);
        if (pts[(size_t) i] >= 0 && n <= 20)
        {
            g.drawText (freqName (freqs[(size_t) i]), la.removeFromLeft (la.getWidth() * 0.55f), juce::Justification::centredRight);
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.setColour (pts[(size_t) i] == 100 ? col::good : pts[(size_t) i] >= 50 ? col::task : col::bad);
            g.drawText ("  " + juce::String (pts[(size_t) i]), la, juce::Justification::centredLeft);
        }
        else g.drawText (freqName (freqs[(size_t) i]), la, juce::Justification::centred);
    }
}

// ---------------- Result ----------------
void ResultView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (shown ? (perfect ? col::good : pts >= 50 ? col::task : col::bad).withAlpha (0.8f) : col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, shown ? 1.5f : 1.0f);
    auto a = r.reduced (16, 8);
    if (! shown)
    {
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (note.isNotEmpty() ? note : T ("Wybierz pasma na kafelkach i naciśnij SPRAWDŹ (Enter)"), a, juce::Justification::centredLeft);
        return;
    }
    auto sc = a.removeFromRight (150);
    g.setColour (perfect ? col::good : pts >= 50 ? col::task : col::bad);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText (juce::String (pts), sc.removeFromLeft (90), juce::Justification::centredRight);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (perfect ? T (" pkt  ✓") : T (" pkt"), sc, juce::Justification::centredLeft);

    auto l1 = a.removeFromTop (a.getHeight() * 0.5f);
    auto tag = [&] (juce::Rectangle<float> row, const juce::String& label, const juce::String& txt, juce::Colour c)
    {
        auto lab = row.removeFromLeft (64);
        g.setColour (c.withAlpha (0.18f));
        g.fillRoundedRectangle (lab.withSizeKeepingCentre (58, 20), 3.0f);
        g.setColour (c);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold).withKerningFactor (0.06f));
        g.drawText (label, lab.withSizeKeepingCentre (58, 20), juce::Justification::centred);
        g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        g.drawFittedText (txt, row.reduced (8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    };
    tag (l1, "EQ", taskTxt, col::task);
    tag (a, T ("TY"), ansTxt, col::answer);
}

// ---------------- Stats / Meter ----------------
void StatsView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto row = r.removeFromTop (62.0f);
    auto cell = [&] (juce::Rectangle<float> c, const juce::String& big, const juce::String& small, juce::Colour colr)
    {
        g.setColour (col::panel2);
        g.fillRoundedRectangle (c.reduced (3), 4.0f);
        g.setColour (colr);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (big, c.withTrimmedBottom (20), juce::Justification::centredBottom);
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (small, c.withTrimmedTop (c.getHeight() - 22), juce::Justification::centred);
    };
    const float w = row.getWidth() / 3.0f;
    cell (row.removeFromLeft (w), juce::String (answered), T ("odpowiedzi"), col::text);
    cell (row.removeFromLeft (w), answered ? juce::String (avg) : T ("–"), T ("śr. punktów"), col::task);
    cell (row, answered ? juce::String (100 * exact / juce::jmax (1, answered)) + "%" : T ("–"), T ("bezbłędne"), col::clean);
    r.removeFromTop (8);
    g.setFont (juce::FontOptions (13.0f));
    g.setColour (col::text);
    g.drawText (T ("Seria: ") + juce::String (streak) + T ("   ·   najlepsza: ") + juce::String (best), r.removeFromTop (20), juce::Justification::centredLeft);
    if (! weak.isEmpty())
    {
        r.removeFromTop (6);
        g.setColour (col::muted);
        g.drawText (T ("Najsłabsze pasma"), r.removeFromTop (18), juce::Justification::centredLeft);
        g.setColour (col::bad.withAlpha (0.9f));
        for (auto& s : weak) g.drawText (s, r.removeFromTop (18), juce::Justification::centredLeft);
    }
}

void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel2);
    g.fillRoundedRectangle (r, 3.0f);
    const float db = level > 1e-6f ? 20.0f * std::log10 (level) : -100.0f;
    const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setGradientFill (juce::ColourGradient (col::clean, r.getX(), 0, col::bad, r.getRight(), 0, false));
    g.fillRoundedRectangle (r.withWidth (r.getWidth() * frac), 3.0f);
}

// ---------------- MainComponent ----------------
static void styleLabel (juce::Label& l, float size, juce::Colour c, bool bold = false)
{
    l.setFont (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain).withKerningFactor (bold ? 0.05f : 0.0f));
    l.setColour (juce::Label::textColourId, c);
}

MainComponent::MainComponent (bool openAudio)
{
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);

    juce::PropertiesFile::Options po;
    po.applicationName = "Kolektyw Ear Trainer";
    po.filenameSuffix = ".settings";
    po.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (po);

    addAndMakeVisible (logo);

    // level control
    levelLbl.setText (T ("POZIOM"), juce::dontSendNotification);
    styleLabel (levelLbl, 11.0f, col::muted, true);
    levelLbl.setJustificationType (juce::Justification::centred);
    styleLabel (levelVal, 30.0f, col::task, true);
    levelVal.setJustificationType (juce::Justification::centred);
    styleLabel (levelInfo, 12.0f, col::muted);
    for (auto* b : { &levelDown, &levelUp })
    {
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", 20.0f);
        b->getProperties().set ("radius", 16.0f);
        addAndMakeVisible (*b);
    }
    levelDown.setButtonText (T ("−")); levelUp.setButtonText ("+");
    levelDown.onClick = [this] { setLevel (level - 1); };
    levelUp.onClick = [this] { setLevel (level + 1); };
    addAndMakeVisible (levelLbl); addAndMakeVisible (levelVal); addAndMakeVisible (levelInfo);

    sourceBox.addItem (T ("Spotify / wejście audio"), 1);
    sourceBox.addItem (T ("Szum różowy"), 2);
    sourceBox.onChange = [this] { engine.source = sourceBox.getSelectedId() - 1; saveSettings(); };
    addAndMakeVisible (sourceBox);
    audioBtn.setButtonText (T ("Audio…"));
    audioBtn.setWantsKeyboardFocus (false);
    audioBtn.onClick = [this] { showAudioSettings(); };
    addAndMakeVisible (audioBtn);
    addAndMakeVisible (inMeter);
    inLbl.setText ("IN", juce::dontSendNotification); styleLabel (inLbl, 11.0f, col::muted, true);
    addAndMakeVisible (inLbl);
    outGain.setSliderStyle (juce::Slider::LinearHorizontal);
    outGain.setRange (-30.0, 6.0, 0.5);
    outGain.setTextBoxStyle (juce::Slider::TextBoxRight, false, 58, 20);
    outGain.setTextValueSuffix (" dB");
    outGain.setWantsKeyboardFocus (false);
    outGain.setDoubleClickReturnValue (true, 0.0);
    outGain.onValueChange = [this] { engine.outGainDb = (float) outGain.getValue(); saveSettings(); };
    addAndMakeVisible (outGain);
    outLbl.setText ("OUT", juce::dontSendNotification); styleLabel (outLbl, 11.0f, col::muted, true);
    addAndMakeVisible (outLbl);

    // settings
    auto hdr = [this] (juce::Label& l, const char* s) { l.setText (T (s), juce::dontSendNotification); styleLabel (l, 11.0f, col::muted, true); addAndMakeVisible (l); };
    hdr (srcHdr, "ŹRÓDŁO DŹWIĘKU"); hdr (setHdr, "ĆWICZENIE"); hdr (statHdr, "WYNIKI SESJI");
    for (auto* l : { &srcHdr, &setHdr, &statHdr }) l->setColour (juce::Label::textColourId, col::text);
    auto mk = [this] (juce::Label& l, const char* s) { l.setText (T (s), juce::dontSendNotification); styleLabel (l, 10.5f, col::muted, true); addAndMakeVisible (l); };
    auto mkDummy = 0; (void) mkDummy;
    mk (bandsLbl, "PASMA DO WYBORU (TERCJE)");
    mk (corrLbl, "PUNKTY KOREKCJI");
    mk (gainLbl, "WIELKOŚĆ ZMIANY");
    mk (dirLbl, "KIERUNEK");
    mk (qLbl, "SZEROKOŚĆ (Q)");
    mk (typeLbl, "FILTRY");

    for (int n = 3; n <= 20; ++n) bandsBox.addItem (juce::String (n) + T (" pasm"), n);
    bandsBox.addItem (T ("31 pasm (wszystkie)"), 31);
    for (int n = 1; n <= 10; ++n) corrBox.addItem (juce::String (n), n);
    for (int gdb : { 3, 6, 9 }) gainBox.addItem (juce::String (gdb) + " dB", gdb);
    typeBox.addItem (T ("Bell"), 1); typeBox.addItem (T ("Półki low i high"), 2); typeBox.addItem (T ("Bell + półki"), 3);
    dirBox.addItem (T ("Tylko boost"), 1); dirBox.addItem (T ("Tylko cut"), 2); dirBox.addItem (T ("Boost i cut"), 3);
    qBox.addItem ("Q 0,5", 5); qBox.addItem ("Q 0,8", 8); qBox.addItem ("Q 1,2", 12);
    qBox.addItem ("Q 3", 30); qBox.addItem ("Q 10", 100); qBox.addItem (T ("Q 25 (sprzężenie)"), 250);
    for (auto* b : { &bandsBox, &corrBox, &gainBox, &dirBox, &qBox, &typeBox })
    {
        addAndMakeVisible (*b);
        b->setWantsKeyboardFocus (false);
        b->onChange = [this] { rebuildBands(); saveSettings(); newQuestion(); };
    }
    matchBtn.setButtonText (T ("Wyrównaj głośność A/B"));
    matchBtn.onClick = [this] { engine.loudnessMatch = matchBtn.getToggleState(); saveSettings(); };
    autoEqBtn.setButtonText (T ("Nowe pytanie startuje od EQ"));
    autoEqBtn.onClick = [this] { saveSettings(); };
    for (auto* b : { &matchBtn, &autoEqBtn }) { b->setWantsKeyboardFocus (false); addAndMakeVisible (*b); }
    addAndMakeVisible (stats);

    // A/B/C
    auto setupAB = [this] (juce::TextButton& b, const char* txt, juce::Colour c, Listen l)
    {
        b.setButtonText (T (txt));
        b.setColour (juce::TextButton::buttonOnColourId, c);
        b.setColour (juce::TextButton::textColourOffId, c);
        b.getProperties().set ("fontSize", l == Listen::Answer ? 15.0f : 19.0f);
        b.setWantsKeyboardFocus (false);
        b.onClick = [this, l] { setListen (l); };
        addAndMakeVisible (b);
    };
    setupAB (cleanBtn, "CZYSTY", col::clean, Listen::Clean);
    setupAB (taskBtn, "EQ", col::task, Listen::Task);
    setupAB (answerBtn, "MOJA ODPOWIEDŹ", col::answer, Listen::Answer);

    hint.setText (T ("Spacja: czysty ⇄ EQ   ·   góra kafelka = boost, dół = cut   ·   B / L / H: bell, low shelf, high shelf   ·   Enter: sprawdź / dalej   ·   M: moja odpowiedź"), juce::dontSendNotification);
    styleLabel (hint, 12.0f, col::muted);
    hint.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (hint);
    styleLabel (question, 15.0f, col::text, true);
    question.setMinimumHorizontalScale (0.7f);
    addAndMakeVisible (question);
    styleLabel (result, 16.0f, col::text, true);
    addAndMakeVisible (result);

    board.onChange = [this] { updateUi(); };
    board.onTooMany = [this]
    {
        resultView.note = T ("Masz już ") + juce::String (corrCount()) + T (" zaznaczone. Odznacz któreś, żeby wybrać inne.");
        resultView.repaint();
    };
    addAndMakeVisible (resultView);
    addAndMakeVisible (board);

    toolLbl.setText (T ("Typ filtra odpowiedzi:"), juce::dontSendNotification);
    styleLabel (toolLbl, 12.0f, col::muted);
    addAndMakeVisible (toolLbl);
    auto setupTool = [this] (juce::TextButton& b, const char* txt, int ty)
    {
        b.setButtonText (T (txt));
        b.setColour (juce::TextButton::buttonOnColourId, col::answer);
        b.getProperties().set ("fontSize", 13.0f);
        b.setWantsKeyboardFocus (false);
        b.onClick = [this, ty] { setTool (ty); };
        addAndMakeVisible (b);
    };
    setupTool (toolBell, "BELL", Bell);
    setupTool (toolLS, "LOW SHELF", LowShelf);
    setupTool (toolHS, "HIGH SHELF", HighShelf);

    for (auto* b : { &checkBtn, &nextBtn })
    {
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", 15.0f);
        b->getProperties().set ("radius", 9.0f);
        addAndMakeVisible (*b);
    }
    checkBtn.setButtonText (T ("SPRAWDŹ"));
    checkBtn.setColour (juce::TextButton::buttonColourId, col::task);
    checkBtn.setColour (juce::TextButton::textColourOffId, col::bg);
    checkBtn.getProperties().set ("fontSize", 19.0f);
    checkBtn.getProperties().set ("solid", true);
    checkBtn.onClick = [this] { checkAnswer(); };
    nextBtn.setButtonText (T ("NASTĘPNE  →"));
    nextBtn.setColour (juce::TextButton::textColourOffId, col::text);
    nextBtn.onClick = [this] { newQuestion(); };
    addAndMakeVisible (view);

    // restore
    sourceBox.setSelectedId (props->getIntValue ("source", 1), juce::dontSendNotification);
    typeBox.setSelectedId (props->getIntValue ("types", 1), juce::dontSendNotification);
    gainBox.setSelectedId (juce::jlimit (3, 9, props->getIntValue ("gain2", 9) / 3 * 3), juce::dontSendNotification);
    dirBox.setSelectedId (props->getIntValue ("dir", 3), juce::dontSendNotification);
    qBox.setSelectedId (props->getIntValue ("q2", 12), juce::dontSendNotification);
    matchBtn.setToggleState (props->getBoolValue ("match2", false), juce::dontSendNotification);
    autoEqBtn.setToggleState (props->getBoolValue ("autoEq", false), juce::dontSendNotification);
    outGain.setValue (props->getDoubleValue ("outGain", -6.0), juce::dontSendNotification);
    engine.source = sourceBox.getSelectedId() - 1;
    engine.loudnessMatch = matchBtn.getToggleState();
    engine.outGainDb = (float) outGain.getValue();

    if (openAudio)
    {
        std::unique_ptr<juce::XmlElement> saved (props->getXmlValue ("audioDevice"));
        deviceManager.initialise (2, 2, saved.get(), true);
        if (saved == nullptr) pickDefaultDevices();
        deviceManager.addAudioCallback (this);
        audioOpen = true;
    }
    else engine.prepare (48000.0);

    setLevel (props->getIntValue ("level", 1));
    setSize (1200, 760);
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    if (audioOpen)
    {
        deviceManager.removeAudioCallback (this);
        if (auto xml = deviceManager.createStateXml()) props->setValue ("audioDevice", xml.get());
        deviceManager.closeAudioDevice();
    }
    saveSettings();
    setLookAndFeel (nullptr);
}

// First run: input = BlackHole (where Spotify plays), output = the first real output that is not BlackHole.
void MainComponent::pickDefaultDevices()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    type->scanForDevices();
    auto setup = deviceManager.getAudioDeviceSetup();
    for (auto& name : type->getDeviceNames (true))
        if (name.containsIgnoreCase ("BlackHole")) { setup.inputDeviceName = name; break; }
    if (setup.outputDeviceName.containsIgnoreCase ("BlackHole") || setup.outputDeviceName.isEmpty())
    {
        const auto outs = type->getDeviceNames (false);
        juce::String pick;
        for (auto& name : outs) if (name.containsIgnoreCase ("MacBook") || name.containsIgnoreCase ("Głośniki") || name.containsIgnoreCase ("Speakers")) { pick = name; break; }
        if (pick.isEmpty()) for (auto& name : outs) if (! name.containsIgnoreCase ("BlackHole")) { pick = name; break; }
        if (pick.isNotEmpty()) setup.outputDeviceName = pick;
    }
    setup.inputChannels.clear(); setup.inputChannels.setRange (0, 2, true);
    setup.outputChannels.clear(); setup.outputChannels.setRange (0, 2, true);
    setup.useDefaultInputChannels = false; setup.useDefaultOutputChannels = false;
    deviceManager.setAudioDeviceSetup (setup, true);
}

void MainComponent::saveSettings()
{
    if (! props) return;
    props->setValue ("source", sourceBox.getSelectedId());
    props->setValue ("gain2", gainBox.getSelectedId());
    props->setValue ("dir", dirBox.getSelectedId());
    props->setValue ("q2", qBox.getSelectedId());
    props->setValue ("types", typeBox.getSelectedId());
    props->setValue ("match2", matchBtn.getToggleState());
    props->setValue ("autoEq", autoEqBtn.getToggleState());
    props->setValue ("outGain", outGain.getValue());
    props->setValue ("level", level);
    props->saveIfNeeded();
}

void MainComponent::audioDeviceAboutToStart (juce::AudioIODevice* d) { engine.prepare (d->getCurrentSampleRate()); }

void MainComponent::audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                                      const juce::AudioIODeviceCallbackContext&)
{
    engine.process (in, numIn, out, numOut, n);
}

void MainComponent::timerCallback()
{
    const float l = engine.inLevel.load();
    inMeter.setLevel (l);
    const float p = juce::jlimit (0.0f, 1.0f, (20.0f * std::log10 (juce::jmax (1e-5f, l)) + 50.0f) / 50.0f);
    if (std::abs (p - logo.pulse) > 0.02f) { logo.pulse = logo.pulse * 0.6f + p * 0.4f; logo.repaint(); }
}

int MainComponent::bandCount() const { return juce::jmax (3, bandsBox.getSelectedId()); }
int MainComponent::corrCount() const { return juce::jlimit (1, juce::jmax (1, bandCount() - 1), corrBox.getSelectedId()); }
float MainComponent::currentGain() const { return (float) juce::jmax (3, gainBox.getSelectedId()); }
float MainComponent::currentQ() const { return juce::jmax (5, qBox.getSelectedId()) / 10.0f; }

// Level L: L+2 bands from the thirds (3..20, then 31) and L correction points (max 10).
void MainComponent::setLevel (int l)
{
    level = juce::jlimit (1, 19, l);
    const int bands = level >= 19 ? 31 : level + 2;
    bandsBox.setSelectedId (bands, juce::dontSendNotification);
    corrBox.setSelectedId (juce::jmin (10, level, bands - 1), juce::dontSendNotification);
    rebuildBands();
    saveSettings();
    newQuestion();
}

void MainComponent::rebuildBands()
{
    board.setBands (spreadBands (bandCount()));
    board.dirMode = dirBox.getSelectedId();
    board.maxSel = corrCount();
    view.setMarks (board.freqs);
    // does the current combo pair match a level?
    const int b = bandCount(), c = corrCount();
    const int guess = b == 31 ? 19 : b - 2;
    const bool isLevel = (juce::jmin (10, guess, b - 1) == c);
    if (isLevel) level = guess;
    levelVal.setText (isLevel ? juce::String (level) : T ("•"), juce::dontSendNotification);
    levelInfo.setText (juce::String (b) + T (" pasm  ·  ") + juce::String (c) + (c == 1 ? T (" punkt korekcji") : c < 5 ? T (" punkty korekcji") : T (" punktów korekcji")), juce::dontSendNotification);
}

void MainComponent::newQuestion()
{
    const auto& fs = board.freqs;
    if (fs.empty()) return;
    const int dirMode = dirBox.getSelectedId();
    const int k = corrCount();
    auto idx = pickSpread ((int) fs.size(), k, mt);
    taskMoves.clear();
    const int tm = typeMode();
    // shelves: low shelf only in the lower part (<= 500 Hz or lower third), high shelf in the upper part (>= 2 kHz or upper third)
    auto lowOk  = [&] (size_t i) { return fs[i] <= 500.0f || i < fs.size() / 3; };
    auto highOk = [&] (size_t i) { return fs[i] >= 2000.0f || i >= fs.size() - fs.size() / 3; };
    bool usedLS = false, usedHS = false;
    for (int i : idx)
    {
        const float sign = dirMode == 2 ? -1.0f : dirMode == 3 ? ((mt() & 1) ? 1.0f : -1.0f) : 1.0f;
        int ty = Bell;
        const size_t ui = (size_t) i;
        if (tm >= 2)
        {
            std::vector<int> opts;
            if (tm == 3) opts.push_back (Bell);
            if (lowOk (ui) && ! usedLS) opts.push_back (LowShelf);
            if (highOk (ui) && ! usedHS) opts.push_back (HighShelf);
            if (opts.empty()) opts.push_back (Bell);
            ty = opts[(size_t) (mt() % opts.size())];
            usedLS |= ty == LowShelf; usedHS |= ty == HighShelf;
        }
        taskMoves.push_back ({ fs[ui], sign * currentGain(), currentQ(), ty });
    }
    engine.setTask (taskMoves);
    engine.setAnswer ({});
    checked = false;
    board.clear();
    board.dirMode = dirMode;
    board.maxSel = k;
    const bool shelves = tm >= 2;
    for (auto* b : { &toolBell, &toolLS, &toolHS }) b->setVisible (shelves);
    toolLbl.setVisible (shelves);
    toolBell.setVisible (tm == 3);
    if (tm == 1) setTool (Bell);
    else if (tm == 2 && board.tool == Bell) setTool (LowShelf);
    else setTool (board.tool);
    resized();
    ++qCount;
    result.setText ({}, juce::dontSendNotification);
    resultView.shown = false; resultView.note = {}; resultView.repaint();
    view.setCurves (false, {}, false, {});
    setListen (autoEqBtn.getToggleState() ? Listen::Task : (listenState == Listen::Answer ? Listen::Task : listenState));
    updateUi();
}

void MainComponent::setTool (int t)
{
    board.tool = t;
    toolBell.setToggleState (t == Bell, juce::dontSendNotification);
    toolLS.setToggleState (t == LowShelf, juce::dontSendNotification);
    toolHS.setToggleState (t == HighShelf, juce::dontSendNotification);
}

void MainComponent::setListen (Listen l)
{
    if (l == Listen::Answer && ! checked) return;
    listenState = l;
    engine.listen = (int) l;
    cleanBtn.setToggleState (l == Listen::Clean, juce::dontSendNotification);
    taskBtn.setToggleState (l == Listen::Task, juce::dontSendNotification);
    answerBtn.setToggleState (l == Listen::Answer, juce::dontSendNotification);
}

void MainComponent::checkAnswer()
{
    if (checked || board.selectedCount() != corrCount()) return;
    std::vector<EqMove> ans;
    for (size_t i = 0; i < board.freqs.size(); ++i)
        if (board.sel[i] != 0) ans.push_back ({ board.freqs[i], board.sel[i] * currentGain(), currentQ(), board.selType[i] });
    engine.setAnswer (ans);

    std::vector<int> per;
    const int pts = scoreMulti (taskMoves, ans, &per);
    checked = true;
    board.locked = true;
    ++answeredCount;
    ptsSum += pts;
    bool allExact = true;
    for (size_t m = 0; m < taskMoves.size(); ++m)
    {
        for (size_t i = 0; i < board.freqs.size(); ++i)
            if (board.freqs[i] == taskMoves[m].freq) { board.truth[i] = taskMoves[m].gainDb > 0 ? 1 : -1; board.truthType[i] = taskMoves[m].type; board.pts[i] = per[m]; }
        auto& pf = perFreq[(int) std::round (taskMoves[m].freq * 10)];
        pf.first++;
        if (per[m] == 100) pf.second++; else allExact = false;
    }
    board.repaint();
    if (allExact) { ++exact; ++streak; bestStreak = juce::jmax (bestStreak, streak); }
    else streak = 0;

    auto describe = [] (const std::vector<EqMove>& mv)
    {
        auto sorted = mv;
        std::sort (sorted.begin(), sorted.end(), [] (auto& a, auto& b) { return a.freq < b.freq; });
        juce::String out;
        for (auto& m : sorted)
            out << (out.isEmpty() ? "" : "     ") << (m.type == LowShelf ? "LS " : m.type == HighShelf ? "HS " : "") << hzName (m.freq) << " " << (m.gainDb > 0 ? "+" : T ("−")) << juce::String ((int) std::abs (m.gainDb)) << " dB";
        return out;
    };
    juce::String corr = describe (taskMoves);
    resultView.shown = true;
    resultView.taskTxt = corr;
    resultView.ansTxt = describe (ans);
    resultView.pts = pts;
    resultView.perfect = allExact;
    resultView.repaint();
    if (allExact)
    {
        result.setColour (juce::Label::textColourId, col::good);
        result.setText (T ("Bezbłędnie!  ") + corr + T ("   ·   100 pkt"), juce::dontSendNotification);
    }
    else
    {
        result.setColour (juce::Label::textColourId, pts >= 50 ? col::task : col::bad);
        result.setText (T ("Było: ") + corr + T ("   ·   ") + juce::String (pts) + " pkt", juce::dontSendNotification);
    }
    view.setCurves (true, taskMoves, true, ans);
    updateUi();
}

void MainComponent::updateUi()
{
    const int k = corrCount();
    checkBtn.setEnabled (! checked && board.selectedCount() == k);
    answerBtn.setEnabled (checked);

    const int dm = dirBox.getSelectedId();
    juce::String dirTxt = dm == 1 ? T ("podbite") : dm == 2 ? T ("wycięte") : T ("zmienione");
    juce::String q = T ("Pytanie ") + juce::String (qCount) + ":  ";
    if (k == 1) q << T ("które pasmo jest ") << dirTxt << "?";
    else if (k < 5) q << T ("które ") << k << T (" pasma są ") << dirTxt << "?";
    else q << T ("które ") << k << T (" pasm jest ") << dirTxt << "?";
    if (! checked && k > 1) q << T ("   (wybrane ") << board.selectedCount() << " / " << k << ")";
    question.setText (q, juce::dontSendNotification);

    stats.answered = answeredCount;
    stats.avg = answeredCount ? ptsSum / answeredCount : 0;
    stats.exact = exact; stats.streak = streak; stats.best = bestStreak;
    std::vector<std::pair<float, juce::String>> weak;
    for (auto& [f, v] : perFreq)
        if (v.first >= 2 && v.second < v.first)
            weak.push_back ({ (float) v.second / v.first, hzName (f / 10.0f) + "   " + juce::String (v.second) + "/" + juce::String (v.first) });
    std::sort (weak.begin(), weak.end(), [] (auto& a, auto& b) { return a.first < b.first; });
    stats.weak.clear();
    for (size_t i = 0; i < std::min<size_t> (3, weak.size()); ++i) stats.weak.add (weak[i].second);
    stats.repaint();
}

bool MainComponent::keyPressed (const juce::KeyPress& kp)
{
    const int c = kp.getKeyCode();
    if (c == juce::KeyPress::spaceKey) { setListen (listenState == Listen::Clean ? Listen::Task : Listen::Clean); return true; }
    if (c == juce::KeyPress::returnKey) { if (checked) newQuestion(); else checkAnswer(); return true; }
    const auto ch = juce::CharacterFunctions::toLowerCase (kp.getTextCharacter());
    if (ch == 'n') { newQuestion(); return true; }
    if (ch == 'm') { setListen (Listen::Answer); return true; }
    if (ch == 'c') { setListen (Listen::Clean); return true; }
    if (ch == 'e') { setListen (Listen::Task); return true; }
    if (typeMode() >= 2)
    {
        if (ch == 'b' && typeMode() == 3) { setTool (Bell); return true; }
        if (ch == 'l') { setTool (LowShelf); return true; }
        if (ch == 'h') { setTool (HighShelf); return true; }
    }
    return false;
}

void MainComponent::showAudioSettings()
{
    auto* sel = new juce::AudioDeviceSelectorComponent (deviceManager, 1, 2, 1, 2, false, false, true, false);
    sel->setSize (520, 380);
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (sel);
    o.dialogTitle = T ("Audio: wejście = BlackHole, wyjście = słuchawki / głośniki");
    o.dialogBackgroundColour = col::panel;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    auto r = getLocalBounds();
    auto header = r.removeFromTop (78);
    g.setColour (col::panel);
    g.fillRect (header);
    g.setColour (col::edge);
    g.drawHorizontalLine (header.getBottom() - 1, 0, (float) getWidth());

    // level pill
    auto lv = levelDown.getBounds().getUnion (levelUp.getBounds()).toFloat().expanded (8, 6);
    g.setColour (col::panel2);
    g.fillRoundedRectangle (lv, 4.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (lv, 4.0f, 1.0f);

    auto side = r.removeFromLeft (300).reduced (14, 14).toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (side, 4.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (side.reduced (0.5f), 4.0f, 1.0f);
}

void MainComponent::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (78).reduced (20, 12);
    logo.setBounds (header.removeFromLeft (250));
    header.removeFromLeft (30);

    auto lv = header.removeFromLeft (230);
    auto lvBox = lv.withSizeKeepingCentre (lv.getWidth(), 46);
    levelDown.setBounds (lvBox.removeFromLeft (36).withSizeKeepingCentre (32, 32).translated (8, 0));
    levelUp.setBounds (lvBox.removeFromRight (36).withSizeKeepingCentre (32, 32).translated (-8, 0));
    levelLbl.setBounds (lvBox.removeFromTop (12));
    levelVal.setBounds (lvBox);
    header.removeFromLeft (10);
    levelInfo.setBounds (header.removeFromLeft (220));

    outGain.setBounds (header.removeFromRight (190).withSizeKeepingCentre (190, 24));
    outLbl.setBounds (header.removeFromRight (34).withSizeKeepingCentre (34, 20));
    header.removeFromRight (14);
    auto mtr = header.removeFromRight (80);
    inMeter.setBounds (mtr.withSizeKeepingCentre (80, 7));
    inLbl.setBounds (header.removeFromRight (24).withSizeKeepingCentre (24, 20));

    auto side = r.removeFromLeft (300).reduced (14, 14).reduced (16, 14);
    srcHdr.setBounds (side.removeFromTop (18));
    side.removeFromTop (6);
    auto srow = side.removeFromTop (30);
    audioBtn.setBounds (srow.removeFromRight (70));
    srow.removeFromRight (6);
    sourceBox.setBounds (srow);
    side.removeFromTop (18);
    setHdr.setBounds (side.removeFromTop (18));
    auto row = [&] (juce::Label& l, juce::Component& c)
    {
        side.removeFromTop (6);
        l.setBounds (side.removeFromTop (20));
        c.setBounds (side.removeFromTop (30));
    };
    row (bandsLbl, bandsBox); row (corrLbl, corrBox); row (typeLbl, typeBox); row (gainLbl, gainBox); row (dirLbl, dirBox); row (qLbl, qBox);
    side.removeFromTop (12);
    matchBtn.setBounds (side.removeFromTop (28));
    autoEqBtn.setBounds (side.removeFromTop (28));
    side.removeFromTop (16);
    statHdr.setBounds (side.removeFromTop (18));
    side.removeFromTop (4);
    stats.setBounds (side);

    auto m = r.reduced (16, 14);
    auto ab = m.removeFromTop (60);
    const int bw = (ab.getWidth() - 28) / 3;
    const int x0 = ab.getX(), x1 = x0 + bw + 14, x2 = x1 + bw + 14;
    cleanBtn.setBounds (x0, ab.getY(), bw, ab.getHeight());
    taskBtn.setBounds (x1, ab.getY(), bw, ab.getHeight());
    checkBtn.setBounds (x2, ab.getY(), ab.getRight() - x2, ab.getHeight());
    hint.setBounds (m.removeFromTop (26));
    m.removeFromTop (4);
    auto qrow = m.removeFromTop (42);
    question.setBounds (x0, qrow.getY(), bw, qrow.getHeight());
    answerBtn.setBounds (x1, qrow.getY(), bw, qrow.getHeight());
    nextBtn.setBounds (x2, qrow.getY(), ab.getRight() - x2, qrow.getHeight());
    if (toolLS.isVisible())
    {
    m.removeFromTop (6);
    auto trow = m.removeFromTop (30);
    toolLbl.setBounds (trow.removeFromLeft (150));
    toolBell.setBounds (trow.removeFromLeft (110)); trow.removeFromLeft (6);
    toolLS.setBounds (trow.removeFromLeft (120)); trow.removeFromLeft (6);
    toolHS.setBounds (trow.removeFromLeft (120));
    }
    m.removeFromTop (8);
    board.setBounds (m.removeFromTop (juce::jlimit (130, 200, m.getHeight() / 2 - 20)));
    m.removeFromTop (6);
    resultView.setBounds (m.removeFromTop (78));
    m.removeFromTop (8);
    view.setBounds (m);
}
} // namespace sl
