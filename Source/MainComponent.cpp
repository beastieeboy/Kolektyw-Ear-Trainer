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
static juce::Typeface::Ptr uiFace (bool bold)
{
    static juce::Typeface::Ptr reg = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiCondensedMedium_ttf, BinaryData::BarlowSemiCondensedMedium_ttfSize);
    static juce::Typeface::Ptr bld = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiCondensedSemiBold_ttf, BinaryData::BarlowSemiCondensedSemiBold_ttfSize);
    return bold ? bld : reg;
}

juce::Typeface::Ptr Look::getTypefaceForFont (const juce::Font& f)
{
    return uiFace (f.isBold());
}

Look::Look()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::PopupMenu::backgroundColourId, col::card);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::ink);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, col::card);
    setColour (juce::TextButton::buttonOnColourId, col::ink);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::AlertWindow::backgroundColourId, col::card);
    setColour (juce::ComboBox::backgroundColourId, col::card);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::outlineColourId, col::edge);
    setColour (juce::ListBox::backgroundColourId, col::card);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool solid = (bool) b.getProperties().getWithDefault ("solid", false);
    const bool dark = (bool) b.getProperties().getWithDefault ("dark", false);
    const float rad = (float) b.getProperties().getWithDefault ("radius", 5.0f);
    juce::Colour c = solid ? base : dark ? col::side2 : col::card;
    if (b.getToggleState()) c = b.findColour (juce::TextButton::buttonOnColourId);
    if (! b.isEnabled()) c = solid ? col::grid : c.withMultipliedAlpha (0.6f);
    if (down) c = c.darker (0.12f); else if (over && b.isEnabled()) c = solid ? c.brighter (0.08f) : c.darker (0.03f);
    if (solid && b.isEnabled())
    {
        g.setColour (base.withAlpha (0.22f));
        g.fillRoundedRectangle (r.translated (0, 2.0f), rad);
    }
    g.setColour (c);
    g.fillRoundedRectangle (r, rad);
    if (! solid && ! b.getToggleState())
    {
        g.setColour (dark ? col::sideEdge : col::edge);
        g.drawRoundedRectangle (r, rad, 1.0f);
    }
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool solid = (bool) b.getProperties().getWithDefault ("solid", false);
    const bool dark = (bool) b.getProperties().getWithDefault ("dark", false);
    juce::Colour tc = solid || b.getToggleState() ? juce::Colours::white : dark ? col::sideText : b.findColour (juce::TextButton::textColourOffId);
    if (! b.isEnabled()) tc = solid ? col::muted : col::dim;
    g.setColour (tc);
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (8, 2), juce::Justification::centred, 2);
}

juce::Font Look::getTextButtonFont (juce::TextButton& b, int h)
{
    const float sz = (float) b.getProperties().getWithDefault ("fontSize", juce::jmin (14.0f, h * 0.45f));
    return juce::Font (juce::FontOptions (sz, juce::Font::bold));
}

void Look::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto sw = r.removeFromLeft (44.0f).withSizeKeepingCentre (38.0f, 22.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::clean : col::gridStrong.brighter (over ? 0.05f : 0.15f));
    g.fillRoundedRectangle (sw, 11.0f);
    const float kx = on ? sw.getRight() - 20.0f : sw.getX() + 2.0f;
    g.setColour (juce::Colours::black.withAlpha (0.12f));
    g.fillEllipse (kx, sw.getY() + 3.0f, 18.0f, 18.0f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (kx, sw.getY() + 2.0f, 18.0f, 18.0f);
    r.removeFromLeft (8.0f);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (15.5f));
    g.drawText (b.getButtonText(), r, juce::Justification::centredLeft);
}

void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    auto track = juce::Rectangle<float> ((float) x, y + h * 0.5f - 2.0f, (float) w, 4.0f);
    g.setColour (col::grid.darker (0.06f));
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (col::ink);
    g.fillRoundedRectangle (track.withRight (pos), 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.15f));
    g.fillEllipse (pos - 7.5f, track.getCentreY() - 6.5f, 15.0f, 15.0f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (pos - 7.5f, track.getCentreY() - 7.5f, 15.0f, 15.0f);
    g.setColour (col::gridStrong);
    g.drawEllipse (pos - 7.5f, track.getCentreY() - 7.5f, 15.0f, 15.0f, 1.0f);
}

// ---------------- ChoiceGrid ----------------
int ChoiceGrid::rowsNeeded() const
{
    const int n = (int) opts.size();
    const int c = cols > 0 ? cols : juce::jmax (1, n);
    return (n + c - 1) / c;
}

juce::Rectangle<float> ChoiceGrid::cell (int i) const
{
    const int n = (int) opts.size();
    const int c = cols > 0 ? cols : juce::jmax (1, n);
    const int rows = rowsNeeded();
    const float gap = 6.0f;
    auto r = getLocalBounds().toFloat();
    const float w = (r.getWidth() - gap * (c - 1)) / c;
    const float h = (r.getHeight() - gap * (rows - 1)) / rows;
    return { r.getX() + (i % c) * (w + gap), r.getY() + (i / c) * (h + gap), w, h };
}

int ChoiceGrid::hit (juce::Point<float> p) const
{
    for (int i = 0; i < (int) opts.size(); ++i) if (cell (i).contains (p)) return i;
    return -1;
}

void ChoiceGrid::setSelected (int id, bool notify)
{
    if (selected == id) return;
    selected = id;
    repaint();
    if (notify && onChange) onChange (id);
}

void ChoiceGrid::mouseDown (const juce::MouseEvent& e)
{
    const int i = hit (e.position);
    if (i >= 0 && isEnabled()) setSelected (opts[(size_t) i].id, true);
}

void ChoiceGrid::paint (juce::Graphics& g)
{
    for (int i = 0; i < (int) opts.size(); ++i)
    {
        auto c = cell (i);
        const bool on = opts[(size_t) i].id == selected;
        if (on)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (c, 5.0f);
        }
        else
        {
            g.setColour (hover == i ? col::grid : col::card2);
            g.fillRoundedRectangle (c, 5.0f);
            g.setColour (hover == i ? col::gridStrong : col::edge);
            g.drawRoundedRectangle (c.reduced (0.5f), 5.0f, 1.0f);
        }
        g.setColour (on ? (accent.getPerceivedBrightness() > 0.55f ? col::bg : juce::Colours::white) : col::text);
        g.setFont (juce::FontOptions (fontSize, juce::Font::bold));
        g.drawFittedText (opts[(size_t) i].label, c.reduced (4, 2).toNearestInt(), juce::Justification::centred, 2, 0.8f);
    }
}

// ---------------- SideNav ----------------
void SideNav::paint (juce::Graphics& g)
{
    for (int i = 0; i < (int) items.size(); ++i)
    {
        auto r = juce::Rectangle<float> (0, i * itemH, (float) getWidth(), itemH).reduced (10, 4);
        const bool on = i == active;
        if (on || hover == i)
        {
            g.setColour (on ? col::side2 : col::side2.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 6.0f);
        }
        if (on)
        {
            g.setColour (col::red);
            g.fillRoundedRectangle (r.withWidth (3.0f).reduced (0, 12), 1.5f);
        }
        auto num = r.removeFromLeft (52).withSizeKeepingCentre (30, 30);
        g.setColour (on ? col::red : col::sideEdge);
        g.fillEllipse (num);
        g.setColour (on ? juce::Colours::white : col::sideText);
        g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
        g.drawText (juce::String (i + 1), num, juce::Justification::centred);
        auto t = r.reduced (0, 11);
        g.setColour (on ? juce::Colours::white : col::sideText);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText (items[(size_t) i].title, t.removeFromTop (t.getHeight() * 0.55f), juce::Justification::bottomLeft);
        g.setColour (col::sideMuted);
        g.setFont (juce::FontOptions (13.5f));
        g.drawText (items[(size_t) i].sub, t, juce::Justification::topLeft);
    }
}

