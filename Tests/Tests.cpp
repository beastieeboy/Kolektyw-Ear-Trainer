#include "MainComponent.h"
#include <cstdio>

using namespace sl;
static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; std::printf ("FAIL: " __VA_ARGS__); std::printf ("\n"); } else { std::printf ("ok:   " __VA_ARGS__); std::printf ("\n"); } } while (0)

static double rmsDb (const std::vector<float>& v, size_t from)
{
    double s = 0; for (size_t i = from; i < v.size(); ++i) s += v[i] * (double) v[i];
    return 10 * std::log10 (s / (v.size() - from) + 1e-30);
}

static void runSine (Engine& e, double f, int listen, std::vector<float>& outL, int seconds = 3)
{
    const double fs = 48000; const int n = 480, total = (int) fs * seconds;
    e.listen = listen;
    std::vector<float> in (n), oL (n), oR (n);
    outL.clear();
    static double ph = 0;
    for (int done = 0; done < total; done += n)
    {
        for (int i = 0; i < n; ++i) { in[i] = 0.125f * (float) std::sin (ph); ph += 2 * M_PI * f / fs; }
        const float* ins[2] = { in.data(), in.data() };
        float* outs[2] = { oL.data(), oR.data() };
        e.process (ins, 2, outs, 2, n);
        outL.insert (outL.end(), oL.begin(), oL.end());
    }
}

static const std::vector<float> iso31 = importantBands (31);
// ---- questions: every band of every level comes up, nothing cancels out
static void testQuestions()
{
    std::mt19937 r (1);
    static const int steps[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 16, 23, 31 };
    bool all = true, sizes = true, strong = true;
    for (int c = 1; c <= 5; ++c)
        for (int st : steps)
        {
            const auto bands = importantBands (std::max (st, c + 1));
            std::map<float, int> seen;
            for (int i = 0; i < 1500; ++i)
            {
                const auto t = makeTask (bands, c, 3, 9, 1.2f, 1, r);
                sizes &= (int) t.size() == c;
                Cascade cs; cs.set (48000, t);
                for (auto& m : t) { seen[m.freq]++; strong &= cs.magnitudeDb (48000, m.freq) / m.gainDb >= 0.6; }
            }
            all &= seen.size() == bands.size();
        }
    CHECK (sizes, "every question has as many moves as the level says");
    CHECK (all, "every band of every level is asked");
    CHECK (strong, "no move is cancelled by its neighbours");
    bool shelves = true;
    for (int i = 0; i < 3000; ++i)
        for (auto& m : makeTask (iso31, 2, 3, 9, 1.2f, 2, r))
            shelves &= (m.type == LowShelf && lowShelfOk (m.freq)) || (m.type == HighShelf && highShelfOk (m.freq));
    CHECK (shelves, "shelf mode: two audible shelves, no bells");
}

// ---- engine: no clipping, no clicks on a new question, no blow-up
static void testEngineSafety()
{
    std::mt19937 r (2);
    std::vector<float> L (512), R (512);
    float* out[2] = { L.data(), R.data() };
    {
        Engine e; e.outGainDb = 6; e.loudnessMatch = false; e.source = 1; e.listen = 1; e.prepare (48000);
        float pk = 0;
        for (int i = 0; i < 2000; ++i)
        {
            if (i % 40 == 0) e.setTask (makeTask (importantBands (9), 5, 1, 9, 1.2f, 1, r));
            e.process (nullptr, 0, out, 2, 512);
            for (float v : L) pk = std::max (pk, std::abs (v));
        }
        CHECK (pk <= 0.8901f, "5 boosts at +6 dB output never pass -1 dBFS (peak %.3f)", pk);
    }
    {
        // 110 Hz tone, a new question every 40 blocks while EQ is on: no steps bigger than the tone itself makes
        Engine e; e.outGainDb = -6; e.loudnessMatch = false; e.listen = 1; e.prepare (48000);
        std::vector<float> in (512);
        const float* ins[1] = { in.data() };
        double ph = 0; float last = 0, step = 0, own = 0;
        for (int i = 0; i < 4000; ++i)
        {
            if (i % 40 == 0) e.setTask (i % 200 == 0 ? std::vector<EqMove>() : makeTask (importantBands (9), 3, 3, 9, 1.2f, 1, r));
            for (auto& v : in) { v = 0.25f * (float) std::sin (ph); ph += 2 * M_PI * 110 / 48000; }
            e.process (ins, 1, out, 2, 512);
            for (float v : L) { auto& m = i % 40 < 8 ? step : own; if (i > 10) m = std::max (m, std::abs (v - last)); last = v; }
        }
        CHECK (step < own * 1.1f, "new question without a click (largest step %.5f, between questions %.5f)", step, own);
    }
    {
        Engine e; e.loudnessMatch = false; e.listen = 1; e.prepare (16000);   // Bluetooth call mode
        e.setTask ({ { 12500, 9, 1.2f }, { 1000, 9, 1.2f } });
        std::vector<float> in (512, 0.1f); in[7] = std::numeric_limits<float>::quiet_NaN();
        const float* ins[1] = { in.data() };
        bool finite = true;
        for (int i = 0; i < 400; ++i) { e.process (ins, 1, out, 2, 512); for (float v : L) finite &= std::isfinite (v) && std::abs (v) < 1.0f; }
        CHECK (finite, "16 kHz device and a NaN at the input stay harmless");
    }
    {
        Engine e; e.outGainDb = 0; e.inputArmed = false; e.prepare (48000);
        std::vector<float> in (512, 0.5f); const float* ins[1] = { in.data() };
        e.process (ins, 1, out, 2, 512);
        float pk = 0; for (float v : L) pk = std::max (pk, std::abs (v));
        CHECK (pk == 0.0f, "an input we did not choose stays silent");
    }
    {
        // loudness match switched while the EQ plays
        Engine e; e.outGainDb = -6; e.loudnessMatch = false; e.listen = 1; e.setTask ({ { 125, 9, 1.2f }, { 800, 9, 1.2f } }); e.prepare (48000);
        std::vector<float> in (512); const float* ins[1] = { in.data() };
        double ph = 0; float last = 0, step = 0, own = 0;
        for (int i = 0; i < 200; ++i)
        {
            if (i == 100) e.loudnessMatch = true;
            for (auto& v : in) { v = 0.1f * (float) std::sin (ph); ph += 2 * M_PI * 110 / 48000; }
            e.process (ins, 1, out, 2, 512);
            for (float v : L) { auto& mx = i >= 100 ? step : own; if (i > 10) mx = std::max (mx, std::abs (v - last)); last = v; }
        }
        CHECK (step < own * 1.1f, "loudness match switches without a click (%.5f, before %.5f)", step, own);
    }
}

