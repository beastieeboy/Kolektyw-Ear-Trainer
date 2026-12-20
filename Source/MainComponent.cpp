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

// Zone names and descriptions follow the usual studio vocabulary: Owsinski (The Mixing Engineer's Handbook),
// FabFilter "Frequency range characteristics", iZotope "EQ cheat sheet", Mike Senior (Mixing Secrets).
const std::vector<Zone>& zones()
{
    static const std::vector<Zone> z = {
        { 20, 60, T ("Sub-bas"),
          T ("Czujesz to bardziej, niż słyszysz: ciśnienie i potęga."),
          T ("Za dużo: buczy, zjada zapas mocy i zamula miks.  Za mało: brak potęgi, mały dół."),
          "Sub-bass / Rumble", "Too much: rumble, eats headroom.  Too little: no power.",
          T ("Stopa EDM, organy, syntezatory basowe, drgania sceny.") },
        { 60, 120, T ("Bas, uderzenie"),
          T ("Fundament stopy i basu, punch w klatce."),
          T ("Za dużo: dudni, rozmywa rytm.  Za mało: chudo, stopa bez uderzenia."),
          "Bass / Thump / Punch", "Too much: boomy.  Too little: thin, no punch.",
          T ("Stopa 60–80 Hz, bas, kotły, floor tom.") },
        { 120, 250, T ("Ciało, pełnia"),
          T ("Ciało werbla, gitar i męskiego wokalu."),
          T ("Za dużo: bumiasto, grubo, tłusto.  Za mało: cienko, bez ciała."),
          "Body / Fullness", "Too much: woofy, fat.  Too little: thin.",
          T ("Werbel 150–250 Hz, gitary, wokal męski, fortepian.") },
        { 250, 500, T ("Zamulenie, ciepło"),
          T ("Ciepło instrumentów, ale też najczęstszy muł w miksie."),
          T ("Za dużo: mętnie, jak przez koc.  Za mało: zimno, pusto, bez ciepła."),
          "Mud / Warmth", "Too much: muddy, cloudy.  Too little: cold, hollow.",
          T ("Stopa i tomy 300–500 Hz, gitara akustyczna, sala.") },
        { 500, 1000, T ("Pudło, nosowość"),
          T ("Pudełkowy, nosowy, trąbkowy charakter środka."),
          T ("Za dużo: jak z kartonu, przez nos, trąbi.  Za mało: wydrążony środek."),
          "Boxy / Honky / Nasal", "Too much: boxy, honky, nasal.  Too little: scooped.",
          T ("Wokal 500 Hz–1,2 kHz, blachy dęte, werbel (ring), tomy.") },
        { 1000, 2000, T ("Blacha, telefon"),
          T ("Twardy środek: megafon, telefon, czytelność."),
          T ("Za dużo: blaszanie, tanio, jak z telefonu.  Za mało: instrument chowa się w miksie."),
          "Tinny / Telephone", "Too much: tinny, cheap, telephone.  Too little: lost in the mix.",
          T ("Werbel papierowy 1 kHz, atak tomów, bas (warkot strun), gitary.") },
        { 2000, 4000, T ("Atak, zrozumiałość"),
          T ("Atak i zrozumiałość słów; ucho jest tu najczulsze."),
          T ("Za dużo: twardo, kłuje, męczy ucho, seplenienie.  Za mało: brak ataku, słowa nieczytelne."),
          "Attack / Bite / Harshness", "Too much: harsh, fatiguing.  Too little: no attack, unclear words.",
          T ("Werbel 2–3,5 kHz, kostka na strunach, stopa (klik), wokal.") },
        { 4000, 6500, T ("Obecność"),
          T ("Definicja: podbijasz i źródło jest bliżej, tniesz i się oddala."),
          T ("Za dużo: agresywnie, w twarz.  Za mało: daleko, matowo, za szybą."),
          "Presence / Definition", "Too much: in your face.  Too little: distant, dull.",
          T ("Wokal, gitary przesterowane, overheady, hi-hat.") },
        { 6500, 10000, T ("Sybilanty, blask"),
          T ("Syczące s, sz, cz, blask talerzy."),
          T ("Za dużo: syczy, przeszywa.  Za mało: głucho, bez blasku."),
          "Sibilance / Brilliance", "Too much: sibilant, piercing.  Too little: dull.",
          T ("Wokal 5–8 kHz (s), hi-hat, talerze, smyczki.") },
        { 10000, 20000, T ("Powietrze"),
          T ("Przestrzeń, oddech i połysk ponad wszystkim."),
          T ("Za dużo: szkliście, szumi, męczy.  Za mało: zamknięte, bez powietrza."),
          "Air / Sparkle", "Too much: glassy, fatiguing.  Too little: closed, no air.",
          T ("Wokal 10 kHz+, overheady, gitara akustyczna, pogłosy.") } };
    return z;
}

const Zone* zoneFor (float f)
{
    for (auto& z : zones()) if (f >= z.lo && f < z.hi) return &z;
    return f >= 20000 ? &zones().back() : &zones().front();
}

// Level number n -> "C.S": C correction points (1..5), S band set (1..14), sets as in Grzegorz's TYE exercises
static constexpr int kSteps = 14;
static const int kBandSteps[kSteps] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 16, 23, 31 };
static constexpr int kLevels = 5 * kSteps;
static int levelCorr (int n)  { return (n - 1) / kSteps + 1; }
static int levelBands (int n) { return juce::jmax (kBandSteps[(n - 1) % kSteps], levelCorr (n) + 1); }
static juce::String levelName (int n) { return juce::String (levelCorr (n)) + "." + juce::String ((n - 1) % kSteps + 1); }

int noteMidi (float f) { return f > 0 ? juce::roundToInt (69.0 + 12.0 * std::log2 (f / 440.0)) : 0; }

juce::String noteName (float f)
{
    static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" };
    const int m = noteMidi (f);
    return juce::String (nm[((m % 12) + 12) % 12]) + juce::String (m / 12 - 1);
}

juce::String hzName (float f)
{
    if (f >= 1000.0f) return freqName (f).dropLastCharacters (1) + " kHz";
    return freqName (f) + " Hz";
}


// ---------------- Look ----------------
juce::Typeface::Ptr Look::getTypefaceForFont (const juce::Font& f)
{
    return LookAndFeel_V4::getTypefaceForFont (f);
}

Look::Look()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::PopupMenu::backgroundColourId, col::solid);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::ink);
    setColour (juce::PopupMenu::highlightedTextColourId, col::onAccent);
    setColour (juce::TextButton::buttonColourId, col::card);
    setColour (juce::TextButton::buttonOnColourId, col::ink);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::onAccent);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::AlertWindow::backgroundColourId, col::solid);
    setColour (juce::ComboBox::backgroundColourId, col::solid);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::outlineColourId, col::edge);
    setColour (juce::ComboBox::arrowColourId, col::muted);
    setColour (juce::AlertWindow::textColourId, col::text);
    setColour (juce::AlertWindow::outlineColourId, col::edge);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1f2023));
    setColour (juce::TextEditor::textColourId, col::text);
    setColour (juce::TextEditor::outlineColourId, col::edge);
    setColour (juce::TextEditor::focusedOutlineColourId, col::gold);
    setColour (juce::TextEditor::highlightColourId, col::gold.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, col::gold);
    setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.25f));
    setColour (juce::TooltipWindow::backgroundColourId, col::solid);
    setColour (juce::TooltipWindow::textColourId, col::text);
    setColour (juce::ListBox::backgroundColourId, col::solid);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool solid = (bool) b.getProperties().getWithDefault ("solid", false);
    const float rad = juce::jmin ((float) b.getProperties().getWithDefault ("radius", 100.0f), r.getHeight() * 0.5f);
    if (solid && b.isEnabled())
    {
        auto c = down ? base.darker (0.15f) : over ? base.brighter (0.08f) : base;
        g.setColour (c.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0, 3.0f).expanded (1.0f), rad);
        g.setGradientFill (juce::ColourGradient (c.brighter (0.25f), r.getX(), r.getY(), c.darker (0.1f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), r.getX(), r.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), r.getX(), r.getY() + r.getHeight() * 0.5f, false));
        g.fillRoundedRectangle (r.reduced (2.0f).withHeight (r.getHeight() * 0.48f), rad);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (r, rad, 1.0f);
        return;
    }
    glass (g, r, rad, (b.isEnabled() ? 1.0f : 0.5f) * (down ? 1.6f : over ? 1.35f : 1.0f), false);
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool solid = (bool) b.getProperties().getWithDefault ("solid", false);
    const bool dark = (bool) b.getProperties().getWithDefault ("dark", false);
    juce::Colour tc = solid || b.getToggleState() ? col::onAccent : (dark ? col::sideText : b.findColour (juce::TextButton::textColourOffId));
    if (! b.isEnabled()) tc = col::dim;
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
    g.setColour (on ? col::accent : juce::Colours::white.withAlpha (over ? 0.22f : 0.15f));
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
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (col::accent);
    g.fillRoundedRectangle (track.withRight (pos), 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (pos - 7.5f, track.getCentreY() - 6.5f, 15.0f, 15.0f);
    g.setColour (juce::Colour (0xffe6e6ea));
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
        const float rad = juce::jmin (c.getHeight() * 0.5f, 10.0f);
        const bool on = opts[(size_t) i].id == selected;
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (accent.brighter (0.25f), c.getX(), c.getY(), accent.darker (0.05f), c.getX(), c.getBottom(), false));
            g.fillRoundedRectangle (c, rad);
            g.setColour (juce::Colours::white.withAlpha (0.25f));
            g.drawRoundedRectangle (c.reduced (0.5f), rad, 1.0f);
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (hover == i ? 0.13f : 0.07f));
            g.fillRoundedRectangle (c, rad);
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.drawRoundedRectangle (c.reduced (0.5f), rad, 1.0f);
        }
        g.setColour (on ? col::onAccent : col::text.withAlpha (0.85f));
        g.setFont (juce::FontOptions (fontSize, on ? juce::Font::bold : juce::Font::plain));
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
    auto r = getLocalBounds().toFloat().withTrimmedLeft (8);
    const juce::Font lf (juce::FontOptions (14.0f)), vf (juce::FontOptions (20.0f, juce::Font::bold)), sf (juce::FontOptions (14.0f));
    auto item = [&] (const juce::String& label, const juce::String& value, const juce::String& sub, juce::Colour vc, bool last)
    {
        const float lw = juce::GlyphArrangement::getStringWidth (lf, label), vw = juce::GlyphArrangement::getStringWidth (vf, value);
        const float sw = sub.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (sf, sub) + 8.0f;
        g.setColour (col::muted); g.setFont (lf);
        g.drawText (label, r.removeFromLeft (lw + 8), juce::Justification::centredLeft);
        g.setColour (vc); g.setFont (vf);
        g.drawText (value, r.removeFromLeft (vw + 4), juce::Justification::centredLeft);
        if (sub.isNotEmpty()) { g.setColour (col::muted); g.setFont (sf); g.drawText (sub, r.removeFromLeft (sw).withTrimmedLeft (6), juce::Justification::centredLeft); }
        if (! last)
        {
            r.removeFromLeft (16);
            g.setColour (col::edge);
            g.fillRect (juce::Rectangle<float> (r.getX(), r.getCentreY() - 12, 1.0f, 24.0f));
            r.removeFromLeft (17);
        }
    };
    item (T ("Ćwiczenie"), exercise, exerciseSub, col::text, false);
    item (T ("Wynik"), total, {}, col::answer, false);
    item (T ("Odpowiedzi"), quizzes, {}, col::text, true);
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
    glass (g, r, 18.0f, 1.0f, false);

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
        const float sr = juce::jmin (12.0f, s.getHeight() * 0.5f);
        if (on)
        {
            g.setColour (cs[i].withAlpha (0.35f));
            g.fillRoundedRectangle (s.expanded (3.0f), sr + 3.0f);
            g.setGradientFill (juce::ColourGradient (cs[i].brighter (0.3f), s.getX(), s.getY(), cs[i].darker (0.1f), s.getX(), s.getBottom(), false));
            g.fillRoundedRectangle (s, sr);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.4f), s.getX(), s.getY(), juce::Colours::white.withAlpha (0.0f), s.getX(), s.getCentreY(), false));
            g.fillRoundedRectangle (s.reduced (2.0f).withHeight (s.getHeight() * 0.45f), sr);
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.fillRoundedRectangle (s, sr);
            g.setColour (en ? cs[i].withAlpha (0.6f) : col::edge);
            g.drawRoundedRectangle (s.reduced (0.75f), sr, 1.5f);
        }
        g.setColour (on ? col::onAccent : en ? cs[i] : col::dim);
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
    glass (g, r, 18.0f, 1.0f, false);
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
    glass (g, r, 18.0f, 1.0f, false);
    auto head = r.reduced (18, 12).removeFromTop (20);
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

