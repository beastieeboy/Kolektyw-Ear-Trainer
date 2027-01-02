#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Logo.h"

namespace sl
{
#if JUCE_MAC
bool appIsRunning (const juce::String& bundleId);
juce::String runAppleScript (const juce::String& source, int& errorCode, juce::String& errorText);
#endif

// ---------------- Teacher mode data ----------------
struct Student
{
    juce::String name;
    int total = 0;              // all plus points ever (whole game)
    int round = 0;              // plus points in the current round
    juce::Array<int> grades;    // grades earned in finished rounds
};

struct SchoolClass
{
    juce::String year, name;
    std::vector<Student> students;
    int rounds = 1;             // current round number
    int bands = 0, corr = 0;    // the exercise this class is on (0 = not known yet)
    juce::String label() const { return year + " " + name; }
};

inline juce::String U8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }
// for comparing only: accents typed as separate characters and capitals must not make two people out of one
inline juce::String foldName (const juce::String& t)
{
    static const juce::juce_wchar marks[][3] = { { 'a', 0x328, 0x105 }, { 'c', 0x301, 0x107 }, { 'e', 0x328, 0x119 }, { 'n', 0x301, 0x144 }, { 'o', 0x301, 0xf3 },
                                                 { 's', 0x301, 0x15b }, { 'z', 0x301, 0x17a }, { 'z', 0x307, 0x17c } };
    static const juce::juce_wchar caps[][2] = { { 0x104, 0x105 }, { 0x106, 0x107 }, { 0x118, 0x119 }, { 0x141, 0x142 }, { 0x143, 0x144 }, { 0xd3, 0xf3 },
                                                { 0x15a, 0x15b }, { 0x179, 0x17a }, { 0x17b, 0x17c } };
    auto s = t.trim().toLowerCase();
    for (auto& c : caps)  s = s.replaceCharacter (c[0], c[1]);
    for (auto& m : marks) s = s.replace (juce::String::charToString (m[0]) + juce::String::charToString (m[1]), juce::String::charToString (m[2]));
    return s;
}
inline bool sameName (const juce::String& a, const juce::String& b) { return foldName (a) == foldName (b); }

// a round ends when the first student reaches this many points
constexpr int kRoundTarget = 5;
// grade for winning a round: (5), or (6) once the student already holds a 5 or 6
inline int nextGrade (const Student& s) { for (int g : s.grades) if (g >= 5) return 6; return 5; }
inline int lastGrade (const Student& s) { return s.grades.isEmpty() ? 0 : s.grades.getLast(); }

class TeacherStore
{
public:
    std::vector<SchoolClass> classes;
    int current = -1;

    // school year like 2026/2027 (from September on the new one starts)
    static juce::String thisSchoolYear()
    {
        const auto t = juce::Time::getCurrentTime();
        const int y = t.getMonth() >= 8 ? t.getYear() : t.getYear() - 1;
        return juce::String (y) + "/" + juce::String (y + 1);
    }
    juce::StringArray years() const
    {
        juce::StringArray y;
        for (auto& c : classes) y.addIfNotAlreadyThere (c.year);
        y.sort (false);
        return y;
    }
    juce::String currentYear() const { return juce::isPositiveAndBelow (current, (int) classes.size()) ? classes[(size_t) current].year : juce::String(); }

