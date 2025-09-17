#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_data_structures/juce_data_structures.h>
#include "utils/Config.h"
#include "utils/Logger.h"
#include "utils/EventQueues.h"
#include "midi/MidiPorts.h"
#include "router/RouterStateMachine.h"
#include "MainComponent.h"

using namespace mtcrouter;

class MTCApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override       { return "MTC Router"; }
    const juce::String getApplicationVersion() override    { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override             { return true; }

    static MTCApp& get() { return *static_cast<MTCApp*>(juce::JUCEApplication::getInstance()); }

    void initialise(const juce::String&) override
    {
        juce::PropertiesFile::Options opts;
        opts.applicationName     = getApplicationName();
        opts.filenameSuffix      = ".settings";
        opts.osxLibrarySubFolder = "Application Support/MTC Router";
        props.setStorageParameters(opts);

        config = std::make_unique<Config>(props);
        config->load();

        logger = std::make_unique<Logger>();

        queue = std::make_unique<TaggedMidiQueue>(4096);
        midi = std::make_unique<MidiPorts>(*queue, *logger);
        const bool ok = midi->createVirtualEndpoints();
        if (!ok)
            logger->push("Failed to create virtual MIDI endpoints");

        router = std::make_unique<RouterStateMachine>(*midi, *config, *logger);
        worker = std::make_unique<RouterWorker>(*queue, *router);

        mainWindow.reset(new MainWindow(getApplicationName(), *config, *logger, *midi, *router));
    }

    void shutdown() override
    {
        mainWindow = nullptr;
        worker = nullptr;
        router = nullptr;
        if (midi) midi->shutdown();
        midi = nullptr;
        if (config) config->save();
        config = nullptr;
    }

    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted(const juce::String&) override {}

private:
    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow(juce::String name, Config& cfg, Logger& log, MidiPorts& ports, RouterStateMachine& router)
            : DocumentWindow(name,
                             juce::Desktop::getInstance().getDefaultLookAndFeel()
                                 .findColour(juce::ResizableWindow::backgroundColourId),
                             DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(cfg, log, ports, router), true);
            centreWithSize(900, 500);
            setResizable(true, true);
            setVisible(true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    juce::ApplicationProperties props;
    std::unique_ptr<Config> config;
    std::unique_ptr<Logger> logger;
    std::unique_ptr<TaggedMidiQueue> queue;
    std::unique_ptr<MidiPorts> midi;
    std::unique_ptr<RouterStateMachine> router;
    std::unique_ptr<RouterWorker> worker;
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(MTCApp)
