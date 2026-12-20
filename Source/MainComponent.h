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

// Numbered navigation in the dark sidebar.
class SideNav : public juce::Component
{
public:
    struct Item { juce::String title, sub; };
    std::vector<Item> items;
    int active = 2;
    std::function<void (int)> onPick;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { const int h = (int) (e.position.y / itemH); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    static constexpr float itemH = 62.0f;
private:
    int hover = -1;
};

// Top info bar: exercise, mode, total score, quizzes.
class InfoBar : public juce::Component
{
public:
    juce::String exercise, exerciseSub, mode = T ("Zgadnij"), total = T ("–"), quizzes = "0";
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

class ResponseView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void setCurves (bool showTask, std::vector<EqMove> t, bool showAnswer, std::vector<EqMove> a)
    { st = showTask; tm = std::move (t); sa = showAnswer; am = std::move (a); repaint(); }
    void setMarks (std::vector<float> f) { marks = std::move (f); repaint(); }
    int score = -1;
private:
    bool st = false, sa = false;
    std::vector<EqMove> tm, am;
    std::vector<float> marks;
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
    int tool = Bell;
    std::vector<int> pts;
    int dirMode = 3;
    int maxSel = 1;
    float gainDb = 9.0f, q = 1.2f;
    bool locked = false;
    std::vector<EqMove> task;
    bool showTask = false, noChange = false;
    int score = -1;
    int listen = 1;            // what you hear: 0 clean, 1 EQ (task), 2 my answer
    int verdict = -1;          // after check: 1 correct, 0 wrong
    std::function<void()> onChange;
    std::function<void()> onTooMany;
    std::function<void (float)> onHover;

    void setBands (std::vector<float> f) { freqs = std::move (f); clear(); }
    void clear()
    {
        const auto n = freqs.size();
        sel.assign (n, 0); selType.assign (n, 0); truthType.assign (n, 0); truth.assign (n, 0); pts.assign (n, -1); pairCol.assign (n, -1);
        locked = false; showTask = false; noChange = false; score = -1; verdict = -1; task.clear(); repaint();
    }
    int selectedCount() const { int n = 0; for (int s : sel) n += s != 0; return n; }
    std::vector<EqMove> answerMoves() const;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; if (onHover) onHover (-1.0f); repaint(); }
    void toggle (int idx, int dir);
    void setSel (int idx, int dir);
    void testHover (int i, juce::Point<float> m) { hover = i; mouse = m; repaint(); }   // offline snapshot only
    juce::Point<float> bandPoint (int i, double db) const { return { xFor (freqs[(size_t) i]), yFor (db) }; }
private:
    juce::Rectangle<float> plot() const;
    float xFor (double f) const;
    float yFor (double db) const;
    int hitIndex (juce::Point<float> p) const;
    int dirFor (float y) const;
    int hover = -1, hoverDir = 0, dragIdx = -1, startSel = 0;
    juce::Point<float> mouse;
    void paintZoneOnPlot (juce::Graphics&, juce::Rectangle<float> a, int focus);
    void paintPiano (juce::Graphics&, juce::Rectangle<float> r, int focus);
    void paintTip (juce::Graphics&, int focus);
};

class HintView : public juce::Component
{
public:
    float freq = -1.0f;
    bool big = false;   // the large card in the top row of the training view
    HintView() { setInterceptsMouseClicks (false, false); }
    void paintBig (juce::Graphics&);
    void paint (juce::Graphics&) override;
};

// Question before checking, result (EQ vs TY) after.
class ResultView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    bool shown = false;
    juce::String question, taskTxt, ansTxt, note;
    int pts = 0;
    bool perfect = false;
};

class StatsView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    int answered = 0, avg = 0, exact = 0, streak = 0, best = 0, total = -1;
    std::vector<int> history;
    juce::StringArray weak;
};