void SideNav::mouseDown (const juce::MouseEvent& e)
{
    const int i = (int) (e.position.y / itemH);
    if (i >= 0 && i < (int) items.size() && onPick) onPick (i);
}

// ---------------- InfoBar ----------------
void InfoBar::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0, 14);
    auto cellF = [&] (float w, const juce::String& label, const juce::String& value, const juce::String& sub, juce::Colour vc)
    {
        auto c = r.removeFromLeft (w);
        g.setColour (col::sideMuted);
        g.setFont (juce::FontOptions (14.5f));
        g.drawText (label, c.removeFromTop (17), juce::Justification::left);
        g.setColour (vc);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        auto vr = c.removeFromTop (28);
        g.drawText (value, vr, juce::Justification::left);
        if (sub.isNotEmpty())
        {
            const float vw = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)), value);
            g.setColour (col::sideMuted);
            g.setFont (juce::FontOptions (15.5f));
            g.drawText (sub, vr.withTrimmedLeft (vw + 8), juce::Justification::left);
        }
    };
    cellF (300, T ("Ćwiczenie"), exercise, exerciseSub, col::sideText);
    cellF (120, T ("Wynik ogólny"), total, {}, col::gold);
    cellF (100, T ("Odpowiedzi"), quizzes, {}, col::sideText);
}

// ---------------- ListenBox ----------------
juce::Rectangle<float> ListenBox::seg (int i) const
{
    auto r = getLocalBounds().toFloat().reduced (16, 12);
    r.removeFromTop (30);
    auto top = r.removeFromTop (r.getHeight() * 0.58f);
    r.removeFromTop (8);
    const float w = (top.getWidth() - 8) * 0.5f;
    if (i == 0) return top.withWidth (w);
    if (i == 1) return top.withTrimmedLeft (w + 8);
    return r.withTrimmedLeft (w + 8);
}

void ListenBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::card);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    const juce::Colour cs[] = { col::clean, col::task, col::answer };
    const char* names[] = { "Czysty", "EQ", "Moja odpowiedź" };
    const int st = (int) state;
    auto head = r.reduced (16, 12).removeFromTop (24);
    g.setColour (col::muted);
    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    g.setFont (juce::FontOptions (15.5f));
    g.drawText (T ("Słuchasz"), head.removeFromLeft (66), juce::Justification::centredLeft);
    g.setColour (cs[st]);
    g.fillEllipse (head.removeFromLeft (12).withSizeKeepingCentre (9, 9));
    head.removeFromLeft (6);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText (T (names[st]), head, juce::Justification::centredLeft);

    for (int i = 0; i < 3; ++i)
    {
        auto s = seg (i);
        const bool on = i == st;
        const bool en = i < 2 || answerEnabled;
        g.setColour (on ? cs[i] : col::card2);
        g.fillRoundedRectangle (s, 6.0f);
        if (! on)
        {
            g.setColour (en ? cs[i].withAlpha (0.55f) : col::edge);
            g.drawRoundedRectangle (s.reduced (0.75f), 6.0f, 1.5f);
        }
        g.setColour (on ? col::bg : en ? cs[i] : col::dim);
        g.setFont (juce::FontOptions (i < 2 ? 22.0f : 14.0f, juce::Font::bold));
        g.drawText (T (names[i]), s, juce::Justification::centred);
    }
    auto tip = seg (2).withX (seg (0).getX()).withWidth (seg (0).getWidth());
    g.setColour (col::muted);
    g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText (T ("Spacja: czysty ⇄ EQ\nM: moja odpowiedź"), tip.toNearestInt(), juce::Justification::centred, 2);
}

void ListenBox::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 3; ++i)
        if (seg (i).contains (e.position) && onPick) { onPick ((Listen) i); return; }
}

// ---------------- Card ----------------
void Card::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.035f));
    g.fillRoundedRectangle (r.translated (0, 2), 8.0f);
    g.setColour (col::card);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
    if (title.isNotEmpty())
    {
        auto t = r.reduced (20, 14).removeFromTop (20);
        g.setColour (col::text);
        g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
        g.drawText (title, t, juce::Justification::left);
        if (sub.isNotEmpty())
        {
            g.setColour (col::muted);
            g.setFont (juce::FontOptions (14.0f));
            g.drawText (sub, t, juce::Justification::right);
        }
    }
}

// ---------------- ResponseView ----------------
static float xForFreq (double f, float w) { return w * (float) (std::log (f / 20.0) / std::log (1000.0)); }

