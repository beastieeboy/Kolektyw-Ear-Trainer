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
          T ("Za dużo: dudniąco, grubo, tłusto.  Za mało: cienko, bez ciała."),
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

// ---------------- Progress ----------------
void Progress::answer (bool correct)
{
    if (days.empty() || days.back().date != today()) days.push_back ({ today(), 0, 0 });
    while (days.size() > 60) days.erase (days.begin());
    days.back().asked++;
    if (correct) { days.back().right++; ++streak; best = juce::jmax (best, streak); }
    else streak = 0;
}

juce::String Progress::toText() const
{
    juce::Array<juce::var> d, f;
    for (auto& x : days) d.add (juce::var (juce::Array<juce::var> { x.date, x.right, x.asked }));
    for (auto& [k, v] : perFreq) f.add (juce::var (juce::Array<juce::var> { k, v.first, v.second }));
    auto* o = new juce::DynamicObject();
    o->setProperty ("days", d); o->setProperty ("bands", f);
    o->setProperty ("streak", streak); o->setProperty ("best", best); o->setProperty ("skipped", skipped);
    return juce::JSON::toString (juce::var (o), true);
}

void Progress::fromText (const juce::String& t)
{
    *this = {};
    const auto v = juce::JSON::parse (t);
    auto num = [] (const juce::var& x) { return juce::jlimit (0, 1000000, (int) x); };
    if (auto* d = v["days"].getArray())
        for (auto& x : *d)
            if (x.size() == 3 && num (x[1]) <= num (x[2])) days.push_back ({ x[0].toString(), num (x[1]), num (x[2]) });
    if (auto* f = v["bands"].getArray())
        for (auto& x : *f)
            if (x.size() == 3 && num (x[2]) <= num (x[1])) perFreq[num (x[0])] = { num (x[1]), num (x[2]) };
    streak = num (v["streak"]); best = juce::jmax (streak, num (v["best"])); skipped = num (v["skipped"]);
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
    const bool roomy = getWidth() > 660;
    item (T ("Ćwiczenie"), exercise, roomy ? exerciseSub : juce::String(), col::text, false);
    item (label, total, {}, col::answer, false);
    item (T ("Seria"), streak, {}, col::text, true);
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
    g.drawFittedText (tip.getWidth() < 118.0f ? T ("Spacja: zmiana\nM: moja odp.") : T ("Spacja: czysty ⇄ EQ\nM: moja odpowiedź"), tip.toNearestInt(), juce::Justification::centred, 2);
}

void ListenBox::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 3; ++i)
        if (seg (i).contains (e.position) && onPick) { onPick ((Listen) i); return; }
}

// ---------------- BandBoard (interactive EQ graph with draggable dots) ----------------
juce::Rectangle<float> BandBoard::plot() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (52).withTrimmedRight (30).withTrimmedTop (52).withTrimmedBottom (104);
}

float BandBoard::xFor (double f) const
{
    auto a = plot();
    return a.getX() + a.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0));
}

