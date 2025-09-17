#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "utils/Config.h"
#include "utils/Logger.h"
#include "midi/MidiPorts.h"
#include "router/RouterStateMachine.h"

namespace mtcrouter {

class MainComponent : public juce::Component, private juce::Timer
{
public:
    MainComponent(Config& config, Logger& logger, MidiPorts& ports, RouterStateMachine& router);
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshUI();

    Config& cfg;
    Logger& log;
    MidiPorts& ports;
    RouterStateMachine& router;

    // UI elements
    juce::Label title { {}, "MTC Router" };

    juce::Label cubaseLabel { {}, "Cubase" }, abletonLabel { {}, "Ableton" };
    juce::Label cubaseTC, abletonTC; // timecodes
    juce::Label cubaseFps, abletonFps;
    juce::Label leaderLabel { {}, "Leader: None" };
    juce::Label stateLabel { {}, "State: Stopped" };
    juce::Label warningLabel;

    // Config
    juce::GroupComponent configGroup { {}, "Config" };
    juce::Slider guardMs, preRollMs, maxQFHz;
    juce::ComboBox fpsPolicy;

    // Log
    juce::GroupComponent logGroup { {}, "Log" };
    juce::TextEditor logView;

    void setupControls();
    void layoutControls();
};

} // namespace mtcrouter