void ResponseView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::card);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
    auto head = r.reduced (16, 10).removeFromTop (20);
    g.setColour (col::muted);
    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    g.drawText (T ("Charakterystyka"), head, juce::Justification::left);
    if (score >= 0)
    {
        auto tag = head.removeFromRight (104).withSizeKeepingCentre (104, 24);
        const auto c = score == 100 ? col::good : score >= 50 ? col::task : col::bad;
        g.setColour (c);
        g.fillRoundedRectangle (tag, 12.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
        g.drawText (T ("Wynik: ") + juce::String (score), tag, juce::Justification::centred);
    }
    auto a = r.reduced (34.0f, 0).withTrimmedTop (38.0f).withTrimmedBottom (22.0f);
    const float range = 12.5f;
    auto yFor = [&] (double db) { return a.getCentreY() - (float) juce::jlimit (-range, range, (float) db) / range * a.getHeight() * 0.5f; };

    g.setFont (juce::FontOptions (12.0f));
    for (float f : { 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
    {
        const float x = a.getX() + xForFreq (f, a.getWidth());
        g.setColour (col::grid);
        g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        g.setColour (col::muted);
        g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x - 20, (int) a.getBottom() + 3, 40, 14, juce::Justification::centred);
    }
    for (int db : { -12, -6, 0, 6, 12 })
    {
        g.setColour (db == 0 ? col::gridStrong : col::grid);
        g.drawHorizontalLine ((int) yFor (db), a.getX(), a.getRight());
        g.setColour (col::muted);
        g.drawText ((db > 0 ? "+" : "") + juce::String (db), (int) a.getX() - 32, (int) yFor (db) - 7, 26, 14, juce::Justification::right);
    }
    for (float f : marks)
    {
        const float x = a.getX() + xForFreq (f, a.getWidth());
        g.setColour (col::dim);
        g.fillEllipse (x - 2.0f, yFor (0) - 2.0f, 4, 4);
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
        g.setColour (c.withAlpha (0.14f));
        g.fillPath (fill);
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    if (sa) curve (am, col::answer);
    if (st) curve (tm, col::task);

    if (sa || st)
    {
        auto leg = juce::Rectangle<float> (a.getX() + 6, a.getY() + 2, 260, 14);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.setColour (col::task);   g.fillRoundedRectangle (leg.removeFromLeft (14).withSizeKeepingCentre (14, 4), 2.0f);
        g.drawText (T (" EQ"), leg.removeFromLeft (40), juce::Justification::left);
        g.setColour (col::answer); g.fillRoundedRectangle (leg.removeFromLeft (14).withSizeKeepingCentre (14, 4), 2.0f);
        g.drawText (T (" moja odpowiedź"), leg, juce::Justification::left);
    }
    else
    {
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (T ("Krzywe pojawią się po sprawdzeniu"), a.withTrimmedBottom (a.getHeight() * 0.5f).toNearestInt(), juce::Justification::centred);
    }
}

// ---------------- BandBoard ----------------
static constexpr float kGutter = 58.0f, kChipTop = 18.0f, kChipH = 36.0f, kStripTop = 70.0f, kLabelH = 28.0f;

juce::Rectangle<float> BandBoard::column (int i) const
{
    const int n = (int) freqs.size();
    if (n == 0) return {};
    auto r = getLocalBounds().toFloat().reduced (14, 12).withTrimmedLeft (kGutter);
    const float gap = n > 20 ? 3.0f : n > 10 ? 6.0f : 10.0f;
    float w = (r.getWidth() - gap * (n - 1)) / n;
    float x0 = r.getX();
    if (w > 130.0f) { w = 130.0f; const float gw = 16.0f; x0 = r.getCentreX() - (n * w + (n - 1) * gw) * 0.5f; return { x0 + i * (w + gw), r.getY(), w, r.getHeight() }; }
    return { x0 + i * (w + gap), r.getY(), w, r.getHeight() };
}

juce::Rectangle<float> BandBoard::chip (int i) const
{
    auto c = column (i);
    return { c.getX(), c.getY() + kChipTop, c.getWidth(), kChipH };
}

juce::Rectangle<float> BandBoard::strip (int i) const
{
    auto c = column (i);
    return c.withTrimmedTop (kStripTop).withTrimmedBottom (kLabelH);
}

float BandBoard::knobY (int i, int dir) const
{
    auto s = strip (i);
    if (dir == 0) return s.getCentreY();
    const float span = s.getHeight() * 0.5f - 20.0f;
    const float frac = juce::jlimit (0.35f, 1.0f, gainDb / 9.0f);
    return s.getCentreY() - dir * span * frac;
}

int BandBoard::hitIndex (juce::Point<float> p) const
{
    for (int i = 0; i < (int) freqs.size(); ++i)
        if (column (i).expanded (2, 0).contains (p)) return i;
    return -1;
}

void BandBoard::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitIndex (e.position);
    int d = 0;
    if (h >= 0) d = e.position.y < strip (h).getCentreY() ? 1 : -1;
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
        if (selectedCount() >= maxSel)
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
    toggle (i, e.position.y < strip (i).getCentreY() ? 1 : -1);
}

static juce::String moveTag (int type, int dir, float gain, bool withGain = true)
{
    juce::String s = type == LowShelf ? "LS " : type == HighShelf ? "HS " : "";
    if (withGain) s << (dir > 0 ? "+" : T ("−")) << juce::String ((int) gain);
    return s.trim();
}

void BandBoard::paint (juce::Graphics& g)
{
    auto all = getLocalBounds().toFloat();
    g.setColour (col::card);
    g.fillRoundedRectangle (all, 8.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (all.reduced (0.5f), 8.0f, 1.0f);

    const int n = (int) freqs.size();
    if (n == 0) return;

    // gutter: row captions + scale
    {
        auto c0 = column (0);
        auto gut = juce::Rectangle<float> (all.getX() + 12, c0.getY(), kGutter - 14, c0.getHeight());
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.setColour (col::task);
        g.drawText ("EQ", gut.withY (c0.getY() + kChipTop).withHeight (kChipH), juce::Justification::centredLeft);
        auto s0 = strip (0);
        g.setColour (col::answer);
        g.drawText ("TY", gut.withY (s0.getY()).withHeight (16), juce::Justification::centredLeft);
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (12.5f));
        const juce::String gtxt = juce::String ((int) gainDb);
        g.drawText ("+" + gtxt, gut.withY (knobY (0, 1) - 8).withHeight (16), juce::Justification::centredRight);
        g.drawText ("0", gut.withY (knobY (0, 0) - 8).withHeight (16), juce::Justification::centredRight);
        g.drawText (T ("−") + gtxt, gut.withY (knobY (0, -1) - 8).withHeight (16), juce::Justification::centredRight);
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText ("boost", gut.withY (s0.getY() + 18).withHeight (14), juce::Justification::centredLeft);
        g.drawText ("cut", gut.withY (s0.getBottom() - 16).withHeight (14), juce::Justification::centredLeft);
    }

    for (int i = 0; i < n; ++i)
    {
        auto col_ = column (i);
        auto s = strip (i);
        const int sv = sel[(size_t) i], tr = truth[(size_t) i];
        const bool hov = hover == i && ! locked;
        const bool hit = tr != 0 && sv == tr && selType[(size_t) i] == truthType[(size_t) i];

        // strip body
        g.setColour (hit ? col::good.withAlpha (0.06f) : sv != 0 ? col::answer.withAlpha (0.05f) : col::card2);
        g.fillRoundedRectangle (s, 6.0f);
        if (hov)
        {
            const bool up = dirMode == 1 || (dirMode == 3 && hoverDir > 0);
            auto half = up ? s.withHeight (s.getHeight() * 0.5f) : s.withTrimmedTop (s.getHeight() * 0.5f);
            g.setColour (col::answer.withAlpha (0.10f));
            g.fillRoundedRectangle (half, 6.0f);
        }
        g.setColour (hit ? col::good.withAlpha (0.6f) : sv != 0 ? col::answer.withAlpha (0.5f) : tr != 0 ? col::task.withAlpha (0.6f) : col::edge);
        g.drawRoundedRectangle (s.reduced (0.5f), 6.0f, sv != 0 || tr != 0 ? 1.4f : 1.0f);

        // centre line + level ticks
        const float cx = s.getCentreX();
        const float barW = juce::jlimit (6.0f, 34.0f, s.getWidth() * 0.42f);
        g.setColour (col::gridStrong);
        g.drawHorizontalLine ((int) s.getCentreY(), s.getX() + 3, s.getRight() - 3);
        for (int d : { 1, -1 })
        {
            g.setColour (col::grid.brighter (0.15f));
            g.drawHorizontalLine ((int) knobY (i, d), cx - barW * 0.5f - 3, cx + barW * 0.5f + 3);
        }

        auto bar = [&] (int dir)
        {
            const float y = knobY (i, dir), yc = s.getCentreY();
            return juce::Rectangle<float> (cx - barW * 0.5f, juce::jmin (y, yc), barW, std::abs (y - yc));
        };
        if (sv != 0)
        {
            auto br = bar (sv);
            const auto c = hit ? col::good : col::answer;
            g.setGradientFill (juce::ColourGradient (c, cx, knobY (i, sv), c.withAlpha (0.55f), cx, s.getCentreY(), false));
            g.fillRoundedRectangle (br, 3.0f);
            if (selType[(size_t) i] != Bell && barW >= 14)
            {
                g.setColour (c.brighter (0.4f));
                g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
                g.drawText (selType[(size_t) i] == LowShelf ? "LS" : "HS", br.withSizeKeepingCentre (barW + 20, 14).withCentre ({ cx, sv > 0 ? br.getY() - 10 : br.getBottom() + 10 }), juce::Justification::centred);
            }
        }
        if (tr != 0 && ! hit)
        {
            g.setColour (col::task);
            g.drawRoundedRectangle (bar (tr).expanded (2.0f), 4.0f, 2.0f);
        }
        if (! locked && sv == 0)
        {
            for (int d : { 1, -1 })
            {
                if ((dirMode == 1 && d < 0) || (dirMode == 2 && d > 0)) continue;
                const bool lit = hov && (dirMode != 3 || hoverDir == d);
                const float ty = (knobY (i, d) + s.getCentreY()) * 0.5f, aw = juce::jmin (12.0f, barW);
                juce::Path p;
                p.addTriangle (cx - aw * 0.5f, ty + d * aw * 0.3f, cx + aw * 0.5f, ty + d * aw * 0.3f, cx, ty - d * aw * 0.4f);
                g.setColour (lit ? col::answer : col::dim);
                g.fillPath (p);
            }
        }

        // solution chip
        auto ch = chip (i).reduced (n > 20 ? 0.0f : 2.0f, 0);
        if (tr != 0)
        {
            g.setColour (hit ? col::good : col::task);
            g.fillRoundedRectangle (ch, 6.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (n > 20 ? 10.0f : n > 12 ? 12.0f : 15.0f, juce::Font::bold));
            g.drawFittedText (moveTag (truthType[(size_t) i], tr, gainDb), ch.reduced (2, 0).toNearestInt(), juce::Justification::centred, 2, 0.7f);
            const int p = pts[(size_t) i];
            if (p >= 0)
            {
                g.setColour (p == 100 ? col::good : p >= 50 ? col::task.darker (0.1f) : col::bad);
                g.setFont (juce::FontOptions (n > 20 ? 10.5f : 13.0f, juce::Font::bold));
                g.drawText (juce::String (p), col_.withHeight (kChipTop - 2), juce::Justification::centredBottom);
            }
        }
        else if (! locked)
        {
            g.setColour (col::edge);
            g.drawRoundedRectangle (ch.reduced (0.5f), 6.0f, 1.0f);
            g.setColour (col::dim);
            g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
            g.drawText ("?", ch, juce::Justification::centred);
        }

        // frequency label
        const float fsz = n > 24 ? 10.0f : n > 14 ? 12.0f : 15.0f;
        g.setFont (juce::FontOptions (fsz, juce::Font::bold));
        g.setColour (hit ? col::good : tr != 0 ? col::task.darker (0.1f) : sv != 0 ? col::answer : col::text);
        g.drawFittedText (freqName (freqs[(size_t) i]), col_.withTop (s.getBottom() + 4).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }

    // connectors: solution chip -> the answer it was paired with
    for (int i = 0; i < n; ++i)
    {
        const int j = pairCol[(size_t) i];
        if (truth[(size_t) i] == 0 || j < 0 || j == i || sel[(size_t) j] == 0) continue;
        auto a = chip (i);
        juce::Point<float> p0 (a.getCentreX(), a.getBottom()), p1 (strip (j).getCentreX(), knobY (j, sel[(size_t) j]));
        juce::Path pth;
        pth.startNewSubPath (p0);
        pth.cubicTo (p0.x, p0.y + 24, p1.x, p1.y - 40, p1.x, p1.y);
        g.setColour (col::task.withAlpha (0.85f));
        float dashes[] = { 5.0f, 4.0f };
        juce::PathStrokeType stroke (2.0f);
        juce::Path dashed;
        stroke.createDashedStroke (dashed, pth, dashes, 2);
        g.fillPath (dashed);
        g.fillEllipse (p0.x - 3, p0.y - 3, 6, 6);
        g.fillEllipse (p1.x - 3, p1.y - 3, 6, 6);
    }
}

// ---------------- Result ----------------
void ResultView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::card);
    g.fillRoundedRectangle (r, 8.0f);
    const auto sc = perfect ? col::good : pts >= 50 ? col::task : col::bad;
    g.setColour (shown ? sc : col::edge);
    g.drawRoundedRectangle (r.reduced (0.75f), 8.0f, shown ? 1.5f : 1.0f);
    auto a = r.reduced (18, 8);
    if (! shown)
    {
        g.setColour (col::text);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawFittedText (question, a.removeFromTop (a.getHeight() * 0.56f).toNearestInt(), juce::Justification::bottomLeft, 1, 0.7f);
        g.setColour (note.isNotEmpty() ? col::bad : col::muted);
        g.setFont (juce::FontOptions (14.5f));
        g.drawText (note.isNotEmpty() ? note : T ("Kliknij górną (boost) lub dolną (cut) połowę paska, potem Sprawdź albo Enter"), a, juce::Justification::centredLeft);
        return;
    }
    auto scr = a.removeFromRight (230);
    g.setColour (sc);
    g.setFont (juce::FontOptions (36.0f, juce::Font::bold));
    g.drawText (juce::String (pts), scr.removeFromLeft (90), juce::Justification::centredRight);
    g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
    g.drawText (perfect ? T (" pkt, bezbłędnie") : T (" pkt"), scr, juce::Justification::centredLeft);

    auto l1 = a.removeFromTop (a.getHeight() * 0.5f);
    auto tag = [&] (juce::Rectangle<float> row, const juce::String& label, const juce::String& txt, juce::Colour c)
    {
        auto lab = row.removeFromLeft (52).withSizeKeepingCentre (44, 22);
        g.setColour (c);
        g.fillRoundedRectangle (lab, 11.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (label, lab, juce::Justification::centred);
        g.setColour (col::text);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawFittedText (txt, row.reduced (8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    };
    tag (l1, "EQ", taskTxt, col::task);
    tag (a, T ("TY"), ansTxt, col::answer);
}

// ---------------- Stats / Meter ----------------
void StatsView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto row = r.removeFromTop (96.0f);
    auto cell = [&] (juce::Rectangle<float> c, const juce::String& big, const juce::String& small, juce::Colour colr)
    {
        c = c.reduced (5, 0);
        g.setColour (col::card2);
        g.fillRoundedRectangle (c, 8.0f);
        g.setColour (col::edge);
        g.drawRoundedRectangle (c.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (colr);
        g.setFont (juce::FontOptions (32.0f, juce::Font::bold));
        g.drawText (big, c.withTrimmedBottom (34), juce::Justification::centredBottom);
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (small, c.withTrimmedTop (c.getHeight() - 32), juce::Justification::centred);
    };
    const float w = row.getWidth() / 5.0f;
    cell (row.removeFromLeft (w), total >= 0 ? juce::String (total) + "%" : T ("–"), T ("wynik ogólny (ost. 50)"), col::red);
    cell (row.removeFromLeft (w), juce::String (answered), T ("odpowiedzi"), col::text);
    cell (row.removeFromLeft (w), answered ? juce::String (avg) : T ("–"), T ("śr. punktów"), col::task);
    cell (row.removeFromLeft (w), answered ? juce::String (100 * exact / juce::jmax (1, answered)) + "%" : T ("–"), T ("bezbłędne"), col::clean);
    cell (row, juce::String (streak) + " / " + juce::String (best), T ("seria / najlepsza"), col::text);

    r.removeFromTop (22);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
    g.drawText (T ("Ostatnie 50 odpowiedzi"), r.removeFromTop (20), juce::Justification::left);
    auto chart = r.removeFromTop (juce::jmin (180.0f, r.getHeight() * 0.55f)).reduced (0, 6);
    g.setColour (col::card2);
    g.fillRoundedRectangle (chart, 6.0f);
    for (int lvl : { 50, 100 })
    {
        g.setColour (col::edge);
        const float y = chart.getBottom() - chart.getHeight() * lvl / 100.0f * 0.9f;
        g.drawHorizontalLine ((int) y, chart.getX(), chart.getRight());
    }
    if (history.empty())
    {
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (14.5f));
        g.drawText (T ("Brak odpowiedzi w tej sesji"), chart, juce::Justification::centred);
    }
    else
    {
        const float bw = chart.getWidth() / 50.0f;
        for (size_t i = 0; i < history.size(); ++i)
        {
            const int p = history[i];
            const float h = juce::jmax (2.0f, chart.getHeight() * 0.9f * p / 100.0f);
            g.setColour (p == 100 ? col::good : p >= 50 ? col::task : col::bad);
            g.fillRoundedRectangle (chart.getX() + i * bw + 2, chart.getBottom() - h, bw - 4, h, 2.0f);
        }
    }
    r.removeFromTop (18);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
    g.drawText (T ("Najsłabsze pasma"), r.removeFromTop (20), juce::Justification::left);
    g.setFont (juce::FontOptions (15.5f));
    if (weak.isEmpty())
    {
        g.setColour (col::muted);
        g.drawText (T ("Pojawią się, gdy pasmo padnie co najmniej 2 razy"), r.removeFromTop (22), juce::Justification::left);
    }
    for (auto& s : weak) { g.setColour (col::bad); g.drawText (s, r.removeFromTop (22), juce::Justification::left); }
}

void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::grid);
    g.fillRoundedRectangle (r, 3.0f);
    const float db = level > 1e-6f ? 20.0f * std::log10 (level) : -100.0f;
    const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setGradientFill (juce::ColourGradient (col::clean, r.getX(), 0, col::bad, r.getRight(), 0, false));
    g.fillRoundedRectangle (r.withWidth (r.getWidth() * frac), 3.0f);
}