// ---- class file: damage, backups, CSV
static void testStore (const juce::File& dir)
{
    TeacherStore s;
    Student a; a.name = U8 ("Żaneta; \"Ż\""); a.total = 7; a.grades.add (5);
    SchoolClass c; c.year = "2026/2027"; c.name = "3A"; c.students = { a }; c.bands = 9; c.corr = 2;
    s.classes = { c }; s.current = 0;
    CHECK (s.save() && TeacherStore::file().isAChildOf (dir), "classes saved inside the test folder");
    CHECK (s.save() && TeacherStore::backups().size() == 1, "daily backup made (%d)", TeacherStore::backups().size());
    TeacherStore::file().replaceWithText (TeacherStore::file().loadFileAsString().dropLastCharacters (9));
    TeacherStore b; b.load();
    CHECK (b.classes.size() == 1 && b.classes[0].students[0].grades[0] == 5, "damaged file: grades come back from the backup");
    CHECK (b.loadMessage.isNotEmpty() && dir.getNumberOfChildFiles (juce::File::findFiles, "klasy-uszkodzony*") == 1, "damaged file put aside and reported");
    const auto csv = b.csv();
    CHECK ((juce::uint8) csv.toRawUTF8()[0] == 0xef && csv.contains (U8 ("\"Żaneta; \"\"Ż\"\"\";7;0;\"5\"")), "CSV has a BOM and quoted names");
    CHECK (TeacherStore::cell ("=1+1") == "\"'=1+1\"", "CSV name is never a formula");
    auto junk = dir.getChildFile ("junk.json"); junk.replaceWithText ("[1,2,3]");
    CHECK (b.importFrom (junk) == -1 && b.classes.size() == 1, "a file without classes is refused");
    CHECK (b.classes[0].bands == 9 && b.classes[0].corr == 2, "a class keeps its exercise");

    // the newest copy of a day wins over the daily one made before it
    const auto day = TeacherStore::backups()[0].getFileNameWithoutExtension().substring (0, 10);
    auto later = c; later.students[0].total = 99;
    TeacherStore l; l.classes = { later }; l.current = 0;
    TeacherStore::backupFolder().getChildFile (day + " 235959 przed-importem.json").replaceWithText (l.toJson());
    TeacherStore::file().deleteFile();
    TeacherStore g; g.load();
    CHECK (g.classes.size() == 1 && g.classes[0].students[0].total == 99 && g.loadMessage.isNotEmpty(), "missing file: the newest copy comes back, with a message");

    TeacherStore::file().replaceWithText (R"({"classes":[{"students":[{"name":"Ola","total":3000000000,"grades":[5,"bdb"]}]}],"current":0})");
    TeacherStore p; p.load();
    CHECK (p.classes.size() == 1 && p.classes[0].year.isNotEmpty() && p.classes[0].students[0].total == 1000000 && p.loadMessage.isNotEmpty()
           && dir.getNumberOfChildFiles (juce::File::findFiles, "klasy-niepelny*") == 1, "partly readable file: nobody disappears, the original is kept");
    TeacherStore::file().deleteFile();
    CHECK (sameName (U8 ("Z\xcc\x87" "aneta \xc5\x81" "UKASZ"), U8 ("\xc5\xbb" "aneta \xc5\x82" "ukasz")), "the same name typed two ways is one person");
    CHECK (! sameName ("Ola", U8 ("Óla")), "different letters stay different");
    CHECK (! TeacherStore::writeSafely (juce::File ("/dev/null/nope/klasy.json"), "x"), "failed write is reported");
}

static juce::KeyPress key (int code, juce::juce_wchar ch = 0, int mods = 0) { return juce::KeyPress (code, juce::ModifierKeys (mods), ch); }

static void answerRight (MainComponent& m)
{
    for (auto& t : m.taskMoves)
        for (size_t i = 0; i < m.board.freqs.size(); ++i)
            if (m.board.freqs[i] == t.freq) { m.board.tool = t.type; m.board.toggle ((int) i, t.gainDb > 0 ? 1 : -1); }
}