class Meter : public juce::Component
{
public:
    void setLevel (float l) { if (std::abs (l - level) > 0.002f) { level = l; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    float level = 0;
};

// Light card behind a group of controls.
class Card : public juce::Component
{
public:
    juce::String title, sub;
    Card() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
};

class MainComponent : public juce::Component,
                      private juce::AudioIODeviceCallback,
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
    void showPage (int p);
    bool wantsVibrancy() const { return glassBtn.getToggleState(); }
    void setTranslucent (bool t) { translucent = t; repaint(); }
    bool translucent = false;
    std::vector<EqMove> taskMoves;

    enum Page { PagePlayer = 0, PageExercise = 1, PageTraining = 2, PageStats = 3 };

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
    void pickDefaultDevices();
    void setTool (int t);
    int typeMode() const { return juce::jmax (1, typeGrid.getSelected()); } // 1 bell, 2 shelves, 3 both
    void layoutPlayer (juce::Rectangle<int>);
    void layoutExercise (juce::Rectangle<int>);
    void layoutTraining (juce::Rectangle<int>);

    juce::AudioDeviceManager deviceManager;
    std::unique_ptr<juce::PropertiesFile> props;
    bool audioOpen = false;
    Look look;
    int page = PageTraining;

    // sidebar + top bar
    LogoComponent logo;
    juce::TextButton sideBtn;
    bool sideHidden = false;
    void setSideHidden (bool h);
    std::vector<juce::Component*> sideComponents();
    SideNav nav;
    InfoBar info;
    Meter inMeter;
    juce::Slider outGain;
    juce::ComboBox outBox;
    juce::Label outDevLbl;
    juce::String lastSys;
    juce::StringArray outNames;
    juce::String outChoice;       // "" = system default output
    int outPoll = 0;
    void refreshOutputs (bool force);
    void applyOutput();
    juce::String systemOutput (juce::AudioIODeviceType*) const;
    juce::Label outLbl, inLbl, keysLbl;

    // page 1: player
    Card srcCard, optCard;
    ChoiceGrid sourceGrid;
    juce::TextButton audioBtn;
    juce::Label deviceInfo, routeHelp;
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
    juce::TextButton addClassBtn, addStudentBtn, newRoundBtn, csvBtn;
    ChoiceGrid viewGrid, stepGrid;
    juce::Label teacherTitle, roundLbl, stepLbl, teacherNote;
    SpotifyBar spotify;
    juce::Rectangle<float> teacherPanel;
    std::unique_ptr<juce::AlertWindow> dialog;
    int awardCount = 0;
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
private:
    void endRound();
    void layoutTeacher (juce::Rectangle<int>);
public:
    void setTeacherMode (bool on);
    TeacherStore& teacherStore() { return tstore; }
private:

    // page 2: exercise
    Card levelCard, designCard;
    juce::Label levelVal, levelInfo;
    juce::TextButton levelDown, levelUp, startBtn;
    juce::Label bandsLbl, corrLbl, typeLbl, gainLbl, dirLbl, qLbl;
    ChoiceGrid bandsGrid, corrGrid, typeGrid, gainGrid, dirGrid, qGrid;

    // page 3: training
    juce::TextButton actionBtn, skipBtn;
    ListenBox listenBox;
    ResponseView view;
    ResultView resultView;
    HintView hintView, zoneCard;
    ChoiceGrid toolGrid;
    juce::Label toolLbl, hint;

    // page 4: stats
    Card statCard;
    StatsView stats;
    juce::TextButton resetStatsBtn;

    std::vector<juce::Component*> pages[4];
    std::vector<juce::Component*> unused;
    juce::Image wall;
    juce::Rectangle<float> sidePanel, ioPill, outPill;
    std::vector<juce::Rectangle<float>> groups;

    std::mt19937 mt { (unsigned) juce::Time::currentTimeMillis() };
    int level = 1;
    bool checked = false;
    int qCount = 0, ptsSum = 0, exact = 0, streak = 0, bestStreak = 0, answeredCount = 0;
    std::deque<int> last50;
    std::map<int, std::pair<int,int>> perFreq; // freq*10 -> (asked, exact)
    Listen listenState = Listen::Clean;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace sl
