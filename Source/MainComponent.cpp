#include "MainComponent.h"

namespace sl
{
// ---------------- Look ----------------
Look::Look()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::ComboBox::backgroundColourId, col::panel2);
    setColour (juce::ComboBox::outlineColourId, col::panel2.brighter (0.15f));
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::dim);
    setColour (juce::PopupMenu::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::clean.withAlpha (0.35f));
    setColour (juce::TextButton::buttonColourId, col::panel2);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::bg);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::ToggleButton::tickColourId, col::clean);
    setColour (juce::ToggleButton::tickDisabledColourId, col::dim);
    setColour (juce::Slider::thumbColourId, col::clean);
    setColour (juce::Slider::trackColourId, col::clean.withAlpha (0.5f));
    setColour (juce::Slider::backgroundColourId, col::panel2);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::AlertWindow::backgroundColourId, col::panel);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : base;
    if (! b.isEnabled()) c = c.withMultipliedAlpha (0.4f);
    if (down) c = c.darker (0.2f); else if (over) c = c.brighter (0.12f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 8.0f);
    if (b.getToggleState())
    {
        g.setColour (c.brighter (0.4f));
        g.drawRoundedRectangle (r, 8.0f, 1.5f);
    }
}

juce::Font Look::getTextButtonFont (juce::TextButton& b, int h)
{
    const float sz = (float) b.getProperties().getWithDefault ("fontSize", juce::jmin (15.0f, h * 0.45f));
    return juce::Font (juce::FontOptions (sz, juce::Font::bold));
}

// ---------------- ResponseView ----------------
static float xForFreq (float f, float w) { return w * (float) (std::log (f / 20.0) / std::log (20000.0 / 20.0)); }

void ResponseView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 10.0f);
    auto a = r.reduced (14.0f, 12.0f);
    const float range = 18.0f;
    auto yFor = [&] (double db) { return a.getCentreY() - (float) db / range * a.getHeight() * 0.5f; };

    g.setFont (juce::FontOptions (11.0f));
    for (float f : { 31.5f, 63.f, 125.f, 250.f, 500.f, 1000.f, 2000.f, 4000.f, 8000.f, 16000.f })
    {
        const float x = a.getX() + xForFreq (f, a.getWidth());
        g.setColour (col::panel2);
        g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        g.setColour (col::dim);
        juce::String s = f >= 1000 ? juce::String (f / 1000.0f, f == 1000 || f == 2000 || f == 4000 || f == 8000 || f == 16000 ? 0 : 1) + "k" : juce::String ((int) f);
        if (f == 31.5f) s = "31";
        g.drawText (s, (int) x - 20, (int) a.getBottom() - 14, 40, 14, juce::Justification::centred);
    }
    for (int db : { -12, -6, 0, 6, 12 })
    {
        g.setColour (db == 0 ? col::dim.withAlpha (0.6f) : col::panel2);
        g.drawHorizontalLine ((int) yFor (db), a.getX(), a.getRight());
        g.setColour (col::dim);
        g.drawText ((db > 0 ? "+" : "") + juce::String (db), (int) a.getX() + 2, (int) yFor (db) - 13, 30, 12, juce::Justification::left);
    }

    for (float f : marks)
    {
        const float x = a.getX() + xForFreq (f, a.getWidth());
        g.setColour (col::dim.withAlpha (0.5f));
        g.fillEllipse (x - 2, yFor (0) - 2, 4, 4);
    }

    auto curve = [&] (EqMove m, juce::Colour c)
    {
        Biquad b; b.setPeak (48000.0, m.freq, m.q, m.gainDb);
        juce::Path p;
        for (int i = 0; i <= (int) a.getWidth(); i += 2)
        {
            const double f = 20.0 * std::pow (1000.0, i / (double) a.getWidth());
            const float y = yFor (b.magnitudeDb (48000.0, f));
            if (i == 0) p.startNewSubPath (a.getX() + i, y); else p.lineTo (a.getX() + i, y);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (2.5f));
    };
    if (sa || st)
    {
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.setColour (col::task);   g.drawText (T ("━ EQ z zadania"), (int) a.getRight() - 230, (int) a.getY(), 110, 16, juce::Justification::right);
        g.setColour (col::answer); g.drawText (T ("━ moja odpowiedź"), (int) a.getRight() - 115, (int) a.getY(), 115, 16, juce::Justification::right);
    }
    if (sa) curve (am, col::answer);
    if (st) curve (tm, col::task);
    if (! st && ! sa)
    {
        g.setColour (col::dim);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (T ("Krzywa pojawi się po sprawdzeniu odpowiedzi"), a.toNearestInt(), juce::Justification::centred);
    }
}