// ---- the quiz itself, driven like a user does it
static void testQuiz()
{
    MainComponent m (false);
    m.setLevel (15);   // 2.1
    do m.newQuestion(); while (m.taskMoves.empty());
    answerRight (m);
    m.requestCheck (true);
    CHECK (m.board.verdict == 1, "right answer = right");
    CHECK (m.statusText().containsIgnoreCase (freqName (m.taskMoves[0].freq).upToFirstOccurrenceOf ("k", false, false)), "status says what it was: %s", m.statusText().toRawUTF8());
    CHECK (m.cardFreq() == m.taskMoves[0].freq, "card explains the band in question");
    const auto before = m.taskMoves;
    m.keyPressed (key (juce::KeyPress::returnKey));
    CHECK (sameTask (before, m.taskMoves) && m.board.verdict == 1, "a double Enter does not wipe the result");

    juce::Thread::sleep (420);
    do { m.newQuestion(); } while (m.taskMoves.empty());
    m.keyStateChanged (false);
    m.keyPressed (key (juce::KeyPress::returnKey));
    CHECK (m.board.verdict < 0, "empty answer asks first");
    m.keyPressed (key (juce::KeyPress::returnKey));
    CHECK (m.board.verdict < 0, "a held Enter does nothing more");
    m.keyStateChanged (false);
    m.keyPressed (key (juce::KeyPress::returnKey));
    CHECK (m.board.verdict == 0, "second Enter = no change, wrong here");
    m.keyPressed (key ('n', 'n'));
    CHECK (m.board.verdict == 0, "N does not wipe a checked answer");

    do m.newQuestion(); while (m.taskMoves.empty());
    for (size_t i = 0; i < m.board.freqs.size(); ++i)
        if (m.board.freqs[i] == m.taskMoves[0].freq) m.board.toggle ((int) i, m.taskMoves[0].gainDb > 0 ? -1 : 1);
    m.requestCheck (false); m.requestCheck (false);
    CHECK (m.board.verdict == 0, "wrong direction = wrong");

    // the winning point does not wipe the answer the class is talking about; undo brings everything back
    auto& ts = m.teacherStore();
    SchoolClass c; c.year = "2026/2027"; c.name = "U"; Student a, b; a.name = "A"; b.name = "B"; a.round = a.total = 4; b.round = b.total = 3; c.students = { a, b };
    ts.classes = { c }; ts.current = 0;
    const int lvl = m.getLevel();
    m.teacherAward (0, 1);
    CHECK (m.board.verdict == 0 && m.getLevel() == lvl && ts.cls()->students[0].grades.size() == 1, "win: grade given, checked answer stays");
    juce::Thread::sleep (420);
    m.teacherAward (1, 1);
    m.undoTeacher();   // someone else's point: the win and its promised level stay
    CHECK (ts.cls()->students[0].grades.size() == 1, "undo of a later point keeps the grade");
    m.undoTeacher();
    CHECK (ts.cls()->students[0].grades.isEmpty() && ts.cls()->students[0].round == 4 && ts.cls()->students[1].round == 3, "undo takes the grade back");
    m.teacherAward (0, 1);
    m.advance();
    CHECK (m.getLevel() == lvl + 1, "next question is one level up: %d", m.getLevel());

    // a winning point that comes late does not swap the question
    m.setTeacherMode (true);
    for (auto& st : ts.cls()->students) st.round = 4;
    const auto asked = m.taskMoves;
    const int lv = m.getLevel();
    m.teacherAward (1, 1);
    CHECK (sameTask (asked, m.taskMoves) && m.getLevel() == lv, "late winning point leaves the question alone");
    m.teacherAward (0, 1); m.undoTeacher();
    m.advance();
    CHECK (m.getLevel() == lv + 1, "and the next one is a level up, also after an unrelated undo");
    m.undoTeacher();
    CHECK (m.getLevel() == lv && ts.cls()->students[1].grades.isEmpty(), "undo of the win takes the level back");
    m.setLevel (lv + 3); m.teacherAward (0, 1);
    const int after = m.getLevel(); m.setLevel (after + 2); m.undoTeacher();
    CHECK (m.getLevel() == after + 2, "undo of a plain point never moves the level");
    for (auto& st : ts.cls()->students) st.round = 4;
    m.teacherAward (0, 1); m.stepLevel (1);
    const int manual = m.getLevel(); m.advance();
    CHECK (m.getLevel() == manual, "no double level up after changing it by hand");

    // every class has its own exercise
    SchoolClass c2; c2.year = "2026/2027"; c2.name = "V"; c2.bands = 3; c2.corr = 1;
    ts.classes.push_back (c2);
    m.switchClass (1);
    CHECK (m.getLevel() == 1, "another class has its own level");
    m.stepLevel (1);
    m.switchClass (0);
    CHECK (m.getLevel() == manual, "and the first one is where it was: %d (%d)", m.getLevel(), manual);
    m.switchClass (1);
    CHECK (m.getLevel() == 2, "both are remembered");

    // holding Cmd+Z takes back one step
    m.setSize (1620, 860);
    for (int i = 0; i < 3; ++i) m.switchClass (0);
    for (auto& st : ts.cls()->students) st.round = 0;
    for (int i = 0; i < 3; ++i) m.teacherAward (0, 1);
    const auto real = MainComponent::keyIsRepeating;
    for (int i = 0; i < 10; ++i) { m.keyPressed (key ('z', 'z', juce::ModifierKeys::commandModifier)); MainComponent::keyIsRepeating = [] { return true; }; }
    CHECK (ts.cls()->students[0].round == 2, "held Cmd+Z = one step (%d)", ts.cls()->students[0].round);
    MainComponent::keyIsRepeating = real;
    m.keyPressed (key ('z', 'z', juce::ModifierKeys::commandModifier));
    CHECK (ts.cls()->students[0].round == 1, "a second press right after it = another step");

    // a win, then another class and back: undo still takes the level down; private practice never gets it
    const int won = m.getLevel();
    for (auto& st : ts.cls()->students) st.round = 4;
    m.teacherAward (0, 1);
    m.switchClass (1); m.switchClass (0);
    CHECK (m.getLevel() == won + 1, "the promised level is paid when the class changes");
    m.undoTeacher();
    CHECK (m.getLevel() == won, "and undo takes it back");
    for (auto& st : ts.cls()->students) st.round = 4;
    m.teacherAward (0, 1); m.newQuestion(); m.advance();
    CHECK (m.getLevel() == won + 1, "a changed setting does not cancel the promised level");
    for (auto& st : ts.cls()->students) st.round = 4;
    m.teacherAward (0, 1);
    const int bandsBefore = ts.cls()->bands;
    m.setTeacherMode (false); m.advance();
    CHECK (ts.cls()->bands > bandsBefore, "switching the lesson off keeps the level with the class");
    m.setTeacherMode (true);

    // the pupils stay when the window gets narrow
    m.setSize (1300, 860);
    CHECK (m.teacherVisible(), "narrow window keeps the pupils");
    m.testSideHidden (false);
    CHECK (! m.teacherVisible(), "Tab opens the settings for a moment");
    m.testSideHidden (true);
    m.setSize (1620, 860);
    CHECK (m.settings()->getBoolValue ("sideHidden", false) == false && m.teacherVisible(), "a narrow window is not remembered as a wish to hide the settings");
    m.setTeacherMode (false);

    // keyboard only: find the band and answer
    m.setLevel (5);
    do m.newQuestion(); while (m.taskMoves.empty());
    const auto t0 = m.taskMoves[0];
    for (int i = 0; i < 40; ++i) m.keyPressed (key (juce::KeyPress::leftKey));
    for (size_t i = 0; m.board.freqs[i] != t0.freq; ++i) m.keyPressed (key (juce::KeyPress::rightKey));
    m.keyPressed (key (t0.gainDb > 0 ? juce::KeyPress::upKey : juce::KeyPress::downKey));
    m.keyStateChanged (false); m.keyPressed (key (juce::KeyPress::returnKey));
    CHECK (m.board.verdict == 1, "arrows and Enter are enough to answer");

    // double click on "Następne"
    juce::Thread::sleep (420);
    m.actionClick(); m.actionClick();
    CHECK (m.board.verdict < 0, "second half of a double click answers nothing");

    // fewer bands with the mouse over the last one
    m.setLevel (14); m.board.testHover (30, {}); m.setLevel (1);
    m.createComponentSnapshot (m.getLocalBounds());
    CHECK (true, "fewer bands under the mouse is safe");

    // + always changes the exercise
    m.setLevel (1);
    bool differs = true; int guard = 0;
    while (m.getLevel() < 70 && ++guard < 80) { const auto f = m.board.freqs.size(); const int k = m.board.maxSel; m.stepLevel (1); differs &= f != m.board.freqs.size() || k != m.board.maxSel; }
    CHECK (differs && m.getLevel() == 70, "every step up is a different exercise (%d steps)", guard);
}