float BandBoard::yFor (double db) const
{
    auto a = dbArea();
    return a.getCentreY() - (float) juce::jlimit ((double) -range, (double) range, db) / range * a.getHeight() * 0.5f;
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

BandBoard::Mark BandBoard::mark (int i) const
{
    const size_t k = (size_t) i;
    if (verdict < 0) return sel[k] != 0 ? Mark::Mine : Mark::None;
    if (sel[k] != 0) return sel[k] == truth[k] && selType[k] == truthType[k] ? Mark::Hit : Mark::Wrong;
    return truth[k] != 0 ? Mark::Missed : Mark::None;
}

juce::Colour BandBoard::markCol (Mark m)
{
    switch (m)
    {
        case Mark::Mine:   return col::answer;
        case Mark::Hit:    return col::good;
        case Mark::Wrong:  return col::bad;
        case Mark::Missed: return col::task;
        case Mark::None:   break;
    }
    return juce::Colours::white;
}

// zone pills on the graph itself, two rows in the strip above +dB
std::vector<std::pair<juce::Rectangle<float>, const Zone*>> BandBoard::zonePills (const juce::Font& zf) const
{
    std::vector<std::pair<juce::Rectangle<float>, const Zone*>> v;
    auto a = plot();
    float rowEnd[2] = { a.getX() - 4.0f, a.getX() - 4.0f };
    int k = 0;
    for (auto& z : zones())
    {
        const float x0 = juce::jmax (a.getX(), xFor (z.lo)), x1 = juce::jmin (a.getRight(), xFor (z.hi));
        const float w = juce::jmax (x1 - x0 - 4.0f, juce::GlyphArrangement::getStringWidth (zf, z.name) + 18.0f);
        const float cx = juce::jlimit (a.getX() + w * 0.5f, a.getRight() - w * 0.5f, (x0 + x1) * 0.5f);
        auto pill = juce::Rectangle<float> (w, 24.0f).withCentre ({ cx, a.getY() + 16.0f + (float) (k % 2) * 28.0f });
        if (pill.getX() < rowEnd[k % 2] + 4.0f) pill.setLeft (rowEnd[k % 2] + 4.0f);   // never on top of the previous one
        rowEnd[k % 2] = pill.getRight();
        v.push_back ({ pill, &z });
        ++k;
    }
    return v;
}

static juce::Font pillFont (float width) { return juce::Font (juce::FontOptions (width < 640.0f ? 11.5f : 13.0f, juce::Font::bold)); }

const Zone* BandBoard::pillAt (juce::Point<float> p) const
{
    for (auto& [r, z] : zonePills (pillFont (plot().getWidth()))) if (r.contains (p)) return z;
    return nullptr;
}

// after the check the scale grows when neighbouring moves add up past the edge
void BandBoard::fitRange()
{
    double peak = 0;
    for (auto& mv : { task, answerMoves() })
    {
        Cascade cs; cs.set (fs, mv);
        for (double f = 20.0; f <= juce::jmin (20000.0, fs * 0.49); f *= 1.03) peak = juce::jmax (peak, std::abs (cs.magnitudeDb (fs, f)));
    }
    range = peak <= 12.5 ? 13.0f : peak <= 18.5 ? 19.0f : peak <= 24.5 ? 25.0f : 37.0f;
}

void BandBoard::mouseMove (const juce::MouseEvent& e)
{
    const Zone* pz = pillAt (e.position);
    const int h = pz != nullptr ? -1 : hitIndex (e.position);
    const int d = h >= 0 && ! locked ? dirFor (e.position.y) : 0;
    const bool moved = h >= 0 && e.position.getDistanceFrom (mouse) > 0.5f;
    mouse = e.position;
    const Zone* z = pz != nullptr ? pz : h >= 0 ? zoneFor (freqs[(size_t) h]) : nullptr;
    if (h != hover || d != hoverDir || z != hoverZone)
    {
        hover = h; hoverDir = d; hoverZone = z;
        if (z != nullptr && onHover) onHover (h >= 0 ? freqs[(size_t) h] : -1.0f, z);
        repaint();
    }
    else if (moved) repaint();
    setMouseCursor (h >= 0 && ! locked && dbArea().expanded (0, 8).contains (e.position) ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

// A marked band keeps its filter while it is moved; only a new mark takes the chosen tool.
int BandBoard::typeFor (int idx) const
{
    if (sel[(size_t) idx] != 0) return selType[(size_t) idx];
    if (dragIdx == idx && startSel != 0) return startType;
    if (autoType) return freqs[(size_t) idx] < 1000.0f ? LowShelf : HighShelf;
    return tool;
}

void BandBoard::showCursor()
{
    hover = cursor; hoverDir = 0;
    hoverZone = zoneFor (freqs[(size_t) cursor]);
    mouse = { xFor (freqs[(size_t) cursor]), yFor (sel[(size_t) cursor] * gainDb) };
    if (onHover) onHover (freqs[(size_t) cursor], hoverZone);
    repaint();
}

void BandBoard::moveCursor (int step)
{
    const int n = (int) freqs.size();
    if (n == 0 || dragIdx >= 0) return;
    const int from = hover >= 0 ? hover : cursor;
    cursor = juce::isPositiveAndBelow (from, n) ? juce::jlimit (0, n - 1, from + step) : step > 0 ? 0 : n - 1;
    showCursor();
}

bool BandBoard::nudge (int dir)
{
    if (locked || dragIdx >= 0) return false;
    if (hover >= 0) cursor = hover;
    if (! juce::isPositiveAndBelow (cursor, (int) freqs.size())) { moveCursor (1); return true; }
    setSel (cursor, juce::jlimit (-1, 1, sel[(size_t) cursor] + dir));
    showCursor();
    return true;
}

void BandBoard::removeAtCursor()
{
    if (hover >= 0) cursor = hover;
    if (juce::isPositiveAndBelow (cursor, (int) freqs.size()) && ! locked) { setSel (cursor, 0); showCursor(); }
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
    if (sel[(size_t) idx] == dir) return;
    selType[(size_t) idx] = typeFor (idx);
    sel[(size_t) idx] = dir;
    repaint();
    if (onChange) onChange();
}

// click helper used by tests: same direction again removes the dot
void BandBoard::toggle (int idx, int dir)
{
    if (idx < 0 || idx >= (int) sel.size()) return;
    if (dirMode == 1) dir = 1;
    if (dirMode == 2) dir = -1;
    setSel (idx, sel[(size_t) idx] == dir ? 0 : dir);
}

void BandBoard::mouseDown (const juce::MouseEvent& e)
{
    mouse = e.position;
    // zone pills and the frequency labels only describe; the answer is given inside the dB area
    dragIdx = locked || ! dbArea().expanded (0, 8).contains (e.position) ? -1 : hitIndex (e.position);
    if (dragIdx < 0) return;
    startSel = sel[(size_t) dragIdx];
    startType = selType[(size_t) dragIdx];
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
    if (dragIdx >= 0 && e.getDistanceFromDragStart() < 4 && startSel != 0 && dirFor (e.position.y) == startSel)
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
    const bool narrow = head.getWidth() < 640.0f;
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
    if (! narrow) legItem (ansCol, T ("Ty"));
    if (showTask && ! narrow) legItem (col::task, T ("EQ"));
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
    const int dbStep = range > 14.0f ? 6 : 3;
    for (int db = -36; db <= 36; db += dbStep)
    {
        if (std::abs ((float) db) > range) continue;
        g.setColour (db == 0 ? col::gridStrong : (db % 6 == 0 ? col::grid.withMultipliedAlpha (1.6f) : col::grid));
        g.drawHorizontalLine ((int) yFor (db), a.getX(), a.getRight());
        {
            g.setColour (col::muted);
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), (int) a.getX() - 44, (int) yFor (db) - 8, 36, 16, juce::Justification::right);
        }
    }

    const int focus = dragIdx >= 0 ? dragIdx : hover;
    const Zone* fz = focus >= 0 ? zoneFor (freqs[(size_t) focus]) : hoverZone;
    paintZoneOnPlot (g, a, fz);

    {
        const juce::Font zf = pillFont (a.getWidth());
        for (auto& [pill, zp] : zonePills (zf))
        {
            // the most important mark inside the zone: a mistake, then a missed band, then a hit
            Mark m = Mark::None;
            auto rank = [] (Mark x) { return x == Mark::Wrong ? 4 : x == Mark::Missed ? 3 : x == Mark::Hit ? 2 : x == Mark::Mine ? 1 : 0; };
            for (int i = 0; i < n; ++i)
                if (zoneFor (freqs[(size_t) i]) == zp && rank (mark (i)) > rank (m)) m = mark (i);
            const juce::Colour tint = markCol (m);
            const bool on = m != Mark::None;
            if (fz == zp)
            {
                g.setColour (col::answer);
                g.fillRoundedRectangle (pill, 12.0f);
                g.setColour (col::onAccent);
            }
            else
            {
                g.setColour (col::bg.withAlpha (0.55f));
                g.fillRoundedRectangle (pill, 12.0f);
                g.setColour (tint.withAlpha (on ? 0.20f : 0.07f));
                g.fillRoundedRectangle (pill, 12.0f);
                g.setColour (tint.withAlpha (on ? 0.75f : 0.14f));
                g.drawRoundedRectangle (pill.reduced (0.5f), 12.0f, 1.0f);
                g.setColour (on ? col::text : col::text.withAlpha (0.72f));
            }
            g.setFont (zf);
            g.drawText (zp->name, pill, juce::Justification::centred, false);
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
        const Mark mk = mark (i);
        const bool on = mk != Mark::None;
        const juce::Colour lc = markCol (mk);
        if (slant && minGap < 17.0f && (i % 2) == 1 && ! hov && ! on) continue;   // too dense: every other label
        const juce::String lt = freqName (freqs[(size_t) i]);
        const juce::Font lf (juce::FontOptions (fs, juce::Font::bold));
        const float lw = juce::GlyphArrangement::getStringWidth (lf, lt) + 12.0f;
        if (! slant)
        {
            auto pill = juce::Rectangle<float> (lw, fs + 9.0f).withCentre ({ x, a.getBottom() + 22.0f });
            g.setColour (hov || on ? lc.withAlpha (0.18f) : juce::Colours::white.withAlpha (0.07f));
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
            if (hov || on)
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
        Cascade cs; cs.set (fs, mv);
        juce::Path p;
        for (float x = a.getX(); x <= a.getRight(); x += 2.0f)
        {
            const double f = 20.0 * std::pow (1000.0, (x - a.getX()) / (double) a.getWidth());
            const float y = yFor (cs.magnitudeDb (fs, juce::jmin (f, fs * 0.49)));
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
        g.drawText (T ("Bez zmiany"), dbArea().withHeight (dbArea().getHeight() * 0.4f), juce::Justification::centred);
    }

    // dashed lines: task dot -> the answer dot it was paired with
    float dashes[] = { 5.0f, 5.0f };
    for (int i = 0; i < n && ! truth.empty(); ++i)
    {
        const int j = pairCol[(size_t) i];
        if (truth[(size_t) i] == 0 || j < 0 || j == i || sel[(size_t) j] == 0) continue;
        juce::Point<float> p0 (xFor (freqs[(size_t) i]), yFor (truth[(size_t) i] * gainDb)), p1 (xFor (freqs[(size_t) j]), yFor (sel[(size_t) j] * gainDb));
        juce::Path pth; pth.startNewSubPath (p0);
        if (p0.y == p1.y)   // an arc, so several pairs at the same height stay apart
            pth.quadraticTo ((p0.x + p1.x) * 0.5f, p0.y + (p0.y < yFor (0) ? 1.0f : -1.0f) * juce::jmin (70.0f, std::abs (p1.x - p0.x) * 0.35f), p1.x, p1.y);
        else pth.lineTo (p1);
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

    auto typeTag = [&] (float x, int dir, int type, juce::Colour c)
    {
        if (type == Bell) return;
        g.setColour (c);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (type == LowShelf ? "LS" : "HS", (int) x - 20, (int) yFor (dir * gainDb) + (dir > 0 ? -30 : 14), 40, 16, juce::Justification::centred);
    };
    for (int i = 0; i < n; ++i)
    {
        const size_t k = (size_t) i;
        const float x = xFor (freqs[k]);
        const int sv = sel[k], tr = truth[k];
        const Mark mk = mark (i);

        // hover ghosts at +gain / -gain
        if (hover == i && ! locked && dragIdx < 0)
            for (int d : { 1, -1 })
            {
                if ((dirMode == 1 && d < 0) || (dirMode == 2 && d > 0) || sv == d) continue;
                dot ({ x, yFor (d * gainDb) }, col::answer.withAlpha (hoverDir == d ? 0.9f : 0.45f), 7.0f, false, false);
            }

        // what it really was: an orange ring (hits already sit on it)
        if (tr != 0 && mk != Mark::Hit)
        {
            dot ({ x, yFor (tr * gainDb) }, col::task, sv == tr ? 14.0f : 10.0f, false, false);
            if (sv != tr) typeTag (x, tr, truthType[k], col::task);
            else if (truthType[k] != selType[k])   // right place, wrong filter: say which one it was
            {
                g.setColour (col::task);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.drawText (truthType[k] == LowShelf ? "LS" : truthType[k] == HighShelf ? "HS" : "Bell", (int) x + 17, (int) yFor (tr * gainDb) - 8, 40, 16, juce::Justification::left);
            }
        }
        if (sv != 0)
        {
            const juce::Point<float> c (x, yFor (sv * gainDb));
            dot (c, markCol (mk), dragIdx == i || verdict >= 0 ? 11.0f : 9.0f, true, dragIdx == i || mk == Mark::Hit);
            typeTag (x, sv, selType[k], markCol (mk));
            if (verdict >= 0)   // tick or cross on my own dot
            {
                juce::Path p;
                if (mk == Mark::Hit) { p.startNewSubPath (c.x - 4.5f, c.y); p.lineTo (c.x - 1.2f, c.y + 3.6f); p.lineTo (c.x + 4.8f, c.y - 3.6f); }
                else { p.startNewSubPath (c.x - 3.8f, c.y - 3.8f); p.lineTo (c.x + 3.8f, c.y + 3.8f); p.startNewSubPath (c.x + 3.8f, c.y - 3.8f); p.lineTo (c.x - 3.8f, c.y + 3.8f); }
                g.setColour (col::onAccent);
                g.strokePath (p, juce::PathStrokeType (2.4f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
            }
        }
        else if (tr == 0)
            dot ({ x, yFor (0) }, hover == i ? col::answer : locked ? col::dim : col::muted, 5.0f, false, false);
    }

    paintTip (g, focus);
}

// the frequency range of the hovered band's zone, lit on the graph itself
void BandBoard::paintZoneOnPlot (juce::Graphics& g, juce::Rectangle<float> a, const Zone* z)
{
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
    auto pill = juce::Rectangle<float> (w, 26.0f).withCentre ({ juce::jlimit (a.getX() + w * 0.5f, a.getRight() - w * 0.5f, (x0 + x1) * 0.5f), a.getBottom() - 18.0f });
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
    std::vector<Mark> lit (128, Mark::None);
    for (int i = 0; i < (int) freqs.size(); ++i)
        if (mark (i) != Mark::None) lit[(size_t) juce::jlimit (0, 127, noteMidi (freqs[(size_t) i]))] = mark (i);
    const int fm = focus >= 0 ? noteMidi (freqs[(size_t) focus]) : -1;
    auto litCol = [&] (int m) -> juce::Colour
    {
        if (m == fm) return col::answer;
        const Mark mk = lit[(size_t) juce::jlimit (0, 127, m)];
        return mk == Mark::None ? juce::Colour() : markCol (mk);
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
        if (m % 12 == 0 && k.getWidth() >= 14.0f)
        {
            g.setColour (lc.isTransparent() ? juce::Colour (0xff6b6760) : col::onAccent);
            g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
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
    const int sv = locked ? truth[(size_t) focus] : sel[(size_t) focus];   // after the check: what it really was
    const juce::String a = hzName (f);
    const juce::String b = noteName (f) + (noteMidi (f) > 108 ? T (" (ponad fortepianem)") : juce::String());
    const juce::String c = sv != 0 ? (sv > 0 ? "+" : T ("−")) + juce::String (juce::roundToInt (gainDb)) + " dB" : juce::String();
    const juce::Font fa (juce::FontOptions (17.0f, juce::Font::bold)), fb (juce::FontOptions (14.0f, juce::Font::bold));
    const float wa = juce::GlyphArrangement::getStringWidth (fa, a), wb = juce::GlyphArrangement::getStringWidth (fb, b), wc = c.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (fb, c) + 14.0f;
    const float w = wa + wb + wc + 52.0f, h = 32.0f;
    const float x = xFor (f);
    auto r = juce::Rectangle<float> (w, h).withPosition (x + 16.0f, mouse.y - h - 12.0f);
    if (r.getRight() > getWidth() - 6.0f) r.setX (x - 16.0f - w);
    r.setY (juce::jlimit (dbArea().getY(), dbArea().getBottom() - h, r.getY()));   // stays under the zone pills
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
void HintView::paint (juce::Graphics& g)
{
    auto all = getLocalBounds().toFloat();
    glass (g, all, 18.0f, 1.0f, false);
    auto r = all.reduced (20, 14);
    const Zone* z = zone;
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
    const auto hz = freq > 0 ? hzName (freq) : hzName (z->lo) + T (" – ") + hzName (z->hi);
    const float w1 = juce::GlyphArrangement::getStringWidth (f1, hz) + 12.0f, w2 = juce::GlyphArrangement::getStringWidth (f2, z->name) + 14.0f;
    g.setColour (col::answer); g.setFont (f1); g.drawText (hz, t.removeFromLeft (w1), juce::Justification::centredLeft, false);
    g.setColour (col::text);   g.setFont (f2); g.drawFittedText (z->name, t.removeFromLeft (juce::jmin (w2, t.getWidth())).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    auto sub = wide ? t : r.removeFromTop (18);
    const float we = juce::GlyphArrangement::getStringWidth (f3, z->en) + 14.0f;
    g.setColour (col::gold); g.setFont (f3); g.drawText (z->en, sub.removeFromLeft (we), juce::Justification::centredLeft, false);
    g.setColour (col::muted); g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText ((freq > 0 ? hzName (z->lo) + T (" – ") + hzName (z->hi) + T (",  nuta ") + noteName (freq) : juce::String()), sub.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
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
        const float pw = juce::GlyphArrangement::getStringWidth (fb, body) + 6.0f, avail = lr.getWidth() - 12.0f;
        const float bw = pw + ew <= avail ? pw : juce::jmax (40.0f, avail * pw / (pw + ew));   // both languages shrink alike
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

// ---------------- StatusLine ----------------
void StatusLine::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (8, 0);
    if (checked)
    {
        auto row = [&] (const juce::String& label, const juce::String& txt, juce::Colour c)
        {
            auto line = r.removeFromTop (26);
            g.setColour (col::muted);
            g.setFont (juce::FontOptions (16.0f));
            g.drawText (label, line.removeFromLeft (52), juce::Justification::centredLeft, false);
            g.setColour (c);
            g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
            g.drawFittedText (txt, line.toNearestInt(), juce::Justification::centredLeft, 1, 0.55f);
        };
        row (T ("Było"), was, col::task);
        row (T ("Ty"), mine, correct ? col::good : col::bad);
    }
    else
    {
        g.setColour (warn ? col::task : col::text);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawFittedText (main, r.removeFromTop (30).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
    }
    g.setColour (problem.isNotEmpty() ? col::bad : col::muted);
    g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText (problem.isNotEmpty() ? problem : small, r.removeFromTop (34).toNearestInt(), juce::Justification::topLeft, 2, 0.8f);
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

static constexpr int kSide = 360;

MainComponent::MainComponent (bool openAudio)
{
    setLookAndFeel (&look);
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    setWantsKeyboardFocus (true);

    juce::PropertiesFile::Options po;
    po.applicationName = "Kolektyw Ear Trainer";
    po.filenameSuffix = ".settings";
    po.osxLibrarySubFolder = "Application Support";
    if (TeacherStore::folderOverride() != juce::File())
        props = std::make_unique<juce::PropertiesFile> (TeacherStore::folderOverride().getChildFile ("test.settings"), po);
    else
        props = std::make_unique<juce::PropertiesFile> (po);

    // ---- sidebar
    addAndMakeVisible (logo);
    sideBtn.setWantsKeyboardFocus (false);
    sideBtn.getProperties().set ("fontSize", 18.0f);
    sideBtn.getProperties().set ("radius", 10.0f);
    sideBtn.onClick = [this] { setSideHidden (! sideHidden); };
    addAndMakeVisible (sideBtn);
    // ---- top bar
    addAndMakeVisible (info);
    info.onClick = [this] { statsMenu(); };
    info.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (inMeter);
    inLbl.setText ("IN", juce::dontSendNotification); styleLabel (inLbl, 13.0f, col::muted);
    addAndMakeVisible (inLbl);
    outGain.setSliderStyle (juce::Slider::LinearHorizontal);
    outGain.setRange (-30.0, 6.0, 0.5);
    outGain.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);
    outGain.setTextValueSuffix (" dB");
    outGain.setColour (juce::Slider::textBoxTextColourId, col::text);
    outGain.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    outGain.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    outGain.setColour (juce::Slider::textBoxHighlightColourId, col::answer.withAlpha (0.3f));
    outGain.setWantsKeyboardFocus (false);
    outGain.setDoubleClickReturnValue (true, -6.0);
    outGain.setTooltip (T ("Dwuklik = -6 dB. Gdy napis obok świeci na pomarańczowo, sygnał jest za głośny i pracuje limiter."));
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
        failedPair = {};
        saveSettings();
        applyDevices();
    };
    addAndMakeVisible (outBox);

    // ---- player
    sourceGrid.setOptions ({ { T ("Spotify"), 1 }, { T ("Szum różowy"), 2 } });
    sourceGrid.fontSize = 15.5f;
    sourceGrid.onChange = [this] (int id) { engine.source = id - 1; saveSettings(); };
    audioBtn.setButtonText (T ("Audio…"));
    audioBtn.setWantsKeyboardFocus (false);
    audioBtn.onClick = [this] { showAudioSettings(); };
    matchBtn.setButtonText (T ("Wyrównaj głośność czysty / EQ"));
    matchBtn.onClick = [this] { engine.loudnessMatch = matchBtn.getToggleState(); saveSettings(); };
    autoEqBtn.setButtonText (T ("Nowe pytanie startuje od EQ"));
    autoEqBtn.onClick = [this] { saveSettings(); };
    glassBtn.setButtonText (T ("Przenikanie pulpitu (po restarcie)"));
    glassBtn.onClick = [this] { saveSettings(); };
    glassBtn.setWantsKeyboardFocus (false);
    addAndMakeVisible (glassBtn);
    noChangeBtn.setButtonText (T ("Pytania bez zmiany"));
    noChangeBtn.onClick = [this]
    {
        saveSettings();
        if (! checked && taskMoves.empty() && ! noChangeBtn.getToggleState()) newQuestion();   // this one would have no right answer any more
        else updateUi();
    };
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
    styleLabel (teacherNote, 13.0f, col::muted);
    teacherNote.setJustificationType (juce::Justification::topLeft);
    note (T ("Klik na uczniu = +1. Kto pierwszy zbierze 5, dostaje (5), a jak ma już piątkę, to (6). Wtedy nowa tura i poziom w górę. Pomyłka: Cofnij (Cmd+Z). Prawy klik: zmień imię, usuń."));
    classBox.setWantsKeyboardFocus (false);
    classBox.onChange = [this]
    {
        const int id = classBox.getSelectedId();
        if (id > 0) switchClass (id - 1);
    };
    yearBox.setWantsKeyboardFocus (false);
    yearBox.setTooltip (T ("Rok szkolny"));
    yearBox.onChange = [this]
    {
        const auto y = yearBox.getText();
        for (int i = 0; i < (int) tstore.classes.size(); ++i)
            if (tstore.classes[(size_t) i].year == y) { switchClass (i); break; }
    };
    for (auto* b : { &addClassBtn, &addStudentBtn, &newRoundBtn, &csvBtn, &undoBtn })
    {
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", 12.5f);
        b->getProperties().set ("radius", 8.0f);
    }
    addClassBtn.setButtonText (T ("Klasa…"));
    addStudentBtn.setButtonText (T ("+ Uczeń"));
    newRoundBtn.setButtonText (T ("Nowa tura"));
    csvBtn.setButtonText ("CSV");
    undoBtn.setButtonText (T ("Cofnij"));
    undoBtn.setTooltip (T ("Cofa ostatni punkt, ocenę, turę albo usunięcie (Cmd+Z)"));
    undoBtn.onClick = [this] { undoTeacher(); };
    undoBtn.setEnabled (false);
    csvBtn.setTooltip (T ("Zestawienie całej zabawy na Biurko (CSV)"));
    addClassBtn.onClick = [this] { classMenu(); };
    addStudentBtn.onClick = [this] { addStudentDialog(); };
    newRoundBtn.onClick = [this] { endRound(); };
    csvBtn.onClick = [this]
    {
        auto f = tstore.exportCsv();
        note (f.existsAsFile() ? T ("Zapisane na Biurku: ") + f.getFileName()
              : tstore.cls() == nullptr ? T ("Najpierw wybierz klasę.") : T ("Nie udało się zapisać na Biurku. Sprawdź zgodę na Biurko w Ustawieniach macOS."), ! f.existsAsFile(), true);
    };
    viewGrid.setOptions ({ { T ("Ta tura"), 1 }, { T ("Zestawienie"), 2 } });
    viewGrid.fontSize = 14.0f;
    viewGrid.setSelected (1, false);
    viewGrid.onChange = [this] (int id) { slist.summary = id == 2; slist.repaint(); };
    slist.store = &tstore;
    slist.onPlus = [this] (int i) { award (i, 1); };
    slist.onMinus = [this] (int i) { award (i, -1); };
    slist.onMenu = [this] (int i) { studentMenu (i); };
    sview.setViewedComponent (&slist, false);
    sview.setScrollBarsShown (true, false);
    sview.setScrollBarThickness (8);
    for (auto* c : teacherComponents()) addChildComponent (c);
    addAndMakeVisible (spotify);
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
    levelDown.onClick = [this] { stepLevel (-1); };
    levelUp.onClick = [this] { stepLevel (1); };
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
        gr->onChange = [this, gr] (int) { if (gr == &bandsGrid || gr == &corrGrid) levelUpPending = false; rebuildBands(); saveSettings(); newQuestion(); };
    // ---- training
    actionBtn.getProperties().set ("solid", true);
    actionBtn.getProperties().set ("fontSize", 22.0f);
    actionBtn.getProperties().set ("radius", 14.0f);
    actionBtn.setColour (juce::TextButton::buttonColourId, col::accent);
    actionBtn.setWantsKeyboardFocus (false);
    actionBtn.onClick = [this] { actionClick(); };
    skipBtn.setButtonText (T ("Pomiń pytanie  (N)"));
    skipBtn.getProperties().set ("fontSize", 13.0f);
    skipBtn.getProperties().set ("radius", 8.0f);
    skipBtn.setWantsKeyboardFocus (false);
    skipBtn.onClick = [this] { ++counting().skipped; saveProgress(); advance(); };
    listenBox.onPick = [this] (Listen l) { setListen (l); };
    toolLbl.setText (T ("Typ filtra odpowiedzi"), juce::dontSendNotification);
    styleLabel (toolLbl, 11.5f, col::muted, true);
    toolGrid.setOptions ({ { "Bell", 1 + Bell }, { "Low shelf", 1 + LowShelf }, { "High shelf", 1 + HighShelf } });
    toolGrid.accent = col::answer;
    toolGrid.fontSize = 14.5f;
    toolGrid.onChange = [this] (int id) { setTool (id - 1); };
    board.onChange = [this] { confirmIncomplete = false; updateUi(); };
    board.onHover = [this] (float f, const Zone* z) { zoneCard.show (f, z); };
    board.onTooMany = [this]
    {
        const int k = corrCount();
        status.main = T ("Masz już ") + juce::String (k) + (k < 5 ? T (" zaznaczone") : T (" zaznaczonych")) + T (". Zdejmij któreś, żeby wybrać inne.");
        status.warn = true;
        status.repaint();
    };
    for (juce::Component* c : { (juce::Component*) &bandsLbl, (juce::Component*) &corrLbl, (juce::Component*) &typeLbl, (juce::Component*) &gainLbl, (juce::Component*) &dirLbl, (juce::Component*) &qLbl,
                                (juce::Component*) &bandsGrid, (juce::Component*) &corrGrid, (juce::Component*) &typeGrid, (juce::Component*) &gainGrid, (juce::Component*) &dirGrid, (juce::Component*) &qGrid,
                                (juce::Component*) &levelVal, (juce::Component*) &levelInfo, (juce::Component*) &levelDown, (juce::Component*) &levelUp,
                                (juce::Component*) &sourceGrid, (juce::Component*) &audioBtn, (juce::Component*) &matchBtn, (juce::Component*) &autoEqBtn, (juce::Component*) &noChangeBtn,
                                (juce::Component*) &actionBtn, (juce::Component*) &skipBtn, (juce::Component*) &listenBox, (juce::Component*) &zoneCard, (juce::Component*) &status, (juce::Component*) &board })
        addAndMakeVisible (c);
    addChildComponent (toolGrid);
    addChildComponent (toolLbl);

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
    sideHidden = props->getBoolValue ("sideHidden", false);
    outGain.setValue (props->getDoubleValue ("outGain", -6.0), juce::dontSendNotification);
    progress.fromText (props->getValue ("progress"));
    classProgress.fromText (props->getValue ("progressClass"));
    outChoice = props->getValue ("outDev", {});
    inChoice = props->getValue ("inDev", {});
    engine.source = sourceGrid.getSelected() - 1;
    engine.loudnessMatch = matchBtn.getToggleState();
    engine.outGainDb = (float) outGain.getValue();

    if (openAudio) startAudio();
    else
    {
        outBox.addItem (T ("Systemowe (domyślne)"), 1);
        outBox.setSelectedId (1, juce::dontSendNotification);
        engine.prepare (48000.0);
    }

    const int savedBands = props->getIntValue ("bands", 0), savedCorr = props->getIntValue ("corr", 0);
    setLevel (props->getIntValue ("level7", 1));
    if (savedBands > 0 && savedCorr > 0 && (savedBands != levelBands (level) || savedCorr != levelCorr (level)))
    {
        setExercise (savedBands, savedCorr);   // a custom exercise comes back as it was
    }
    ready = true;
    lessonOn = teacherOn();
    if (teacherOn() && tstore.cls() != nullptr) switchClass (tstore.current);
    setSize (teacherOn() ? 1620 : 1300, 860);
    refreshTeacher();
    setTeacherMode (teacherOn());
    if (tstore.loadMessage.isNotEmpty()) note (tstore.loadMessage, true);
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    audioDlg.deleteAndZero();   // its device list still points at our deviceManager
    dialog.reset();
    spendLevelUp();   // the level promised to the class
    if (audioOpen)
    {
        deviceManager.removeChangeListener (this);
        deviceManager.removeAudioCallback (this);
        deviceManager.closeAudioDevice();
    }
    saveSettings();
    props->saveIfNeeded();
    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &look) juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

// ---------------- audio devices ----------------
#if JUCE_MAC
bool aggregateContainsBlackHole (const juce::String& deviceName);   // AudioDevices.mm
bool microphoneDenied();
bool currentKeyIsRepeat();                                           // AppleScript.mm
#else
static bool currentKeyIsRepeat() { return false; }
static bool microphoneDenied() { return false; }
static bool aggregateContainsBlackHole (const juce::String&) { return false; }
#endif
bool (*MainComponent::containsBlackHole) (const juce::String&) = aggregateContainsBlackHole;
bool (*MainComponent::keyIsRepeating)() = currentKeyIsRepeat;

// Playing into BlackHole (also through a Multi-Output Device that contains it) would feed our output
// straight back into our input.
static bool isLoopOutput (const juce::String& name)
{
    for (auto* cable : { "BlackHole", "VB-Cable", "Soundflower", "Loopback Audio" }) if (name.containsIgnoreCase (cable)) return true;
    return MainComponent::containsBlackHole (name);
}

// The app owns the device choice: input = BlackHole (or what was picked by hand in "Audio…"), never a
// microphone by accident; output = the choice from the list or the macOS default. JUCE falls back to default
// devices when one disappears, so until our own pair is back the input stays muted (engine.inputArmed).
void MainComponent::startAudio()
{
    engine.inputArmed = false;
    deviceManager.addAudioCallback (this);
    deviceManager.addChangeListener (this);
    audioOpen = true;
    deviceManager.getAvailableDeviceTypes();   // creates the list of device types
    refreshOutputs (true);
    applyDevices();
}

juce::String MainComponent::systemOutput (juce::AudioIODeviceType* type) const
{
    const auto outs = type->getDeviceNames (false);
    const int di = type->getDefaultDeviceIndex (false);
    if (juce::isPositiveAndBelow (di, outs.size()) && ! isLoopOutput (outs[di])) return outs[di];
    for (auto& name : outs) if (name.containsIgnoreCase ("MacBook") || name.containsIgnoreCase (T ("Głośniki")) || name.containsIgnoreCase ("Speakers")) return name;
    for (auto& name : outs) if (! isLoopOutput (name)) return name;
    return {};
}

void MainComponent::refreshOutputs (bool force)
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    type->scanForDevices();
    juce::StringArray names;
    for (auto& n : type->getDeviceNames (false)) if (! isLoopOutput (n)) names.add (n);
    const auto sys = systemOutput (type);
    if (! force && names == outNames && sys == lastSys) return;
    outNames = names;
    lastSys = sys;
    failedPair = {};
    outBox.clear (juce::dontSendNotification);
    outBox.addItem (T ("Systemowe") + (sys.isNotEmpty() ? T (" (") + sys + ")" : juce::String()), 1);
    outBox.addSeparator();
    for (int i = 0; i < names.size(); ++i)
        outBox.addItem (names[i], i + 2);
    const int idx = outChoice.isEmpty() ? -1 : names.indexOf (outChoice);
    outBox.setSelectedId (idx >= 0 ? idx + 2 : 1, juce::dontSendNotification);
}

void MainComponent::applyDevices()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;
    const auto ins = type->getDeviceNames (true);
    wantIn = ins.contains (inChoice) ? inChoice : juce::String();
    if (wantIn.isEmpty()) for (auto& n : ins) if (n.containsIgnoreCase ("BlackHole")) { wantIn = n; break; }
    wantOut = outChoice.isNotEmpty() && outNames.contains (outChoice) ? outChoice : systemOutput (type);

    const auto current = deviceManager.getAudioDeviceSetup();
    const bool open = deviceManager.getCurrentAudioDevice() != nullptr;
    const bool inputOk = open && current.inputDeviceName == wantIn && (wantIn.isEmpty() || ! current.inputChannels.isZero());
    if (inputOk && current.outputDeviceName == wantOut && ! current.outputChannels.isZero())
    {
        engine.inputArmed = wantIn.isNotEmpty();
        audioErr = {};
        return;
    }
    const auto pair = wantIn + "|" + wantOut;
    auto looksUsable = [&]
    {
        const std::unique_ptr<juce::AudioIODevice> probe (type->createDevice (wantOut, wantIn));
        return probe != nullptr && probe->getLastError().isEmpty() && ! probe->getAvailableSampleRates().isEmpty();
    };
    if (pair == failedPair && inputOk)
    {
        // the chosen output does not work, so the music goes through another one and must not stop.
        // Every half a minute look (without opening anything) whether the chosen one is usable again.
        engine.inputArmed = wantIn.isNotEmpty();
        if (++retryPoll < 15) return;
        retryPoll = 0;
        const bool good = looksUsable(), before = probeWasGood;
        probeWasGood = good;
        if (! good || before) return;   // it looked just as good when it failed: trying again would only cut the music
    }
    engine.inputArmed = false;
    if (wantOut.isEmpty()) { audioErr = T ("Nie widzę żadnego wyjścia audio."); return; }
    if (pair == failedPair && ! inputOk && (open || ++retryPoll < 5)) return;   // do not hammer a pair that does not open
    retryPoll = 0;

    auto tryOpen = [this] (const juce::String& in, const juce::String& out)
    {
        juce::AudioDeviceManager::AudioDeviceSetup setup;
        setup.inputDeviceName = in; setup.outputDeviceName = out;
        setup.bufferSize = props->getIntValue ("bufSize", 0);
        setup.useDefaultInputChannels = setup.useDefaultOutputChannels = false;
        if (in.isNotEmpty()) setup.inputChannels.setRange (0, 2, true);
        setup.outputChannels.setRange (0, 2, true);
        return deviceManager.setAudioDeviceSetup (setup, false);
    };
    const auto err = tryOpen (wantIn, wantOut);
    if (err.isEmpty()) { engine.inputArmed = wantIn.isNotEmpty(); audioErr = failedPair = {}; return; }

    failedPair = pair;
    probeWasGood = looksUsable();
    audioErr = T ("Nie mogę otworzyć „") + wantOut + T ("” razem z „") + wantIn + T ("”. Wybierz inne wyjście.");
    if (lastSys.isNotEmpty() && lastSys != wantOut && tryOpen (wantIn, lastSys).isEmpty())
    {
        engine.inputArmed = wantIn.isNotEmpty();
        audioErr = T ("„") + wantOut + T ("” nie działa razem z BlackHole, gram przez „") + lastSys + T ("”.");
    }
}

void MainComponent::pollDevices()
{
    if (audioDlg != nullptr) return;   // the user is choosing right now
    // a device that stopped by itself (sleep, a re-plugged interface) keeps its name but plays nothing.
    // Two polls in a row, because JUCE restarts devices on its own too.
    auto* d = deviceManager.getCurrentAudioDevice();
    if (d == nullptr || (d->isOpen() && d->isPlaying())) deadPolls = 0;
    else if (++deadPolls >= 2)
    {
        deadPolls = 0;
        deviceManager.closeAudioDevice();
        failedPair = {};
    }
    refreshOutputs (false);
    applyDevices();
}

// a choice made in the "Audio…" window becomes our own choice
void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*)
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr || deviceManager.getCurrentAudioDevice() == nullptr) return;
    const auto setup = deviceManager.getAudioDeviceSetup();
    const bool oldStillThere = (wantIn.isEmpty() || type->getDeviceNames (true).contains (wantIn)) && type->getDeviceNames (false).contains (wantOut);
    if (audioDlg != nullptr && oldStillThere)
    {
        if (setup.inputDeviceName.isNotEmpty() && setup.inputDeviceName != wantIn) inChoice = setup.inputDeviceName;
        if (setup.outputDeviceName != wantOut && setup.outputDeviceName.isNotEmpty() && ! isLoopOutput (setup.outputDeviceName)) outChoice = setup.outputDeviceName;
        props->setValue ("bufSize", setup.bufferSize);
        failedPair = {};
        saveSettings();
        refreshOutputs (true);
    }
    applyDevices();
}

// one sentence for the user when something stands between Spotify and the ears
juce::String MainComponent::audioProblem()
{
    if (! audioOpen) return {};
    auto* d = deviceManager.getCurrentAudioDevice();
    if (audioErr.isNotEmpty()) return audioErr;
    if (d == nullptr) return T ("Brak wyjścia audio. Wybierz je w „Audio…”.");
    if (d->getCurrentSampleRate() < 44100.0) return T ("Wyjście pracuje w ") + juce::String (d->getCurrentSampleRate() / 1000.0, 0) + T (" kHz (tryb rozmowy Bluetooth), góra pasma nie istnieje. Wybierz inne wyjście.");
    if (engine.source.load() == (int) Source::Pink) { silentTicks = 0; return {}; }
    if (wantIn.isEmpty()) return T ("Nie widzę BlackHole, więc Spotify tu nie dociera. Zainstaluj BlackHole 2ch albo włącz szum różowy.");
    if (microphoneDenied()) return T ("macOS nie wpuszcza dźwięku do aplikacji. Ustawienia macOS → Prywatność i ochrona → Mikrofon → włącz Kolektyw Ear Trainer.");
    silentTicks = engine.rawIn.load() < 1.0e-5f ? silentTicks + 1 : 0;
    return silentTicks > 16 ? T ("Cisza na wejściu „") + wantIn + T ("”. Puść muzykę i ustaw w macOS wyjście na BlackHole.") : juce::String();
}

// ---------------- teacher mode ----------------
void MainComponent::setTeacherMode (bool on)
{
    const bool starts = on && ! lessonOn && ready;
    lessonOn = on;
    if (! on && levelUpPending)
    {
        teacherBtn.setToggleState (true, juce::dontSendNotification);   // it belongs to the class, not to the practice after it
        spendLevelUp();
    }
    teacherBtn.setToggleState (on, juce::dontSendNotification);
    refreshTeacher();
    // make room for the panel: widen the window if the screen allows it
    if (auto* w = findParentComponentOfClass<juce::ResizableWindow>())
    {
        const int want = on ? 1640 : 1300;
        int maxW = 3000;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (w->getScreenBounds())) maxW = d->userArea.getWidth();
        const int nw = juce::jlimit (1240, juce::jmax (1240, maxW), want);
        if ((on && w->getWidth() < nw) || (! on && w->getWidth() > 1300 && w->getWidth() <= 1640)) w->setSize (nw, w->getHeight());
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (w->getScreenBounds()))
            w->setBounds (w->getBounds().constrainedWithin (d->userArea));   // the +1 buttons must stay on the screen
    }
    resized();
    repaint();
    if (starts && tstore.cls() != nullptr) switchClass (tstore.current);
    updateUi();   // lessons have their own score
}

std::vector<juce::Component*> MainComponent::teacherComponents()
{
    return { &teacherTitle, &roundLbl, &yearBox, &classBox, &addClassBtn, &addStudentBtn, &newRoundBtn, &csvBtn, &undoBtn, &viewGrid, &teacherNote, &sview };
}

bool MainComponent::storeClasses()
{
    const bool before = tstore.lastSaveOk, ok = tstore.save();
    if (ok != before || ! ok) note (T ("Klasy zapisane."));   // a failure replaces the text by itself
    return ok;
}

bool MainComponent::saveBeforeQuit() { return tstore.lastSaveOk || tstore.classes.empty() || storeClasses(); }

// each class goes on with its own exercise
void MainComponent::switchClass (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) tstore.classes.size())) return;
    if (index != tstore.current) spendLevelUp();
    tstore.current = index;
    const auto& c = tstore.classes[(size_t) index];
    if (teacherOn() && c.bands > 0 && c.corr > 0 && (c.bands != bandCount() || c.corr != corrCount())) setExercise (c.bands, c.corr);
    else rememberExercise();
    storeClasses();
    refreshTeacher();
}

void MainComponent::rememberExercise()
{
    auto* c = tstore.cls();
    if (! ready || ! teacherOn() || c == nullptr || (c->bands == bandCount() && c->corr == corrCount())) return;
    c->bands = bandCount(); c->corr = corrCount();
    storeClasses();
}

void MainComponent::note (const juce::String& text, bool important, bool evenIfNotSaved)
{
    const bool bad = ! tstore.lastSaveOk && ! evenIfNotSaved;
    styleLabel (teacherNote, important || bad ? 15.0f : 13.0f, bad ? col::bad : important ? col::gold : col::muted, important || bad);
    teacherNote.setText (bad ? T ("Nie zapisano klas na dysku! Sprawdź wolne miejsce. Wyniki są tylko w pamięci, zapisz CSV.") : text, juce::dontSendNotification);
}

// The one way to show a dialog: the cursor starts in the text field, and the Enter that closes it
// is not taken for an answer in the exercise.
void MainComponent::openDialog (juce::Component* focus, std::function<void (int)> done)
{
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([self = juce::Component::SafePointer<MainComponent> (this), this, done] (int r)
    {
        if (self == nullptr) return;
        enterHeld = true;
        done (r);
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (this)]
        {
            if (safe != nullptr) { safe->dialog.reset(); safe->namesBox.reset(); }
        });
    }), false);
    if (focus == nullptr) return;
    focus->grabKeyboardFocus();
    juce::MessageManager::callAsync ([f = juce::Component::SafePointer<juce::Component> (focus)] { if (f != nullptr) f->grabKeyboardFocus(); });
}