// ---------------- BandBoard (interactive EQ graph with draggable dots) ----------------
static constexpr float kRange = 13.0f;

juce::Rectangle<float> BandBoard::plot() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (52).withTrimmedRight (22).withTrimmedTop (52).withTrimmedBottom (104);
}

float BandBoard::xFor (double f) const
{
    auto a = plot();
    return a.getX() + a.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0));
}

float BandBoard::yFor (double db) const
{
    auto a = plot();
    return a.getCentreY() - (float) juce::jlimit ((double) -kRange, (double) kRange, db) / kRange * a.getHeight() * 0.5f;
}

int BandBoard::hitIndex (juce::Point<float> p) const
{
    const int n = (int) freqs.size();
    if (n == 0 || ! plot().expanded (0, 30).contains (p)) return -1;
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < n; ++i)
    {
        const float d = std::abs (xFor (freqs[(size_t) i]) - p.x);
        if (d < bd) { bd = d; best = i; }
    }
    float spacing = plot().getWidth();
    if (n > 1) spacing = (xFor (freqs.back()) - xFor (freqs.front())) / (n - 1);
    return bd <= juce::jmax (16.0f, spacing * 0.5f) ? best : -1;
}

int BandBoard::dirFor (float y) const
{
    const float dead = std::abs (yFor (gainDb) - yFor (0)) * 0.4f;
    const float dy = yFor (0) - y;
    return dy > dead ? 1 : dy < -dead ? -1 : 0;
}