// ---------------- MainComponent ----------------
static void styleLabel (juce::Label& l, float size, juce::Colour c, bool bold = false)
{
    l.setFont (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain).withKerningFactor (bold ? 0.06f : 0.0f));
    l.setColour (juce::Label::textColourId, c);
}

static constexpr int kSide = 360, kInfoH = 84;

MainComponent::MainComponent (bool openAudio)
{
    setLookAndFeel (&look);
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    setWantsKeyboardFocus (true);

    juce::PropertiesFile::Options po;
    po.applicationName = "Kolektyw Ear Trainer";
    po.filenameSuffix = ".settings";
    po.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (po);

    // ---- sidebar
    addAndMakeVisible (logo);
    nav.items = { { T ("Odtwarzacz"), T ("Spotify, szum, audio") },
                  { T ("Ćwiczenie"),  T ("Poziom i filtry") },
                  { T ("Trening"),    T ("Słuchaj i zgaduj") },
                  { T ("Wyniki"),     T ("Statystyki sesji") } };
    nav.onPick = [this] (int p) { showPage (p); };
    keysLbl.setText (T ("Skróty\nSpacja   czysty ⇄ EQ\nEnter   sprawdź / dalej\nN   nowe pytanie\nM   moja odpowiedź\nB / L / H   bell, low, high shelf"), juce::dontSendNotification);
    styleLabel (keysLbl, 13.0f, col::sideMuted);
    keysLbl.setJustificationType (juce::Justification::bottomLeft);

    // ---- top bar
    addAndMakeVisible (info);
    addAndMakeVisible (inMeter);
    inLbl.setText ("IN", juce::dontSendNotification); styleLabel (inLbl, 11.5f, col::muted, true);
    addAndMakeVisible (inLbl);
    outGain.setSliderStyle (juce::Slider::LinearHorizontal);
    outGain.setRange (-30.0, 6.0, 0.5);
    outGain.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);
    outGain.setTextValueSuffix (" dB");
    outGain.setColour (juce::Slider::textBoxTextColourId, col::text);
    outGain.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentWhite);
    outGain.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentWhite);
    outGain.setColour (juce::Slider::textBoxHighlightColourId, col::answer.withAlpha (0.3f));
    outGain.setWantsKeyboardFocus (false);
    outGain.setDoubleClickReturnValue (true, 0.0);
    outGain.setTooltip (T ("Dwuklik = 0 dB"));
    outGain.onValueChange = [this] { engine.outGainDb = (float) outGain.getValue(); saveSettings(); };
    addAndMakeVisible (outGain);
    outLbl.setText (T ("Głośność"), juce::dontSendNotification); styleLabel (outLbl, 11.5f, col::muted, true);
    addAndMakeVisible (outLbl);

    // ---- page 1: player
    srcCard.title = T ("Źródło dźwięku");
    optCard.title = T ("Opcje odsłuchu");
    sourceGrid.setOptions ({ { T ("Spotify (BlackHole)"), 1 }, { T ("Szum różowy"), 2 } });
    sourceGrid.fontSize = 15.5f;
    sourceGrid.onChange = [this] (int id) { engine.source = id - 1; saveSettings(); };
    audioBtn.setButtonText (T ("Audio…"));
    audioBtn.setWantsKeyboardFocus (false);
    audioBtn.onClick = [this] { showAudioSettings(); };
    routeHelp.setText (T ("Spotify → wyjście BlackHole 2ch.  Ear Trainer: wejście = BlackHole, wyjście = słuchawki lub głośniki.\nPrzełączasz czysty sygnał i EQ, Ear Trainer gra wszystko na Twoje wyjście."), juce::dontSendNotification);
    styleLabel (routeHelp, 15.0f, col::muted);
    routeHelp.setJustificationType (juce::Justification::topLeft);
    styleLabel (deviceInfo, 14.0f, col::muted);
    matchBtn.setButtonText (T ("Wyrównaj głośność czysty / EQ"));
    matchBtn.onClick = [this] { engine.loudnessMatch = matchBtn.getToggleState(); saveSettings(); };
    autoEqBtn.setButtonText (T ("Nowe pytanie startuje od EQ"));
    autoEqBtn.onClick = [this] { saveSettings(); };
    for (auto* b : { &matchBtn, &autoEqBtn }) b->setWantsKeyboardFocus (false);
    pages[PagePlayer] = { &srcCard, &optCard, &sourceGrid, &audioBtn, &routeHelp, &deviceInfo, &matchBtn, &autoEqBtn };

    // ---- page 2: exercise designer
    levelCard.title = T ("Poziom trudności");
    designCard.title = T ("Projektant ćwiczenia");
    designCard.sub = T ("zmiana dowolnej opcji = nowe pytanie");
    styleLabel (levelVal, 33.0f, col::gold, true);
    levelVal.setJustificationType (juce::Justification::centred);
    styleLabel (levelInfo, 15.0f, col::muted);
    for (auto* b : { &levelDown, &levelUp })
    {
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", 20.0f);
        b->getProperties().set ("radius", 17.0f);
    }
    levelDown.setButtonText (T ("−")); levelUp.setButtonText ("+");
    levelDown.onClick = [this] { setLevel (level - 1); };
    levelUp.onClick = [this] { setLevel (level + 1); };
    startBtn.setButtonText (T ("Zacznij trening"));
    startBtn.getProperties().set ("solid", true);
    startBtn.getProperties().set ("fontSize", 16.0f);
    startBtn.setColour (juce::TextButton::buttonColourId, col::red);
    startBtn.setWantsKeyboardFocus (false);
    startBtn.onClick = [this] { showPage (PageTraining); };

    auto mk = [this] (juce::Label& l, const char* s) { l.setText (T (s), juce::dontSendNotification); styleLabel (l, 14.5f, col::muted); l.setBorderSize ({}); };
    mk (bandsLbl, "Pasma do wyboru (tercje)"); mk (corrLbl, "Punkty korekcji"); mk (typeLbl, "Filtry");
    mk (gainLbl, "Wielkość zmiany"); mk (dirLbl, "Kierunek"); mk (qLbl, "Szerokość (Q)");
    std::vector<ChoiceGrid::Opt> bo;
    for (int n = 1; n <= 20; ++n) bo.push_back ({ juce::String (n), n });
    bo.push_back ({ T ("31"), 31 });
    bandsGrid.setOptions (bo, 11);
    std::vector<ChoiceGrid::Opt> co;
    for (int n = 1; n <= 10; ++n) co.push_back ({ juce::String (n), n });
    corrGrid.setOptions (co);
    typeGrid.setOptions ({ { "Bell", 1 }, { T ("Półki low i high"), 2 }, { T ("Bell + półki"), 3 } });
    gainGrid.setOptions ({ { "3 dB", 3 }, { "6 dB", 6 }, { "9 dB", 9 } });
    dirGrid.setOptions ({ { T ("Tylko boost"), 1 }, { T ("Tylko cut"), 2 }, { T ("Boost i cut"), 3 } });
    qGrid.setOptions ({ { "0,5", 5 }, { "0,8", 8 }, { "1,2", 12 }, { "3", 30 }, { "10", 100 }, { T ("25"), 250 } });
    for (auto* gr : { &bandsGrid, &corrGrid, &typeGrid, &gainGrid, &dirGrid, &qGrid }) gr->fontSize = 15.0f;
    for (auto* gr : { &bandsGrid, &corrGrid, &typeGrid, &gainGrid, &dirGrid, &qGrid })
        gr->onChange = [this] (int) { rebuildBands(); saveSettings(); newQuestion(); };
    pages[PageExercise] = { &levelCard, &designCard, &levelVal, &levelInfo, &levelDown, &levelUp, &startBtn,
                            &bandsLbl, &corrLbl, &typeLbl, &gainLbl, &dirLbl, &qLbl,
                            &bandsGrid, &corrGrid, &typeGrid, &gainGrid, &dirGrid, &qGrid };

    // ---- page 3: training
    actionBtn.getProperties().set ("solid", true);
    actionBtn.getProperties().set ("fontSize", 22.0f);
    actionBtn.getProperties().set ("radius", 8.0f);
    actionBtn.setColour (juce::TextButton::buttonColourId, col::red);
    actionBtn.setWantsKeyboardFocus (false);
    actionBtn.onClick = [this] { if (checked) newQuestion(); else checkAnswer(); };
    skipBtn.setButtonText (T ("Pomiń pytanie  (N)"));
    skipBtn.getProperties().set ("fontSize", 13.0f);
    skipBtn.getProperties().set ("radius", 8.0f);
    skipBtn.setWantsKeyboardFocus (false);
    skipBtn.onClick = [this] { newQuestion(); };
    listenBox.onPick = [this] (Listen l) { setListen (l); };
    toolLbl.setText (T ("Typ filtra odpowiedzi"), juce::dontSendNotification);
    styleLabel (toolLbl, 11.5f, col::muted, true);
    toolGrid.setOptions ({ { "Bell", 1 + Bell }, { "Low shelf", 1 + LowShelf }, { "High shelf", 1 + HighShelf } });
    toolGrid.accent = col::answer;
    toolGrid.fontSize = 14.5f;
    toolGrid.onChange = [this] (int id) { setTool (id - 1); };
    hint.setText (T ("Górna połowa paska = boost, dolna = cut.  Po sprawdzeniu: pomarańczowe = EQ z zadania, niebieskie = Twoja odpowiedź, zielone = trafione."), juce::dontSendNotification);
    styleLabel (hint, 13.0f, col::muted);
    hint.setJustificationType (juce::Justification::centred);
    board.onChange = [this] { resultView.note = {}; updateUi(); };
    board.onTooMany = [this]
    {
        resultView.note = T ("Masz już ") + juce::String (corrCount()) + T (" zaznaczone. Odznacz któreś, żeby wybrać inne.");
        resultView.repaint();
    };
    pages[PageTraining] = { &actionBtn, &skipBtn, &listenBox, &view, &resultView, &toolGrid, &toolLbl, &hint, &board };

    // ---- page 4: stats
    statCard.title = T ("Wyniki sesji");
    resetStatsBtn.setButtonText (T ("Wyzeruj"));
    resetStatsBtn.setWantsKeyboardFocus (false);
    resetStatsBtn.onClick = [this]
    {
        ptsSum = exact = streak = bestStreak = answeredCount = 0;
        last50.clear(); perFreq.clear();
        updateUi();
    };
    pages[PageStats] = { &statCard, &stats, &resetStatsBtn };

    for (auto& p : pages) for (auto* c : p) addChildComponent (c);
    for (juce::Component* c : { (juce::Component*) &srcCard, (juce::Component*) &optCard, (juce::Component*) &levelCard, (juce::Component*) &designCard,
                                (juce::Component*) &statCard, (juce::Component*) &startBtn, (juce::Component*) &routeHelp, (juce::Component*) &stats, (juce::Component*) &resetStatsBtn })
        unused.push_back (c);

    // restore
    sourceGrid.setSelected (juce::jlimit (1, 2, props->getIntValue ("source", 1)));
    typeGrid.setSelected (juce::jlimit (1, 3, props->getIntValue ("types", 1)));
    gainGrid.setSelected (juce::jlimit (3, 9, props->getIntValue ("gain2", 9) / 3 * 3));
    dirGrid.setSelected (juce::jlimit (1, 3, props->getIntValue ("dir", 3)));
    {
        int q = props->getIntValue ("q2", 12);
        if (q != 5 && q != 8 && q != 12 && q != 30 && q != 100 && q != 250) q = 12;
        qGrid.setSelected (q);
    }
    matchBtn.setToggleState (props->getBoolValue ("match2", false), juce::dontSendNotification);
    autoEqBtn.setToggleState (props->getBoolValue ("autoEq", false), juce::dontSendNotification);
    outGain.setValue (props->getDoubleValue ("outGain", -6.0), juce::dontSendNotification);
    engine.source = sourceGrid.getSelected() - 1;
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

    setLevel (props->getIntValue ("level2", props->getIntValue ("level", 1) + 2));
    setSize (1280, 800);
    showPage (PageTraining);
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
    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &look) juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainComponent::showPage (int)
{
    // single window: everything visible except the unused page-only parts
    for (auto& pg : pages)
        for (auto* c : pg) c->setVisible (std::find (unused.begin(), unused.end(), c) == unused.end());
    const bool shelves = typeMode() >= 2;
    toolGrid.setVisible (shelves);
    toolLbl.setVisible (shelves);
    skipBtn.setVisible (! checked);
    resized();
    repaint();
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
        for (auto& name : outs) if (name.containsIgnoreCase ("MacBook") || name.containsIgnoreCase (T ("Głośniki")) || name.containsIgnoreCase ("Speakers")) { pick = name; break; }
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
    props->setValue ("source", sourceGrid.getSelected());
    props->setValue ("gain2", gainGrid.getSelected());
    props->setValue ("dir", dirGrid.getSelected());
    props->setValue ("q2", qGrid.getSelected());
    props->setValue ("types", typeGrid.getSelected());
    props->setValue ("match2", matchBtn.getToggleState());
    props->setValue ("autoEq", autoEqBtn.getToggleState());
    props->setValue ("outGain", outGain.getValue());
    props->setValue ("level2", level);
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
    {
        juce::String t;
        if (auto* d = deviceManager.getCurrentAudioDevice())
        {
            auto s = deviceManager.getAudioDeviceSetup();
            t << T ("Wejście: ") << (s.inputDeviceName.isEmpty() ? T ("brak") : s.inputDeviceName)
              << T ("     Wyjście: ") << (s.outputDeviceName.isEmpty() ? T ("brak") : s.outputDeviceName)
              << "     " << juce::String ((int) d->getCurrentSampleRate()) << " Hz";
        }
        else t = audioOpen ? T ("Brak urządzenia audio, kliknij Ustawienia audio") : T ("Audio wyłączone");
        if (deviceInfo.getText() != t) deviceInfo.setText (t, juce::dontSendNotification);
    }
}