// ---- shelves only: the right band and direction is always a right answer; a marked band keeps its filter
static void testShelves()
{
    {
        juce::PropertiesFile::Options o;
        juce::PropertiesFile f (TeacherStore::folderOverride().getChildFile ("test.settings"), o);
        f.setValue ("types", 2); f.setValue ("teacher", false); f.save();
    }
    MainComponent m (false);
    bool all = true;
    for (int lvl : { 1, 4, 14, 15, 20 })
    {
        m.setLevel (lvl);
        for (int i = 0; i < 20; ++i)
        {
            do m.newQuestion(); while (m.taskMoves.empty());
            for (auto& t : m.taskMoves)
                for (size_t b = 0; b < m.board.freqs.size(); ++b)
                    if (m.board.freqs[b] == t.freq) m.board.toggle ((int) b, t.gainDb > 0 ? 1 : -1);   // no tool chosen
            m.checkAnswer();
            all &= m.board.verdict == 1;
        }
    }
    CHECK (all, "shelves only: no hidden filter trap");
    BandBoard b; b.setBands ({ 125, 800, 4000 }); b.maxSel = 2;
    b.tool = LowShelf; b.toggle (0, 1); b.tool = HighShelf; b.setSel (0, -1);
    CHECK (b.selType[0] == LowShelf && b.sel[0] == -1, "moving a mark keeps its filter");
    b.toggle (0, -1);
    CHECK (b.sel[0] == 0, "a click takes the mark away whatever the tool is");
}

// ---- results survive a restart; lessons and own practice are apart
static void testProgress()
{
    TeacherStore::folderOverride().getChildFile ("test.settings").deleteFile();
    int asked = 0;
    {
        MainComponent m (false);
        for (int i = 0; i < 3; ++i) { do m.newQuestion(); while (m.taskMoves.empty()); answerRight (m); m.checkAnswer(); }
        m.newQuestion(); m.keyPressed (key ('n', 'n'));
        asked = m.results().now().asked;
        m.setTeacherMode (true);
        CHECK (m.results().now().asked == 0, "a lesson starts with its own score");
        m.setTeacherMode (false);
    }
    MainComponent m (false);
    const auto& p = m.results();
    CHECK (asked == 3 && p.now().asked == 3 && p.now().right == 3 && p.streak == 3 && p.skipped == 1 && ! p.perFreq.empty(), "score, streak and bands come back after a restart");
    Progress q; q.fromText ("{broken"); q.fromText (R"({"days":[["x",9,2],5],"streak":-4})");
    CHECK (q.days.empty() && q.streak == 0, "damaged results are harmless");
}