void BandBoard::mouseMove (const juce::MouseEvent& e)
{
    const int h = locked ? -1 : hitIndex (e.position);
    const int d = h >= 0 ? dirFor (e.position.y) : 0;
    const bool moved = h >= 0 && e.position.getDistanceFrom (mouse) > 0.5f;
    mouse = e.position;
    if (h != hover || d != hoverDir) { if (h != hover && onHover) onHover (h >= 0 ? freqs[(size_t) h] : -1.0f); hover = h; hoverDir = d; repaint(); }
    else if (moved) repaint();
    setMouseCursor (h >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

void BandBoard::setSel (int idx, int dir)
{
    if (locked || idx < 0 || idx >= (int) sel.size()) return;
    if (dirMode == 1 && dir < 0) dir = 0;
    if (dirMode == 2 && dir > 0) dir = 0;
    if (dir != 0 && sel[(size_t) idx] == 0 && selectedCount() >= maxSel)
    {
        if (maxSel == 1) std::fill (sel.begin(), sel.end(), 0);
        else { if (onTooMany) onTooMany(); return; }
    }
    if (sel[(size_t) idx] == dir && (dir == 0 || selType[(size_t) idx] == tool)) return;
    sel[(size_t) idx] = dir;
    selType[(size_t) idx] = tool;
    repaint();
    if (onChange) onChange();
}

// click helper used by tests: same direction again removes the dot
void BandBoard::toggle (int idx, int dir)
{
    if (idx < 0 || idx >= (int) sel.size()) return;
    if (dirMode == 1) dir = 1;
    if (dirMode == 2) dir = -1;
    setSel (idx, sel[(size_t) idx] == dir && selType[(size_t) idx] == tool ? 0 : dir);
}

void BandBoard::mouseDown (const juce::MouseEvent& e)
{
    mouse = e.position;
    dragIdx = locked ? -1 : hitIndex (e.position);
    if (dragIdx < 0) return;
    startSel = sel[(size_t) dragIdx];
    const int d = dirFor (e.position.y);
    if (d != 0) setSel (dragIdx, d);
}

void BandBoard::mouseDrag (const juce::MouseEvent& e)
{
    if (dragIdx < 0) return;
    mouse = e.position;
    setSel (dragIdx, dirFor (e.position.y));
    hover = dragIdx; hoverDir = dirFor (e.position.y);
    repaint();
}

void BandBoard::mouseUp (const juce::MouseEvent& e)
{
    // a plain click on an existing dot at the same side takes it away
    if (dragIdx >= 0 && e.getDistanceFromDragStart() < 4 && startSel != 0 && dirFor (e.position.y) == startSel && selType[(size_t) dragIdx] == tool)
        setSel (dragIdx, 0);
    dragIdx = -1;
}

std::vector<EqMove> BandBoard::answerMoves() const
{
    std::vector<EqMove> v;
    for (size_t i = 0; i < freqs.size(); ++i)
        if (sel[i] != 0) v.push_back ({ freqs[i], sel[i] * gainDb, q, selType[i] });
    return v;
}

void BandBoard::paint (juce::Graphics& g)
{
    auto all = getLocalBounds().toFloat();
    glass (g, all, 22.0f, 1.0f, false);
    auto a = plot();
    const int n = (int) freqs.size();

    // header
    auto head = all.reduced (22, 14).removeFromTop (24);
    g.setColour (col::text);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText (T ("Twoja korekcja"), head, juce::Justification::centredLeft);
    const juce::Colour ansCol = verdict == 1 ? col::good : verdict == 0 ? col::bad : col::answer;
    {
        // what you are hearing right now
        static const char* names[] = { "Słyszysz: czysty sygnał", "Słyszysz: EQ z zadania", "Słyszysz: Twoją odpowiedź" };
        const juce::Colour lc[] = { col::clean, col::task, ansCol };
        const int li = juce::jlimit (0, 2, listen);
        auto lr = head.withTrimmedLeft (head.getWidth() * 0.5f - 130).withWidth (260);
        g.setColour (lc[li].withAlpha (0.16f));
        g.fillRoundedRectangle (lr.withSizeKeepingCentre (lr.getWidth(), 26), 13.0f);
        g.setColour (lc[li]);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (T (names[li]), lr, juce::Justification::centred);
    }
    auto leg = head.withTrimmedLeft (140).withWidth (360);
    auto legItem = [&] (juce::Colour c, const juce::String& t)
    {
        g.setColour (c);
        g.fillEllipse (leg.removeFromLeft (10).withSizeKeepingCentre (9, 9));
        leg.removeFromLeft (6);
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (13.5f));
        const float w = juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (13.5f)), t);
        g.drawText (t, leg.removeFromLeft (w + 4), juce::Justification::centredLeft);
        leg.removeFromLeft (16);
    };
    legItem (ansCol, T ("Ty"));
    if (showTask) legItem (col::task, T ("EQ"));
    if (verdict >= 0)
    {
        auto tag = head.removeFromRight (150).withSizeKeepingCentre (150, 28);
        const auto c = verdict == 1 ? col::good : col::bad;
        g.setGradientFill (juce::ColourGradient (c.brighter (0.15f), tag.getX(), tag.getY(), c.darker (0.1f), tag.getX(), tag.getBottom(), false));
        g.fillRoundedRectangle (tag, 14.0f);
        g.setColour (col::onAccent);
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.drawText (verdict == 1 ? T ("Dobrze, 1 pkt") : T ("Źle, 0 pkt"), tag, juce::Justification::centred);
    }

    // grid
    g.setFont (juce::FontOptions (12.0f));
    for (float f : { 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
    {
        g.setColour (col::grid);
        g.drawVerticalLine ((int) xFor (f), a.getY(), a.getBottom());
    }
    for (int db : { -12, -9, -6, -3, 0, 3, 6, 9, 12 })
    {
        g.setColour (db == 0 ? col::gridStrong : (db % 6 == 0 ? col::grid.withMultipliedAlpha (1.6f) : col::grid));
        g.drawHorizontalLine ((int) yFor (db), a.getX(), a.getRight());
        if (db % 3 == 0)
        {
            g.setColour (col::muted);
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), (int) a.getX() - 44, (int) yFor (db) - 8, 36, 16, juce::Justification::right);
        }
    }

    const int focus = locked ? -1 : (dragIdx >= 0 ? dragIdx : hover);
    paintZoneOnPlot (g, a, focus);

    // zone pills on the graph itself, two rows at the top
    {
        const Zone* fz = focus >= 0 ? zoneFor (freqs[(size_t) focus]) : nullptr;
        const juce::Font zf (juce::FontOptions (13.0f, juce::Font::bold));
        int k = 0;
        for (auto& z : zones())
        {
            bool mine = false, theirs = false;
            for (int i = 0; i < n; ++i)
                if (zoneFor (freqs[(size_t) i]) == &z)
                {
                    mine |= sel[(size_t) i] != 0;
                    theirs |= ! truth.empty() && truth[(size_t) i] != 0;
                }
            const float x0 = juce::jmax (a.getX(), xFor (z.lo)), x1 = juce::jmin (a.getRight(), xFor (z.hi));
            const float tw = juce::GlyphArrangement::getStringWidth (zf, z.name) + 20.0f;
            const float w = juce::jmax (x1 - x0 - 4.0f, tw);
            const float cx = juce::jlimit (a.getX() + w * 0.5f, a.getRight() - w * 0.5f, (x0 + x1) * 0.5f);
            auto pill = juce::Rectangle<float> (w, 24.0f).withCentre ({ cx, a.getY() + 18.0f + (float) (k % 2) * 29.0f });
            const bool hov = fz == &z;
            const juce::Colour tint = mine ? (verdict == 0 ? col::bad : verdict == 1 ? col::good : col::answer) : theirs ? col::task : juce::Colours::white;
            if (hov)
            {
                g.setColour (col::answer);
                g.fillRoundedRectangle (pill, 12.0f);
                g.setColour (col::onAccent);
            }
            else
            {
                g.setColour (col::bg.withAlpha (0.55f));
                g.fillRoundedRectangle (pill, 12.0f);
                g.setColour (tint.withAlpha (mine || theirs ? 0.20f : 0.07f));
                g.fillRoundedRectangle (pill, 12.0f);
                g.setColour (tint.withAlpha (mine || theirs ? 0.75f : 0.14f));
                g.drawRoundedRectangle (pill.reduced (0.5f), 12.0f, 1.0f);
                g.setColour (mine || theirs ? col::text : col::text.withAlpha (0.72f));
            }
            g.setFont (zf);
            g.drawText (z.name, pill, juce::Justification::centred, false);
            ++k;
        }
    }

    paintPiano (g, juce::Rectangle<float> (a.getX(), a.getBottom() + 64, a.getWidth(), 32), focus);

    // candidate band guides + labels: one row of pills; when bands are too dense for that, slanted labels
    float minGap = 1e9f;
    for (int i = 1; i < n; ++i) minGap = juce::jmin (minGap, xFor (freqs[(size_t) i]) - xFor (freqs[(size_t) i - 1]));
    auto widest = [&] (float size)
    {
        float w = 0;
        for (float f : freqs) w = juce::jmax (w, juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (size, juce::Font::bold)), freqName (f)));
        return w + 12.0f;
    };
    float fs = 19.0f;
    while (fs > 14.0f && widest (fs) + 4.0f > minGap) fs -= 1.0f;
    const bool slant = n > 1 && widest (fs) + 4.0f > minGap;
    if (slant) fs = 15.0f;
    for (int i = 0; i < n; ++i)
    {
        const float x = xFor (freqs[(size_t) i]);
        const bool hov = hover == i;
        g.setColour (hov ? col::answer.withAlpha (0.18f) : juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (juce::Rectangle<float> (x - 1.5f, a.getY(), 3.0f, a.getHeight()), 1.5f);
        const int tr = truth.empty() ? 0 : truth[(size_t) i];
        const int sv = sel[(size_t) i];
        const bool hit = tr != 0 && sv == tr && selType[(size_t) i] == truthType[(size_t) i];
        const juce::Colour lc = hit ? col::good : tr != 0 ? col::task : sv != 0 ? col::answer : juce::Colours::white;
        const juce::String lt = freqName (freqs[(size_t) i]);
        const juce::Font lf (juce::FontOptions (fs, juce::Font::bold));
        const float lw = juce::GlyphArrangement::getStringWidth (lf, lt) + 12.0f;
        if (! slant)
        {
            auto pill = juce::Rectangle<float> (lw, fs + 9.0f).withCentre ({ x, a.getBottom() + 22.0f });
            g.setColour (hov || sv != 0 || tr != 0 ? lc.withAlpha (0.18f) : juce::Colours::white.withAlpha (0.07f));
            g.fillRoundedRectangle (pill, pill.getHeight() * 0.5f);
            g.setColour (lc);
            g.setFont (lf);
            g.drawText (lt, pill, juce::Justification::centred, false);
        }
        else
        {
            // text starts under its band and runs down-right at 35 degrees, so neighbours never collide
            juce::Graphics::ScopedSaveState ss (g);
            const float y = a.getBottom() + 8.0f;
            g.addTransform (juce::AffineTransform::rotation (0.61f, x, y));
            auto box = juce::Rectangle<float> (x - 4.0f, y - (fs + 6.0f) * 0.5f, lw, fs + 6.0f);
            if (hov || sv != 0 || tr != 0)
            {
                g.setColour (lc.withAlpha (0.20f));
                g.fillRoundedRectangle (box, box.getHeight() * 0.5f);
            }
            g.setColour (lc);
            g.setFont (lf);
            g.drawText (lt, box.withTrimmedLeft (6), juce::Justification::centredLeft, false);
        }
    }

    auto curve = [&] (const std::vector<EqMove>& mv, juce::Colour c, float core, float strength)
    {
        if (mv.empty()) return;
        Cascade cs; cs.set (48000.0, mv);
        juce::Path p;
        for (float x = a.getX(); x <= a.getRight(); x += 2.0f)
        {
            const double f = 20.0 * std::pow (1000.0, (x - a.getX()) / (double) a.getWidth());
            const float y = yFor (cs.magnitudeDb (48000.0, f));
            if (x == a.getX()) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        juce::Path fill (p);
        fill.lineTo (a.getRight(), yFor (0)); fill.lineTo (a.getX(), yFor (0)); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.26f * strength), 0, a.getY(), c.withAlpha (0.03f * strength), 0, yFor (0), false));
        g.fillPath (fill);
        if (strength >= 0.99f) glowStroke (g, p, c, core, 1.0f);
        else
        {
            g.setColour (c.withAlpha (0.55f * strength + 0.1f));
            g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    };
    // the curve you are listening to is lit, the others are dimmed
    {
        juce::Path flat;
        flat.startNewSubPath (a.getX(), yFor (0)); flat.lineTo (a.getRight(), yFor (0));
        if (listen == 0) glowStroke (g, flat, col::clean, 2.0f, 0.8f);
    }
    if (showTask) curve (task, col::task, 2.4f, listen == 1 ? 1.0f : 0.45f);
    curve (answerMoves(), ansCol, 2.6f, (listen == 2 || ! showTask) && listen != 0 ? 1.0f : (listen == 0 ? 0.4f : 0.45f));
    if (listen == 1 && ! showTask)
    {
        g.setColour (col::task.withAlpha (0.8f));
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (T ("EQ z zadania zobaczysz po sprawdzeniu"), juce::Rectangle<float> (a.getX(), yFor (-5.0), a.getWidth(), 24), juce::Justification::centred);
    }

    if (noChange && showTask)
    {
        g.setColour (col::task);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (T ("Bez zmiany"), a.withHeight (a.getHeight() * 0.4f), juce::Justification::centred);
    }

    // dashed lines: task dot -> the answer dot it was paired with
    float dashes[] = { 5.0f, 5.0f };
    for (int i = 0; i < n && ! truth.empty(); ++i)
    {
        const int j = pairCol[(size_t) i];
        if (truth[(size_t) i] == 0 || j < 0 || j == i || sel[(size_t) j] == 0) continue;
        juce::Point<float> p0 (xFor (freqs[(size_t) i]), yFor (truth[(size_t) i] * gainDb)), p1 (xFor (freqs[(size_t) j]), yFor (sel[(size_t) j] * gainDb));
        juce::Path pth; pth.startNewSubPath (p0); pth.lineTo (p1);
        juce::Path dashed;
        juce::PathStrokeType (2.0f).createDashedStroke (dashed, pth, dashes, 2);
        g.setColour (col::task.withAlpha (0.9f));
        g.fillPath (dashed);
    }

    auto dot = [&] (juce::Point<float> c, juce::Colour colr, float r, bool filled, bool glowOn)
    {
        if (glowOn)
        {
            g.setGradientFill (juce::ColourGradient (colr.withAlpha (0.5f), c.x, c.y, colr.withAlpha (0.0f), c.x + r * 3.2f, c.y, true));
            g.fillEllipse (juce::Rectangle<float> (r * 6.4f, r * 6.4f).withCentre (c));
        }
        if (filled)
        {
            g.setColour (colr);
            g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c));
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c), 1.5f);
        }
        else
        {
            g.setColour (colr.withAlpha (0.18f));
            g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c));
            g.setColour (colr);
            g.drawEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c), 2.0f);
        }
    };

    for (int i = 0; i < n; ++i)
    {
        const float x = xFor (freqs[(size_t) i]);
        const int sv = sel[(size_t) i];
        const int tr = truth.empty() ? 0 : truth[(size_t) i];
        const bool hit = tr != 0 && sv == tr && selType[(size_t) i] == truthType[(size_t) i];

        // hover ghosts at +gain / -gain
        if (hover == i && ! locked && dragIdx < 0)
            for (int d : { 1, -1 })
            {
                if ((dirMode == 1 && d < 0) || (dirMode == 2 && d > 0) || sv == d) continue;
                dot ({ x, yFor (d * gainDb) }, col::answer.withAlpha (hoverDir == d ? 0.9f : 0.45f), 7.0f, false, false);
            }

        if (tr != 0 && ! hit)
        {
            dot ({ x, yFor (tr * gainDb) }, col::task, 9.0f, false, false);
            if (truthType[(size_t) i] != Bell)
            {
                g.setColour (col::task);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawText (truthType[(size_t) i] == LowShelf ? "LS" : "HS", (int) x - 20, (int) yFor (tr * gainDb) + (tr > 0 ? -30 : 14), 40, 16, juce::Justification::centred);
            }
        }
        if (sv != 0)
        {
            const auto c = hit ? col::good : verdict >= 0 ? col::bad : col::answer;
            dot ({ x, yFor (sv * gainDb) }, c, dragIdx == i ? 10.0f : 9.0f, true, dragIdx == i || hit);
            if (selType[(size_t) i] != Bell)
            {
                g.setColour (c);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawText (selType[(size_t) i] == LowShelf ? "LS" : "HS", (int) x - 20, (int) yFor (sv * gainDb) + (sv > 0 ? -30 : 14), 40, 16, juce::Justification::centred);
            }
        }
        else if (tr == 0)
            dot ({ x, yFor (0) }, locked ? col::dim : (hover == i ? col::answer : col::muted), 5.0f, false, false);

        if (tr != 0 && pts[(size_t) i] >= 0)
        {
            const bool ok = pts[(size_t) i] == 100;
            const float cy = yFor (tr * gainDb) + (tr > 0 ? -28.0f : 28.0f);
            juce::Path mk;
            if (ok) { mk.startNewSubPath (x - 6, cy); mk.lineTo (x - 1.5f, cy + 5); mk.lineTo (x + 7, cy - 5); }
            else    { mk.startNewSubPath (x - 5, cy - 5); mk.lineTo (x + 5, cy + 5); mk.startNewSubPath (x + 5, cy - 5); mk.lineTo (x - 5, cy + 5); }
            g.setColour (ok ? col::good : col::bad);
            g.strokePath (mk, juce::PathStrokeType (2.6f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }
    }

    paintTip (g, focus);
}

// the frequency range of the hovered band's zone, lit on the graph itself
void BandBoard::paintZoneOnPlot (juce::Graphics& g, juce::Rectangle<float> a, int focus)
{
    const Zone* z = focus >= 0 ? zoneFor (freqs[(size_t) focus]) : nullptr;
    if (z == nullptr) return;
    const float x0 = juce::jmax (a.getX(), xFor (z->lo)), x1 = juce::jmin (a.getRight(), xFor (z->hi));
    g.setGradientFill (juce::ColourGradient (col::answer.withAlpha (0.11f), 0, a.getY(), col::answer.withAlpha (0.03f), 0, a.getBottom(), false));
    g.fillRect (juce::Rectangle<float> (x0, a.getY(), x1 - x0, a.getHeight()));
    g.setColour (col::answer.withAlpha (0.45f));
    float dash[] = { 3.0f, 4.0f };
    for (float x : { x0, x1 })
        g.drawDashedLine (juce::Line<float> (x, a.getY(), x, a.getBottom()), dash, 2, 1.0f);

    // range pill at the bottom of the graph, inside the zone
    const auto range = hzName (z->lo) + T (" – ") + hzName (z->hi);
    const juce::String& title = z->en;
    const juce::Font fb (juce::FontOptions (13.5f, juce::Font::bold)), fr (juce::FontOptions (12.5f));
    const float w1 = juce::GlyphArrangement::getStringWidth (fb, title), w2 = juce::GlyphArrangement::getStringWidth (fr, range);
    const float w = w1 + w2 + 48.0f;
    auto pill = juce::Rectangle<float> (w, 26.0f).withCentre ({ juce::jlimit (a.getX() + w * 0.5f, a.getRight() - w * 0.5f, (x0 + x1) * 0.5f), yFor (-11.2) });
    g.setColour (col::bg.withAlpha (0.85f));
    g.fillRoundedRectangle (pill, 13.0f);
    g.setColour (col::answer.withAlpha (0.22f));
    g.fillRoundedRectangle (pill, 13.0f);
    g.setColour (col::answer.withAlpha (0.8f));
    g.drawRoundedRectangle (pill.reduced (0.5f), 13.0f, 1.2f);
    auto t = pill.reduced (12, 0);
    g.setColour (col::text);
    g.setFont (fb);
    g.drawText (title, t.removeFromLeft (w1 + 6), juce::Justification::centredLeft, false);
    t.removeFromLeft (10);
    g.setColour (col::answer);
    g.setFont (fr);
    g.drawText (range, t, juce::Justification::centredLeft, false);
}

// piano keyboard on the same log-frequency axis as the graph: each band sits above its key
void BandBoard::paintPiano (juce::Graphics& g, juce::Rectangle<float> r, int focus)
{
    auto edge = [] (int midi) { return 440.0 * std::pow (2.0, (midi - 69 - 0.5) / 12.0); };   // lower edge of a semitone
    const int lo = 21, hi = 108;   // A0 .. C8
    std::vector<int> lit (128, 0); // 1 answer, 2 task, 3 hit, 4 focus
    for (size_t i = 0; i < freqs.size(); ++i)
    {
        const int m = juce::jlimit (0, 127, noteMidi (freqs[i]));
        const int tr = truth.empty() ? 0 : truth[i];
        const bool hit = tr != 0 && sel[i] == tr && selType[i] == truthType[i];
        if (hit) lit[(size_t) m] = 3;
        else if (sel[i] != 0) lit[(size_t) m] = juce::jmax (lit[(size_t) m], 1);
        else if (tr != 0) lit[(size_t) m] = juce::jmax (lit[(size_t) m], 2);
    }
    const int fm = focus >= 0 ? noteMidi (freqs[(size_t) focus]) : -1;
    auto litCol = [&] (int m) -> juce::Colour
    {
        if (m == fm) return col::answer;
        switch (lit[(size_t) juce::jlimit (0, 127, m)])
        {
            case 1: return verdict == 0 ? col::bad : col::answer.withAlpha (0.75f);
            case 2: return col::task;
            case 3: return col::good;
            default: return {};
        }
    };
    const bool isBlack[] = { false, true, false, true, false, false, true, false, true, false, true, false };
    const float kx0 = juce::jmax (r.getX(), xFor (edge (lo))), kx1 = juce::jmin (r.getRight(), xFor (edge (hi + 1)));

    // white keys: 7 per octave, laid out evenly inside each octave (C lower edge .. next C lower edge)
    juce::Rectangle<float> keysArea (kx0, r.getY(), kx1 - kx0, r.getHeight());
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRoundedRectangle (keysArea.expanded (2, 2), 5.0f);
    static const int whiteIdx[] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    auto whiteRect = [&] (int m)
    {
        const int c = m - ((m % 12) + 12) % 12;
        const float o0 = xFor (edge (c)), o1 = xFor (edge (c + 12));
        const float kw = (o1 - o0) / 7.0f;
        return juce::Rectangle<float> (o0 + kw * whiteIdx[m % 12], r.getY(), kw, r.getHeight());
    };
    for (int m = lo; m <= hi; ++m)
    {
        if (isBlack[m % 12]) continue;
        auto k = whiteRect (m).getIntersection (keysArea).reduced (0.5f, 0);
        const auto lc = litCol (m);
        g.setColour (lc.isTransparent() ? juce::Colour (0xffd9d6cf) : lc);
        g.fillRoundedRectangle (k.withTrimmedTop (-2.0f), 2.0f);
        if (m % 12 == 0)
        {
            g.setColour (lc.isTransparent() ? juce::Colour (0xff6b6760) : col::onAccent);
            g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
            g.drawText ("C" + juce::String (m / 12 - 1), k.withTrimmedTop (k.getHeight() - 11), juce::Justification::centred);
        }
    }
    for (int m = lo; m <= hi; ++m)
    {
        if (! isBlack[m % 12]) continue;
        const float kw = whiteRect (m - 1).getWidth();
        const float x = whiteRect (m - 1).getRight();
        auto k = juce::Rectangle<float> (kw * 0.62f, r.getHeight() * 0.6f).withCentre ({ x, r.getY() + r.getHeight() * 0.3f });
        const auto lc = litCol (m);
        g.setColour (lc.isTransparent() ? juce::Colour (0xff1d1c1b) : lc);
        g.fillRoundedRectangle (k, 1.5f);
    }
    // above the top key the piano ends; say so instead of drawing keys that do not exist
    if (kx1 < r.getRight() - 40)
    {
        g.setColour (col::dim);
        g.setFont (juce::FontOptions (11.0f));
        g.drawFittedText (T ("koniec klawiatury fortepianu (C8, 4,2 kHz)"), juce::Rectangle<float> (kx1 + 10, r.getY(), r.getRight() - kx1 - 10, r.getHeight()).toNearestInt(), juce::Justification::centredLeft, 2, 0.8f);
    }
    // the focused band's key gets a tick from the frequency pill
    if (fm >= 0)
    {
        const float x = xFor (freqs[(size_t) focus]);
        g.setColour (col::answer.withAlpha (0.7f));
        g.drawVerticalLine ((int) x, r.getY() - 6, r.getY());
    }
}

// frequency + piano note next to the mouse while you point at or drag a band
void BandBoard::paintTip (juce::Graphics& g, int focus)
{
    if (focus < 0) return;
    const float f = freqs[(size_t) focus];
    const int sv = sel[(size_t) focus];
    const juce::String a = hzName (f);
    const juce::String b = noteName (f) + (noteMidi (f) > 108 ? T (" (ponad fortepianem)") : juce::String());
    const juce::String c = sv != 0 ? (sv > 0 ? "+" : T ("−")) + juce::String (juce::roundToInt (gainDb)) + " dB" : juce::String();
    const juce::Font fa (juce::FontOptions (17.0f, juce::Font::bold)), fb (juce::FontOptions (14.0f, juce::Font::bold));
    const float wa = juce::GlyphArrangement::getStringWidth (fa, a), wb = juce::GlyphArrangement::getStringWidth (fb, b), wc = c.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (fb, c) + 14.0f;
    const float w = wa + wb + wc + 52.0f, h = 32.0f;
    const float x = xFor (f);
    auto r = juce::Rectangle<float> (w, h).withPosition (x + 16.0f, mouse.y - h - 12.0f);
    if (r.getRight() > getWidth() - 6.0f) r.setX (x - 16.0f - w);
    r.setY (juce::jlimit (plot().getY() + 64.0f, plot().getBottom() - h, r.getY()));   // stays under the zone pills
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0, 3), h * 0.5f);
    g.setColour (col::bg.brighter (0.12f));
    g.fillRoundedRectangle (r, h * 0.5f);
    g.setColour (col::answer.withAlpha (0.7f));
    g.drawRoundedRectangle (r.reduced (0.5f), h * 0.5f, 1.2f);
    auto t = r.reduced (14, 0);
    g.setColour (col::text);
    g.setFont (fa);
    g.drawText (a, t.removeFromLeft (wa + 6), juce::Justification::centredLeft, false);
    t.removeFromLeft (10);
    g.setColour (col::answer);
    g.setFont (fb);
    g.drawText (b, t.removeFromLeft (wb + 6), juce::Justification::centredLeft, false);
    if (c.isNotEmpty())
    {
        t.removeFromLeft (10);
        g.setColour (sv > 0 ? col::text : col::muted);
        g.drawText (c, t, juce::Justification::centredLeft, false);
    }
}