int MainComponent::bandCount() const { return juce::jmax (1, bandsGrid.getSelected()); }
int MainComponent::corrCount() const { return juce::jlimit (1, juce::jmax (1, bandCount() - 1), corrGrid.getSelected()); }
float MainComponent::currentGain() const { return (float) juce::jmax (3, gainGrid.getSelected()); }
float MainComponent::currentQ() const { return juce::jmax (5, qGrid.getSelected()) / 10.0f; }

// Level L: L+2 bands from the thirds (3..20, then 31) and L correction points (max 10).
void MainComponent::setLevel (int l)
{
    level = juce::jlimit (1, 21, l);
    const int bands = level >= 21 ? 31 : level;
    bandsGrid.setSelected (bands);
    corrGrid.setSelected (juce::jmin (10, juce::jmax (1, level - 2)));
    rebuildBands();
    saveSettings();
    newQuestion();
}

void MainComponent::rebuildBands()
{
    board.setBands (spreadBands (bandCount()));
    board.dirMode = dirGrid.getSelected();
    board.maxSel = corrCount();
    board.gainDb = currentGain();
    if (corrGrid.getSelected() != corrCount()) corrGrid.setSelected (corrCount());
    view.setMarks (board.freqs);
    const int b = bandCount(), c = corrCount();
    const int guess = b == 31 ? 21 : b;
    const bool isLevel = (juce::jmin (10, juce::jmax (1, guess - 2)) == c);
    if (isLevel) level = guess;
    levelVal.setText (isLevel ? juce::String (level) : T ("–"), juce::dontSendNotification);
    const juce::String pk = c == 1 ? T (" punkt korekcji") : c < 5 ? T (" punkty korekcji") : T (" punktów korekcji");
    levelInfo.setText ((b == 1 ? T ("1 pasmo") : juce::String (b) + (b < 5 ? T (" pasma") : T (" pasm"))) + "\n" + juce::String (c) + pk + (isLevel ? juce::String() : T (", własne")), juce::dontSendNotification);
    info.exercise = isLevel ? T ("Poziom ") + juce::String (level) : T ("Własne");
    const int tm = typeMode();
    info.exerciseSub = juce::String (b) + T (" pasm, ") + juce::String (c) + T (" pkt, ±") + juce::String ((int) currentGain()) + " dB" + (tm == 2 ? T (", półki") : tm == 3 ? T (", bell i półki") : juce::String());
    info.repaint();
}