    // merge another klasy.json: new classes are added, known classes get the missing students.
    // Returns the number of added students, or -1 when this is not a file with classes.
    int importFrom (const juce::File& f)
    {
        TeacherStore other;
        if (! other.parse (f.loadFileAsString()) || other.classes.empty()) return -1;
        backup ("przed-importem");
        int added = 0;
        alreadyThere = 0;
        for (auto& oc : other.classes)
        {
            SchoolClass* mine = find (oc.year, oc.name);
            if (mine == nullptr) { classes.push_back (oc); added += (int) oc.students.size(); continue; }
            for (auto& s : oc.students)
            {
                if (hasStudent (*mine, s.name)) ++alreadyThere;
                else { mine->students.push_back (s); ++added; }
            }
        }
        if (current < 0 && ! classes.empty()) current = 0;
        return added;
    }
    SchoolClass* find (const juce::String& year, const juce::String& name)
    {
        for (auto& c : classes) if (sameName (c.year, year) && sameName (c.name, name)) return &c;
        return nullptr;
    }
    static bool hasStudent (const SchoolClass& c, const juce::String& name)
    {
        for (auto& s : c.students) if (sameName (s.name, name)) return true;
        return false;
    }

    // ---- files. Tests set folderOverride(), so they can never touch the real classes or settings.
    static juce::File& folderOverride() { static juce::File f; return f; }
    static juce::File folder()
    {
        if (folderOverride() != juce::File()) return folderOverride();
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Application Support").getChildFile ("Kolektyw Ear Trainer");
    }
    static juce::File file()         { return folder().getChildFile ("klasy.json"); }
    static juce::File backupFolder() { return folder().getChildFile ("Kopie klas"); }

    bool lastSaveOk = true;
    juce::String loadMessage;   // set when the file was damaged, incomplete or missing
    int alreadyThere = 0;       // pupils of the last import who were on the list before (their points stay as they are)
    int dropped = 0;            // things parse() could not read