void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel2);
    g.fillRoundedRectangle (r, 3.0f);
    const float db = level > 1e-6f ? 20.0f * std::log10 (level) : -100.0f;
    const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setColour (db > -1.0f ? col::bad : db > -12.0f ? col::task : col::clean);
    g.fillRoundedRectangle (r.withWidth (r.getWidth() * frac), 3.0f);
}

// ---------------- MainComponent ----------------
static void styleLabel (juce::Label& l, float size, juce::Colour c, bool bold = false)
{
    l.setFont (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    l.setColour (juce::Label::textColourId, c);
}

MainComponent::MainComponent (bool openAudio)
{
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);

    juce::PropertiesFile::Options po;
    po.applicationName = "Sluchownia";
    po.filenameSuffix = ".settings";
    po.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (po);

    title.setText (T ("SŁUCHOWNIA"), juce::dontSendNotification);
    styleLabel (title, 24.0f, col::text, true);
    subtitle.setText (T ("trening słuchu · EQ"), juce::dontSendNotification);
    styleLabel (subtitle, 13.0f, col::dim);
    addAndMakeVisible (title); addAndMakeVisible (subtitle);

    sourceBox.addItem (T ("Wejście audio (Spotify przez BlackHole)"), 1);
    sourceBox.addItem (T ("Szum różowy"), 2);
    sourceBox.onChange = [this] { engine.source = sourceBox.getSelectedId() - 1; saveSettings(); };
    addAndMakeVisible (sourceBox);

    audioBtn.setButtonText (T ("Ustawienia audio"));
    audioBtn.onClick = [this] { showAudioSettings(); };
    addAndMakeVisible (audioBtn);
    addAndMakeVisible (inMeter);

    outGain.setSliderStyle (juce::Slider::LinearHorizontal);
    outGain.setRange (-30.0, 6.0, 0.5);
    outGain.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
    outGain.setTextValueSuffix (" dB");
    outGain.onValueChange = [this] { engine.outGainDb = (float) outGain.getValue(); saveSettings(); };
    addAndMakeVisible (outGain);
    outLbl.setText (T ("Głośność"), juce::dontSendNotification);
    styleLabel (outLbl, 13.0f, col::dim);
    addAndMakeVisible (outLbl);

    // settings
    setHdr.setText (T ("ĆWICZENIE"), juce::dontSendNotification);
    styleLabel (setHdr, 13.0f, col::dim, true);
    addAndMakeVisible (setHdr);
    auto mkLbl = [this] (juce::Label& l, const char* s) { l.setText (T (s), juce::dontSendNotification); styleLabel (l, 13.0f, col::text); addAndMakeVisible (l); };
    mkLbl (freqLbl, "Częstotliwości");
    mkLbl (gainLbl, "Wielkość zmiany");
    mkLbl (dirLbl, "Kierunek");
    mkLbl (qLbl, "Szerokość (Q)");

    freqSet.addItem (T ("Oktawy: 63 Hz – 8 kHz (8)"), 1);
    freqSet.addItem (T ("Oktawy: 31 Hz – 16 kHz (10)"), 2);
    freqSet.addItem (T ("Tercje: 100 Hz – 10 kHz (21)"), 3);
    freqSet.addItem (T ("Tercje: 25 Hz – 16 kHz (29)"), 4);
    gainBox.addItem ("3 dB", 3); gainBox.addItem ("6 dB", 6); gainBox.addItem ("9 dB", 9);
    gainBox.addItem ("12 dB", 12); gainBox.addItem ("15 dB", 15);
    dirBox.addItem (T ("Tylko boost"), 1); dirBox.addItem (T ("Tylko cut"), 2); dirBox.addItem (T ("Boost i cut"), 3);
    qBox.addItem (T ("Szeroko (Q 0,7)"), 7); qBox.addItem (T ("Średnio (Q 1,4)"), 14);
    qBox.addItem (T ("Wąsko (Q 3)"), 30); qBox.addItem (T ("Bardzo wąsko (Q 6)"), 60);
    for (auto* b : { &freqSet, &gainBox, &dirBox, &qBox })
    {
        addAndMakeVisible (*b);
        b->onChange = [this] { rebuildFreqButtons(); saveSettings(); newQuestion(); };
    }
    matchBtn.setButtonText (T ("Wyrównaj głośność A/B"));
    matchBtn.onClick = [this] { engine.loudnessMatch = matchBtn.getToggleState(); saveSettings(); };
    autoEqBtn.setButtonText (T ("Nowe pytanie startuje od EQ"));
    autoEqBtn.onClick = [this] { saveSettings(); };
    addAndMakeVisible (matchBtn); addAndMakeVisible (autoEqBtn);

    statHdr.setText (T ("WYNIKI SESJI"), juce::dontSendNotification);
    styleLabel (statHdr, 13.0f, col::dim, true);
    styleLabel (statText, 14.0f, col::text);
    statText.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (statHdr); addAndMakeVisible (statText);

    // A/B
    auto setupAB = [this] (juce::TextButton& b, const char* txt, juce::Colour c, Listen l)
    {
        b.setButtonText (T (txt));
        b.setColour (juce::TextButton::buttonOnColourId, c);
        b.setColour (juce::TextButton::buttonColourId, col::panel2);
        b.setColour (juce::TextButton::textColourOffId, c);
        b.getProperties().set ("fontSize", 22.0f);
        b.setWantsKeyboardFocus (false);
        b.onClick = [this, l] { setListen (l); };
        addAndMakeVisible (b);
    };
    setupAB (cleanBtn, "CZYSTY", col::clean, Listen::Clean);
    setupAB (taskBtn, "EQ", col::task, Listen::Task);
    setupAB (answerBtn, "MOJA ODPOWIEDŹ", col::answer, Listen::Answer);

    hint.setText (T ("Spacja: czysty ⇄ EQ   ·   ← → wybór pasma   ·   ↑ boost  ↓ cut   ·   Enter: sprawdź   ·   N: następne"), juce::dontSendNotification);
    styleLabel (hint, 12.0f, col::dim);
    hint.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (hint);

    styleLabel (question, 16.0f, col::text, true);
    question.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (question);

    for (auto* b : { &boostBtn, &cutBtn, &checkBtn, &nextBtn })
    {
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", 16.0f);
        addAndMakeVisible (*b);
    }
    boostBtn.setButtonText (T ("BOOST  +"));
    cutBtn.setButtonText (T ("CUT  −"));
    boostBtn.setColour (juce::TextButton::buttonOnColourId, col::answer);
    cutBtn.setColour (juce::TextButton::buttonOnColourId, col::answer);
    boostBtn.onClick = [this] { selectDir (+1); };
    cutBtn.onClick = [this] { selectDir (-1); };
    checkBtn.setButtonText (T ("SPRAWDŹ"));
    checkBtn.setColour (juce::TextButton::buttonColourId, col::clean.withAlpha (0.85f));
    checkBtn.setColour (juce::TextButton::textColourOffId, col::bg);
    checkBtn.onClick = [this] { checkAnswer(); };
    nextBtn.setButtonText (T ("NASTĘPNE"));
    nextBtn.onClick = [this] { newQuestion(); };

    styleLabel (result, 17.0f, col::text, true);
    result.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (result);
    addAndMakeVisible (view);

    // restore settings
    sourceBox.setSelectedId (props->getIntValue ("source", 1), juce::dontSendNotification);
    freqSet.setSelectedId (props->getIntValue ("freqSet", 1), juce::dontSendNotification);
    gainBox.setSelectedId (props->getIntValue ("gain", 12), juce::dontSendNotification);
    dirBox.setSelectedId (props->getIntValue ("dir", 1), juce::dontSendNotification);
    qBox.setSelectedId (props->getIntValue ("q", 14), juce::dontSendNotification);
    matchBtn.setToggleState (props->getBoolValue ("match", true), juce::dontSendNotification);
    autoEqBtn.setToggleState (props->getBoolValue ("autoEq", false), juce::dontSendNotification);
    outGain.setValue (props->getDoubleValue ("outGain", -6.0), juce::dontSendNotification);
    engine.source = sourceBox.getSelectedId() - 1;
    engine.loudnessMatch = matchBtn.getToggleState();
    engine.outGainDb = (float) outGain.getValue();

    rebuildFreqButtons();

    if (openAudio)
    {
        std::unique_ptr<juce::XmlElement> saved (props->getXmlValue ("audioDevice"));
        const juce::String err = deviceManager.initialise (2, 2, saved.get(), true);
        deviceManager.addAudioCallback (this);
        audioOpen = true;
    }
    else
    {
        engine.prepare (48000.0);
    }

    newQuestion();
    setSize (1100, 700);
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

void MainComponent::saveSettings()
{
    if (! props) return;
    props->setValue ("source", sourceBox.getSelectedId());
    props->setValue ("freqSet", freqSet.getSelectedId());
    props->setValue ("gain", gainBox.getSelectedId());
    props->setValue ("dir", dirBox.getSelectedId());
    props->setValue ("q", qBox.getSelectedId());
    props->setValue ("match", matchBtn.getToggleState());
    props->setValue ("autoEq", autoEqBtn.getToggleState());
    props->setValue ("outGain", outGain.getValue());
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
    inMeter.setLevel (engine.inLevel.load());
}

std::vector<float> MainComponent::currentFreqs() const
{
    int n = 0;
    std::vector<float> v;
    switch (freqSet.getSelectedId())
    {
        case 2: { auto* f = isoOctaves (n); v.assign (f, f + n); break; }
        case 3: { auto* f = isoThirds (n); for (int i = 0; i < n; ++i) if (f[i] >= 100 && f[i] <= 10000) v.push_back (f[i]); break; }
        case 4: { auto* f = isoThirds (n); v.assign (f, f + n); break; }
        default: { auto* f = isoOctaves (n); for (int i = 0; i < n; ++i) if (f[i] >= 63 && f[i] <= 8000) v.push_back (f[i]); break; }
    }
    return v;
}

float MainComponent::currentGain() const { return (float) juce::jmax (3, gainBox.getSelectedId()); }
float MainComponent::currentQ() const { return juce::jmax (7, qBox.getSelectedId()) / 10.0f; }

static juce::String freqName (float f)
{
    if (f >= 1000.0f)
    {
        const float k = f / 1000.0f;
        return (std::abs (k - std::round (k)) < 0.01f ? juce::String ((int) std::round (k)) : juce::String (k, 2).trimCharactersAtEnd ("0").replaceCharacter ('.', ',')) + "k";
    }
    if (f == 31.5f) return "31,5";
    return juce::String ((int) f);
}

static juce::String hzName (float f)
{
    if (f >= 1000.0f) return freqName (f).dropLastCharacters (1) + " kHz";
    return freqName (f) + " Hz";
}

void MainComponent::rebuildFreqButtons()
{
    for (auto* b : freqBtns) removeChildComponent (b);
    freqBtns.clear();
    auto fs = currentFreqs();
    for (size_t i = 0; i < fs.size(); ++i)
    {
        auto* b = freqBtns.add (new juce::TextButton (freqName (fs[i])));
        b->setColour (juce::TextButton::buttonOnColourId, col::answer);
        b->setWantsKeyboardFocus (false);
        b->getProperties().set ("fontSize", fs.size() > 12 ? 13.0f : 16.0f);
        const int idx = (int) i;
        b->onClick = [this, idx] { selectFreq (idx); };
        addAndMakeVisible (b);
    }
    selFreq = -1;
    view.setMarks (fs);
    resized();
}

void MainComponent::newQuestion()
{
    auto fs = currentFreqs();
    if (fs.empty()) return;
    const int dirMode = dirBox.getSelectedId();
    float sign = dirMode == 2 ? -1.0f : dirMode == 3 ? (rng.nextBool() ? 1.0f : -1.0f) : 1.0f;

    int idx = rng.nextInt ((int) fs.size());
    if (haveQuestion && fs.size() > 1) // avoid repeating identical frequency
        for (int tries = 0; tries < 4 && fs[(size_t) idx] == taskMove.freq; ++tries) idx = rng.nextInt ((int) fs.size());

    taskMove = { fs[(size_t) idx], sign * currentGain(), currentQ() };
    engine.setTask (taskMove);
    engine.setAnswer ({ 1000.0f, 0.0f, currentQ() });
    haveQuestion = true;
    checked = false;
    selFreq = -1;
    selDir = dirMode == 1 ? +1 : dirMode == 2 ? -1 : 0;
    ++qCount;
    result.setText ({}, juce::dontSendNotification);
    view.setCurves (false, {}, false, {});
    setListen (autoEqBtn.getToggleState() ? Listen::Task : (listenState == Listen::Answer ? Listen::Task : listenState));
    updateUi();
}

void MainComponent::selectFreq (int idx)
{
    if (checked) return;
    selFreq = idx;
    updateUi();
}

void MainComponent::selectDir (int d)
{
    if (checked || dirBox.getSelectedId() != 3) return;
    selDir = d;
    updateUi();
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
    if (checked || selFreq < 0 || selDir == 0) return;
    auto fs = currentFreqs();
    const float af = fs[(size_t) selFreq];
    const float ag = selDir * std::abs (taskMove.gainDb);
    const EqMove ans { af, ag, taskMove.q };
    engine.setAnswer (ans);
    const int pts = scoreAnswer (taskMove.freq, taskMove.gainDb, af, ag);
    checked = true;
    ptsSum += pts;
    auto& pf = perFreq[(int) std::round (taskMove.freq * 10)];
    pf.first++;
    if (pts == 100) { ++exact; ++streak; bestStreak = juce::jmax (bestStreak, streak); pf.second++; }
    else streak = 0;

    const juce::String corr = hzName (taskMove.freq) + " " + (taskMove.gainDb > 0 ? "+" : T ("−")) + juce::String ((int) std::abs (taskMove.gainDb)) + " dB";
    juce::String msg;
    if (pts == 100) { msg = T ("Trafione! ") + corr + T ("  ·  100 pkt"); result.setColour (juce::Label::textColourId, col::good); }
    else
    {
        const double oct = std::log2 (af / taskMove.freq);
        juce::String dist = std::abs (oct) < 0.05 ? juce::String() : T ("o ") + juce::String (std::abs (oct), 1).trimCharactersAtEnd ("0").trimCharactersAtEnd (".").replaceCharacter ('.', ',') + T (" okt. ") + (oct > 0 ? T ("za wysoko") : T ("za nisko"));
        juce::String dir = (ag > 0) != (taskMove.gainDb > 0) ? T (", zły kierunek") : juce::String();
        msg = T ("Było: ") + corr + T ("  ·  ") + dist + dir + T ("  ·  ") + juce::String (pts) + " pkt";
        result.setColour (juce::Label::textColourId, pts >= 40 ? col::task : col::bad);
    }
    result.setText (msg, juce::dontSendNotification);
    view.setCurves (true, taskMove, true, ans);
    updateUi();
}

void MainComponent::updateUi()
{
    const bool both = dirBox.getSelectedId() == 3;
    for (int i = 0; i < freqBtns.size(); ++i)
    {
        auto* b = freqBtns[i];
        b->setToggleState (i == selFreq, juce::dontSendNotification);
        b->setEnabled (! checked || i == selFreq);
    }
    // after check: highlight correct frequency in task colour
    if (checked)
    {
        auto fs = currentFreqs();
        for (int i = 0; i < freqBtns.size(); ++i)
            if (fs[(size_t) i] == taskMove.freq)
            {
                freqBtns[i]->setEnabled (true);
                freqBtns[i]->setColour (juce::TextButton::buttonColourId, col::task.withAlpha (0.8f));
            }
            else freqBtns[i]->setColour (juce::TextButton::buttonColourId, col::panel2);
    }
    else for (auto* b : freqBtns) b->setColour (juce::TextButton::buttonColourId, col::panel2);

    boostBtn.setVisible (both); cutBtn.setVisible (both);
    boostBtn.setToggleState (selDir > 0, juce::dontSendNotification);
    cutBtn.setToggleState (selDir < 0, juce::dontSendNotification);
    checkBtn.setEnabled (! checked && selFreq >= 0 && selDir != 0);
    answerBtn.setEnabled (checked);

    juce::String dirTxt = dirBox.getSelectedId() == 1 ? T ("podbite") : dirBox.getSelectedId() == 2 ? T ("wycięte") : T ("podbite albo wycięte");
    question.setText (T ("Pytanie ") + juce::String (qCount) + T (":  które pasmo jest ") + dirTxt + "?", juce::dontSendNotification);

    const int answered = checked ? qCount : qCount - 1;
    juce::String s;
    s << T ("Odpowiedzi: ") << answered << "\n";
    s << T ("Średnia: ") << (answered > 0 ? juce::String (ptsSum / answered) : juce::String ("–")) << " pkt\n";
    s << T ("Dokładnie trafione: ") << exact << (answered > 0 ? " (" + juce::String (100 * exact / answered) + "%)" : juce::String()) << "\n";
    s << T ("Seria: ") << streak << T ("   (najlepsza ") << bestStreak << ")\n";
    // weakest bands
    std::vector<std::pair<float, juce::String>> weak;
    for (auto& [k, v] : perFreq)
        if (v.first >= 2) weak.push_back ({ (float) v.second / v.first, freqName (k / 10.0f) + " (" + juce::String (v.second) + "/" + juce::String (v.first) + ")" });
    std::sort (weak.begin(), weak.end(), [] (auto& a, auto& b) { return a.first < b.first; });
    if (! weak.empty())
    {
        s << T ("\nNajsłabsze pasma:\n");
        for (size_t i = 0; i < std::min<size_t> (3, weak.size()); ++i) s << "  " << weak[i].second << "\n";
    }
    statText.setText (s, juce::dontSendNotification);
}

bool MainComponent::keyPressed (const juce::KeyPress& k)
{
    const int c = k.getKeyCode();
    if (c == juce::KeyPress::spaceKey)
    {
        setListen (listenState == Listen::Clean ? Listen::Task : Listen::Clean);
        return true;
    }
    if (c == juce::KeyPress::returnKey) { if (checked) newQuestion(); else checkAnswer(); return true; }
    if (k.getTextCharacter() == 'n' || k.getTextCharacter() == 'N') { newQuestion(); return true; }
    if (k.getTextCharacter() == 'm' || k.getTextCharacter() == 'M') { setListen (Listen::Answer); return true; }
    if (c == juce::KeyPress::leftKey)  { selectFreq (selFreq < 0 ? freqBtns.size() / 2 : juce::jmax (0, selFreq - 1)); return true; }
    if (c == juce::KeyPress::rightKey) { selectFreq (selFreq < 0 ? freqBtns.size() / 2 : juce::jmin (freqBtns.size() - 1, selFreq + 1)); return true; }
    if (c == juce::KeyPress::upKey)   { selectDir (+1); return true; }
    if (c == juce::KeyPress::downKey) { selectDir (-1); return true; }
    return false;
}

void MainComponent::showAudioSettings()
{
    auto* sel = new juce::AudioDeviceSelectorComponent (deviceManager, 1, 2, 1, 2, false, false, true, false);
    sel->setSize (520, 380);
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (sel);
    o.dialogTitle = T ("Ustawienia audio – wejście: BlackHole, wyjście: Twoje słuchawki/głośniki");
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
    auto header = r.removeFromTop (64);
    g.setColour (col::panel);
    g.fillRect (header);
    auto side = r.removeFromLeft (290).reduced (12);
    g.fillRoundedRectangle (side.toFloat(), 10.0f);
}

void MainComponent::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (64).reduced (16, 10);
    auto tl = header.removeFromLeft (220);
    title.setBounds (tl.removeFromTop (26));
    subtitle.setBounds (tl);
    auto hr = header;
    outGain.setBounds (hr.removeFromRight (200).withSizeKeepingCentre (200, 24));
    outLbl.setBounds (hr.removeFromRight (70).withSizeKeepingCentre (70, 24));
    hr.removeFromRight (12);
    audioBtn.setBounds (hr.removeFromRight (150).withSizeKeepingCentre (150, 32));
    hr.removeFromRight (12);
    inMeter.setBounds (hr.removeFromRight (90).withSizeKeepingCentre (90, 8));
    hr.removeFromRight (8);
    sourceBox.setBounds (hr.removeFromRight (300).withSizeKeepingCentre (300, 30));

    auto side = r.removeFromLeft (290).reduced (12).reduced (14, 12);
    setHdr.setBounds (side.removeFromTop (22));
    auto row = [&] (juce::Label& l, juce::Component& c)
    {
        side.removeFromTop (6);
        l.setBounds (side.removeFromTop (20));
        c.setBounds (side.removeFromTop (30));
    };
    row (freqLbl, freqSet); row (gainLbl, gainBox); row (dirLbl, dirBox); row (qLbl, qBox);
    side.removeFromTop (10);
    matchBtn.setBounds (side.removeFromTop (26));
    autoEqBtn.setBounds (side.removeFromTop (26));
    side.removeFromTop (16);
    statHdr.setBounds (side.removeFromTop (22));
    statText.setBounds (side);

    auto m = r.reduced (16, 12);
    auto ab = m.removeFromTop (92);
    const int bw = (ab.getWidth() - 24) / 3;
    cleanBtn.setBounds (ab.removeFromLeft (bw)); ab.removeFromLeft (12);
    taskBtn.setBounds (ab.removeFromLeft (bw)); ab.removeFromLeft (12);
    answerBtn.setBounds (ab);
    hint.setBounds (m.removeFromTop (24));
    m.removeFromTop (6);
    question.setBounds (m.removeFromTop (28));
    m.removeFromTop (6);

    const int n = freqBtns.size();
    const int perRow = n > 12 ? (n + 1) / 2 : n;
    const int rows = n > 0 ? (n + perRow - 1) / perRow : 0;
    for (int rIdx = 0; rIdx < rows; ++rIdx)
    {
        auto fr = m.removeFromTop (48);
        const int w = fr.getWidth() / perRow;
        for (int i = 0; i < perRow; ++i)
        {
            const int idx = rIdx * perRow + i;
            if (idx < n) freqBtns[idx]->setBounds (fr.getX() + i * w, fr.getY(), w - 4, fr.getHeight() - 4);
        }
    }
    m.removeFromTop (8);
    auto act = m.removeFromTop (46);
    nextBtn.setBounds (act.removeFromRight (150));
    act.removeFromRight (10);
    checkBtn.setBounds (act.removeFromRight (180));
    if (boostBtn.isVisible() || true)
    {
        boostBtn.setBounds (act.removeFromLeft (140)); act.removeFromLeft (8);
        cutBtn.setBounds (act.removeFromLeft (140));
    }
    m.removeFromTop (6);
    result.setBounds (m.removeFromTop (32));
    m.removeFromTop (6);
    view.setBounds (m);
}
} // namespace sl