MainComponent::Undo MainComponent::snapshot (const juce::String& what) const
{
    Undo u;
    u.classes = tstore.classes; u.current = tstore.current; u.what = what; u.pending = levelUpPending;
    return u;
}

void MainComponent::pushUndo (const juce::String& what)
{
    undo.push_back (snapshot (what));
    while (undo.size() > 30) undo.pop_front();
    undoBtn.setEnabled (true);
}

void MainComponent::undoTeacher()
{
    if (undo.empty()) return;
    auto u = undo.back(); undo.pop_back();
    // the exercise of a class is not part of what is undone, unless this very step raised it
    for (auto& c : u.classes)
        if (auto* present = tstore.find (c.year, c.name)) { c.bands = present->bands; c.corr = present->corr; }
    tstore.classes = u.classes;
    tstore.current = u.current;
    if (u.win) levelUpPending = levelUpPending && u.pending;   // undoing anything else leaves the promised level alone
    if (auto* c = tstore.cls())
    {
        if (u.win && u.bands1 > 0 && c->bands == u.bands1 && c->corr == u.corr1) { c->bands = u.bands0; c->corr = u.corr0; }
        if (teacherOn() && c->bands > 0 && (c->bands != bandCount() || c->corr != corrCount()))
        {
            const bool pending = levelUpPending;
            setExercise (c->bands, c->corr);
            levelUpPending = pending;
        }
    }
    storeClasses();
    undoBtn.setEnabled (! undo.empty());
    refreshTeacher();
    note (T ("Cofnięte: ") + u.what);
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
    if (delta < 0 && s.round <= 0) { note (T ("Nie ma czego odjąć w tej turze. Wygraną turę cofa przycisk Cofnij.")); return; }
    pushUndo (s.name + (delta > 0 ? T (": +1") : T (": −1")));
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
        storeClasses();
        // the question on the screen stays, also when the point came late; the level goes up with the next one
        levelUpPending = true;
        undo.back().win = true;
        refreshTeacher();
        note (who + T (" dostaje (") + juce::String (grade) + T (")! Tura ") + juce::String (c->rounds) + T (", następne pytanie poziom wyżej."), true);
        return;
    }
    storeClasses();
    refreshTeacher();
    note (delta > 0 ? s.name + T (": +1, w tej turze ") + juce::String (s.round) + "/" + juce::String (kRoundTarget)
                                   : s.name + T (": cofnięty punkt"));
}