// ---- audio devices, with a fake CoreAudio
struct FakeHw { juce::String name; bool in, out; juce::Array<double> rates; bool busy = false; };
static int opened = 0;
static std::vector<FakeHw> hw;
static juce::String hwDefaultOut;
static const FakeHw* findHw (const juce::String& n) { for (auto& h : hw) if (h.name == n) return &h; return nullptr; }
struct FakeDevice : juce::AudioIODevice
{
    juce::String o, i, err; juce::Array<double> rates; juce::BigInteger ic, oc; double sr = 48000; bool isOn = false; juce::AudioIODeviceCallback* cb = nullptr;
    FakeDevice (const juce::String& out, const juce::String& in) : juce::AudioIODevice (out.isEmpty() ? in : out, "Fake"), o (out), i (in)
    {
        if (auto* a = findHw (o)) rates = a->rates;
        if (auto* b = findHw (i)) { if (o.isEmpty()) rates = b->rates; else rates.removeValuesNotIn (b->rates); }
        if (rates.isEmpty()) err = "no common sample rate";
    }
    juce::StringArray getOutputChannelNames() override { return o.isEmpty() ? juce::StringArray() : juce::StringArray { "1", "2" }; }
    juce::StringArray getInputChannelNames() override  { return i.isEmpty() ? juce::StringArray() : juce::StringArray { "1", "2" }; }
    juce::Array<double> getAvailableSampleRates() override { return rates; }
    juce::Array<int> getAvailableBufferSizes() override { return { 512 }; }
    int getDefaultBufferSize() override { return 512; }
    juce::String open (const juce::BigInteger& a, const juce::BigInteger& b, double s, int) override { if (auto* h = findHw (o); h != nullptr && h->busy) return "busy"; ++opened; ic = a; oc = b; sr = s; isOn = true; return {}; }
    void close() override { isOn = false; }
    bool isOpen() override { return isOn; }
    void start (juce::AudioIODeviceCallback* c) override { cb = c; if (c) c->audioDeviceAboutToStart (this); }
    void stop() override { auto* c = cb; cb = nullptr; if (c) c->audioDeviceStopped(); }
    bool isPlaying() override { return cb != nullptr; }
    juce::String getLastError() override { return err; }
    int getCurrentBufferSizeSamples() override { return 512; }
    double getCurrentSampleRate() override { return sr; }
    int getCurrentBitDepth() override { return 32; }
    juce::BigInteger getActiveOutputChannels() const override { return oc; }
    juce::BigInteger getActiveInputChannels() const override { return ic; }
    int getOutputLatencyInSamples() override { return 0; }
    int getInputLatencyInSamples() override { return 0; }
};
struct FakeType : juce::AudioIODeviceType
{
    juce::StringArray ins, outs;
    FakeType() : juce::AudioIODeviceType ("Fake") {}
    void scanForDevices() override { ins.clear(); outs.clear(); for (auto& h : hw) { if (h.in) ins.add (h.name); if (h.out) outs.add (h.name); } }
    juce::StringArray getDeviceNames (bool i) const override { return i ? ins : outs; }
    int getDefaultDeviceIndex (bool i) const override { return juce::jmax (0, i ? ins.indexOf ("Mic") : outs.indexOf (hwDefaultOut)); }
    int getIndexOfDevice (juce::AudioIODevice*, bool) const override { return 0; }
    bool hasSeparateInputsAndOutputs() const override { return true; }
    juce::AudioIODevice* createDevice (const juce::String& o, const juce::String& i) override { return outs.contains (o) || ins.contains (i) ? new FakeDevice (o, i) : nullptr; }
    void changed() { scanForDevices(); callDeviceChangeListeners(); }
};
static FakeType* plug (MainComponent& m)
{
    auto& dm = m.deviceManager;
    while (dm.getAvailableDeviceTypes().size() > 0) dm.removeAudioDeviceType (dm.getAvailableDeviceTypes()[0]);
    auto* t = new FakeType();
    dm.addAudioDeviceType (std::unique_ptr<juce::AudioIODeviceType> (t));
    t->scanForDevices();
    m.startAudio();
    return t;
}
static juce::String pairOf (MainComponent& m) { auto s = m.deviceManager.getAudioDeviceSetup(); return s.inputDeviceName + " > " + s.outputDeviceName; }

