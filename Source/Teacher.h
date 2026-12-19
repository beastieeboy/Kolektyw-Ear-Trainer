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
    juce::String label() const { return year + " " + name; }
};

// 5 points in a round = grade 5, 10 points = grade 6.
inline int gradeFor (int roundPts) { return roundPts >= 10 ? 6 : roundPts >= 5 ? 5 : 0; }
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

    // merge another klasy.json: new classes are added, known classes get the missing students
    int importFrom (const juce::File& f)
    {
        TeacherStore other;
        other.parse (juce::JSON::parse (f.loadFileAsString()));
        int added = 0;
        for (auto& oc : other.classes)
        {
            SchoolClass* mine = nullptr;
            for (auto& c : classes) if (c.year == oc.year && c.name == oc.name) mine = &c;
            if (mine == nullptr) { classes.push_back (oc); added += (int) oc.students.size(); continue; }
            for (auto& s : oc.students)
            {
                bool have = false;
                for (auto& m : mine->students) have |= m.name == s.name;
                if (! have) { mine->students.push_back (s); ++added; }
            }
        }
        if (current < 0 && ! classes.empty()) current = 0;
        return added;
    }

    static juce::File file()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Application Support").getChildFile ("Kolektyw Ear Trainer").getChildFile ("klasy.json");
    }

    void load() { parse (juce::JSON::parse (file().loadFileAsString())); }

    void parse (const juce::var& v)
    {
        classes.clear(); current = -1;
        if (auto* arr = v["classes"].getArray())
            for (auto& c : *arr)
            {
                SchoolClass sc;
                sc.year = c["year"].toString(); sc.name = c["name"].toString();
                sc.rounds = juce::jmax (1, (int) c["rounds"]);
                if (auto* st = c["students"].getArray())
                    for (auto& s : *st)
                    {
                        Student x;
                        x.name = s["name"].toString(); x.total = (int) s["total"]; x.round = (int) s["round"];
                        if (auto* g = s["grades"].getArray()) for (auto& gv : *g) x.grades.add ((int) gv);
                        sc.students.push_back (x);
                    }
                classes.push_back (sc);
            }
        current = classes.empty() ? -1 : juce::jlimit (0, (int) classes.size() - 1, (int) v["current"]);
    }

    void save() const
    {
        juce::Array<juce::var> arr;
        for (auto& c : classes)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("year", c.year); o->setProperty ("name", c.name); o->setProperty ("rounds", c.rounds);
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
        file().getParentDirectory().createDirectory();
        file().replaceWithText (juce::JSON::toString (juce::var (root)));
    }

    SchoolClass* cls() { return juce::isPositiveAndBelow (current, (int) classes.size()) ? &classes[(size_t) current] : nullptr; }

    // CSV summary of the whole game for the current class (Excel/Sheets with ; separator)
    juce::File exportCsv() const
    {
        if (! juce::isPositiveAndBelow (current, (int) classes.size())) return {};
        auto& c = classes[(size_t) current];
        juce::String out = juce::String (juce::CharPointer_UTF8 ("Uczeń;Plusy łącznie;Plusy w tej turze;Oceny z tur\n"));
        for (auto& s : c.students)
        {
            juce::StringArray g; for (int x : s.grades) g.add (juce::String (x));
            out << s.name << ";" << s.total << ";" << s.round << ";" << g.joinIntoString (", ") << "\n";
        }
        auto f = juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                     .getNonexistentChildFile ("Ear Trainer " + c.label().replaceCharacters ("/\\:", "---") + " " + juce::Time::getCurrentTime().formatted ("%d.%m.%Y"), ".csv");
        f.replaceWithText (out, false, false, "\n");
        return f;
    }
};

// ---------------- Student list (rows: name, round dots, grade, +/−) ----------------
class StudentList : public juce::Component
{
public:
    TeacherStore* store = nullptr;
    bool summary = false;   // false: this round, true: whole game
    std::function<void (int)> onPlus, onMinus, onMenu;
    static constexpr int rowH = 46;