// ---------------- HintView ----------------
void HintView::paintBig (juce::Graphics& g)
{
    auto all = getLocalBounds().toFloat();
    glass (g, all, 18.0f, 1.0f, false);
    auto r = all.reduced (20, 14);
    const Zone* z = freq > 0 ? zoneFor (freq) : nullptr;
    if (z == nullptr)
    {
        g.setColour (col::text);
        g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        g.drawText (T ("Co robi pasmo?"), r.removeFromTop (28), juce::Justification::centredLeft);
        g.setColour (col::muted);
        g.setFont (juce::FontOptions (14.5f));
        g.drawFittedText (T ("Najedź myszką na kropkę albo pastylkę strefy: zobaczysz, jak to pasmo opisują realizatorzy, co słychać, gdy jest go za dużo i za mało, i gdzie siedzą instrumenty."),
                          r.toNearestInt(), juce::Justification::topLeft, 4, 1.0f);
        return;
    }
    // title row: frequency and Polish name; the studio terms in English, range and note under it
    const bool wide = r.getWidth() > 520;
    auto t = r.removeFromTop (wide ? 30 : 26);
    const juce::Font f1 (juce::FontOptions (wide ? 24.0f : 21.0f, juce::Font::bold)), f2 (juce::FontOptions (wide ? 21.0f : 18.0f, juce::Font::bold)), f3 (juce::FontOptions (15.0f, juce::Font::bold));
    const auto hz = hzName (freq);
    const float w1 = juce::GlyphArrangement::getStringWidth (f1, hz) + 12.0f, w2 = juce::GlyphArrangement::getStringWidth (f2, z->name) + 14.0f;
    g.setColour (col::answer); g.setFont (f1); g.drawText (hz, t.removeFromLeft (w1), juce::Justification::centredLeft, false);
    g.setColour (col::text);   g.setFont (f2); g.drawFittedText (z->name, t.removeFromLeft (juce::jmin (w2, t.getWidth())).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    auto sub = wide ? t : r.removeFromTop (18);
    const float we = juce::GlyphArrangement::getStringWidth (f3, z->en) + 14.0f;
    g.setColour (col::gold); g.setFont (f3); g.drawText (z->en, sub.removeFromLeft (we), juce::Justification::centredLeft, false);
    g.setColour (col::muted); g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText (hzName (z->lo) + T (" – ") + hzName (z->hi) + T (",  nuta ") + noteName (freq), sub.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    g.setColour (col::text.withAlpha (0.8f)); g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText (z->what, r.removeFromTop (18).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
    r.removeFromTop (3);
    // too much / too little, the part that matters while listening
    const int cut = z->tip.indexOf (T ("Za mało:"));
    const auto more = (cut > 0 ? z->tip.substring (0, cut) : z->tip).trim(), less = cut > 0 ? z->tip.substring (cut).trim() : juce::String();
    // English studio words right next to the Polish ones ("Too much: muddy, cloudy.  Too little: cold, hollow.")
    const int ecut = z->enWhat.indexOf ("Too little:");
    auto enPart = [] (juce::String t) { t = t.fromFirstOccurrenceOf (":", false, false).trim(); return t.trimCharactersAtEnd ("."); };
    const auto enMore = enPart (ecut > 0 ? z->enWhat.substring (0, ecut) : z->enWhat), enLess = ecut > 0 ? enPart (z->enWhat.substring (ecut)) : juce::String();
    auto line = [&] (const juce::String& txt, const juce::String& en, juce::Colour c)
    {
        auto lr = r.removeFromTop (20);
        const int colon = txt.indexOfChar (':');
        const auto head = txt.substring (0, colon + 1);
        const auto body = txt.substring (colon + 1).trim().trimCharactersAtEnd (".");
        const juce::Font hb (juce::FontOptions (15.0f, juce::Font::bold)), fb (juce::FontOptions (15.0f)), fe (juce::FontOptions (14.0f, juce::Font::bold));
        const float hw = juce::GlyphArrangement::getStringWidth (hb, head) + 8.0f;
        g.setColour (c); g.setFont (hb); g.drawText (head, lr.removeFromLeft (hw), juce::Justification::centredLeft, false);
        const float ew = en.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (fe, en) + 4.0f;
        const float bw = juce::jmin (juce::GlyphArrangement::getStringWidth (fb, body) + 16.0f, juce::jmax (60.0f, lr.getWidth() - ew - 10.0f));
        g.setColour (col::text); g.setFont (fb); g.drawFittedText (body, lr.removeFromLeft (bw).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
        lr.removeFromLeft (10);
        g.setColour (col::gold); g.setFont (fe); g.drawFittedText (en, lr.toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
    };
    line (more, enMore, col::task);
    if (less.isNotEmpty()) line (less, enLess, col::clean);
    r.removeFromTop (2);
    g.setColour (col::muted);
    g.setFont (juce::FontOptions (12.5f, juce::Font::italic));
    g.drawFittedText (z->ex, r.removeFromTop (17).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
}

void HintView::paint (juce::Graphics& g)
{
    if (big) { paintBig (g); return; }
    auto r = getLocalBounds().toFloat().reduced (14, 12);
    g.setColour (col::muted);
    g.setFont (juce::FontOptions (13.5f));
    g.drawText (T ("Podpowiedź"), r.removeFromTop (18), juce::Justification::centredLeft);
    r.removeFromTop (4);
    const Zone* z = freq > 0 ? zoneFor (freq) : nullptr;
    if (z == nullptr)
    {
        g.setColour (col::text.withAlpha (0.8f));
        g.setFont (juce::FontOptions (14.5f));
        g.drawFittedText (T ("Najedź na kropkę pasma, a zobaczysz, za co ono odpowiada i jak brzmi za dużo albo za mało.\n\nHover a band dot to see what it does and how too much or too little sounds."), r.toNearestInt(), juce::Justification::topLeft, 8, 1.0f);
        return;
    }
    g.setColour (col::text);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText (hzName (freq) + "  " + z->name, r.removeFromTop (26), juce::Justification::centredLeft);
    g.setColour (col::gold);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (z->en, r.removeFromTop (18), juce::Justification::centredLeft);
    g.setColour (col::muted);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (juce::String ((int) z->lo) + T ("–") + (z->hi >= 1000 ? juce::String (z->hi / 1000.0f, 1).replaceCharacter ('.', ',') + " kHz" : juce::String ((int) z->hi) + " Hz"), r.removeFromTop (18), juce::Justification::centredLeft);
    g.setColour (col::muted);
    g.drawText (T ("Nuta na fortepianie: ") + noteName (freq) + (noteMidi (freq) > 108 ? T (" (ponad klawiaturą)") : juce::String()), r.removeFromTop (18), juce::Justification::centredLeft);
    r.removeFromTop (6);
    g.setColour (col::text.withAlpha (0.9f));
    g.setFont (juce::FontOptions (14.5f));
    juce::AttributedString as;
    as.append (z->what + "\n", juce::Font (juce::FontOptions (14.5f)), col::text.withAlpha (0.9f));
    as.append (z->tip + "\n", juce::Font (juce::FontOptions (14.5f)), col::answer);
    as.append (z->enWhat, juce::Font (juce::FontOptions (13.5f, juce::Font::italic)), col::muted);
    as.setWordWrap (juce::AttributedString::byWord);
    as.setLineSpacing (3.0f);
    as.draw (g, r);
}

// ---------------- Result ----------------
void ResultView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    glass (g, r, 18.0f, 1.0f, false);
    const auto sc = perfect ? col::good : col::bad;
    if (shown)
    {
        g.setColour (sc.withAlpha (0.7f));
        g.drawRoundedRectangle (r.reduced (0.75f), 18.0f, 1.5f);
    }
    auto a = r.reduced (20, 14);
    if (! shown)
    {
        g.setColour (col::text);
        g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        g.drawFittedText (question, a.removeFromTop (a.getHeight() * 0.55f).toNearestInt(), juce::Justification::bottomLeft, 2, 0.85f);
        a.removeFromTop (6);
        g.setColour (note.isNotEmpty() ? col::bad : col::muted);
        g.setFont (juce::FontOptions (14.5f));
        g.drawFittedText (note.isNotEmpty() ? note : T ("Pociągnij kropki w górę albo w dół, potem Sprawdź (Enter)"), a.toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
        return;
    }
    auto scr = a.removeFromRight (96);
    g.setColour (sc);
    g.setFont (juce::FontOptions (44.0f, juce::Font::bold));
    g.drawText (juce::String (pts), scr.removeFromTop (scr.getHeight() * 0.68f), juce::Justification::centredBottom);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (perfect ? T ("pkt, dobrze") : T ("pkt, źle"), scr, juce::Justification::centredTop);
    a = a.reduced (0, 10);
    auto l1 = a.removeFromTop (a.getHeight() * 0.5f);
    auto tag = [&] (juce::Rectangle<float> row, const juce::String& label, const juce::String& txt, juce::Colour c)
    {
        auto lab = row.removeFromLeft (52).withSizeKeepingCentre (44, 22);
        g.setColour (c);
        g.fillRoundedRectangle (lab, 11.0f);
        g.setColour (col::onAccent);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (label, lab, juce::Justification::centred);
        g.setColour (col::text);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawFittedText (txt, row.reduced (8, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
    };
    tag (l1, "EQ", taskTxt, col::task);
    tag (a, T ("TY"), ansTxt, sc);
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
    sideBtn.setWantsKeyboardFocus (false);
    sideBtn.getProperties().set ("fontSize", 18.0f);
    sideBtn.getProperties().set ("radius", 10.0f);
    sideBtn.onClick = [this] { setSideHidden (! sideHidden); };
    addAndMakeVisible (sideBtn);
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
    inLbl.setText ("IN", juce::dontSendNotification); styleLabel (inLbl, 13.0f, col::muted);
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
    outLbl.setText (T ("Głośność"), juce::dontSendNotification); styleLabel (outLbl, 13.0f, col::muted);
    addAndMakeVisible (outLbl);
    outDevLbl.setText (T ("Wyjście"), juce::dontSendNotification); styleLabel (outDevLbl, 14.0f, col::muted);
    addAndMakeVisible (outDevLbl);
    outBox.setWantsKeyboardFocus (false);
    outBox.setTooltip (T ("Gdzie gra Ear Trainer. Systemowe = to, co wybrane w macOS (nigdy BlackHole)."));
    outBox.onChange = [this]
    {
        const int id = outBox.getSelectedId();
        outChoice = id >= 2 && id - 2 < outNames.size() ? outNames[id - 2] : juce::String();
        saveSettings();
        applyOutput();
    };
    addAndMakeVisible (outBox);

    // ---- page 1: player
    srcCard.title = T ("Źródło dźwięku");
    optCard.title = T ("Opcje odsłuchu");
    sourceGrid.setOptions ({ { T ("Spotify"), 1 }, { T ("Szum różowy"), 2 } });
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
    glassBtn.setButtonText (T ("Przenikanie pulpitu (po restarcie)"));
    glassBtn.onClick = [this] { saveSettings(); };
    glassBtn.setWantsKeyboardFocus (false);
    addAndMakeVisible (glassBtn);
    noChangeBtn.setButtonText (T ("Pytania bez zmiany"));
    noChangeBtn.onClick = [this] { saveSettings(); };
    for (auto* b : { &matchBtn, &autoEqBtn, &noChangeBtn }) b->setWantsKeyboardFocus (false);
    teacherBtn.setButtonText (T ("Tryb nauczyciela"));
    teacherBtn.setWantsKeyboardFocus (false);
    teacherBtn.onClick = [this] { setTeacherMode (teacherBtn.getToggleState()); saveSettings(); };
    addAndMakeVisible (teacherBtn);

    // ---- teacher panel
    tstore.load();
    teacherTitle.setText (T ("Tryb nauczyciela"), juce::dontSendNotification);
    styleLabel (teacherTitle, 17.0f, col::text, true);
    styleLabel (roundLbl, 14.0f, col::gold, true);
    roundLbl.setJustificationType (juce::Justification::centredRight);
    styleLabel (stepLbl, 13.5f, col::muted);
    stepLbl.setText (T ("Poziom w górę co"), juce::dontSendNotification);
    styleLabel (teacherNote, 13.0f, col::muted);
    teacherNote.setJustificationType (juce::Justification::topLeft);
    teacherNote.setText (T ("Klik na uczniu = +1. Kto pierwszy zbierze 5, dostaje (5), a jak ma już piątkę, to (6). Wtedy nowa tura i poziom w górę. Prawy klik: zmień imię, usuń."), juce::dontSendNotification);
    classBox.setWantsKeyboardFocus (false);
    classBox.onChange = [this]
    {
        const int id = classBox.getSelectedId();
        if (id > 0) { tstore.current = id - 1; tstore.save(); refreshTeacher(); }
    };
    yearBox.setWantsKeyboardFocus (false);
    yearBox.setTooltip (T ("Rok szkolny"));
    yearBox.onChange = [this]
    {
        const auto y = yearBox.getText();
        for (int i = 0; i < (int) tstore.classes.size(); ++i)
            if (tstore.classes[(size_t) i].year == y) { tstore.current = i; break; }
        tstore.save();
        refreshTeacher();
    };
    for (auto* b : { &addClassBtn, &addStudentBtn, &newRoundBtn, &csvBtn })
    {
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", 13.5f);
        b->getProperties().set ("radius", 8.0f);
    }
    addClassBtn.setButtonText (T ("Klasa…"));
    addStudentBtn.setButtonText (T ("+ Uczeń"));
    newRoundBtn.setButtonText (T ("Nowa tura"));
    csvBtn.setButtonText (T ("Zapisz CSV"));
    csvBtn.setTooltip (T ("Zestawienie całej zabawy na Biurko (CSV)"));
    addClassBtn.onClick = [this] { classMenu(); };
    addStudentBtn.onClick = [this] { addStudentDialog(); };
    newRoundBtn.onClick = [this] { endRound(); };
    csvBtn.onClick = [this]
    {
        auto f = tstore.exportCsv();
        teacherNote.setText (f.existsAsFile() ? T ("Zapisane na Biurku: ") + f.getFileName() : T ("Najpierw wybierz klasę."), juce::dontSendNotification);
    };
    viewGrid.setOptions ({ { T ("Ta tura"), 1 }, { T ("Zestawienie"), 2 } });
    viewGrid.fontSize = 14.0f;
    viewGrid.setSelected (1, false);
    viewGrid.onChange = [this] (int id) { slist.summary = id == 2; slist.repaint(); };
    stepGrid.setOptions ({ { "1", 1 }, { "3", 3 }, { "5", 5 }, { T ("nie"), 0 } });
    stepGrid.fontSize = 14.0f;
    stepGrid.onChange = [this] (int) { saveSettings(); };
    slist.store = &tstore;
    slist.onPlus = [this] (int i) { award (i, 1); };
    slist.onMinus = [this] (int i) { award (i, -1); };
    slist.onMenu = [this] (int i) { studentMenu (i); };
    sview.setViewedComponent (&slist, false);
    sview.setScrollBarsShown (true, false);
    sview.setScrollBarThickness (8);
    for (juce::Component* c : { (juce::Component*) &teacherTitle, (juce::Component*) &roundLbl, (juce::Component*) &classBox, (juce::Component*) &addClassBtn,
                                (juce::Component*) &addStudentBtn, (juce::Component*) &newRoundBtn, (juce::Component*) &csvBtn, (juce::Component*) &viewGrid,
                                (juce::Component*) &stepGrid, (juce::Component*) &stepLbl, (juce::Component*) &teacherNote, (juce::Component*) &sview, (juce::Component*) &yearBox })
        addChildComponent (c);
    addAndMakeVisible (spotify);
    pages[PagePlayer] = { &srcCard, &optCard, &sourceGrid, &audioBtn, &routeHelp, &deviceInfo, &matchBtn, &autoEqBtn, &noChangeBtn };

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
    for (int n = 3; n <= 20; ++n) bo.push_back ({ juce::String (n), n });
    bo.push_back ({ T ("23"), 23 });
    bo.push_back ({ T ("31"), 31 });
    bandsGrid.setOptions (bo, 7);
    std::vector<ChoiceGrid::Opt> co;
    for (int n = 1; n <= 5; ++n) co.push_back ({ juce::String (n), n });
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
    actionBtn.setColour (juce::TextButton::buttonColourId, col::accent);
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
    hint.setText (T ("Kropki pasm ciągniesz w górę albo w dół. Klik na kropce ją zdejmuje. Spacja: czysty / EQ, Enter: sprawdź i dalej, N: pomiń.\nDrag band dots up or down, click a dot to clear it. Space: clean / EQ, Enter: check and next, N: skip."), juce::dontSendNotification);
    styleLabel (hint, 14.0f, col::muted);
    hint.setJustificationType (juce::Justification::centred);
    board.onChange = [this] { resultView.note = {}; updateUi(); };
    board.onHover = [this] (float f)
    {
        static const juce::String keys = hint.getText();
        if (f > 0)
        {
            hintView.freq = f; hintView.repaint();
            zoneCard.freq = f; zoneCard.repaint();
            hint.setText (keys, juce::dontSendNotification);
            hint.setColour (juce::Label::textColourId, col::muted);
        }
        else { hint.setText (keys, juce::dontSendNotification); hint.setColour (juce::Label::textColourId, col::muted); }
    };
    addAndMakeVisible (hintView);
    zoneCard.big = true;
    addAndMakeVisible (zoneCard);
    resultView.setVisible (false);
    board.onTooMany = [this]
    {
        hint.setText (T ("Masz już ") + juce::String (corrCount()) + T (" zaznaczone. Odznacz któreś, żeby wybrać inne.\nYou already have ") + juce::String (corrCount()) + T (" selected. Clear one to pick another."), juce::dontSendNotification);
        hint.setColour (juce::Label::textColourId, col::task);
    };
    pages[PageTraining] = { &actionBtn, &skipBtn, &listenBox, &view, &zoneCard, &toolGrid, &toolLbl, &hint, &board };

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
                                (juce::Component*) &statCard, (juce::Component*) &startBtn, (juce::Component*) &routeHelp, (juce::Component*) &stats, (juce::Component*) &resetStatsBtn, (juce::Component*) &view })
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
    noChangeBtn.setToggleState (props->getBoolValue ("noChange", true), juce::dontSendNotification);
    glassBtn.setToggleState (props->getBoolValue ("vibrancy", true), juce::dontSendNotification);
    teacherBtn.setToggleState (props->getBoolValue ("teacher", false), juce::dontSendNotification);
    stepGrid.setSelected (props->getIntValue ("teacherStep", 3), false);
    sideHidden = props->getBoolValue ("sideHidden", false);
    outGain.setValue (props->getDoubleValue ("outGain", -6.0), juce::dontSendNotification);
    outChoice = props->getValue ("outDev", {});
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
        refreshOutputs (true);
        applyOutput();
    }
    else
    {
        outBox.addItem (T ("Systemowe (domyślne)"), 1);
        outBox.setSelectedId (1, juce::dontSendNotification);
        engine.prepare (48000.0);
    }

    setLevel (props->getIntValue ("level7", 1));
    setSize (teacherOn() ? 1620 : 1300, 860);
    refreshTeacher();
    setTeacherMode (teacherOn());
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

// Output used when "Systemowe" is picked: the macOS default output, but never BlackHole
// (Spotify plays into BlackHole, playing back into it would loop).
juce::String MainComponent::systemOutput (juce::AudioIODeviceType* type) const
{
    const auto outs = type->getDeviceNames (false);
    const int di = type->getDefaultDeviceIndex (false);
    if (juce::isPositiveAndBelow (di, outs.size()) && ! outs[di].containsIgnoreCase ("BlackHole")) return outs[di];
    for (auto& name : outs) if (name.containsIgnoreCase ("MacBook") || name.containsIgnoreCase (T ("Głośniki")) || name.containsIgnoreCase ("Speakers")) return name;
    for (auto& name : outs) if (! name.containsIgnoreCase ("BlackHole")) return name;
    return {};
}

void MainComponent::refreshOutputs (bool force)
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    type->scanForDevices();
    const auto names = type->getDeviceNames (false);
    const auto sys = systemOutput (type);
    if (! force && names == outNames && sys == lastSys) return;
    outNames = names;
    lastSys = sys;
    outBox.clear (juce::dontSendNotification);
    outBox.addItem (T ("Systemowe") + (sys.isNotEmpty() ? T (" (") + sys + ")" : juce::String()), 1);
    outBox.addSeparator();
    for (int i = 0; i < names.size(); ++i)
        outBox.addItem (names[i], i + 2);
    const int idx = outChoice.isEmpty() ? -1 : names.indexOf (outChoice);
    outBox.setSelectedId (idx >= 0 ? idx + 2 : 1, juce::dontSendNotification);
}

void MainComponent::applyOutput()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    juce::String want = outChoice;
    if (want.isEmpty() || ! outNames.contains (want)) want = systemOutput (type);
    if (want.isEmpty()) return;
    auto setup = deviceManager.getAudioDeviceSetup();
    if (setup.outputDeviceName == want) return;
    setup.outputDeviceName = want;
    setup.outputChannels.clear(); setup.outputChannels.setRange (0, 2, true);
    setup.useDefaultOutputChannels = false;
    deviceManager.setAudioDeviceSetup (setup, true);
}

// ---------------- teacher mode ----------------
void MainComponent::setTeacherMode (bool on)
{
    teacherBtn.setToggleState (on, juce::dontSendNotification);
    refreshTeacher();
    for (juce::Component* c : { (juce::Component*) &teacherTitle, (juce::Component*) &roundLbl, (juce::Component*) &classBox, (juce::Component*) &addClassBtn,
                                (juce::Component*) &addStudentBtn, (juce::Component*) &newRoundBtn, (juce::Component*) &csvBtn, (juce::Component*) &viewGrid,
                                (juce::Component*) &stepGrid, (juce::Component*) &stepLbl, (juce::Component*) &teacherNote, (juce::Component*) &sview, (juce::Component*) &yearBox })
        c->setVisible (on);
    // make room for the panel: widen the window if the screen allows it
    if (auto* w = findParentComponentOfClass<juce::ResizableWindow>())
    {
        const int want = on ? 1640 : 1300;
        int maxW = 3000;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (w->getScreenBounds())) maxW = d->userArea.getWidth();
        const int nw = juce::jlimit (1240, maxW, want);
        if ((on && w->getWidth() < nw) || (! on && w->getWidth() > 1300 && w->getWidth() <= 1640)) w->setSize (nw, w->getHeight());
    }
    resized();
    repaint();
}

void MainComponent::refreshTeacher()
{
    const auto years = tstore.years();
    const auto cy = tstore.currentYear();
    yearBox.clear (juce::dontSendNotification);
    for (int i = 0; i < years.size(); ++i) yearBox.addItem (years[i], i + 1);
    yearBox.setTextWhenNothingSelected (TeacherStore::thisSchoolYear());
    if (years.contains (cy)) yearBox.setSelectedId (years.indexOf (cy) + 1, juce::dontSendNotification);
    classBox.clear (juce::dontSendNotification);
    for (int i = 0; i < (int) tstore.classes.size(); ++i)
        if (tstore.classes[(size_t) i].year == cy) classBox.addItem (tstore.classes[(size_t) i].name, i + 1);
    if (tstore.current >= 0) classBox.setSelectedId (tstore.current + 1, juce::dontSendNotification);
    else classBox.setTextWhenNothingSelected (T ("brak klasy"));
    auto* c = tstore.cls();
    roundLbl.setText (c ? T ("Tura ") + juce::String (c->rounds) : juce::String(), juce::dontSendNotification);
    slist.setSize (juce::jmax (10, sview.getWidth() - 10), juce::jmax (sview.getHeight(), slist.rows() * StudentList::rowH));
    slist.repaint();
}

void MainComponent::award (int i, int delta)
{
    auto* c = tstore.cls();
    if (c == nullptr || ! juce::isPositiveAndBelow (i, (int) c->students.size())) return;
    auto& s = c->students[(size_t) i];
    if (delta < 0 && s.round <= 0) return;
    s.round += delta;
    s.total = juce::jmax (0, s.total + delta);
    if (delta > 0 && s.round >= kRoundTarget)
    {
        // first student to 5 points wins the round: grade (5), or (6) when they already have a 5;
        // everybody starts the next round from zero and the exercise goes one level up
        const int grade = nextGrade (s);
        s.grades.add (grade);
        const auto who = s.name;
        for (auto& x : c->students) x.round = 0;
        c->rounds++;
        tstore.save();
        if (level < kLevels) setLevel (level + 1);
        refreshTeacher();
        teacherNote.setText (who + T (" dostaje (") + juce::String (grade) + T (")! Tura ") + juce::String (c->rounds) + T (", poziom ") + levelName (level) + ".",
                             juce::dontSendNotification);
        return;
    }
    tstore.save();
    refreshTeacher();
    teacherNote.setText (delta > 0 ? s.name + T (": +1, w tej turze ") + juce::String (s.round) + "/" + juce::String (kRoundTarget)
                                   : s.name + T (": cofnięty punkt"), juce::dontSendNotification);
}

void MainComponent::endRound()
{
    auto* c = tstore.cls();
    if (c == nullptr) return;
    dialog = std::make_unique<juce::AlertWindow> (T ("Nowa tura"), T ("Zakończyć turę ") + juce::String (c->rounds) + T ("? Oceny z tej tury trafią do zestawienia, punkty tury się wyzerują."), juce::MessageBoxIconType::NoIcon);
    dialog->addButton (T ("Zakończ turę"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1)
            if (auto* cc = tstore.cls())
            {
                for (auto& s : cc->students) { if (gradeFor (s.round) > 0) s.grades.add (gradeFor (s.round)); s.round = 0; }
                cc->rounds++;
                awardCount = 0;
                tstore.save();
                refreshTeacher();
                teacherNote.setText (T ("Tura ") + juce::String (cc->rounds) + T (". Punkty od zera, zestawienie zostaje."), juce::dontSendNotification);
            }
        juce::MessageManager::callAsync ([this] { dialog.reset(); });
    }), false);
}

void MainComponent::classMenu()
{
    juce::PopupMenu m;
    m.addItem (1, T ("Nowa klasa…"));
    m.addItem (2, T ("Zmień nazwę tej klasy…"), tstore.cls() != nullptr);
    m.addItem (3, T ("Importuj klasy z pliku…"));
    m.addSeparator();
    m.addItem (4, T ("Usuń tę klasę"), tstore.cls() != nullptr);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&addClassBtn), [this] (int r)
    {
        if (r == 1) addClassDialog();
        if (r == 2) renameClassDialog();
        if (r == 3) importClasses();
        if (r == 4 && tstore.cls() != nullptr)
        {
            dialog = std::make_unique<juce::AlertWindow> (T ("Usunąć klasę?"), tstore.cls()->label() + T (" zniknie razem z uczniami i punktami. Zapisz wcześniej CSV, jeśli chcesz zachować wyniki."), juce::MessageBoxIconType::WarningIcon);
            dialog->addButton (T ("Usuń"), 1);
            dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
            dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int rr)
            {
                if (rr == 1 && tstore.cls() != nullptr)
                {
                    tstore.classes.erase (tstore.classes.begin() + tstore.current);
                    tstore.current = tstore.classes.empty() ? -1 : 0;
                    tstore.save();
                    refreshTeacher();
                }
                juce::MessageManager::callAsync ([this] { dialog.reset(); });
            }), false);
        }
    });
}