void MainComponent::newQuestion()
{
    if (bandCount() < 3)
    {
        // 1 or 2 bands: new random bands every question (2 bands: one low, one high, far apart)
        const auto all = iso31();
        std::vector<float> f;
        if (bandCount() == 1) f.push_back (all[(size_t) (6 + mt() % 24)]);
        else { f.push_back (all[(size_t) (6 + mt() % 10)]); f.push_back (all[(size_t) (20 + mt() % 10)]); }
        board.setBands (f);
        view.setMarks (board.freqs);
    }
    const auto& fs = board.freqs;
    if (fs.empty()) return;
    const int dirMode = dirGrid.getSelected();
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
    board.gainDb = currentGain();
    if (tm == 2) toolGrid.setOptions ({ { "Low shelf", 1 + LowShelf }, { "High shelf", 1 + HighShelf } });
    else toolGrid.setOptions ({ { "Bell", 1 + Bell }, { "Low shelf", 1 + LowShelf }, { "High shelf", 1 + HighShelf } });
    if (tm == 1) setTool (Bell);
    else if (tm == 2 && board.tool == Bell) setTool (LowShelf);
    else setTool (board.tool);
    showPage (page);
    ++qCount;
    resultView.shown = false; resultView.note = {}; resultView.repaint();
    view.score = -1;
    view.setCurves (false, {}, false, {});
    setListen (autoEqBtn.getToggleState() ? Listen::Task : (listenState == Listen::Answer ? Listen::Task : listenState));
    updateUi();
}

