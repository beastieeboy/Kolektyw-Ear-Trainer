#include "MainComponent.h"

class EarTrainerApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Kolektyw Ear Trainer"; }
    const juce::String getApplicationVersion() override { return KET_VERSION; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override { window = std::make_unique<Window>(); }
    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override { quit(); }

private:
    struct Window : public juce::DocumentWindow
    {
        Window() : DocumentWindow ("Kolektyw Ear Trainer v" KET_VERSION, sl::col::bg, DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new sl::MainComponent (true), true);
            setResizable (true, true);
            setResizeLimits (1200, 760, 3000, 2000);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
            getContentComponent()->grabKeyboardFocus();
        }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (EarTrainerApp)