void MainComponent::renameClassDialog()
{
    auto* c = tstore.cls();
    if (c == nullptr) return;
    dialog = std::make_unique<juce::AlertWindow> (T ("Zmień nazwę klasy"), juce::String(), juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("year", c->year, T ("Rok szkolny"));
    dialog->addTextEditor ("name", c->name, T ("Klasa"));
    dialog->addButton (T ("Zapisz"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1)
            if (auto* cc = tstore.cls())
            {
                const auto y = dialog->getTextEditorContents ("year").trim(), n = dialog->getTextEditorContents ("name").trim();
                if (y.isNotEmpty()) cc->year = y;
                if (n.isNotEmpty()) cc->name = n;
                tstore.save();
                refreshTeacher();
            }
        juce::MessageManager::callAsync ([this] { dialog.reset(); });
    }), false);
}

void MainComponent::importClasses()
{
    chooser = std::make_unique<juce::FileChooser> (T ("Wybierz plik z klasami (klasy.json)"),
                                                   juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        const int n = tstore.importFrom (f);
        tstore.save();
        refreshTeacher();
        teacherNote.setText (T ("Zaimportowano uczniów: ") + juce::String (n), juce::dontSendNotification);
    });
}

void MainComponent::addClassDialog()
{
    dialog = std::make_unique<juce::AlertWindow> (T ("Nowa klasa"), T ("Rok szkolny i nazwa klasy, np. 2026/2027 i 3A"), juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("year", tstore.currentYear().isNotEmpty() ? tstore.currentYear() : TeacherStore::thisSchoolYear(), T ("Rok szkolny"));
    dialog->addTextEditor ("name", {}, T ("Klasa"));
    dialog->addButton (T ("Dodaj"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1)
        {
            SchoolClass c;
            c.year = dialog->getTextEditorContents ("year").trim();
            c.name = dialog->getTextEditorContents ("name").trim();
            if (c.name.isNotEmpty())
            {
                tstore.classes.push_back (c);
                tstore.current = (int) tstore.classes.size() - 1;
                tstore.save();
                refreshTeacher();
            }
        }
        juce::MessageManager::callAsync ([this] { dialog.reset(); });
    }), false);
}