    // A damaged file is put aside (never overwritten) and the newest good backup is used instead.
    void load()
    {
        loadMessage = {};
        classes.clear(); current = -1;
        const auto f = file();
        if (! f.existsAsFile())
        {
            // gone, but there are copies: an empty list would look as if all the grades were lost
            for (auto& b : backups())
                if (parse (b.loadFileAsString()) && ! classes.empty())
                {
                    loadMessage = U8 ("Nie było pliku z klasami. Wczytałam kopię: ") + b.getFileNameWithoutExtension() + ".";
                    return;
                }
            classes.clear(); current = -1;
            return;
        }
        if (parse (f.loadFileAsString()))
        {
            if (dropped > 0)
            {
                juce::File copy;
                for (auto& old : folder().findChildFiles (juce::File::findFiles, false, "klasy-niepelny*.json"))
                    if (old.hasIdenticalContentTo (f)) copy = old;   // already kept at an earlier start
                const bool kept = copy != juce::File();
                if (! kept) copy = folder().getNonexistentChildFile ("klasy-niepelny " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d"), ".json");
                if (! kept && ! f.copyFileTo (copy)) blocked = true;
                loadMessage = U8 ("Części pliku z klasami nie umiem odczytać (") + juce::String (dropped) + U8 ("). Oryginał odłożyłam jako ") + copy.getFileName() + ".";
            }
            return;
        }
        const auto aside = folder().getNonexistentChildFile ("klasy-uszkodzony " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d"), ".json");
        if (! f.copyFileTo (aside)) { loadMessage = U8 ("Nie mogę odczytać pliku z klasami: ") + f.getFullPathName(); blocked = true; return; }
        for (auto& b : backups())
            if (parse (b.loadFileAsString()))
            {
                loadMessage = U8 ("Plik z klasami był uszkodzony. Wczytałam kopię: ") + b.getFileNameWithoutExtension() + ".";
                return;
            }
        loadMessage = U8 ("Plik z klasami jest uszkodzony, a kopii nie ma. Odłożyłam go jako ") + aside.getFileName() + ".";
    }

    bool parse (const juce::String& text)
    {
        classes.clear(); current = -1; dropped = 0;
        juce::var v;
        auto number = [this] (const juce::var& x)
        {
            if (! x.isVoid() && ! x.isInt() && ! x.isInt64() && ! x.isDouble()) ++dropped;
            return (int) juce::jlimit (0.0, 1.0e6, (double) x);
        };
        if (juce::JSON::parse (text, v).failed()) return false;
        auto* arr = v["classes"].getArray();
        if (arr == nullptr) return false;
        for (auto& c : *arr)
        {
            SchoolClass sc;
            sc.year = c["year"].toString().trim(); sc.name = c["name"].toString().trim();
            if (! c.isObject()) { ++dropped; continue; }
            if (sc.name.isEmpty()) { sc.name = "bez nazwy"; ++dropped; }
            if (sc.year.isEmpty()) sc.year = thisSchoolYear();   // without a year the class could not be picked from the lists
            sc.rounds = juce::jmax (1, number (c["rounds"]));
            sc.bands = juce::jlimit (0, 31, number (c["bands"])); sc.corr = juce::jlimit (0, 5, number (c["corr"]));
            if (! c["students"].isArray()) ++dropped;
            if (auto* st = c["students"].getArray())
                for (auto& s : *st)
                {
                    Student x;
                    x.name = s["name"].toString().trim(); x.total = number (s["total"]); x.round = number (s["round"]);
                    if (x.name.isEmpty()) { ++dropped; continue; }
                    if (auto* g = s["grades"].getArray())
                        for (auto& gv : *g)
                        {
                            const int n = (int) gv;
                            if ((gv.isInt() || gv.isInt64() || gv.isDouble()) && n >= 1 && n <= 6) x.grades.add (n);
                            if (! (gv.isInt() || gv.isInt64()) || n < 1 || n > 6) ++dropped;
                        }
                    sc.students.push_back (x);
                }
            classes.push_back (sc);
        }
        current = classes.empty() ? -1 : juce::jlimit (0, (int) classes.size() - 1, (int) v["current"]);
        return true;
    }

    juce::String toJson() const
    {
        juce::Array<juce::var> arr;
        for (auto& c : classes)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("year", c.year); o->setProperty ("name", c.name); o->setProperty ("rounds", c.rounds);
            if (c.bands > 0) { o->setProperty ("bands", c.bands); o->setProperty ("corr", c.corr); }
            juce::Array<juce::var> st;
            for (auto& s : c.students)
            {
                auto* so = new juce::DynamicObject();
                so->setProperty ("name", s.name); so->setProperty ("total", s.total); so->setProperty ("round", s.round);
                juce::Array<juce::var> g; for (int x : s.grades) g.add (x);
                so->setProperty ("grades", g);
                st.add (juce::var (so));
            }
            o->setProperty ("students", st);
            arr.add (juce::var (o));
        }
        auto* root = new juce::DynamicObject();
        root->setProperty ("classes", arr);
        root->setProperty ("current", current);
        return juce::JSON::toString (juce::var (root));
    }

    bool save()
    {
        if (blocked) return lastSaveOk = false;
        backup ({});   // once a day, before the first change
        return lastSaveOk = writeSafely (file(), toJson());
    }

    // Copy of the file as it is on disk now. An empty label = the daily copy. The 30 newest stay.
    void backup (const juce::String& label) const
    {
        const auto f = file();
        if (! f.existsAsFile()) return;
        const auto now = juce::Time::getCurrentTime();
        const auto name = label.isEmpty() ? now.formatted ("%Y-%m-%d") : now.formatted ("%Y-%m-%d %H%M%S ") + label;
        const auto b = backupFolder().getChildFile (name + ".json");
        if (b.existsAsFile()) return;
        TeacherStore check;
        if (! check.parse (f.loadFileAsString())) return;
        backupFolder().createDirectory();
        f.copyFileTo (b);
        auto all = backups();
        for (int i = 30; i < all.size(); ++i) all[i].deleteFile();
    }
    static juce::Array<juce::File> backups()   // newest first
    {
        auto a = backupFolder().findChildFiles (juce::File::findFiles, false, "*.json");
        std::sort (a.begin(), a.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileNameWithoutExtension() > y.getFileNameWithoutExtension(); });   // the daily copy is the oldest of its day
        return a;
    }