void MainComponent::setTool (int t)
{
    board.tool = t;
    toolGrid.setSelected (1 + t);
}

void MainComponent::setListen (Listen l)
{
    if (l == Listen::Answer && ! checked) return;
    listenState = l;
    engine.listen = (int) l;
    listenBox.state = l;
    listenBox.repaint();
}

void MainComponent::checkAnswer()
{
    if (checked || board.selectedCount() != corrCount()) return;
    std::vector<EqMove> ans;
    std::vector<int> ansCol;
    for (size_t i = 0; i < board.freqs.size(); ++i)
        if (board.sel[i] != 0) { ans.push_back ({ board.freqs[i], board.sel[i] * currentGain(), currentQ(), board.selType[i] }); ansCol.push_back ((int) i); }
    engine.setAnswer (ans);

    std::vector<int> per, pair;
    const int pts = scoreMulti (taskMoves, ans, &per, &pair);
    checked = true;
    board.locked = true;
    ++answeredCount;
    ptsSum += pts;
    last50.push_back (pts);
    while (last50.size() > 50) last50.pop_front();
    bool allExact = true;
    for (size_t m = 0; m < taskMoves.size(); ++m)
    {
        for (size_t i = 0; i < board.freqs.size(); ++i)
            if (board.freqs[i] == taskMoves[m].freq)
            {
                board.truth[i] = taskMoves[m].gainDb > 0 ? 1 : -1;
                board.truthType[i] = taskMoves[m].type;
                board.pts[i] = per[m];
                board.pairCol[i] = pair[m] >= 0 ? ansCol[(size_t) pair[m]] : -1;
            }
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
    resultView.shown = true;
    resultView.taskTxt = describe (taskMoves);
    resultView.ansTxt = describe (ans);
    resultView.pts = pts;
    resultView.perfect = allExact;
    resultView.repaint();
    view.score = pts;
    view.setCurves (true, taskMoves, true, ans);
    updateUi();
}

void MainComponent::updateUi()
{
    const int k = corrCount();
    actionBtn.setButtonText (checked ? T ("Następne") : T ("Sprawdź"));
    actionBtn.setEnabled (checked || board.selectedCount() == k);
    skipBtn.setVisible (! checked);
    listenBox.answerEnabled = checked;
    listenBox.repaint();

    const int dm = dirGrid.getSelected();
    juce::String dirTxt = dm == 1 ? T ("podbite") : dm == 2 ? T ("wycięte") : T ("zmienione");
    juce::String q = T ("Pytanie ") + juce::String (qCount) + ":  ";
    if (k == 1) q << T ("które pasmo jest ") << dirTxt << "?";
    else if (k < 5) q << T ("które ") << k << T (" pasma są ") << dirTxt << "?";
    else q << T ("które ") << k << T (" pasm jest ") << dirTxt << "?";
    if (! checked && k > 1) q << T ("   (wybrane ") << board.selectedCount() << " / " << k << ")";
    resultView.question = q;
    resultView.repaint();

    int tot = -1;
    if (! last50.empty()) { int s = 0; for (int x : last50) s += x; tot = s / (int) last50.size(); }
    info.total = tot >= 0 ? juce::String (tot) + "%" : T ("–");
    info.quizzes = juce::String (answeredCount);
    info.repaint();

    stats.answered = answeredCount;
    stats.avg = answeredCount ? ptsSum / answeredCount : 0;
    stats.exact = exact; stats.streak = streak; stats.best = bestStreak;
    stats.total = tot;
    stats.history.assign (last50.begin(), last50.end());
    std::vector<std::pair<float, juce::String>> weak;
    for (auto& [f, v] : perFreq)
        if (v.first >= 2 && v.second < v.first)
            weak.push_back ({ (float) v.second / v.first, hzName (f / 10.0f) + T ("   trafione ") + juce::String (v.second) + " z " + juce::String (v.first) });
    std::sort (weak.begin(), weak.end(), [] (auto& a, auto& b) { return a.first < b.first; });
    stats.weak.clear();
    for (size_t i = 0; i < std::min<size_t> (5, weak.size()); ++i) stats.weak.add (weak[i].second);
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
    o.dialogBackgroundColour = col::card;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    g.setColour (col::side);
    g.fillRect (0, 0, getWidth(), kInfoH);
    g.setColour (col::sideEdge);
    g.drawHorizontalLine (kInfoH - 1, 0, (float) getWidth());
    auto left = juce::Rectangle<int> (0, kInfoH, kSide, getHeight() - kInfoH).reduced (14).toFloat();
    g.setColour (col::card);
    g.fillRoundedRectangle (left, 8.0f);
    // level stepper pill
    auto lv = levelDown.getBounds().getUnion (levelUp.getBounds()).toFloat().expanded (5, 5);
    g.setColour (col::card2);
    g.fillRoundedRectangle (lv, lv.getHeight() * 0.5f);
}

void MainComponent::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (kInfoH).reduced (22, 0);
    logo.setBounds (top.removeFromLeft (220).withSizeKeepingCentre (220, 64));
    top.removeFromLeft (40);
    outGain.setBounds (top.removeFromRight (190).withSizeKeepingCentre (190, 24).translated (0, 8));
    outLbl.setBounds (outGain.getBounds().withHeight (16).translated (0, -20));
    top.removeFromRight (24);
    auto mtr = top.removeFromRight (90);
    inMeter.setBounds (mtr.withSizeKeepingCentre (90, 8).translated (0, 8));
    inLbl.setBounds (inMeter.getBounds().withHeight (16).translated (0, -22));
    info.setBounds (top);

    // left: exercise settings
    auto L = r.removeFromLeft (kSide).reduced (14).reduced (16, 14);
    auto lab = [&] (juce::Label& l) { l.setBounds (L.removeFromTop (18)); L.removeFromTop (4); };
    auto srow = L.removeFromTop (32);
    audioBtn.setBounds (srow.removeFromRight (74));
    srow.removeFromRight (6);
    sourceGrid.setBounds (srow);
    deviceInfo.setBounds (L.removeFromTop (22));
    L.removeFromTop (10);
    auto lrow = L.removeFromTop (42);
    auto step = lrow.removeFromLeft (150);
    levelDown.setBounds (step.removeFromLeft (34).withSizeKeepingCentre (34, 34).translated (5, 0));
    levelUp.setBounds (step.removeFromRight (34).withSizeKeepingCentre (34, 34).translated (-5, 0));
    levelVal.setBounds (step);
    lrow.removeFromLeft (14);
    levelInfo.setBounds (lrow);
    L.removeFromTop (14);
    lab (bandsLbl); bandsGrid.setBounds (L.removeFromTop (62)); L.removeFromTop (10);
    lab (corrLbl);  corrGrid.setBounds (L.removeFromTop (28)); L.removeFromTop (10);
    lab (typeLbl);  typeGrid.setBounds (L.removeFromTop (28)); L.removeFromTop (10);
    lab (gainLbl);  gainGrid.setBounds (L.removeFromTop (28)); L.removeFromTop (10);
    lab (dirLbl);   dirGrid.setBounds (L.removeFromTop (28)); L.removeFromTop (10);
    lab (qLbl);     qGrid.setBounds (L.removeFromTop (28)); L.removeFromTop (14);
    matchBtn.setBounds (L.removeFromTop (28));
    autoEqBtn.setBounds (L.removeFromTop (28));

    layoutTraining (r.reduced (6, 14).withTrimmedRight (8));
}