static void testDevices()
{
    const juce::Array<double> ok { 44100.0, 48000.0 };
    const FakeHw bh { "BlackHole 2ch", true, true, ok }, mic { "Mic", true, false, ok }, spk { "MacBook Speakers", false, true, ok },
                 hp { "Headphones", false, true, ok }, multi { "Multi-Output Device", false, true, ok }, call { "AirPods", false, true, { 24000.0 } };
    TeacherStore::folderOverride().getChildFile ("test.settings").deleteFile();
    {
        hw = { bh, mic, spk, hp }; hwDefaultOut = "Headphones";
        MainComponent m (false); auto* t = plug (m);
        CHECK (pairOf (m) == "BlackHole 2ch > Headphones" && m.engine.inputArmed, "start: %s", pairOf (m).toRawUTF8());
        hw = { bh, mic, spk }; hwDefaultOut = "BlackHole 2ch"; t->changed();
        CHECK (! pairOf (m).startsWith ("Mic") || ! m.engine.inputArmed, "headphones unplugged: the microphone is never heard");
        m.pollDevices();
        CHECK (pairOf (m) == "BlackHole 2ch > MacBook Speakers" && m.engine.inputArmed, "after unplugging: %s", pairOf (m).toRawUTF8());
        hw = { bh, mic, spk, hp }; hwDefaultOut = "Headphones"; t->changed(); m.pollDevices();
        CHECK (pairOf (m) == "BlackHole 2ch > Headphones" && m.engine.inputArmed, "plugged back: %s", pairOf (m).toRawUTF8());
    }
    {
        hw = { mic, spk }; hwDefaultOut = "MacBook Speakers";
        MainComponent m (false); auto* t = plug (m);
        CHECK (pairOf (m) == " > MacBook Speakers" && ! m.engine.inputArmed && m.audioProblem().contains ("BlackHole"), "no BlackHole: no input, and the app says so");
        hw = { bh, mic, spk }; t->changed(); m.pollDevices();
        CHECK (pairOf (m) == "BlackHole 2ch > MacBook Speakers", "BlackHole installed later: %s", pairOf (m).toRawUTF8());
    }
    {
        hw = { bh, mic, spk, multi }; hwDefaultOut = "Multi-Output Device";
        // CoreAudio does not know the fake device, so the answer about its contents is supplied here.
        const auto real = MainComponent::containsBlackHole;
        MainComponent::containsBlackHole = [] (const juce::String& n) { return n == "Multi-Output Device"; };
        {
        MainComponent m (false); plug (m);
        CHECK (pairOf (m) == "BlackHole 2ch > MacBook Speakers", "Multi-Output with BlackHole is not used: %s", pairOf (m).toRawUTF8());
        }
        MainComponent::containsBlackHole = real;
    }
    {
        hw = { bh, mic, spk, call }; hwDefaultOut = "AirPods";
        MainComponent m (false); auto* t = plug (m);
        CHECK (m.audioProblem().contains ("AirPods"), "device that will not open is reported: %s", m.audioProblem().toRawUTF8());
        // picked by hand, so the app falls back to another output: the music must go on
        {
            juce::PropertiesFile::Options o;
            juce::PropertiesFile f (TeacherStore::folderOverride().getChildFile ("test.settings"), o);
            f.setValue ("outDev", "AirPods"); f.save();
            hwDefaultOut = "MacBook Speakers";
            MainComponent mf (false); plug (mf);
            bool armed = mf.engine.inputArmed;
            for (int i = 0; i < 20; ++i) { mf.pollDevices(); armed &= mf.engine.inputArmed; }
            CHECK (armed && pairOf (mf) == "BlackHole 2ch > MacBook Speakers", "fallback output keeps playing");
            for (auto& h : hw) if (h.name == "AirPods") h.rates = ok;
            for (int i = 0; i < 20; ++i) mf.pollDevices();
            CHECK (pairOf (mf) == "BlackHole 2ch > AirPods" && mf.audioProblem().isEmpty(), "and the chosen one is used again when it recovers: %s", pairOf (mf).toRawUTF8());
            auto* dead = mf.deviceManager.getCurrentAudioDevice();
            dead->stop(); dead->close();
            for (int i = 0; i < 4; ++i) mf.pollDevices();
            auto* d2 = mf.deviceManager.getCurrentAudioDevice();
            CHECK (d2 != nullptr && d2->isPlaying() && mf.engine.inputArmed, "a device that died by itself is started again");
        }
        {
            FakeHw held { "AirPods", false, true, ok, true };   // looks fine, but another program holds it
            hw = { bh, mic, spk, held };
            MainComponent mh (false); plug (mh);
            const int n = opened;
            for (int i = 0; i < 100; ++i) mh.pollDevices();
            CHECK (opened == n && mh.engine.inputArmed && pairOf (mh) == "BlackHole 2ch > MacBook Speakers", "a busy output is not tried over and over while music plays");
        }
        hw = { bh, mic, spk, call };
        hwDefaultOut = "MacBook Speakers"; t->changed(); m.pollDevices();
        CHECK (pairOf (m) == "BlackHole 2ch > MacBook Speakers" && m.engine.inputArmed && m.audioProblem().isEmpty(), "and the input survives it: %s", pairOf (m).toRawUTF8());
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    // never the real classes and settings of the person running this
    const auto sandbox = juce::File::createTempFile ("ket-tests");
    sandbox.createDirectory();
    TeacherStore::folderOverride() = sandbox;

    // 1. biquad magnitude at centre
    for (float g : { 3.f, 6.f, 12.f, -12.f })
    {
        Biquad b; b.setPeak (48000, 1000, 1.4, g);
        CHECK (std::abs (b.magnitudeDb (48000, 1000) - g) < 0.01, "peak %+.0f dB -> %.3f dB @1k", g, b.magnitudeDb (48000, 1000));
    }

    // 2. engine: clean null, task gain measured, no loudness match
    Engine e; e.prepare (48000); e.outGainDb = 0; e.loudnessMatch = false; e.source = 0;
    e.setTask ({ { 1000, 12, 1.4f } });
    std::vector<float> c, t;
    runSine (e, 1000, 0, c);
    runSine (e, 1000, 1, t);
    const double dc = rmsDb (c, 48000), dt = rmsDb (t, 48000);
    CHECK (std::abs (dc - (20*std::log10 (0.125) - 3.0103)) < 0.05, "clean path level %.3f dB (expect -21.07)", dc);
    CHECK (std::abs ((dt - dc) - 12.0) < 0.1, "task path +%.2f dB at 1 kHz (expect 12)", dt - dc);
    std::vector<float> t2; runSine (e, 8000, 1, t2);
    std::vector<float> c2; runSine (e, 8000, 0, c2);
    CHECK (std::abs (rmsDb (t2, 48000) - rmsDb (c2, 48000)) < 0.3, "task path far from centre ~0 dB (%.2f)", rmsDb (t2, 48000) - rmsDb (c2, 48000));

    // 3. crossfade: no jump larger than signal allows
    {
        std::vector<float> a, b; runSine (e, 1000, 0, a, 1);
        runSine (e, 1000, 1, b, 1);
        float maxStep = 0; for (size_t i = 1; i < 2000; ++i) maxStep = std::max (maxStep, std::abs (b[i] - b[i - 1]));
        const float sineMaxStep = (float) (4 * 0.125 * 2 * M_PI * 1000 / 48000);
        CHECK (maxStep < sineMaxStep * 1.2f, "crossfade click-free (max step %.4f < %.4f)", maxStep, sineMaxStep * 1.2f);
    }

    // 4. loudness match brings task close to clean
    {
        Engine m; m.prepare (48000); m.outGainDb = 0; m.loudnessMatch = true; m.setTask ({ { 1000, 12, 1.4f } });
        std::vector<float> a, b; runSine (m, 8000, 0, a, 2); runSine (m, 8000, 1, b, 2);
        const double comp = rmsDb (b, 48000) - rmsDb (a, 48000);
        CHECK (comp < -0.5 && comp > -5.0, "static loudness comp far from band %.2f dB (small, steady)", comp);
    }

    // 5. scoring
    // values computed from the reference formula
    CHECK (scoreAnswer (1000, 9, 1000, 9) == 100, "exact = 100");
    CHECK (scoreAnswer (1000, 9, 1250, 9) == 93, "1 step = 93 (%d)", scoreAnswer (1000, 9, 1250, 9));
    CHECK (scoreAnswer (1000, 9, 1600, 9) == 87, "2 steps = 87 (%d)", scoreAnswer (1000, 9, 1600, 9));
    CHECK (scoreAnswer (1000, 9, 2000, 9) == 81, "3 steps = 81 (%d)", scoreAnswer (1000, 9, 2000, 9));
    CHECK (scoreAnswer (1000, 9, 4000, 9) == 64, "6 steps = 64 (%d)", scoreAnswer (1000, 9, 4000, 9));
    CHECK (scoreAnswer (1000, 9, 1000, -9) == 59, "wrong sign 9 dB = 59 (%d)", scoreAnswer (1000, 9, 1000, -9));

    // 6. bands, spread, multi scoring
    {
        std::vector<EqMove> c { { 100, 6, 1 }, { 1000, -6, 1 } };
        CHECK (scoreMulti (c, { { 1000, -6, 1 }, { 100, 6, 1 } }) == 100, "multi exact (order-free) = 100");
        CHECK (scoreMulti (c, { { 100, 6, 1 }, { 2000, -6, 1 } }) == 90, "multi one exact, one 1 oct off = 90 (%d)", scoreMulti (c, { { 100, 6, 1 }, { 2000, -6, 1 } }));
        // two-band task through engine
        Engine e2; e2.prepare (48000); e2.loudnessMatch = false; e2.outGainDb = 0;
        e2.setTask ({ { 250, 12, 1.4f }, { 4000, -12, 1.4f } });
        std::vector<float> a1, b1, a2, b2;
        runSine (e2, 250, 0, a1); runSine (e2, 250, 1, b1); runSine (e2, 4000, 0, a2); runSine (e2, 4000, 1, b2);
        CHECK (std::abs (rmsDb (b1, 48000) - rmsDb (a1, 48000) - 12) < 0.2, "2-point task: 250 Hz %+.2f dB", rmsDb (b1, 48000) - rmsDb (a1, 48000));
        CHECK (std::abs (rmsDb (b2, 48000) - rmsDb (a2, 48000) + 12) < 0.2, "2-point task: 4 kHz %+.2f dB", rmsDb (b2, 48000) - rmsDb (a2, 48000));
    }

    // 6b. shelves: half gain at corner, full gain far away
    {
        Biquad ls; ls.setShelf (48000, 250, 1.2, 9, false);
        CHECK (std::abs (ls.magnitudeDb (48000, 250) - 4.5) < 0.05, "low shelf at f0 = %.2f dB (4.5)", ls.magnitudeDb (48000, 250));
        CHECK (std::abs (ls.magnitudeDb (48000, 20) - 9.0) < 0.2, "low shelf at 20 Hz = %.2f dB (~9)", ls.magnitudeDb (48000, 20));
        CHECK (std::abs (ls.magnitudeDb (48000, 8000)) < 0.1, "low shelf at 8 kHz = %.2f dB (~0)", ls.magnitudeDb (48000, 8000));
        Biquad hs; hs.setShelf (48000, 4000, 1.2, -6, true);
        CHECK (std::abs (hs.magnitudeDb (48000, 4000) + 3.0) < 0.05, "high shelf at f0 = %.2f dB (-3)", hs.magnitudeDb (48000, 4000));
        CHECK (std::abs (hs.magnitudeDb (48000, 100)) < 0.1, "high shelf at 100 Hz = %.2f dB (~0)", hs.magnitudeDb (48000, 100));
        CHECK (scoreAnswer (250, 9, 250, 9, LowShelf, Bell) == 90, "bell instead of LS = 90 (%d)", scoreAnswer (250, 9, 250, 9, LowShelf, Bell));
    }

    // 6b. piano note names (Polish H = B natural) and the Spotify status line parser
    {
        CHECK (noteName (440.0f) == "A4", "440 Hz = %s (A4)", noteName (440.0f).toRawUTF8());
        CHECK (noteName (1000.0f) == "H5", "1 kHz = %s (H5)", noteName (1000.0f).toRawUTF8());
        CHECK (noteName (261.6f) == "C4", "261.6 Hz = %s (C4)", noteName (261.6f).toRawUTF8());
        CHECK (noteName (125.0f) == "H2", "125 Hz = %s (H2)", noteName (125.0f).toRawUTF8());
        CHECK (noteName (4000.0f) == "H7", "4 kHz = %s (H7)", noteName (4000.0f).toRawUTF8());
        SpotifyBar sb;
        sb.applyPoll (juce::String (juce::CharPointer_UTF8 ("75\x1f" "200\x1fWish You | Were Here\x1fPink Floyd")));
        CHECK (std::abs (sb.seekValue() - 75.0) < 0.01, "seek after poll = %.1f (75)", sb.seekValue());
        CHECK (sb.trackText() == "Wish You | Were Here / Pink Floyd", "track label = %s", sb.trackText().toRawUTF8());
    }

    testQuestions();
    testEngineSafety();
    testStore (sandbox);
    testQuiz();
    testShelves();
    testProgress();
    testDevices();

    // 7. UI snapshots
    auto snap = [] (MainComponent& mc, const char* path)
    {
        auto img = mc.createComponentSnapshot (mc.getLocalBounds());
        juce::File out (path); out.deleteFile();
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat().writeImageToStream (img, fos);
        std::printf ("snapshot -> %s\n", path);
    };
    {
        MainComponent mc (false);
        mc.setLevel (3);
        mc.setListen (Listen::Task);
        // answer: one right, others wrong
        const auto& f = mc.board.freqs;
        int picked = 0;
        for (auto& m : mc.taskMoves) for (size_t i = 0; i < f.size() && picked < 1; ++i) if (f[i] == m.freq) { mc.board.toggle ((int) i, m.gainDb > 0 ? 1 : -1); ++picked; }
        for (size_t i = 0; i < f.size() && mc.board.selectedCount() < 3; ++i) if (mc.board.sel[i] == 0) mc.board.toggle ((int) i, 1);
        mc.checkAnswer();
        snap (mc, argc > 1 ? argv[1] : "/tmp/ket.png");
        MainComponent m2 (false);
        m2.setLevel (19);
        m2.board.toggle (5, 1);
        m2.board.testHover (5, m2.board.bandPoint (5, 9.0));
        {
            juce::Image fake (juce::Image::RGB, 64, 64, true);
            juce::Graphics fg (fake);
            fg.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a6b5a), 0, 0, juce::Colour (0xffd9a441), 64, 64, false));
            fg.fillAll();
            for (auto* mm : { &m2 }) { mm->spotifyBar().applyPoll (juce::String (juce::CharPointer_UTF8 ("75\x1f" "200\x1fWish You Were Here\x1fPink Floyd\x1f"))); mm->spotifyBar().testArt (fake); }
        }
        snap (m2, "/tmp/ket31.png");
        {
            MainComponent m5 (false);
            m5.setSize (1512, 949);
            m5.testSideHidden (false);
            m5.setLevel (39);
            m5.board.toggle (3, 1);
            m5.board.testHover (3, m5.board.bandPoint (3, 9.0));
            if (m5.board.onHover) m5.board.onHover (m5.board.freqs[3], zoneFor (m5.board.freqs[3]));
            snap (m5, "/tmp/ket-small.png");
            m5.testSideHidden (true);
            snap (m5, "/tmp/ket-wide.png");
            m5.testSideHidden (false);
        }
        MainComponent m3 (false);
        m3.setLevel (1); m3.board.toggle (0, 1); m3.checkAnswer(); snap (m3, "/tmp/ket1.png");
        {
            MainComponent m4 (false);
            auto& ts = m4.teacherStore();
            ts.classes.clear();
            SchoolClass c; c.year = "2026/2027"; c.name = "3A"; c.rounds = 2;
            const char* names[] = { "Ania Kowalska", "Bartek Nowak", "Celina Wójcik", "Darek Lis", "Ewa Mazur", "Filip Zając" };
            int pts[] = { 6, 2, 11, 0, 4, 5 };
            for (int i = 0; i < 6; ++i) { Student st; st.name = juce::String (juce::CharPointer_UTF8 (names[i])); st.round = pts[i]; st.total = pts[i] + 3; if (i % 2 == 0) st.grades.add (5); c.students.push_back (st); }
            ts.classes.push_back (c); ts.current = 0;
            {
                MainComponent mt (false);
                auto& t2 = mt.teacherStore(); t2.classes.clear();
                SchoolClass k; k.year = "2026/2027"; k.name = "T"; Student a; a.name = "A"; Student b; b.name = "B"; k.students = { a, b };
                t2.classes.push_back (k); t2.current = 0;
                mt.setTeacherMode (true); mt.setLevel (3);
                mt.teacherAward (1, 1); mt.teacherAward (1, 1);
                for (int i = 0; i < 5; ++i) mt.teacherAward (0, 1);
                auto* cc = t2.cls();
                CHECK (cc->students[0].grades.size() == 1 && cc->students[0].grades[0] == 5, "first win = (5), grades %d", cc->students[0].grades.size());
                CHECK (cc->rounds == 2 && cc->students[1].round == 0, "round ended for all: rounds %d, B round %d", cc->rounds, cc->students[1].round);
                mt.advance();
                CHECK (mt.getLevel() == 4, "level up after round: %d (4)", mt.getLevel());
                for (int i = 0; i < 5; ++i) mt.teacherAward (0, 1);
                CHECK (cc->students[0].grades.getLast() == 6, "second win = (6): %d", cc->students[0].grades.getLast());
                CHECK (cc->students[0].total == 10 && cc->students[1].total == 2, "totals kept: %d, %d", cc->students[0].total, cc->students[1].total);
            }
            m4.setSize (1620, 860);
            m4.setTeacherMode (true);
            m4.setLevel (12);
            m4.spotifyBar().applyPoll (juce::String (juce::CharPointer_UTF8 ("75\x1f" "200\x1fShine On You Crazy Diamond (Pts. 1-5)\x1fPink Floyd\x1f")));
            snap (m4, "/tmp/ket-teacher.png");
        }
    }

    // 7. app icon + logo preview
    if (argc > 2)
    {
        juce::Image icon (juce::Image::ARGB, 1024, 1024, true);
        { juce::Graphics g (icon); LogoComponent::drawIcon (g, { 0, 0, 1024, 1024 }); }
        juce::File f (argv[2]); f.deleteFile(); juce::FileOutputStream fo (f);
        juce::PNGImageFormat().writeImageToStream (icon, fo);
        std::printf ("icon -> %s\n", argv[2]);
    }
    sandbox.deleteRecursively();
    std::printf (fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails ? 1 : 0;
}