void MainComponent::addStudentDialog (int renameIdx)
{
    auto* c = tstore.cls();
    if (c == nullptr) { addClassDialog(); return; }
    const bool rename = juce::isPositiveAndBelow (renameIdx, (int) c->students.size());
    dialog = std::make_unique<juce::AlertWindow> (rename ? T ("Zmień imię") : T ("Nowy uczeń"),
                                                  rename ? juce::String() : T ("Imię i nazwisko. Kilku naraz: oddziel przecinkami."), juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("name", rename ? c->students[(size_t) renameIdx].name : juce::String(), T ("Uczeń"));
    dialog->addButton (rename ? T ("Zapisz") : T ("Dodaj"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this, renameIdx, rename] (int r)
    {
        auto* cc = tstore.cls();
        if (r == 1 && cc != nullptr)
        {
            const auto txt = dialog->getTextEditorContents ("name").trim();
            if (rename) { if (txt.isNotEmpty()) cc->students[(size_t) renameIdx].name = txt; }
            else
            {
                juce::StringArray names; names.addTokens (txt, ",;\n", {});
                for (auto& n : names) if (n.trim().isNotEmpty()) { Student s; s.name = n.trim(); cc->students.push_back (s); }
            }
            tstore.save();
            refreshTeacher();
        }
        juce::MessageManager::callAsync ([this] { dialog.reset(); });
    }), false);
}