void MainComponent::layoutPlayer (juce::Rectangle<int> m)
{
    auto c1 = m.removeFromTop (250);
    srcCard.setBounds (c1);
    auto in = c1.reduced (20, 14);
    in.removeFromTop (34);
    sourceGrid.setBounds (in.removeFromTop (64));
    in.removeFromTop (18);
    routeHelp.setBounds (in.removeFromTop (48));
    in.removeFromTop (12);
    auto dr = in.removeFromTop (40);
    audioBtn.setBounds (dr.removeFromRight (200));
    deviceInfo.setBounds (dr);
    m.removeFromTop (18);
    auto c2 = m.removeFromTop (130);
    optCard.setBounds (c2);
    auto o = c2.reduced (20, 14);
    o.removeFromTop (36);
    matchBtn.setBounds (o.removeFromTop (32).withWidth (420));
    o.removeFromTop (6);
    autoEqBtn.setBounds (o.removeFromTop (32).withWidth (420));
}

void MainComponent::layoutExercise (juce::Rectangle<int> m)
{
    auto c1 = m.removeFromTop (136);
    levelCard.setBounds (c1);
    auto in = c1.reduced (20, 14);
    in.removeFromTop (30);
    startBtn.setBounds (in.removeFromRight (240).withSizeKeepingCentre (240, 56));
    auto step = in.removeFromLeft (220).withSizeKeepingCentre (204, 60);
    levelDown.setBounds (step.removeFromLeft (44).withSizeKeepingCentre (44, 44).translated (8, 0));
    levelUp.setBounds (step.removeFromRight (44).withSizeKeepingCentre (44, 44).translated (-8, 0));
    levelVal.setBounds (step);
    in.removeFromLeft (24);
    levelInfo.setBounds (in);

    m.removeFromTop (18);
    designCard.setBounds (m);
    auto d = m.reduced (20, 14);
    d.removeFromTop (38);
    auto row = [&] (juce::Label& l, ChoiceGrid& gr, int h, int maxW)
    {
        auto rr = d.removeFromTop (h);
        l.setBounds (rr.removeFromLeft (170));
        gr.setBounds (rr.withWidth (juce::jmin (rr.getWidth(), maxW)));
        d.removeFromTop (12);
    };
    const int hh = juce::jlimit (34, 44, (d.getHeight() - 7 * 12) / 8);
    row (bandsLbl, bandsGrid, hh * 2 + 6, 760);
    row (corrLbl, corrGrid, hh, 760);
    row (typeLbl, typeGrid, hh, 560);
    row (gainLbl, gainGrid, hh, 360);
    row (dirLbl, dirGrid, hh, 560);
    row (qLbl, qGrid, hh, 560);
}

void MainComponent::layoutTraining (juce::Rectangle<int> m)
{
    auto row1 = m.removeFromTop (178);
    auto act = row1.removeFromLeft (170);
    actionBtn.setBounds (act.removeFromTop (118));
    act.removeFromTop (10);
    skipBtn.setBounds (act);
    row1.removeFromLeft (14);
    listenBox.setBounds (row1.removeFromLeft (300));
    row1.removeFromLeft (14);
    view.setBounds (row1);

    m.removeFromTop (14);
    auto row2 = m.removeFromTop (66);
    if (toolGrid.isVisible())
    {
        auto t = row2.removeFromRight (360);
        toolLbl.setBounds (t.removeFromTop (16));
        t.removeFromTop (4);
        toolGrid.setBounds (t);
        row2.removeFromRight (14);
    }
    resultView.setBounds (row2);

    m.removeFromTop (14);
    hint.setBounds (m.removeFromBottom (20));
    m.removeFromBottom (4);
    board.setBounds (m);
}
} // namespace sl