    // Write next to the target, check what really landed on the disk, only then replace the target.
    static bool writeSafely (const juce::File& target, const juce::String& text)
    {
        target.getParentDirectory().createDirectory();
        juce::TemporaryFile tmp (target);
        {
            juce::FileOutputStream out (tmp.getFile());
            if (! out.openedOk() || ! out.writeText (text, false, false, nullptr)) return false;
            out.flush();
            if (out.getStatus().failed()) return false;
        }
        juce::MemoryBlock back;
        if (! tmp.getFile().loadFileAsData (back) || back.getSize() != text.getNumBytesAsUTF8()
            || std::memcmp (back.getData(), text.toRawUTF8(), back.getSize()) != 0) return false;
        return tmp.overwriteTargetFileWithTemporary();
    }

    SchoolClass* cls() { return juce::isPositiveAndBelow (current, (int) classes.size()) ? &classes[(size_t) current] : nullptr; }

    // one CSV cell: always quoted, and never read as a formula by a spreadsheet
    static juce::String cell (juce::String t)
    {
        if (t.isNotEmpty() && juce::String ("=+-@").containsChar (t[0])) t = "'" + t;
        return "\"" + t.replace ("\"", "\"\"") + "\"";
    }

    // CSV summary of the whole game for the current class (Excel/Sheets with ; separator).
    // The BOM at the start makes Excel read Polish letters correctly.
    juce::String csv() const
    {
        auto& c = classes[(size_t) current];
        juce::String out = U8 ("\xef\xbb\xbfUczeń;Plusy łącznie;Plusy w tej turze;Oceny z tur\n");
        for (auto& s : c.students)
        {
            juce::StringArray g; for (int x : s.grades) g.add (juce::String (x));
            out << cell (s.name) << ";" << s.total << ";" << s.round << ";" << cell (g.joinIntoString (", ")) << "\n";
        }
        return out;
    }
    // empty File = nothing was written
    juce::File exportCsv() const
    {
        if (! juce::isPositiveAndBelow (current, (int) classes.size())) return {};
        auto f = juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                     .getNonexistentChildFile ("Ear Trainer " + juce::File::createLegalFileName (classes[(size_t) current].label().replaceCharacters ("/\\:", "---"))
                                               + " " + juce::Time::getCurrentTime().formatted ("%d.%m.%Y"), ".csv");
        return writeSafely (f, csv()) ? f : juce::File();
    }

private:
    bool blocked = false;   // the real file could not even be copied aside: do not write over it
};

// ---------------- Student list (rows: name, round dots, grade, +/−) ----------------
class StudentList : public juce::Component, public juce::SettableTooltipClient
{
public:
    TeacherStore* store = nullptr;
    bool summary = false;   // false: this round, true: whole game
    std::function<void (int)> onPlus, onMinus, onMenu;
    static constexpr int rowH = 42;

    int rows() const { auto* c = store ? store->cls() : nullptr; return c ? (int) c->students.size() : 0; }

    juce::Rectangle<float> plusBox (int i) const  { return { getWidth() - 40.0f, i * (float) rowH + 5.0f, 34.0f, rowH - 10.0f }; }
    juce::Rectangle<float> minusBox (int i) const { return { getWidth() - 76.0f, i * (float) rowH + 9.0f, 28.0f, rowH - 18.0f }; }

