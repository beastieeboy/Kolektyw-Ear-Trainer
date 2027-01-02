#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include <deque>
#include <functional>
#include "Dsp.h"
#include "Logo.h"
#include "Teacher.h"

namespace sl
{
inline juce::String T (const char* utf8) { return juce::String (juce::CharPointer_UTF8 (utf8)); }
juce::String freqName (float f);
juce::String hzName (float f);
// piano note nearest to f, Polish naming with sharps (H = B natural), e.g. "A4", "C#6"
juce::String noteName (float f);
int noteMidi (float f);
struct Zone { float lo, hi; juce::String name, what, tip, en, enWhat, ex; };
const std::vector<Zone>& zones();
const Zone* zoneFor (float f);

// Results that survive closing the app: the last days, the streak and how each band is going.
struct Progress
{
    struct Day { juce::String date; int right = 0, asked = 0; };
    std::vector<Day> days;                       // oldest first, the newest 60
    std::map<int, std::pair<int,int>> perFreq;   // freq*10 -> (asked, exact)
    int streak = 0, best = 0, skipped = 0;

    static juce::String today() { return juce::Time::getCurrentTime().formatted ("%Y-%m-%d"); }
    Day now() const { return days.empty() || days.back().date != today() ? Day { today(), 0, 0 } : days.back(); }
    void answer (bool correct);
    juce::String toText() const;
    void fromText (const juce::String&);
};

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (14.0f)); }
};

// Grid of toggle cells (one selected), like the option grids of the original designer.
class ChoiceGrid : public juce::Component
{
public:
    struct Opt { juce::String label; int id; };
    std::function<void (int)> onChange;
    juce::Colour accent = col::ink;
    float fontSize = 14.0f;