void MainComponent::studentMenu (int i)
{
    juce::PopupMenu m;
    m.addItem (1, T ("Zmień imię"));
    m.addItem (2, T ("Usuń z listy"));
    m.showMenuAsync (juce::PopupMenu::Options(), [this, i] (int r)
    {
        auto* c = tstore.cls();
        if (c == nullptr || ! juce::isPositiveAndBelow (i, (int) c->students.size())) return;
        if (r == 1) addStudentDialog (i);
        if (r == 2)
        {
            dialog = std::make_unique<juce::AlertWindow> (T ("Usunąć ucznia?"), c->students[(size_t) i].name + T (" zniknie z listy razem z punktami."), juce::MessageBoxIconType::WarningIcon);
            dialog->addButton (T ("Usuń"), 1);
            dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
            dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this, i] (int rr)
            {
                auto* cc = tstore.cls();
                if (rr == 1 && cc != nullptr && juce::isPositiveAndBelow (i, (int) cc->students.size()))
                {
                    cc->students.erase (cc->students.begin() + i);
                    tstore.save();
                    refreshTeacher();
                }
                juce::MessageManager::callAsync ([this] { dialog.reset(); });
            }), false);
        }
    });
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
    props->setValue ("noChange", noChangeBtn.getToggleState());
    props->setValue ("vibrancy", glassBtn.getToggleState());
    props->setValue ("outGain", outGain.getValue());
    props->setValue ("outDev", outChoice);
    props->setValue ("teacher", teacherBtn.getToggleState());
    props->setValue ("teacherStep", stepGrid.getSelected());
    props->setValue ("level7", level);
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
        if (outBox.getTooltip() != t) outBox.setTooltip (t);
    }
    // follow the macOS default output (and new / removed devices) every ~2 s
    if (audioOpen && ++outPoll >= 60)
    {
        outPoll = 0;
        refreshOutputs (false);
        applyOutput();
    }
}

int MainComponent::corrCount() const { return juce::jlimit (1, 5, corrGrid.getSelected()); }
int MainComponent::bandCount() const { return juce::jmax (corrCount() + 1, bandsGrid.getSelected()); }
float MainComponent::currentGain() const { return (float) juce::jmax (3, gainGrid.getSelected()); }
float MainComponent::currentQ() const { return juce::jmax (5, qGrid.getSelected()) / 10.0f; }

// Level L: L+2 bands from the thirds (3..20, then 31) and L correction points (max 10).
void MainComponent::setLevel (int l)
{
    level = juce::jlimit (1, kLevels, l);
    bandsGrid.setSelected (levelBands (level));
    corrGrid.setSelected (levelCorr (level));
    rebuildBands();
    saveSettings();
    newQuestion();
}

void MainComponent::rebuildBands()
{
    board.setBands (importantBands (bandCount()));
    board.dirMode = dirGrid.getSelected();
    board.maxSel = corrCount();
    board.gainDb = currentGain();
    if (corrGrid.getSelected() != corrCount()) corrGrid.setSelected (corrCount());
    if (bandsGrid.getSelected() != bandCount()) bandsGrid.setSelected (bandCount());
    view.setMarks (board.freqs);
    const int b = bandCount(), c = corrCount();
    bool isLevel = levelBands (level) == b && levelCorr (level) == c;
    for (int n = 1; n <= kLevels && ! isLevel; ++n)
        if (levelBands (n) == b && levelCorr (n) == c) { level = n; isLevel = true; }
    levelVal.setText (isLevel ? levelName (level) : T ("–"), juce::dontSendNotification);
    const juce::String pk = c == 1 ? T (" punkt korekcji") : c < 5 ? T (" punkty korekcji") : T (" punktów korekcji");
    levelInfo.setText ((b == 1 ? T ("1 pasmo") : juce::String (b) + (b < 5 ? T (" pasma") : T (" pasm"))) + "\n" + juce::String (c) + pk + (isLevel ? juce::String() : T (", własne")), juce::dontSendNotification);
    info.exercise = isLevel ? T ("Poziom ") + levelName (level) : T ("Własne");
    const int tm = typeMode();
    info.exerciseSub = juce::String (b) + "/" + juce::String (c) + T (", ±") + juce::String ((int) currentGain()) + " dB";
    (void) tm;
    info.repaint();
}

void MainComponent::newQuestion()
{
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
    if (noChangeBtn.getToggleState() && (mt() % 100) < 15) taskMoves.clear(); // ~15%: nothing changed
    engine.setTask (taskMoves);
    engine.setAnswer ({});
    checked = false;
    board.clear();
    board.dirMode = dirMode;
    board.maxSel = k;
    board.gainDb = currentGain();
    board.q = currentQ();
    toolGrid.setOptions ({ { "Bell", 1 + Bell }, { "Low shelf", 1 + LowShelf }, { "High shelf", 1 + HighShelf } });
    if (tm == 1) setTool (Bell);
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
    board.listen = (int) l;
    board.repaint();
}