    void paint (juce::Graphics& g) override
    {
        auto* c = store ? store->cls() : nullptr;
        if (c == nullptr || c->students.empty())
        {
            g.setColour (col::muted);
            g.setFont (juce::FontOptions (14.0f));
            g.drawFittedText (c == nullptr ? juce::String (juce::CharPointer_UTF8 ("Dodaj klasę: przycisk „Klasa…”, potem „Nowa klasa…”."))
                                           : juce::String (juce::CharPointer_UTF8 ("Dodaj uczniów przyciskiem „+ Uczeń”.")),
                              getLocalBounds().reduced (6, 4), juce::Justification::topLeft, 3);
            return;
        }
        for (int i = 0; i < (int) c->students.size(); ++i)
        {
            auto& s = c->students[(size_t) i];
            auto r = juce::Rectangle<float> (0, i * (float) rowH, (float) getWidth(), (float) rowH).reduced (0, 2);
            g.setColour (juce::Colours::white.withAlpha (hover == i ? 0.09f : 0.045f));
            g.fillRoundedRectangle (r, 9.0f);
            auto t = r.reduced (10, 0);
            const int gr = lastGrade (s);
            if (! summary)
            {
                t.removeFromRight (80);
                // grade badge
                if (gr > 0)
                {
                    auto b = t.removeFromRight (34).withSizeKeepingCentre (30, 24);
                    g.setColour (gr == 6 ? col::good : col::gold);
                    g.fillRoundedRectangle (b, 12.0f);
                    g.setColour (col::onAccent);
                    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
                    g.drawText ("(" + juce::String (gr) + ")", b, juce::Justification::centred);
                    t.removeFromRight (6);
                }
                // name on top, dots toward the next grade under it
                auto nameR = t.withTrimmedBottom (t.getHeight() * 0.42f);
                auto dotR = t.withTrimmedTop (t.getHeight() * 0.62f);
                g.setColour (col::text);
                g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
                g.drawFittedText (s.name, nameR.toNearestInt(), juce::Justification::bottomLeft, 1, 0.85f);
                const int inStep = juce::jmin (s.round, kRoundTarget);
                for (int k = 0; k < 5; ++k)
                {
                    auto e = juce::Rectangle<float> (dotR.getX() + k * 10.0f, dotR.getY(), 7.0f, 7.0f);
                    g.setColour (k < inStep ? (gr == 6 ? col::good : col::gold) : juce::Colours::white.withAlpha (0.14f));
                    g.fillEllipse (e);
                }
                if (s.round > 0)
                {
                    g.setColour (col::muted);
                    g.setFont (juce::FontOptions (11.5f));
                    g.drawText (juce::String (s.round) + " pkt", dotR.withTrimmedLeft (56).expanded (0, 4), juce::Justification::centredLeft);
                }

                auto pb = plusBox (i);
                g.setColour (col::accent);
                g.fillRoundedRectangle (pb, 8.0f);
                g.setColour (col::onAccent);
                g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
                g.drawText ("+1", pb, juce::Justification::centred);
                auto mb = minusBox (i);
                g.setColour (juce::Colours::white.withAlpha (0.08f));
                g.fillRoundedRectangle (mb, 7.0f);
                g.setColour (col::muted);
                g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
                g.drawText (juce::String (juce::CharPointer_UTF8 ("−")), mb, juce::Justification::centred);
            }
            else
            {
                juce::StringArray gs; for (int x : s.grades) gs.add (juce::String (x));
                auto right = t.removeFromRight (t.getWidth() * 0.42f);
                g.setColour (col::text);
                g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
                g.drawFittedText (s.name, t.toNearestInt(), juce::Justification::centredLeft, 2, 0.85f);
                g.setColour (col::gold);
                g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
                g.drawText ("+" + juce::String (s.total), right.removeFromLeft (44), juce::Justification::centredLeft);
                g.setColour (col::muted);
                g.setFont (juce::FontOptions (13.5f));
                g.drawFittedText (gs.isEmpty() ? juce::String (juce::CharPointer_UTF8 ("bez ocen")) : juce::String (juce::CharPointer_UTF8 ("oceny: ")) + gs.joinIntoString (", "),
                                  right.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            }
        }
    }

    int rowAt (juce::Point<float> p) const { const int i = (int) (p.y / rowH); return juce::isPositiveAndBelow (i, rows()) ? i : -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int h = rowAt (e.position); if (h != hover) { hover = h; setTooltip (h >= 0 ? store->cls()->students[(size_t) h].name : juce::String()); repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = rowAt (e.position);
        if (i < 0) return;
        if (e.mods.isPopupMenu()) { if (onMenu) onMenu (i); return; }
        if (summary || e.getNumberOfClicks() > 1) return;   // the second half of a double click is not a second point
        if (minusBox (i).contains (e.position)) { if (onMinus) onMinus (i); }
        else if (onPlus) onPlus (i);    // click anywhere on the row = +1
    }
private:
    int hover = -1;
};

// ---------------- Spotify transport (AppleScript, run inside the app) ----------------
class SpotifyBar : public juce::Component, private juce::Timer
{
public:
    SpotifyBar()
    {
        const char* labels[] = { "\xe2\x88\x92" "10 s", "\xe2\x97\x80\xe2\x97\x80", "\xe2\x96\xb6 \xe2\x9d\x9a\xe2\x9d\x9a", "\xe2\x96\xb6\xe2\x96\xb6", "+10 s" };
        const char* tips[] = { "Cofnij 10 s", "Poprzedni utwór", "Play / pauza", "Następny utwór", "Do przodu 10 s" };
        for (int i = 0; i < 5; ++i)
        {
            auto* b = btns.add (new juce::TextButton (juce::String (juce::CharPointer_UTF8 (labels[i]))));
            b->setTooltip (juce::String (juce::CharPointer_UTF8 (tips[i])));
            b->setWantsKeyboardFocus (false);
            b->getProperties().set ("fontSize", 13.0f);
            b->getProperties().set ("radius", 8.0f);
            b->onClick = [this, i] { command (i); };
            addAndMakeVisible (b);
        }
        for (auto* l : { &track, &artist, &tPos, &tDur })
        {
            l->setColour (juce::Label::textColourId, col::muted);
            l->setFont (juce::FontOptions (12.5f));
            l->setBorderSize ({});
            l->setMinimumHorizontalScale (0.75f);
            l->setInterceptsMouseClicks (l == &track, false);
            addAndMakeVisible (l);
        }
        artist.setJustificationType (juce::Justification::centredLeft);
        track.setJustificationType (juce::Justification::centredLeft);
        tPos.setJustificationType (juce::Justification::centredLeft);
        tDur.setJustificationType (juce::Justification::centredRight);
        track.setText ("Spotify", juce::dontSendNotification);
        tPos.setText ("0:00", juce::dontSendNotification);
        tDur.setText ("0:00", juce::dontSendNotification);
        seek.setSliderStyle (juce::Slider::LinearHorizontal);
        seek.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        seek.setRange (0.0, 1.0, 1.0);
        seek.setWantsKeyboardFocus (false);
        seek.setTooltip (juce::String (juce::CharPointer_UTF8 ("Przewijanie utworu w Spotify")));
        seek.onDragStart = [this] { dragging = true; };
        seek.onDragEnd = [this]
        {
            dragging = false;
            const int p = (int) seek.getValue();
            seekTo (p);
            hold = juce::jmax (hold, 1);
        };
        seek.onValueChange = [this] { tPos.setText (fmt ((int) seek.getValue()), juce::dontSendNotification); };
        addAndMakeVisible (seek);
        track.addMouseListener (this, false);
        startTimer (1000);
    }
    ~SpotifyBar() override { stopTimer(); }

    void resized() override
    {
        auto r = getLocalBounds();
        // cover on the left; big title and artist next to it; seek bar and buttons under (tall) or beside (compact)
        const bool tall = r.getHeight() >= 130;
        const int cs = tall ? 84 : r.getHeight();
        auto top = tall ? r.removeFromTop (cs) : r;
        cover = top.removeFromLeft (cs).toFloat();
        top.removeFromLeft (12);
        if (tall) r.removeFromTop (8);
        auto text = tall ? top : top.removeFromTop (top.getHeight() - 52);
        const float big = tall ? 19.0f : 16.5f;
        track.setFont (juce::FontOptions (big, juce::Font::bold));
        artist.setFont (juce::FontOptions (big - 3.0f));
        const int th = (int) big + 6;
        auto tt = text.withSizeKeepingCentre (text.getWidth(), th + th - 2);
        track.setBounds (tt.removeFromTop (th));
        artist.setBounds (tt);
        auto rest = tall ? r : top;
        auto sr = rest.removeFromTop (20);
        tPos.setBounds (sr.removeFromLeft (38));
        tDur.setBounds (sr.removeFromRight (38));
        seek.setBounds (sr);
        rest.removeFromTop (2);
        auto row = rest.removeFromTop (30);
        const int w = (row.getWidth() - 4 * 5) / 5;
        for (int i = 0; i < 5; ++i) { btns[i]->setBounds (row.removeFromLeft (w)); row.removeFromLeft (5); }
    }

    void paint (juce::Graphics& g) override
    {
        if (cover.isEmpty()) return;
        juce::Path clip; clip.addRoundedRectangle (cover, 10.0f);
        if (art.isValid())
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (clip);
            g.drawImage (art, cover, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.fillPath (clip);
            g.setColour (col::dim);
            g.setFont (juce::FontOptions (cover.getHeight() * 0.42f));
            g.drawText (juce::String (juce::CharPointer_UTF8 ("\xe2\x99\xaa")), cover, juce::Justification::centred);
        }
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.strokePath (clip, juce::PathStrokeType (1.0f));
    }

private:
    juce::OwnedArray<juce::TextButton> btns;
    juce::Label track, artist, tPos, tDur;
    juce::Slider seek;
    juce::Rectangle<float> cover;
    juce::Image art;
    juce::String artUrl;

    juce::String failedUrl;
    juce::uint32 retryAt = 0;

    // fetch the cover once per track (about 640 px, ~100 kB download, ~1.6 MB in memory; only the current one is kept)
    void loadArt (const juce::String& url)
    {
        if (url == artUrl || (url == failedUrl && juce::Time::getMillisecondCounter() < retryAt)) return;
        artUrl = url;
        art = {}; repaint();
        if (! url.startsWith ("https://")) return;
        juce::Thread::launch ([url, safe = juce::Component::SafePointer<SpotifyBar> (this)]
        {
            juce::MemoryBlock mb;
            juce::Image img;
            if (juce::URL (url).readEntireBinaryStream (mb))
                img = juce::ImageFileFormat::loadFrom (mb.getData(), mb.getSize());
            juce::MessageManager::callAsync ([safe, url, img]
            {
                if (safe == nullptr || safe->artUrl != url) return;
                safe->art = img;
                if (! img.isValid()) { safe->artUrl = {}; safe->failedUrl = url; safe->retryAt = juce::Time::getMillisecondCounter() + 15000; }
                safe->repaint();
            });
        });
    }
    bool dragging = false;
    int hold = 0;

    static juce::String fmt (int s) { return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2); }

    // Spotify is driven in-process with NSAppleScript (main thread, a few ms per call),
    // so macOS asks once for "Kolektyw Ear Trainer -> Spotify" in Automation and errors are shown.
    bool spotifyCall (const juce::String& body, juce::String& out)
    {
#if JUCE_MAC
        if (! appIsRunning ("com.spotify.client")) { showState ("Spotify nie jest uruchomiony", false); return false; }
        int code = 0; juce::String err;
        // without the timeout a hanging Spotify would freeze the whole window for two minutes
        out = runAppleScript ("with timeout of 2 seconds\n" + body + "\nend timeout", code, err);
        if (code == -1743)
        {
            showState (juce::String (juce::CharPointer_UTF8 ("Brak zgody na Spotify. Kliknij, otworz\xc4\x99 Automatyzacj\xc4\x99")), true);
            return false;
        }
        if (code == -1712) { hold = 15; showState ("Spotify nie odpowiada", false); return false; }
        if (code != 0) { showState ("Spotify: " + (err.isNotEmpty() ? err : juce::String (code)), false); return false; }
        return true;
#else
        juce::ignoreUnused (body, out);
        return false;
#endif
    }

    void showState (const juce::String& t, bool linkToSettings)
    {
        needsPermission = linkToSettings;
        artist.setText ({}, juce::dontSendNotification);
        loadArt ({});
        if (! dragging) seek.setValue (0.0, juce::dontSendNotification);
        tPos.setText ("0:00", juce::dontSendNotification);
        tDur.setText ("0:00", juce::dontSendNotification);
        track.setColour (juce::Label::textColourId, linkToSettings ? col::accent : col::muted);
        if (track.getText() != t) track.setText (t, juce::dontSendNotification);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (needsPermission && e.eventComponent == &track)
            juce::URL ("x-apple.systempreferences:com.apple.preference.security?Privacy_Automation").launchInDefaultBrowser();
    }

    void command (int i)
    {
        static const char* cmds[] = { "set player position to ((player position) - 10)", "previous track", "playpause", "next track", "set player position to ((player position) + 10)" };
        juce::String out;
        if (spotifyCall ("tell application \"Spotify\" to " + juce::String (cmds[i]), out)) poll();   // no second wait for a hanging Spotify
    }

    void seekTo (int seconds)
    {
        juce::String out;
        spotifyCall ("tell application \"Spotify\" to set player position to " + juce::String (seconds), out);
    }

    void timerCallback() override
    {
        if (hold > 0) { --hold; return; }
        if (! isShowing()) return;
        poll();
    }

    void poll()
    {
#if JUCE_MAC
        juce::String s;
        // fields are split by an invisible character, because titles may contain anything; adverts have no cover
        if (! spotifyCall ("set u to \"\"\n"
                           "tell application \"Spotify\"\n"
                           "set {p, d, n, a} to {player position, duration of current track, name of current track, artist of current track}\n"
                           "try\nset u to artwork url of current track\nend try\n"
                           "end tell\n"
                           "if u is missing value then set u to \"\"\n"
                           "set x to character id 31\n"
                           "return ((p div 1) as string) & x & ((d div 1000) as string) & x & n & x & a & x & u", s))
            return;
        applyPoll (s);
#endif
    }

public:
    // position, length (seconds), title, artist, cover address, split by fieldSep; public for the offline test
    static constexpr const char* fieldSep = "\x1f";
    void applyPoll (const juce::String& s)
    {
        juce::StringArray p; p.addTokens (s, fieldSep, {});
        if (p.size() < 4) { showState ("Spotify: brak utworu", false); return; }
        const int pos = p[0].getIntValue();
        const int dur = p[1].getIntValue();
        needsPermission = false;
        track.setColour (juce::Label::textColourId, col::text);
        artist.setColour (juce::Label::textColourId, col::muted);
        if (track.getText() != p[2]) track.setText (p[2], juce::dontSendNotification);
        if (artist.getText() != p[3]) artist.setText (p[3], juce::dontSendNotification);
        loadArt (p.size() > 4 ? p[4] : juce::String());
        tDur.setText (fmt (dur), juce::dontSendNotification);
        if (! dragging && dur > 0)
        {
            seek.setRange (0.0, (double) dur, 1.0);
            seek.setValue (juce::jlimit (0, dur, pos), juce::dontSendNotification);
            tPos.setText (fmt (pos), juce::dontSendNotification);
        }
    }
    double seekValue() const { return seek.getValue(); }
    void testArt (juce::Image i) { art = i; repaint(); }
    juce::String trackText() const { return track.getText() + " / " + artist.getText(); }
private:
    bool needsPermission = false;
};
} // namespace sl