    int rows() const { auto* c = store ? store->cls() : nullptr; return c ? (int) c->students.size() : 0; }
    void refresh() { setSize (getWidth(), juce::jmax (rowH, rows() * rowH)); repaint(); }

    juce::Rectangle<float> plusBox (int i) const  { return { getWidth() - 40.0f, i * (float) rowH + 5.0f, 34.0f, rowH - 10.0f }; }
    juce::Rectangle<float> minusBox (int i) const { return { getWidth() - 76.0f, i * (float) rowH + 9.0f, 28.0f, rowH - 18.0f }; }

    void paint (juce::Graphics& g) override
    {
        auto* c = store ? store->cls() : nullptr;
        if (c == nullptr || c->students.empty())
        {
            g.setColour (col::muted);
            g.setFont (juce::FontOptions (14.0f));
            g.drawFittedText (c == nullptr ? juce::String (juce::CharPointer_UTF8 ("Dodaj klasę przyciskiem „+ Klasa”."))
                                           : juce::String (juce::CharPointer_UTF8 ("Dodaj uczniów przyciskiem „+ Uczeń”.")),
                              getLocalBounds().reduced (6, 4), juce::Justification::topLeft, 3);
            return;
        }
        // ranking order in summary view, list order in round view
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
                auto right = t.removeFromRight (t.getWidth() * 0.55f);
                g.setColour (col::text);
                g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
                g.drawFittedText (s.name, t.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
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
    void mouseMove (const juce::MouseEvent& e) override { const int h = rowAt (e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = rowAt (e.position);
        if (i < 0) return;
        if (e.mods.isPopupMenu()) { if (onMenu) onMenu (i); return; }
        if (summary) return;
        if (minusBox (i).contains (e.position)) { if (onMinus) onMinus (i); }
        else if (onPlus) onPlus (i);    // click anywhere on the row = +1
    }
private:
    int hover = -1;
};

// ---------------- Spotify transport (AppleScript via osascript) ----------------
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
            hold = 1;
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

    // fetch the cover once per track (about 640 px, ~100 kB download, ~1.6 MB in memory; only the current one is kept)
    void loadArt (const juce::String& url)
    {
        if (url == artUrl) return;
        artUrl = url;
        if (! url.startsWith ("https://")) { art = {}; repaint(); return; }
        juce::Thread::launch ([url, safe = juce::Component::SafePointer<SpotifyBar> (this)]
        {
            juce::MemoryBlock mb;
            juce::Image img;
            if (juce::URL (url).readEntireBinaryStream (mb))
                img = juce::ImageFileFormat::loadFrom (mb.getData(), mb.getSize());
            juce::MessageManager::callAsync ([safe, url, img]
            {
                if (safe != nullptr && safe->artUrl == url) { safe->art = img; safe->repaint(); }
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
        out = runAppleScript (body, code, err);
        if (code == -1743)
        {
            showState (juce::String (juce::CharPointer_UTF8 ("Brak zgody na Spotify. Kliknij, otworz\xc4\x99 Automatyzacj\xc4\x99")), true);
            return false;
        }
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
        spotifyCall ("tell application \"Spotify\" to " + juce::String (cmds[i]), out);
        poll();
    }

    void seekTo (int seconds)
    {
        juce::String out;
        spotifyCall ("tell application \"Spotify\" to set player position to " + juce::String (seconds), out);
    }

    void timerCallback() override
    {
        if (hold > 0) { --hold; return; }
        poll();
    }

    void poll()
    {
#if JUCE_MAC
        juce::String s;
        if (! spotifyCall ("tell application \"Spotify\" to set {p, d, n, a, u} to {player position, duration of current track, name of current track, artist of current track, artwork url of current track}\n"
                           "return ((p div 1) as string) & \"|\" & ((d div 1000) as string) & \"|\" & n & \"|\" & a & \"|\" & u", s))
            return;
        applyPoll (s);
#endif
    }

public:
    // "pos|dur|name|artist", shown as "Artist: Title" (seconds); public for the offline test
    void applyPoll (const juce::String& s)
    {
        juce::StringArray p; p.addTokens (s, "|", {});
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