void MainComponent::checkAnswer()
{
    if (checked || board.selectedCount() > corrCount()) return;
    std::vector<EqMove> ans;
    std::vector<int> ansCol;
    for (size_t i = 0; i < board.freqs.size(); ++i)
        if (board.sel[i] != 0) { ans.push_back ({ board.freqs[i], board.sel[i] * currentGain(), currentQ(), board.selType[i] }); ansCol.push_back ((int) i); }
    engine.setAnswer (ans);

    std::vector<int> per, pair;
    int pts = scoreMulti (taskMoves, ans, &per, &pair);
    if (taskMoves.empty()) pts = ans.empty() ? 100 : 0;
    checked = true;
    board.locked = true;
    ++answeredCount;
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
    if (taskMoves.empty()) allExact = pts == 100;
    const bool correct = allExact && ans.size() == taskMoves.size();
    // one point for a fully correct answer, zero otherwise
    pts = correct ? 1 : 0;
    ptsSum += pts;
    last50.push_back (pts * 100);
    while (last50.size() > 50) last50.pop_front();
    allExact = correct;
    board.verdict = correct ? 1 : 0;
    board.task = taskMoves;
    board.showTask = true;
    board.noChange = taskMoves.empty();
    board.score = pts;
    board.repaint();
    if (allExact) { ++exact; ++streak; bestStreak = juce::jmax (bestStreak, streak); }
    else streak = 0;

    auto describe = [] (const std::vector<EqMove>& mv)
    {
        auto sorted = mv;
        std::sort (sorted.begin(), sorted.end(), [] (auto& a, auto& b) { return a.freq < b.freq; });
        juce::String out;
        if (sorted.empty()) return T ("bez zmiany");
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
    view.score = pts * 100;
    view.setCurves (true, taskMoves, true, ans);
    updateUi();
}

void MainComponent::updateUi()
{
    const int k = corrCount();
    actionBtn.setButtonText (checked ? T ("Następne") : T ("Sprawdź"));
    actionBtn.setEnabled (true);
    skipBtn.setVisible (! checked);
    listenBox.answerEnabled = checked;
    listenBox.repaint();

    const int dm = dirGrid.getSelected();
    juce::String dirTxt = dm == 1 ? T ("podbite") : dm == 2 ? T ("wycięte") : T ("zmienione");
    juce::String q = T ("Pytanie ") + juce::String (qCount) + ":  ";
    if (k == 1) q << T ("które pasmo jest ") << dirTxt;
    else if (k < 5) q << T ("które ") << k << T (" pasma są ") << dirTxt;
    else q << T ("które ") << k << T (" pasm jest ") << dirTxt;
    q << (noChangeBtn.getToggleState() ? T (", a może nic?") : T ("?"));
    if (! checked && k > 1) q << T ("   (") << board.selectedCount() << " / " << k << ")";
    resultView.question = q;
    resultView.repaint();

    int tot = -1;
    if (! last50.empty()) { int s = 0; for (int x : last50) s += x; tot = s / (int) last50.size(); }
    info.total = answeredCount > 0 ? juce::String (ptsSum) + " / " + juce::String (answeredCount) + "  (" + juce::String (juce::roundToInt (100.0 * ptsSum / answeredCount)) + "%)" : T ("–");
    info.quizzes = juce::String (answeredCount);
    info.repaint();

    stats.answered = answeredCount;
    stats.avg = answeredCount ? juce::roundToInt (100.0 * ptsSum / answeredCount) : 0;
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
    if (c == juce::KeyPress::tabKey) { setSideHidden (! sideHidden); return true; }
    if (c == juce::KeyPress::spaceKey) { setListen (listenState == Listen::Clean ? Listen::Task : Listen::Clean); return true; }
    if (c == juce::KeyPress::returnKey) { if (checked) newQuestion(); else checkAnswer(); return true; }
    const auto ch = juce::CharacterFunctions::toLowerCase (kp.getTextCharacter());
    if (ch == 'n') { newQuestion(); return true; }
    if (ch == 'm') { setListen (Listen::Answer); return true; }
    if (ch == 'c') { setListen (Listen::Clean); return true; }
    if (ch == 'e') { setListen (Listen::Task); return true; }
    if (typeMode() >= 2)
    {
        if (ch == 'b') { setTool (Bell); return true; }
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
    o.dialogBackgroundColour = col::solid;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void MainComponent::paint (juce::Graphics& g)
{
    if (translucent)
    {
        // the desktop shows through (macOS dark blur behind the window): a graphite tint on top
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff202124).withAlpha (0.55f), 0, 0, juce::Colour (0xff141517).withAlpha (0.70f), 0, (float) getHeight(), false));
        g.fillAll();
    }
    else
    {
        if (wall.getWidth() != getWidth() || wall.getHeight() != getHeight())
        {
            wall = juce::Image (juce::Image::RGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
            juce::Graphics w (wall);
            const float W = (float) getWidth(), H = (float) getHeight();
            juce::ColourGradient base (col::wallTop, 0, 0, col::wallLow, W * 0.3f, H, false);
            base.addColour (0.55, col::wallMid);
            w.setGradientFill (base);
            w.fillAll();
            auto blob = [&] (float cx, float cy, float rad, juce::Colour c)
            {
                w.setGradientFill (juce::ColourGradient (c, cx, cy, c.withAlpha (0.0f), cx + rad, cy, true));
                w.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
            };
            blob (W * 0.80f, H * 0.10f, W * 0.55f, juce::Colours::white.withAlpha (0.05f));
            blob (W * 0.20f, H * 0.95f, W * 0.45f, juce::Colour (0xffe9c54b).withAlpha (0.025f));
        }
        g.drawImageAt (wall, 0, 0);
    }

    auto shadow = [&] (juce::Rectangle<float> r, float rad)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.08f));
            g.fillRoundedRectangle (r.expanded ((float) i * 2.5f).translated (0, (float) i * 2.5f), rad + i * 2.5f);
        }
    };
    if (! sidePanel.isEmpty())
    {
        shadow (sidePanel, 24.0f);
        glass (g, sidePanel, 24.0f, 1.0f, false);
    }
    for (auto& gr : groups)
    {
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.fillRoundedRectangle (gr, 14.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawRoundedRectangle (gr.reduced (0.5f), 14.0f, 1.0f);
    }
    for (juce::Component* c : { (juce::Component*) &listenBox, (juce::Component*) &view, (juce::Component*) &board })
        shadow (c->getBounds().toFloat(), 18.0f);
    if (! teacherPanel.isEmpty()) { shadow (teacherPanel, 22.0f); glass (g, teacherPanel, 22.0f, 1.0f, false); }
    shadow (ioPill, ioPill.getHeight() * 0.5f);
    glass (g, ioPill, ioPill.getHeight() * 0.5f, 1.0f, false);
}

void MainComponent::setSideHidden (bool h)
{
    sideHidden = h;
    if (props != nullptr) props->setValue ("sideHidden", h);
    resized();
    repaint();
}

std::vector<juce::Component*> MainComponent::sideComponents()
{
    return { &logo, &audioBtn, &sourceGrid, &outDevLbl, &outBox, &deviceInfo, &levelDown, &levelUp, &levelVal, &levelInfo,
             &bandsLbl, &bandsGrid, &corrLbl, &corrGrid, &typeLbl, &typeGrid, &gainLbl, &gainGrid, &dirLbl, &dirGrid, &qLbl, &qGrid,
             &teacherBtn, &noChangeBtn, &matchBtn, &autoEqBtn, &glassBtn, &hintView };
}

void MainComponent::resized()
{
    auto r = getLocalBounds();
    const int side = sideHidden ? 0 : kSide;
    sidePanel = sideHidden ? juce::Rectangle<float>() : juce::Rectangle<int> (14, 14, kSide - 28, getHeight() - 28).toFloat();
    sideBtn.setButtonText (juce::String (juce::CharPointer_UTF8 (sideHidden ? "\xe2\x80\xba" : "\xe2\x80\xb9")));
    sideBtn.setTooltip (sideHidden ? T ("Pokaż ustawienia (Tab)") : T ("Schowaj ustawienia, większy wykres (Tab)"));
    groups.clear();
    auto L = sidePanel.toNearestInt().reduced (16, 18);
    logo.setBounds (L.removeFromTop (62).reduced (6, 0));
    L.removeFromTop (10);
    auto lab = [&] (juce::Label& l) { l.setBounds (L.removeFromTop (18)); L.removeFromTop (5); };
    auto group = [&] (int h) { auto gr = L.removeFromTop (h); groups.push_back (gr.toFloat()); L.removeFromTop (10); return gr.reduced (12, 9); };

    auto g1 = group (88);
    auto srow = g1.removeFromTop (32);
    audioBtn.setBounds (srow.removeFromRight (78));
    srow.removeFromRight (8);
    sourceGrid.setBounds (srow);
    g1.removeFromTop (6);
    auto orow = g1.removeFromTop (30);
    outDevLbl.setBounds (orow.removeFromLeft (62));
    outBox.setBounds (orow);
    deviceInfo.setBounds ({});

    auto g2 = group (58);
    auto step = g2.removeFromLeft (140);
    levelDown.setBounds (step.removeFromLeft (34).withSizeKeepingCentre (34, 34));
    levelUp.setBounds (step.removeFromRight (34).withSizeKeepingCentre (34, 34));
    levelVal.setBounds (step);
    g2.removeFromLeft (12);
    levelInfo.setBounds (g2);

    const int gh = 26;
    auto g3 = group (6 * 21 + 3 * gh + 12 + 5 * gh + 5 * 7 + 18);
    auto sub = [&] (juce::Label& l, ChoiceGrid& gr, int h)
    {
        l.setBounds (g3.removeFromTop (17)); g3.removeFromTop (4);
        gr.setBounds (g3.removeFromTop (h)); g3.removeFromTop (7);
    };
    sub (bandsLbl, bandsGrid, 3 * gh + 12);
    sub (corrLbl, corrGrid, gh);
    sub (typeLbl, typeGrid, gh);
    sub (gainLbl, gainGrid, gh);
    sub (dirLbl, dirGrid, gh);
    sub (qLbl, qGrid, gh);
    (void) lab;

    auto g4 = group (5 * 26 + 16);
    for (auto* b : { &teacherBtn, &noChangeBtn, &matchBtn, &autoEqBtn, &glassBtn }) b->setBounds (g4.removeFromTop (26));
    if (L.getHeight() > 60) { groups.push_back (L.toFloat()); hintView.setBounds (L); hintView.setVisible (true); }
    else hintView.setVisible (false);
    for (juce::Component* c : sideComponents()) c->setVisible (! sideHidden);
    if (sideHidden) { groups.clear(); hintView.setVisible (false); }
    else
    {
        sideBtn.setBounds (juce::Rectangle<int> (kSide - 28 - 2 - 34, 26, 32, 32));
        logo.setBounds (logo.getBounds().withTrimmedRight (34));
    }

    // main area
    auto m = r.withTrimmedLeft (side).reduced (sideHidden ? 14 : 2, 14).withTrimmedRight (sideHidden ? 0 : 12);
    auto top = m.removeFromTop (52);
    if (sideHidden)
    {
        // the logo with the version number moves into the header
        sideBtn.setBounds (top.removeFromLeft (36).withSizeKeepingCentre (34, 34));
        top.removeFromLeft (10);
        logo.setVisible (true);
        logo.setBounds (top.removeFromLeft (190).withSizeKeepingCentre (190, 52));
        top.removeFromLeft (14);
    }
    auto io = top.removeFromRight (340);
    ioPill = io.toFloat().reduced (0, 4);
    auto iin = io.reduced (22, 0);
    inLbl.setBounds (iin.removeFromLeft (22));
    inMeter.setBounds (iin.removeFromLeft (70).withSizeKeepingCentre (70, 6));
    iin.removeFromLeft (16);
    outLbl.setBounds (iin.removeFromLeft (62));
    outGain.setBounds (iin.withSizeKeepingCentre (iin.getWidth(), 24));
    info.setBounds (top.withTrimmedRight (12));
    m.removeFromTop (14);
    if (teacherOn())
    {
        auto tp = m.removeFromRight (330);
        m.removeFromRight (14);
        layoutTeacher (tp);
    }
    else teacherPanel = {};
    layoutTraining (m);
}

void MainComponent::layoutTeacher (juce::Rectangle<int> tp)
{
    teacherPanel = tp.toFloat();
    auto r = tp.reduced (14, 14);
    auto t = r.removeFromTop (26);
    roundLbl.setBounds (t.removeFromRight (80));
    teacherTitle.setBounds (t);
    r.removeFromTop (8);
    auto c = r.removeFromTop (30);
    addClassBtn.setBounds (c.removeFromRight (70));
    c.removeFromRight (6);
    yearBox.setBounds (c.removeFromLeft (112));
    c.removeFromLeft (6);
    classBox.setBounds (c);
    r.removeFromTop (8);
    viewGrid.setBounds (r.removeFromTop (30));
    r.removeFromTop (8);
    auto sp = r.removeFromBottom (140);
    spotify.setBounds (sp);
    r.removeFromBottom (10);
    teacherNote.setBounds (r.removeFromBottom (54));
    r.removeFromBottom (4);
    stepLbl.setBounds ({}); stepGrid.setBounds ({});
    auto bb = r.removeFromBottom (30);
    const int w3 = (bb.getWidth() - 12) / 3;
    addStudentBtn.setBounds (bb.removeFromLeft (w3)); bb.removeFromLeft (6);
    newRoundBtn.setBounds (bb.removeFromLeft (w3)); bb.removeFromLeft (6);
    csvBtn.setBounds (bb);
    r.removeFromBottom (8);
    sview.setBounds (r);
    slist.setSize (r.getWidth() - 10, juce::jmax (r.getHeight(), slist.rows() * StudentList::rowH));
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
    auto row1 = m.removeFromTop (150);
    auto act = row1.removeFromLeft (170);
    actionBtn.setBounds (act.removeFromTop (96));
    act.removeFromTop (10);
    skipBtn.setBounds (act);
    row1.removeFromLeft (14);
    listenBox.setBounds (row1.removeFromLeft (300));
    row1.removeFromLeft (14);
    resultView.setBounds ({});
    zoneCard.setBounds (row1);

    m.removeFromTop (14);
    auto bottom = m.removeFromBottom (teacherOn() ? 70 : 92);
    if (! teacherOn()) { spotify.setBounds (bottom.removeFromRight (420)); bottom.removeFromRight (14); }
    hint.setBounds (bottom);
    m.removeFromBottom (4);
    if (toolGrid.isVisible())
    {
        auto t = m.removeFromTop (34);
        toolGrid.setBounds (t.removeFromRight (360));
        toolLbl.setBounds (t.removeFromRight (190));
        m.removeFromTop (10);
    }
    board.setBounds (m);
}
} // namespace sl
