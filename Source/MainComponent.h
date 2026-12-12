#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include "Dsp.h"
#include "Logo.h"

namespace sl
{
inline juce::String T (const char* utf8) { return juce::String (juce::CharPointer_UTF8 (utf8)); }

namespace col
{
    const juce::Colour bg      { 0xff0f141b };
    const juce::Colour panel   { 0xff17202b };
    const juce::Colour panel2  { 0xff1f2a37 };
    const juce::Colour text    { 0xffe6edf3 };
    const juce::Colour dim     { 0xff8b9bb0 };
    const juce::Colour clean   { 0xff2ec4b6 };
    const juce::Colour task    { 0xffff9f43 };
    const juce::Colour answer  { 0xffa78bfa };
    const juce::Colour good    { 0xff4ade80 };
    const juce::Colour bad     { 0xfff87171 };
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
};

class ResponseView : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void setCurves (bool showTask, EqMove t, bool showAnswer, EqMove a) { st = showTask; tm = t; sa = showAnswer; am = a; repaint(); }
    void setMarks (std::vector<float> f) { marks = std::move (f); repaint(); }
private:
    bool st = false, sa = false;
    EqMove tm, am;
    std::vector<float> marks;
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
    void newQuestion();
    void checkAnswer();
    void selectFreq (int idx);
    void selectDir (int d);
    void setListen (Listen l);

private:
    // audio
    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}
    void timerCallback() override;

    void rebuildFreqButtons();
    void updateUi();
    void showAudioSettings();
    std::vector<float> currentFreqs() const;
    float currentGain() const;
    float currentQ() const;
    void saveSettings();

    juce::AudioDeviceManager deviceManager;
    std::unique_ptr<juce::PropertiesFile> props;
    bool audioOpen = false;
    Look look;

    // header
    LogoComponent logo;
    juce::ComboBox sourceBox;
    juce::TextButton audioBtn;
    Meter inMeter;
    juce::Slider outGain;
    juce::Label outLbl;

    // settings panel
    juce::Label setHdr, freqLbl, gainLbl, dirLbl, qLbl;
    juce::ComboBox freqSet, gainBox, dirBox, qBox;
    juce::ToggleButton matchBtn, autoEqBtn;

    // stats
    juce::Label statHdr, statText;

    // main
    juce::TextButton cleanBtn, taskBtn, answerBtn;
    juce::Label hint, question;
    juce::OwnedArray<juce::TextButton> freqBtns;
    juce::TextButton boostBtn, cutBtn, checkBtn, nextBtn;
    juce::Label result;
    ResponseView view;

    // quiz state
    juce::Random rng;
    EqMove taskMove;
    int selFreq = -1, selDir = 0; // dir: +1 boost, -1 cut
    bool checked = false, haveQuestion = false;
    int qCount = 0, ptsSum = 0, exact = 0, streak = 0, bestStreak = 0;
    std::map<int, std::pair<int,int>> perFreq; // freq(Hz rounded) -> (asked, exact)
    Listen listenState = Listen::Clean;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace sl
