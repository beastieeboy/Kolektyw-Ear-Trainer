#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include <functional>
#include "Dsp.h"
#include "Logo.h"

namespace sl
{
inline juce::String T (const char* utf8) { return juce::String (juce::CharPointer_UTF8 (utf8)); }
juce::String freqName (float f);
juce::String hzName (float f);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (14.0f)); }
};

class ResponseView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void setCurves (bool showTask, std::vector<EqMove> t, bool showAnswer, std::vector<EqMove> a)
    { st = showTask; tm = std::move (t); sa = showAnswer; am = std::move (a); repaint(); }
    void setMarks (std::vector<float> f) { marks = std::move (f); repaint(); }
private:
    bool st = false, sa = false;
    std::vector<EqMove> tm, am;
    std::vector<float> marks;
};

// Candidate bands as GEQ-like tiles: upper half = boost, lower half = cut.
class BandBoard : public juce::Component
{
public:
    std::vector<float> freqs;
    std::vector<int> sel;      // 0 / +1 / -1 per band (my answer)
    std::vector<int> selType;  // filter type of my answer per band
    std::vector<int> truth;    // revealed task per band (after check)
    std::vector<int> truthType;
    int tool = Bell;           // filter type applied by the next click
    std::vector<int> pts;      // points per task band (after check), -1 none
    int dirMode = 3;           // 1 boost, 2 cut, 3 both
    int maxSel = 1;
    bool locked = false;
    std::function<void()> onChange;
    std::function<void()> onTooMany;

    void setBands (std::vector<float> f) { freqs = std::move (f); clear(); }
    void clear() { sel.assign (freqs.size(), 0); selType.assign (freqs.size(), 0); truthType.assign (freqs.size(), 0); truth.assign (freqs.size(), 0); pts.assign (freqs.size(), -1); locked = false; repaint(); }
    int selectedCount() const { int n = 0; for (int s : sel) n += s != 0; return n; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void toggle (int idx, int dir);
private:
    int hitIndex (juce::Point<float> p) const;
    juce::Rectangle<float> tileBounds (int i) const;
    int hover = -1, hoverDir = 0;
};

class ResultView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    bool shown = false;
    juce::String taskTxt, ansTxt, note;
    int pts = 0;
    bool perfect = false;
};

class StatsView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    int answered = 0, avg = 0, exact = 0, streak = 0, best = 0;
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
    void pickDefaultDevices();

    juce::AudioDeviceManager deviceManager;
    std::unique_ptr<juce::PropertiesFile> props;
    bool audioOpen = false;
    Look look;

    LogoComponent logo;
    juce::Label levelLbl, levelVal, levelInfo;
    juce::TextButton levelDown, levelUp;
    juce::ComboBox sourceBox;
    juce::TextButton audioBtn;
    Meter inMeter;
    juce::Slider outGain;
    juce::Label outLbl, inLbl;

    juce::Label srcHdr, setHdr, bandsLbl, corrLbl, gainLbl, dirLbl, qLbl, statHdr;
    juce::ComboBox bandsBox, corrBox, gainBox, dirBox, qBox, typeBox;
    juce::Label typeLbl, toolLbl;
    juce::TextButton toolBell, toolLS, toolHS;
    void setTool (int t);
    int typeMode() const { return juce::jmax (1, typeBox.getSelectedId()); } // 1 bell, 2 shelves, 3 both
    juce::ToggleButton matchBtn, autoEqBtn;
    StatsView stats;

    juce::TextButton cleanBtn, taskBtn, answerBtn;
    juce::Label hint, question, result;
    ResultView resultView;
    juce::TextButton checkBtn, nextBtn;
    ResponseView view;

    std::mt19937 mt { (unsigned) juce::Time::currentTimeMillis() };
    int level = 1;
    bool checked = false;
    int qCount = 0, ptsSum = 0, exact = 0, streak = 0, bestStreak = 0, answeredCount = 0;
    std::map<int, std::pair<int,int>> perFreq; // freq*10 -> (asked, exact)
    Listen listenState = Listen::Clean;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace sl