void MainComponent::endRound()
{
    auto* c = tstore.cls();
    if (c == nullptr) return;
    dialog = std::make_unique<juce::AlertWindow> (T ("Nowa tura"), T ("Zakończyć turę ") + juce::String (c->rounds) + T ("? Punkty tej tury się wyzerują i nikt nie dostanie oceny. Suma plusów zostaje."), juce::MessageBoxIconType::NoIcon);
    dialog->addButton (T ("Zakończ turę"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    openDialog (nullptr, [this] (int r)
    {
        if (r == 1) endRoundNow();
    });
}

void MainComponent::endRoundNow()
{
    auto* c = tstore.cls();
    if (c == nullptr) return;
    pushUndo (T ("nowa tura"));
    for (auto& s : c->students) s.round = 0;
    c->rounds++;
    storeClasses();
    refreshTeacher();
    note (T ("Tura ") + juce::String (c->rounds) + T (". Punkty od zera, zestawienie zostaje."));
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
            dialog = std::make_unique<juce::AlertWindow> (T ("Usunąć klasę?"), tstore.cls()->label() + T (" zniknie razem z uczniami i punktami. Kopia zostaje na dysku, a Cofnij przywraca klasę."), juce::MessageBoxIconType::WarningIcon);
            dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey), juce::KeyPress (juce::KeyPress::returnKey));   // Enter must never delete
            dialog->addButton (T ("Usuń"), 1);
            dialog->getButton (1)->setWantsKeyboardFocus (false);
            openDialog (nullptr, [this] (int rr)
            {
                if (rr == 1 && tstore.cls() != nullptr)
                {
                    pushUndo (T ("usunięcie klasy ") + tstore.cls()->name);
                    tstore.backup ("przed-usunieciem");
                    tstore.classes.erase (tstore.classes.begin() + tstore.current);
                    tstore.current = tstore.classes.empty() ? -1 : 0;
                    levelUpPending = false;
                    if (tstore.current >= 0) switchClass (0);
                    else { storeClasses(); refreshTeacher(); }
                }
            });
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
    openDialog (dialog->getTextEditor ("name"), [this] (int r)
    {
        if (r == 1)
            if (auto* cc = tstore.cls())
            {
                const auto y = dialog->getTextEditorContents ("year").trim(), n = dialog->getTextEditorContents ("name").trim();
                auto* other = tstore.find (y.isNotEmpty() ? y : cc->year, n.isNotEmpty() ? n : cc->name);
                if (other != nullptr && other != cc) note (T ("Taka klasa już jest: ") + other->label(), true);
                else
                {
                    pushUndo (T ("zmiana nazwy klasy"));
                    if (y.isNotEmpty()) cc->year = y;
                    if (n.isNotEmpty()) cc->name = n;
                    storeClasses();
                    refreshTeacher();
                    note (T ("Zapisane: ") + cc->label());
                }
            }
    });
}

