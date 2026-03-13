#include <JuceHeader.h>
#include "AppIdentity.h"
#include "MainComponent.h"
#include "UI/PatchBaseLookAndFeel.h"

// ----------------------------------------------------------------------------
// MainWindow
// ----------------------------------------------------------------------------
class MainWindow : public juce::DocumentWindow
{
public:
    explicit MainWindow(const juce::String& name)
        : juce::DocumentWindow(name,
                               juce::Colour(PatchBaseLookAndFeel::COL_BG),
                               juce::DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar(true);
        setContentOwned(new MainComponent(), true);
        tooltipWindow = std::make_unique<juce::TooltipWindow>(getContentComponent(), 500);
        setResizable(true, true);
        setResizeLimits(800, 500, 3840, 2160);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

private:
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};

// ----------------------------------------------------------------------------
// PatchPresentFutureApplication
// ----------------------------------------------------------------------------
class PatchPresentFutureApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName()    override { return AppIdentity::displayName(); }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed()          override { return false; }

    void initialise(const juce::String&) override
    {
        lookAndFeel = std::make_unique<PatchBaseLookAndFeel>();
        juce::LookAndFeel::setDefaultLookAndFeel(lookAndFeel.get());

        mainWindow = std::make_unique<MainWindow>(getApplicationName());
    }

    void shutdown() override
    {
        mainWindow.reset();
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
        lookAndFeel.reset();
    }

    void systemRequestedQuit() override { quit(); }

    void anotherInstanceStarted(const juce::String&) override {}

private:
    std::unique_ptr<PatchBaseLookAndFeel> lookAndFeel;
    std::unique_ptr<MainWindow>           mainWindow;
};

// ----------------------------------------------------------------------------
START_JUCE_APPLICATION(PatchPresentFutureApplication)
