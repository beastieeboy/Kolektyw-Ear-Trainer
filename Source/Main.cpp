#include "MainComponent.h"

namespace sl { bool enableVibrancy (juce::Component&); }
#if ! JUCE_MAC
bool sl::enableVibrancy (juce::Component&) { return false; }
#endif

class EarTrainerApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Kolektyw Ear Trainer"; }
    const juce::String getApplicationVersion() override { return KET_VERSION; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override { window = std::make_unique<Window>(); }
    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override
    {
        auto* mc = window != nullptr ? dynamic_cast<sl::MainComponent*> (window->getContentComponent()) : nullptr;
        if (mc == nullptr || mc->saveBeforeQuit()) { quit(); return; }
        if (asking) return;
        asking = true;
        juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon)
                                          .withTitle (sl::T ("Klasy nie są zapisane"))
                                          .withMessage (sl::T ("Nie mogę zapisać punktów i ocen na dysku. Zwolnij miejsce albo zapisz CSV. Jeśli zamkniesz teraz, ostatnie zmiany przepadną."))
                                          .withButton (sl::T ("Wróć")).withButton (sl::T ("Zamknij mimo to")),
                                      [this] (int r) { asking = false; if (r == 0) quit(); });   // JUCE: the last button returns 0
    }

private:
    struct Window : public juce::DocumentWindow
    {
        Window() : DocumentWindow ("Kolektyw Ear Trainer v" KET_VERSION, sl::col::bg, DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            auto* mc = new sl::MainComponent (true);
            const bool glass = mc->wantsVibrancy();
            if (glass) { setBackgroundColour (juce::Colours::transparentBlack); setOpaque (false); }
            setContentOwned (mc, true);
            setResizable (true, true);
            setResizeLimits (1240, 800, 3000, 2000);
            centreWithSize (getWidth(), getHeight());
            const auto saved = mc->settings()->getValue ("window");
            if (saved.isNotEmpty()) restoreWindowStateFromString (saved);
            // never wider or higher than the screen: in teacher mode the +1 buttons sit at the right edge
            if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getBounds()))
            {
                auto area = d->userArea;
                area.removeFromTop (28);   // title bar
                setBounds (getBounds().constrainedWithin (area));
            }
            setVisible (true);
            if (glass && sl::enableVibrancy (*this)) mc->setTranslucent (true);
            getContentComponent()->grabKeyboardFocus();
        }
        ~Window() override
        {
            if (auto* mc = dynamic_cast<sl::MainComponent*> (getContentComponent())) mc->settings()->setValue ("window", getWindowStateAsString());
        }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Window> window;
    bool asking = false;
};

START_JUCE_APPLICATION (EarTrainerApp)