void MainComponent::importClasses()
{
    chooser = std::make_unique<juce::FileChooser> (T ("Wybierz plik z klasami (klasy.json)"),
                                                   juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        const auto before = snapshot (T ("import klas"));
        const int n = tstore.importFrom (f);
        if (n < 0) { note (T ("To nie jest plik z klasami: ") + f.getFileName(), true); return; }
        undo.push_back (before);
        undoBtn.setEnabled (true);
        if (before.current < 0 && tstore.current >= 0) switchClass (tstore.current);
        else { storeClasses(); refreshTeacher(); }
        note (T ("Nowych uczniów z pliku: ") + juce::String (n)
              + (tstore.alreadyThere > 0 ? T (". Już byli na liście: ") + juce::String (tstore.alreadyThere) + T (", ich punktów i ocen nie ruszałam.") : juce::String (".")));
    });
}

void MainComponent::addClassDialog()
{
    dialog = std::make_unique<juce::AlertWindow> (T ("Nowa klasa"), T ("Rok szkolny i nazwa klasy, np. 2026/2027 i 3A"), juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("year", tstore.currentYear().isNotEmpty() ? tstore.currentYear() : TeacherStore::thisSchoolYear(), T ("Rok szkolny"));
    dialog->addTextEditor ("name", {}, T ("Klasa"));
    dialog->addButton (T ("Dodaj"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    openDialog (dialog->getTextEditor ("name"), [this] (int r)
    {
        if (r == 1)
        {
            SchoolClass c;
            c.year = dialog->getTextEditorContents ("year").trim();
            c.name = dialog->getTextEditorContents ("name").trim();
            if (c.year.isEmpty()) c.year = TeacherStore::thisSchoolYear();
            if (auto* have = c.name.isNotEmpty() ? tstore.find (c.year, c.name) : nullptr)
            {
                switchClass ((int) (have - tstore.classes.data()));
                note (T ("Ta klasa już jest, przełączyłam na nią."));
            }
            else if (c.name.isNotEmpty())
            {
                pushUndo (T ("nowa klasa ") + c.name);
                c.bands = levelBands (1); c.corr = levelCorr (1);   // a new class starts from the first level
                tstore.classes.push_back (c);
                switchClass ((int) tstore.classes.size() - 1);
            }
        }
    });
}

void MainComponent::addStudentDialog (int renameIdx)
{
    auto* c = tstore.cls();
    if (c == nullptr) { addClassDialog(); return; }
    const bool rename = juce::isPositiveAndBelow (renameIdx, (int) c->students.size());
    dialog = std::make_unique<juce::AlertWindow> (rename ? T ("Zmień imię") : T ("Nowy uczeń"),
                                                  rename ? juce::String() : T ("Imię i nazwisko. Kilku naraz: po przecinku albo wklej kolumnę z arkusza."), juce::MessageBoxIconType::NoIcon);
    // a list pasted from a spreadsheet or the school register: every line is one pupil
    struct NamesBox : juce::TextEditor
    {
        void insertTextAtCaret (const juce::String& t) override
        {
            juce::StringArray lines; lines.addLines (t.trimEnd());
            for (auto& l : lines) l = l.replaceCharacter ('\t', ' ').trim();
            lines.removeEmptyStrings();
            TextEditor::insertTextAtCaret (lines.size() > 1 ? lines.joinIntoString (", ") : t);
        }
    };
    namesBox = std::make_unique<NamesBox>();
    namesBox->setSize (360, 30);
    namesBox->setFont (juce::FontOptions (16.0f));
    namesBox->setEscapeAndReturnKeysConsumed (false);
    namesBox->setSelectAllWhenFocused (rename);
    if (rename) namesBox->setText (c->students[(size_t) renameIdx].name, false);
    dialog->addCustomComponent (namesBox.get());
    dialog->addButton (rename ? T ("Zapisz") : T ("Dodaj"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    openDialog (namesBox.get(), [this, renameIdx, rename] (int r)
    {
        auto* cc = tstore.cls();
        if (r == 1 && cc != nullptr)
        {
            const auto txt = namesBox->getText().trim();
            const auto before = snapshot (rename ? T ("zmiana imienia") : T ("nowi uczniowie"));
            bool changed = false;
            juce::String twice;
            if (rename)
            {
                auto& me = cc->students[(size_t) renameIdx];
                if (txt.isNotEmpty() && ! sameName (me.name, txt) && TeacherStore::hasStudent (*cc, txt)) twice = txt;
                else if (txt.isNotEmpty() && me.name != txt) { me.name = txt; changed = true; }
            }
            else
            {
                juce::StringArray names; names.addTokens (txt, ",;\n", {});
                for (auto& n : names)
                {
                    if (n.trim().isEmpty()) continue;
                    if (TeacherStore::hasStudent (*cc, n)) { twice = n.trim(); continue; }
                    Student s; s.name = n.trim(); cc->students.push_back (s); changed = true;
                }
            }
            if (changed)
            {
                undo.push_back (before);
                undoBtn.setEnabled (true);
                storeClasses();
            }
            refreshTeacher();
            if (twice.isNotEmpty()) note (T ("Taki uczeń już jest: ") + twice + T (". Dopisz coś do imienia, żeby ich odróżnić."), true);
        }
    });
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
            dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey), juce::KeyPress (juce::KeyPress::returnKey));   // Enter must never delete
            dialog->addButton (T ("Usuń"), 1);
            dialog->getButton (1)->setWantsKeyboardFocus (false);
            openDialog (nullptr, [this, i] (int rr)
            {
                auto* cc = tstore.cls();
                if (rr == 1 && cc != nullptr && juce::isPositiveAndBelow (i, (int) cc->students.size()))
                {
                    pushUndo (T ("usunięcie: ") + cc->students[(size_t) i].name);
                    cc->students.erase (cc->students.begin() + i);
                    storeClasses();
                    refreshTeacher();
                }
            });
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
    props->setValue ("inDev", inChoice);
    props->setValue ("teacher", teacherBtn.getToggleState());
    props->setValue ("level7", level);
    props->setValue ("bands", bandsGrid.getSelected());
    props->setValue ("corr", corrGrid.getSelected());
}

void MainComponent::audioDeviceAboutToStart (juce::AudioIODevice* d) 
{
    engine.inputArmed = false;   // until applyDevices() has seen that this is the pair we asked for
    engine.prepare (d->getCurrentSampleRate());
}

void MainComponent::audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                                      const juce::AudioIODeviceCallbackContext&)
{
    const juce::ScopedNoDenormals noDenormals;
    engine.process (in, numIn, out, numOut, n);
}

void MainComponent::timerCallback()
{
    const float l = engine.inLevel.load();
    inMeter.setLevel (l);
    const float p = juce::jlimit (0.0f, 1.0f, (20.0f * std::log10 (juce::jmax (1e-5f, l)) + 50.0f) / 50.0f);
    if (std::abs (p - logo.pulse) > 0.02f) { logo.pulse = logo.pulse * 0.6f + p * 0.4f; logo.repaint(); }
    const auto volCol = engine.limiterGain.load() < 0.97f ? col::task : col::muted;
    if (outLbl.findColour (juce::Label::textColourId) != volCol) outLbl.setColour (juce::Label::textColourId, volCol);

    // a held key must not run through questions
    if (enterHeld && ! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::returnKey)) enterHeld = false;
    if (nHeld && ! juce::KeyPress::isKeyCurrentlyDown ('N') && ! juce::KeyPress::isKeyCurrentlyDown ('n')) nHeld = false;
    if (spaceHeld && ! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey)) spaceHeld = false;

    if (++problemPoll >= 15)
    {
        problemPoll = 0;
        const auto t = audioProblem();
        if (t != status.problem) { status.problem = t; status.repaint(); }
    }
    // follow the macOS default output (and new / removed devices) every ~2 s
    if (audioOpen && ++outPoll >= 60) { outPoll = 0; pollDevices(); }
}