    void setOptions (std::vector<Opt> o, int columns = 0) { opts = std::move (o); cols = columns; repaint(); }
    void setSelected (int id, bool notify = false);
    int getSelected() const { return selected; }
    int rowsNeeded() const;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { const int h = hit (e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
private:
    juce::Rectangle<float> cell (int i) const;
    int hit (juce::Point<float>) const;
    std::vector<Opt> opts;
    int cols = 0, selected = 0, hover = -1;
};

// Top info bar: exercise, score, streak. A click opens the session statistics.
class InfoBar : public juce::Component
{
public:
    juce::String exercise, exerciseSub, total = T ("–"), streak = "0", label = T ("Dziś");
    std::function<void()> onClick;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
    void paint (juce::Graphics&) override;
};

// "Słuchasz:" box: CZYSTY | EQ, MOJA ODPOWIEDŹ under EQ.
class ListenBox : public juce::Component
{
public:
    Listen state = Listen::Clean;
    bool answerEnabled = false;
    std::function<void (Listen)> onPick;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> seg (int i) const;
};

// Candidate bands as dots on an EQ graph: drag a dot up (boost) or down (cut). After checking the task curve and dots appear too.
class BandBoard : public juce::Component
{
public:
    std::vector<float> freqs;
    std::vector<int> sel;      // 0 / +1 / -1 per band (my answer)
    std::vector<int> selType;  // filter type of my answer per band
    std::vector<int> truth;    // revealed task per band (after check)
    std::vector<int> truthType;
    std::vector<int> pairCol;  // for a task band: column of the answer it was paired with, -1 none
    int tool = Bell;           // filter type given to a newly marked band
    bool autoType = false;     // shelves only: low bands take a low shelf, high bands a high shelf
    double fs = 48000.0;       // rate the curves are drawn for = rate of the audio device
    std::vector<int> pts;
    int dirMode = 3;
    int maxSel = 1;
    float range = 13.0f;       // dB shown above and below zero; grows after the check when the curves need it
    float gainDb = 9.0f, q = 1.2f;
    bool locked = false;
    std::vector<EqMove> task;
    bool showTask = false, noChange = false;
    int listen = 1;            // what you hear: 0 clean, 1 EQ (task), 2 my answer
    int verdict = -1;          // after check: 1 correct, 0 wrong
    std::function<void()> onChange;
    std::function<void()> onTooMany;
    std::function<void (float, const Zone*)> onHover;   // band under the mouse (or -1) and its zone; a zone pill gives only the zone
    void fitRange();

    void setBands (std::vector<float> f) { freqs = std::move (f); clear(); }
    void clear()
    {
        const auto n = freqs.size();
        sel.assign (n, 0); selType.assign (n, 0); truthType.assign (n, 0); truth.assign (n, 0); pts.assign (n, -1); pairCol.assign (n, -1);
        hover = dragIdx = -1; hoverDir = 0; hoverZone = nullptr;   // these point into the old bands
        locked = false; showTask = false; noChange = false; range = 13.0f; verdict = -1; task.clear(); repaint();
    }
    int selectedCount() const { int n = 0; for (int s : sel) n += s != 0; return n; }
    std::vector<EqMove> answerMoves() const;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; hoverZone = nullptr; repaint(); }
    void toggle (int idx, int dir);
    void setSel (int idx, int dir);
    void moveCursor (int step);   // keyboard: previous / next band
    bool nudge (int dir);         // keyboard: the band at the cursor one step up (boost) or down (cut)
    void removeAtCursor();
    void testHover (int i, juce::Point<float> m) { hover = i; mouse = m; repaint(); }   // offline snapshot only
    juce::Point<float> bandPoint (int i, double db) const { return { xFor (freqs[(size_t) i]), yFor (db) }; }
private:
    juce::Rectangle<float> plot() const;
    juce::Rectangle<float> dbArea() const { return plot().withTrimmedTop (62.0f); }   // the zone pills have the strip above
    // one place that decides the colour of a band: dot, label, pill and piano key always agree
    enum class Mark { None, Mine, Hit, Wrong, Missed };
    Mark mark (int i) const;
    static juce::Colour markCol (Mark);
    std::vector<std::pair<juce::Rectangle<float>, const Zone*>> zonePills (const juce::Font&) const;
    const Zone* pillAt (juce::Point<float>) const;
    const Zone* hoverZone = nullptr;
    float xFor (double f) const;
    float yFor (double db) const;
    int hitIndex (juce::Point<float> p) const;
    int dirFor (float y) const;
    int typeFor (int idx) const;
    void showCursor();
    int hover = -1, hoverDir = 0, dragIdx = -1, startSel = 0, startType = Bell, cursor = -1;
    juce::Point<float> mouse;
    void paintZoneOnPlot (juce::Graphics&, juce::Rectangle<float> a, const Zone*);
    void paintPiano (juce::Graphics&, juce::Rectangle<float> r, int focus);
    void paintTip (juce::Graphics&, int focus);
};

// Card with the description of a band or a whole zone.
class HintView : public juce::Component
{
public:
    void show (float f, const Zone* z) { if (f == freq && z == zone) return; freq = f; zone = z; repaint(); }
    HintView() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    float shownFreq() const { return freq; }
private:
    float freq = -1.0f;
    const Zone* zone = nullptr;
};

// The strip under the graph: what to do now, or (after checking) what it was and what you marked.
class StatusLine : public juce::Component
{
public:
    juce::String main, small, problem;      // problem (audio) replaces the small line
    bool warn = false, checked = false, correct = false;
    juce::String was, mine;
    StatusLine() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
};

class Meter : public juce::Component
{
public:
    void setLevel (float l) { if (std::abs (l - level) > 0.002f) { level = l; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    float level = 0;
};

class MainComponent : public juce::Component,
                      private juce::AudioIODeviceCallback,
                      private juce::ChangeListener,
                      private juce::Timer
{
public:
    explicit MainComponent (bool openAudio = true);
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // exposed for tests
    Engine engine;
    BandBoard board;
    void newQuestion();
    void checkAnswer();
    void setListen (Listen l);
    void setLevel (int l);
    void setExercise (int bands, int corr);
    bool storeClasses();
    bool saveBeforeQuit();          // false: the classes still cannot be written
    void switchClass (int index);
    void actionClick();
    static bool (*keyIsRepeating)();   // is the current key event an auto-repeat; replaced in tests
    const Progress& results() const { return teacherOn() ? classProgress : progress; }
    void advance();                 // after the check: next question (and the next level, when a round was just won)
    void requestCheck (bool fromKey);
    void stepLevel (int dir);
    bool keyStateChanged (bool isKeyDown) override;
    void startAudio();
    void applyDevices();
    void pollDevices();
    juce::String audioProblem();
    static bool (*containsBlackHole) (const juce::String& outputName);   // replaced in tests
    juce::AudioDeviceManager deviceManager;
    juce::PropertiesFile* settings() { return props.get(); }
    juce::String statusText() const { return status.main + "|" + status.was + "|" + status.mine; }
    float cardFreq() const { return zoneCard.shownFreq(); }
    void undoTeacher();
    bool wantsVibrancy() const { return glassBtn.getToggleState(); }
    void setTranslucent (bool t) { translucent = t; repaint(); }
    bool translucent = false;
    std::vector<EqMove> taskMoves;

private:
    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}
    void timerCallback() override;

    void rebuildBands();
    void updateUi();
    void showAudioSettings();
    int bandCount() const;
    int corrCount() const;
    float currentGain() const;
    float currentQ() const;
    void saveSettings();
    void updateStatus();
    void statsMenu();
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void setTool (int t);
    int typeMode() const { return juce::jmax (1, typeGrid.getSelected()); } // 1 bell, 2 shelves, 3 both
    void layoutTraining (juce::Rectangle<int>);

    std::unique_ptr<juce::PropertiesFile> props;
    bool audioOpen = false;
    Look look;
    juce::TooltipWindow tooltips { this, 600 };

    // sidebar + top bar
    LogoComponent logo;
    juce::TextButton sideBtn;
    bool sideHidden = false;
    void setSideHidden (bool h);
    std::vector<juce::Component*> sideComponents();
    InfoBar info;
    Meter inMeter;
    // the arrows belong to the graph, also after a click on the volume
    struct VolumeSlider : juce::Slider { bool keyPressed (const juce::KeyPress&) override { return false; } };
    VolumeSlider outGain;
    juce::ComboBox outBox;
    juce::Label outDevLbl;
    juce::String lastSys;
    juce::StringArray outNames;
    juce::String outChoice;       // "" = system default output
    int outPoll = 0;
    void refreshOutputs (bool force);
    juce::String inChoice;        // "" = the first BlackHole; a microphone is used only when picked by hand
    juce::String wantIn, wantOut, failedPair, audioErr;
    int problemPoll = 0, silentTicks = 0, retryPoll = 0, deadPolls = 0;
    bool probeWasGood = false;
    juce::Component::SafePointer<juce::DialogWindow> audioDlg;
    juce::String systemOutput (juce::AudioIODeviceType*) const;
    juce::Label outLbl, inLbl;

    // player
    ChoiceGrid sourceGrid;
    juce::TextButton audioBtn;
    juce::ToggleButton matchBtn, autoEqBtn, noChangeBtn, glassBtn, teacherBtn;

    // teacher mode (right panel)
    TeacherStore tstore;
    StudentList slist;
    juce::Viewport sview;
    juce::ComboBox classBox, yearBox;
    std::unique_ptr<juce::FileChooser> chooser;
    void classMenu();
    void renameClassDialog();
    void importClasses();
    juce::TextButton addClassBtn, addStudentBtn, newRoundBtn, csvBtn, undoBtn;
    ChoiceGrid viewGrid;
    juce::Label teacherTitle, roundLbl, teacherNote;
    SpotifyBar spotify;
    juce::Rectangle<float> teacherPanel;
    std::unique_ptr<juce::AlertWindow> dialog;
    // a round win also remembers the exercise before and after it, so that only a real level-up is taken back
    struct Undo { std::vector<SchoolClass> classes; int current; juce::String what; bool pending = false, win = false; int bands0 = 0, corr0 = 0, bands1 = 0, corr1 = 0; };
    Undo snapshot (const juce::String& what) const;
    void spendLevelUp();
    void openDialog (juce::Component* focus, std::function<void (int)> done);
    std::unique_ptr<juce::TextEditor> namesBox;
    void rememberExercise();
    bool ready = false, wasNarrow = false, autoHid = false, lessonOn = false;
    std::deque<Undo> undo;
    void pushUndo (const juce::String& what);
    void note (const juce::String& text, bool important = false, bool evenIfNotSaved = false);
    std::vector<juce::Component*> teacherComponents();
    bool levelUpPending = false;
    bool teacherOn() const { return teacherBtn.getToggleState(); }
    void refreshTeacher();
    void addClassDialog();
    void addStudentDialog (int renameIdx = -1);
    void studentMenu (int i);
    void award (int i, int delta);
public:
    void teacherAward (int i, int delta) { award (i, delta); }   // offline test
    int getLevel() const { return level; }
    SpotifyBar& spotifyBar() { return spotify; }
    void testSideHidden (bool h) { setSideHidden (h); }
    void endRoundNow();
    bool teacherVisible() const { return teacherOn() && (sideHidden || getWidth() >= 1500); }
private:
    void endRound();
    void layoutTeacher (juce::Rectangle<int>);
public:
    void setTeacherMode (bool on);
    TeacherStore& teacherStore() { return tstore; }
private:

    // exercise
    juce::Label levelVal, levelInfo;
    juce::TextButton levelDown, levelUp;
    juce::Label bandsLbl, corrLbl, typeLbl, gainLbl, dirLbl, qLbl;
    ChoiceGrid bandsGrid, corrGrid, typeGrid, gainGrid, dirGrid, qGrid;

    // training
    juce::TextButton actionBtn, skipBtn;
    ListenBox listenBox;
    HintView zoneCard;
    StatusLine status;
    bool confirmIncomplete = false, enterHeld = false, nHeld = false, spaceHeld = false;
    juce::uint32 checkedAt = 0, questionAt = 0;
    ChoiceGrid toolGrid;
    juce::Label toolLbl;

    juce::Image wall;
    juce::Rectangle<float> sidePanel, ioPill;
    std::vector<juce::Rectangle<float>> groups;

    std::mt19937 mt { (unsigned) juce::Time::currentTimeMillis() };
    int level = 1;
    bool checked = false;
    Progress progress, classProgress;   // own practice and lessons are counted apart
    Progress& counting() { return teacherOn() ? classProgress : progress; }
    void saveProgress();
    bool shelvesOnly() const { return typeMode() == 2 && corrCount() <= 2; }   // then a bell is never the answer
    Listen listenState = Listen::Clean;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace sl