int MainComponent::corrCount() const { return juce::jlimit (1, 5, corrGrid.getSelected()); }
int MainComponent::bandCount() const { return juce::jmax (corrCount() + 1, bandsGrid.getSelected()); }
float MainComponent::currentGain() const { return (float) juce::jmax (3, gainGrid.getSelected()); }
float MainComponent::currentQ() const { return juce::jmax (5, qGrid.getSelected()) / 10.0f; }

void MainComponent::setLevel (int l)
{
    levelUpPending = false;   // the level is set right here
    level = juce::jlimit (1, kLevels, l);
    bandsGrid.setSelected (levelBands (level));
    corrGrid.setSelected (levelCorr (level));
    rebuildBands();
    saveSettings();
    newQuestion();
}

void MainComponent::setExercise (int bands, int corr)
{
    levelUpPending = false;
    bandsGrid.setSelected (bands);
    corrGrid.setSelected (corr);
    rebuildBands();
    saveSettings();
    newQuestion();
}

// Next or previous level that really differs: the first sets of levels 3.x, 4.x and 5.x have to be widened
// (always more bands than corrections), so some neighbours would be the same exercise.
void MainComponent::stepLevel (int dir)
{
    const int b = bandCount(), c = corrCount();
    int n = level;
    if (levelBands (n) != b || levelCorr (n) != c)   // custom exercise: nearest level with as many corrections
    {
        n = (c - 1) * kSteps + 1;
        while (n < c * kSteps && levelBands (n) < b) ++n;
        if (dir > 0 && levelBands (n) <= b) ++n;
        if (dir < 0 && levelBands (n) >= b) --n;
    }
    else while (n + dir >= 1 && n + dir <= kLevels && levelBands (n) == b && levelCorr (n) == c) n += dir;
    n = juce::jlimit (1, kLevels, n);
    while (n > 1 && levelBands (n - 1) == levelBands (n) && levelCorr (n - 1) == levelCorr (n)) --n;
    setLevel (n);
}

void MainComponent::rebuildBands()
{
    board.setBands (importantBands (bandCount()));
    board.dirMode = dirGrid.getSelected();
    board.maxSel = corrCount();
    board.gainDb = currentGain();
    if (corrGrid.getSelected() != corrCount()) corrGrid.setSelected (corrCount());
    if (bandsGrid.getSelected() != bandCount()) bandsGrid.setSelected (bandCount());
    const int b = bandCount(), c = corrCount();
    bool isLevel = levelBands (level) == b && levelCorr (level) == c;
    for (int n = 1; n <= kLevels && ! isLevel; ++n)
        if (levelBands (n) == b && levelCorr (n) == c) { level = n; isLevel = true; }
    levelVal.setText (isLevel ? levelName (level) : T ("–"), juce::dontSendNotification);
    const juce::String pk = c == 1 ? T (" korekcja") : c < 5 ? T (" korekcje") : T (" korekcji");
    const bool few = b % 10 >= 2 && b % 10 <= 4 && (b % 100 < 12 || b % 100 > 14);
    const juce::String pasma = juce::String (b) + (few ? T (" pasma") : T (" pasm"));
    levelInfo.setText (pasma + "\n" + juce::String (c) + pk + (isLevel ? juce::String() : T (", własne")), juce::dontSendNotification);
    info.exercise = isLevel ? T ("Poziom ") + levelName (level) : T ("Własne");
    const int dm = dirGrid.getSelected();
    info.exerciseSub = pasma + ", " + juce::String (c) + pk + ", " + (dm == 1 ? T ("+") : dm == 2 ? T ("−") : T ("±")) + juce::String ((int) currentGain()) + " dB";
    info.repaint();
    rememberExercise();
}

void MainComponent::newQuestion()
{
    if (board.freqs.empty()) return;
    const int dirMode = dirGrid.getSelected(), k = corrCount(), tm = typeMode();
    const auto previous = taskMoves;
    for (int t = 0; t < 8; ++t)   // not the same question twice in a row
    {
        if (noChangeBtn.getToggleState() && (mt() % 100) < 15) taskMoves.clear(); // ~15%: nothing changed
        else taskMoves = makeTask (board.freqs, k, dirMode, currentGain(), currentQ(), tm, mt);
        if (! sameTask (taskMoves, previous)) break;
    }
    engine.setTask (taskMoves);
    engine.setAnswer ({});
    checked = false;
    questionAt = juce::Time::getMillisecondCounter();
    status.checked = false;
    board.fs = engine.sampleRate();
    board.autoType = shelvesOnly();
    board.clear();
    board.dirMode = dirMode;
    board.maxSel = k;
    board.gainDb = currentGain();
    board.q = currentQ();
    toolGrid.setOptions ({ { "Bell", 1 + Bell }, { "Low shelf", 1 + LowShelf }, { "High shelf", 1 + HighShelf } });
    if (tm == 1) setTool (Bell);
    else setTool (board.tool);
    const bool pick = tm >= 2 && ! shelvesOnly();   // with shelves only, the band decides which shelf it is
    toolGrid.setVisible (pick);
    toolLbl.setVisible (pick);
    confirmIncomplete = false;
    zoneCard.show (-1.0f, nullptr);
    resized();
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
    scoreMulti (taskMoves, ans, &per, &pair);
    checked = true;
    board.locked = true;
    checkedAt = juce::Time::getMillisecondCounter();
    int hits = 0;
    const EqMove* toLearn = taskMoves.empty() ? nullptr : &taskMoves.front();   // what the card explains: the first band that was missed
    bool anyMissed = false;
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
        auto& pf = counting().perFreq[(int) std::round (taskMoves[m].freq * 10)];
        pf.first++;
        if (per[m] == 100) { pf.second++; ++hits; }
        else if (! anyMissed) { anyMissed = true; toLearn = &taskMoves[m]; }
    }
    // one point for a fully correct answer, zero otherwise
    const bool correct = hits == (int) taskMoves.size() && ans.size() == taskMoves.size();
    counting().answer (correct);
    saveProgress();
    board.verdict = correct ? 1 : 0;
    board.task = taskMoves;
    board.showTask = true;
    board.fs = engine.sampleRate();
    board.noChange = taskMoves.empty();
    board.fitRange();
    board.repaint();
    if (toLearn != nullptr) zoneCard.show (toLearn->freq, zoneFor (toLearn->freq));

    auto describe = [] (const std::vector<EqMove>& mv)
    {
        auto sorted = mv;
        std::sort (sorted.begin(), sorted.end(), [] (auto& a, auto& b) { return a.freq < b.freq; });
        juce::String out;
        if (sorted.empty()) return T ("bez zmiany");
        for (auto& m : sorted)
            out << (out.isEmpty() ? "" : ",  ") << (m.type == LowShelf ? "LS " : m.type == HighShelf ? "HS " : "") << hzName (m.freq) << " " << (m.gainDb > 0 ? "+" : T ("−")) << juce::String ((int) std::abs (m.gainDb));
        return out + " dB";
    };
    status.checked = true;
    status.correct = correct;
    status.was = describe (taskMoves);
    status.mine = describe (ans);
    if (! correct && taskMoves.size() == 1)   // nearly right deserves a word about what was wrong
        for (auto& a : ans)
            if (a.freq == taskMoves[0].freq)
                status.mine << ((a.gainDb > 0) != (taskMoves[0].gainDb > 0) ? T ("   (dobre pasmo, zły kierunek)") : T ("   (dobre pasmo i kierunek, zły typ filtra)"));
    if (! correct && taskMoves.size() > 1) status.mine << T ("   (trafione ") << hits << " z " << (int) taskMoves.size() << ")";
    updateUi();
}

// Everything that leads from "I am done" to the verdict goes through here: an empty or incomplete answer is
// never taken silently.
void MainComponent::requestCheck (bool fromKey)
{
    if (checked) return;
    const int have = board.selectedCount(), k = corrCount();
    juce::String ask;
    if (have == 0 && ! noChangeBtn.getToggleState())
    {
        status.main = T ("Najpierw zaznacz na wykresie, co się zmieniło.");
        status.warn = true;
        status.repaint();
        return;
    }
    if (have == 0 && fromKey) ask = T ("Nic nie zaznaczone. Enter jeszcze raz = odpowiadasz „bez zmiany”.");
    if (have > 0 && have < k) ask = T ("Zaznaczone ") + juce::String (have) + " z " + juce::String (k) + T (". Jeszcze raz = sprawdzasz tak, jak jest.");
    if (ask.isNotEmpty() && ! confirmIncomplete)
    {
        confirmIncomplete = true;
        status.main = ask;
        status.warn = true;
        status.repaint();
        return;
    }
    checkAnswer();
}

void MainComponent::actionClick()
{
    if (checked) { advance(); return; }
    // the second half of a double click on "Następne" must not answer a question nobody has heard yet
    if (board.selectedCount() == 0 && juce::Time::getMillisecondCounter() - questionAt < 600) return;
    requestCheck (false);
}

void MainComponent::saveProgress()
{
    props->setValue ("progress", progress.toText());
    props->setValue ("progressClass", classProgress.toText());
}

void MainComponent::advance()
{
    if (checked && juce::Time::getMillisecondCounter() - checkedAt < 400) return;   // a double Enter must not wipe the result
    if (levelUpPending) spendLevelUp(); else newQuestion();
}

// the level promised to the class that has just won a round
void MainComponent::spendLevelUp()
{
    if (! levelUpPending) return;
    const int b = bandCount(), c = corrCount();
    levelUpPending = false;
    stepLevel (1);
    for (auto u = undo.rbegin(); u != undo.rend(); ++u)
        if (u->win && u->bands1 == 0) { u->bands0 = b; u->corr0 = c; u->bands1 = bandCount(); u->corr1 = corrCount(); break; }
}

void MainComponent::updateStatus()
{
    const int k = corrCount(), have = board.selectedCount();
    status.main = T ("Zaznacz ") + juce::String (k) + (k == 1 ? T (" pasmo") : k < 5 ? T (" pasma") : T (" pasm"))
                + (k > 1 || have > 0 ? T ("  ·  masz ") + juce::String (have) + " z " + juce::String (k) : juce::String())
                + (noChangeBtn.getToggleState() && have == 0 ? T ("  ·  może też nie być żadnej zmiany") : juce::String());
    status.small = checked ? T ("Najedź na dowolne pasmo, żeby o nim poczytać. M: moja odpowiedź, Spacja: czysty / EQ, Enter: następne.")
                           : T ("Ciągnij kropkę w górę albo w dół, klik ją zdejmuje. Strzałki ← →: pasmo, ↑ ↓: w górę, w dół. Spacja: czysty / EQ, Enter: sprawdź, N: pomiń") + (toolGrid.isVisible() ? T (", B / L / H: typ filtra.") : T ("."));
    status.warn = false;
    status.repaint();
}

void MainComponent::updateUi()
{
    const int k = corrCount(), have = board.selectedCount();
    actionBtn.setButtonText (checked ? T ("Następne")
                             : have == 0 ? (noChangeBtn.getToggleState() ? T ("Bez zmiany") : T ("Zaznacz pasmo"))
                             : have < k ? T ("Sprawdź ") + juce::String (have) + "/" + juce::String (k) : T ("Sprawdź"));
    actionBtn.getProperties().set ("solid", checked || have > 0);   // gold only when there is something to check
    actionBtn.repaint();
    if (skipBtn.isVisible() == checked) { skipBtn.setVisible (! checked); resized(); }
    listenBox.answerEnabled = checked;
    listenBox.repaint();
    updateStatus();
    const auto day = results().now();
    info.label = teacherOn() ? T ("Lekcja") : T ("Dziś");
    info.total = day.asked > 0 ? juce::String (day.right) + " / " + juce::String (day.asked) + "  (" + juce::String (juce::roundToInt (100.0 * day.right / day.asked)) + "%)" : T ("–");
    info.streak = juce::String (results().streak);
    info.repaint();
}

// statistics kept between launches, opened by a click on the score
void MainComponent::statsMenu()
{
    std::vector<std::pair<float, juce::String>> weak;
    const auto& p = results();
    for (auto& [f, v] : p.perFreq)
        if (v.first >= 2 && v.second < v.first)
            weak.push_back ({ (float) v.second / v.first, hzName (f / 10.0f) + T (":  trafione ") + juce::String (v.second) + " z " + juce::String (v.first) });
    std::sort (weak.begin(), weak.end(), [] (auto& a, auto& b) { return a.first < b.first; });
    juce::PopupMenu m;
    m.addSectionHeader (teacherOn() ? T ("Lekcje, ostatnie dni") : T ("Ostatnie dni"));
    if (p.days.empty()) m.addItem (12, T ("Jeszcze nic, graj"), false);
    for (int i = 0; i < 7 && i < (int) p.days.size(); ++i)
    {
        const auto& d = p.days[p.days.size() - 1 - (size_t) i];
        m.addItem (30 + i, (d.date == Progress::today() ? T ("dziś") : d.date.substring (8) + "." + d.date.substring (5, 7)) + ":  " + juce::String (d.right) + " z " + juce::String (d.asked)
                           + "  (" + juce::String (juce::roundToInt (100.0 * d.right / juce::jmax (1, d.asked))) + "%)");
    }
    m.addItem (10, T ("Najdłuższa seria:  ") + juce::String (p.best));
    m.addItem (11, T ("Pominięte pytania:  ") + juce::String (p.skipped));
    m.addSectionHeader (T ("Najsłabsze pasma"));
    if (weak.empty()) m.addItem (12, T ("Za mało odpowiedzi, graj dalej"), false);
    for (size_t i = 0; i < juce::jmin<size_t> (6, weak.size()); ++i) m.addItem (20 + (int) i, weak[i].second);
    m.addSeparator();
    m.addItem (1, T ("Wyzeruj całą historię…"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&info), [this] (int r)
    {
        if (r != 1) return;
        dialog = std::make_unique<juce::AlertWindow> (T ("Wyzerować historię?"), teacherOn() ? T ("Znikną wyniki lekcji i statystyki pasm. Punkty i oceny uczniów zostają.") : T ("Znikną wszystkie dni, seria i statystyki pasm. Tego nie da się cofnąć."), juce::MessageBoxIconType::WarningIcon);
        dialog->addButton (T ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey), juce::KeyPress (juce::KeyPress::returnKey));
        dialog->addButton (T ("Wyzeruj"), 1);
        dialog->getButton (1)->setWantsKeyboardFocus (false);
        openDialog (nullptr, [this] (int rr)
        {
            if (rr != 1) return;
            counting() = {};
            saveProgress();
            updateUi();
        });
    });
}

bool MainComponent::keyStateChanged (bool)
{
    if (! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::returnKey)) enterHeld = false;
    if (! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey)) spaceHeld = false;
    return false;
}

bool MainComponent::keyPressed (const juce::KeyPress& kp)
{
    const int c = kp.getKeyCode();
    const auto mods = kp.getModifiers();
    const auto ch = juce::CharacterFunctions::toLowerCase (kp.getTextCharacter());
    if (dynamic_cast<juce::TextEditor*> (juce::Component::getCurrentlyFocusedComponent()) != nullptr) return false;   // typing, not playing
    if (mods.isCommandDown() && ! mods.isShiftDown() && (c == 'z' || c == 'Z'))
    {
        if (teacherVisible() && ! keyIsRepeating()) undoTeacher();   // one press = one step back, also when held
        return true;
    }
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return false;
    if (c == juce::KeyPress::tabKey) { setSideHidden (! sideHidden); return true; }
    if (c == juce::KeyPress::spaceKey)
    {
        if (! spaceHeld) { spaceHeld = true; setListen (listenState == Listen::Clean ? Listen::Task : Listen::Clean); }
        return true;
    }
    if (c == juce::KeyPress::leftKey || c == juce::KeyPress::rightKey) { board.moveCursor (c == juce::KeyPress::leftKey ? -1 : 1); return true; }
    if (c == juce::KeyPress::upKey || c == juce::KeyPress::downKey) { board.nudge (c == juce::KeyPress::upKey ? 1 : -1); return true; }
    if (c == juce::KeyPress::deleteKey || c == juce::KeyPress::backspaceKey) { board.removeAtCursor(); return true; }
    if (c == juce::KeyPress::returnKey)
    {
        if (! enterHeld) { enterHeld = true; if (checked) advance(); else requestCheck (true); }
        return true;
    }
    if (ch == 'n')   // only skips; after the check it would wipe the answer, and it sits right next to M
    {
        if (! nHeld && ! checked) { nHeld = true; ++counting().skipped; saveProgress(); advance(); }
        return true;
    }
    if (ch == 'm') { setListen (Listen::Answer); return true; }
    if (ch == 'c') { setListen (Listen::Clean); return true; }
    if (ch == 'e') { setListen (Listen::Task); return true; }
    if (toolGrid.isVisible())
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
    audioDlg = o.launchAsync();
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
    for (juce::Component* c : { (juce::Component*) &listenBox, (juce::Component*) &zoneCard, (juce::Component*) &board })
        shadow (c->getBounds().toFloat(), 18.0f);
    if (! teacherPanel.isEmpty()) { shadow (teacherPanel, 22.0f); glass (g, teacherPanel, 22.0f, 1.0f, false); }
    shadow (ioPill, ioPill.getHeight() * 0.5f);
    glass (g, ioPill, ioPill.getHeight() * 0.5f, 1.0f, false);
}

void MainComponent::setSideHidden (bool h)
{
    sideHidden = h;
    autoHid = h && teacherOn() && getWidth() < 1500;   // a choice made for lack of room is not a preference
    if (props != nullptr && ! (teacherOn() && getWidth() < 1500)) props->setValue ("sideHidden", h);
    resized();
    repaint();
}

std::vector<juce::Component*> MainComponent::sideComponents()
{
    return { &logo, &audioBtn, &sourceGrid, &outDevLbl, &outBox, &levelDown, &levelUp, &levelVal, &levelInfo,
             &bandsLbl, &bandsGrid, &corrLbl, &corrGrid, &typeLbl, &typeGrid, &gainLbl, &gainGrid, &dirLbl, &dirGrid, &qLbl, &qGrid,
             &teacherBtn, &noChangeBtn, &matchBtn, &autoEqBtn, &glassBtn };
}

void MainComponent::resized()
{
    // Both panels do not fit below 1500 px. Then the pupils stay and the settings fold away by themselves
    // (Tab opens them for a moment), and they come back when there is room again.
    const bool narrow = teacherOn() && getWidth() < 1500;
    if (narrow && ! wasNarrow && ! sideHidden) sideHidden = autoHid = true;
    if (! narrow && wasNarrow && autoHid) sideHidden = autoHid = false;
    wasNarrow = narrow;

    auto r = getLocalBounds();
    const int side = sideHidden ? 0 : kSide;
    sidePanel = sideHidden ? juce::Rectangle<float>() : juce::Rectangle<int> (14, 14, kSide - 28, getHeight() - 28).toFloat();
    sideBtn.setButtonText (juce::String (juce::CharPointer_UTF8 (sideHidden ? "\xe2\x80\xba" : "\xe2\x80\xb9")));
    sideBtn.setTooltip (sideHidden ? T ("Pokaż ustawienia (Tab)") : T ("Schowaj ustawienia, większy wykres (Tab)"));
    groups.clear();
    auto L = sidePanel.toNearestInt().reduced (16, 18);
    const bool low = getHeight() < 850;   // squeeze the rows so that every switch stays visible
    logo.setBounds (L.removeFromTop (low ? 56 : 62).reduced (6, 0));
    L.removeFromTop (low ? 6 : 10);
    auto group = [&] (int h) { auto gr = L.removeFromTop (h); groups.push_back (gr.toFloat()); L.removeFromTop (low ? 7 : 10); return gr.reduced (12, low ? 7 : 9); };

    auto g1 = group (low ? 82 : 88);
    auto srow = g1.removeFromTop (32);
    audioBtn.setBounds (srow.removeFromRight (78));
    srow.removeFromRight (8);
    sourceGrid.setBounds (srow);
    g1.removeFromTop (6);
    auto orow = g1.removeFromTop (30);
    outDevLbl.setBounds (orow.removeFromLeft (62));
    outBox.setBounds (orow);

    auto g2 = group (low ? 50 : 58);
    auto step = g2.removeFromLeft (140);
    levelDown.setBounds (step.removeFromLeft (34).withSizeKeepingCentre (34, 34));
    levelUp.setBounds (step.removeFromRight (34).withSizeKeepingCentre (34, 34));
    levelVal.setBounds (step);
    g2.removeFromLeft (12);
    levelInfo.setBounds (g2);

    const int gh = low ? 24 : 26, gapL = low ? 2 : 4, gapR = low ? 4 : 7;
    auto g3 = group (6 * (17 + gapL) + 3 * gh + 12 + 5 * gh + 5 * gapR + (low ? 14 : 18));
    auto sub = [&] (juce::Label& l, ChoiceGrid& gr, int h)
    {
        l.setBounds (g3.removeFromTop (17)); g3.removeFromTop (gapL);
        gr.setBounds (g3.removeFromTop (h)); g3.removeFromTop (gapR);
    };
    sub (bandsLbl, bandsGrid, 3 * gh + 12);
    sub (corrLbl, corrGrid, gh);
    sub (typeLbl, typeGrid, gh);
    sub (gainLbl, gainGrid, gh);
    sub (dirLbl, dirGrid, gh);
    sub (qLbl, qGrid, gh);

    const int th = low ? 24 : 27;
    auto g4 = group (5 * th + 16);
    for (auto* b : { &teacherBtn, &noChangeBtn, &matchBtn, &autoEqBtn, &glassBtn }) b->setBounds (g4.removeFromTop (th));
    for (juce::Component* c : sideComponents()) c->setVisible (! sideHidden);
    if (sideHidden) groups.clear();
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
    auto io = top.removeFromRight (top.getWidth() > 900 ? 440 : 340);
    ioPill = io.toFloat().reduced (0, 4);
    auto iin = io.reduced (22, 0);
    inLbl.setBounds (iin.removeFromLeft (22));
    inMeter.setBounds (iin.removeFromLeft (70).withSizeKeepingCentre (70, 6));
    iin.removeFromLeft (16);
    outLbl.setBounds (iin.removeFromLeft (62));
    outGain.setBounds (iin.withSizeKeepingCentre (iin.getWidth(), 24));
    info.setBounds (top.withTrimmedRight (12));
    m.removeFromTop (14);
    const bool tv = teacherVisible();
    for (auto* c : teacherComponents()) c->setVisible (tv);
    if (tv)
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
    auto bb = r.removeFromBottom (30);
    const int w4 = (bb.getWidth() - 15) / 4;
    for (auto* b : { &addStudentBtn, &newRoundBtn, &undoBtn }) { b->setBounds (bb.removeFromLeft (w4)); bb.removeFromLeft (5); }
    csvBtn.setBounds (bb);
    r.removeFromBottom (8);
    sview.setBounds (r);
    slist.setSize (r.getWidth() - 10, juce::jmax (r.getHeight(), slist.rows() * StudentList::rowH));
}

void MainComponent::layoutTraining (juce::Rectangle<int> m)
{
    auto row1 = m.removeFromTop (150);
    const bool tight = m.getWidth() < 900;
    auto act = row1.removeFromLeft (tight ? 140 : 170);
    if (skipBtn.isVisible())
    {
        actionBtn.setBounds (act.removeFromTop (96));
        act.removeFromTop (10);
        skipBtn.setBounds (act);
    }
    else actionBtn.setBounds (act);
    row1.removeFromLeft (14);
    listenBox.setBounds (row1.removeFromLeft (tight ? 250 : 300));
    row1.removeFromLeft (14);
    zoneCard.setBounds (row1);

    m.removeFromTop (14);
    auto bottom = m.removeFromBottom (92);
    if (! teacherVisible()) { spotify.setBounds (bottom.removeFromRight (420)); bottom.removeFromRight (14); }
    status.setBounds (bottom.withTrimmedTop (4));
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
