#include "MainComponent.h"
#include "utils/Timecode.h"

namespace mtcrouter {

MainComponent::MainComponent(Config& config, Logger& logger, MidiPorts& mp, RouterStateMachine& r)
    : cfg(config), log(logger), ports(mp), router(r)
{
    setupControls();
    startTimerHz(15); // UI poll ~15 Hz
}

MainComponent::~MainComponent() = default;

void MainComponent::setupControls()
{
    addAndMakeVisible(title);
    title.setJustificationType(juce::Justification::centredLeft);
    title.setFont(juce::Font(18.0f, juce::Font::bold));

    addAndMakeVisible(cubaseLabel);
    addAndMakeVisible(abletonLabel);
    addAndMakeVisible(cubaseTC);
    addAndMakeVisible(abletonTC);
    cubaseTC.setFont(juce::Font(24.0f, juce::Font::bold));
    abletonTC.setFont(juce::Font(24.0f, juce::Font::bold));

    addAndMakeVisible(cubaseFps);
    addAndMakeVisible(abletonFps);

    addAndMakeVisible(leaderLabel);
    addAndMakeVisible(stateLabel);
    addAndMakeVisible(warningLabel);
    warningLabel.setColour(juce::Label::textColourId, juce::Colours::red);

    addAndMakeVisible(configGroup);
    addAndMakeVisible(guardMs); guardMs.setTextValueSuffix(" ms"); guardMs.setRange(100, 3000, 10);
    addAndMakeVisible(preRollMs); preRollMs.setTextValueSuffix(" ms"); preRollMs.setRange(0, 5000, 10);
    addAndMakeVisible(maxQFHz); maxQFHz.setTextValueSuffix(" Hz"); maxQFHz.setRange(30, 240, 1);
    addAndMakeVisible(fpsPolicy);
    fpsPolicy.addItem("Auto (suspend on mismatch)", 1);
    fpsPolicy.addItem("Use Cubase FPS", 2);
    fpsPolicy.addItem("Use Ableton FPS", 3);
    fpsPolicy.addItem("Force 24", 24);
    fpsPolicy.addItem("Force 25", 25);
    fpsPolicy.addItem("Force 29.97 DF", 29);
    fpsPolicy.addItem("Force 30", 30);

    guardMs.onValueChange = [this]{ cfg.get().guardWindowMs = (int) guardMs.getValue(); cfg.save(); };
    preRollMs.onValueChange = [this]{ cfg.get().preRollMs = (int) preRollMs.getValue(); cfg.save(); };
    maxQFHz.onValueChange = [this]{ cfg.get().maxQFForwardHz = (int) maxQFHz.getValue(); cfg.save(); };
    fpsPolicy.onChange = [this]{
        int id = fpsPolicy.getSelectedId();
        int policy = -1;
        if (id == 1) policy = -1; else if (id == 2) policy = 0; else if (id == 3) policy = 1;
        else if (id == 24) policy = 24; else if (id == 25) policy = 25; else if (id == 29) policy = 29; else if (id == 30) policy = 30;
        cfg.get().fpsPolicy = policy; cfg.save(); };

    // Log view
    addAndMakeVisible(logGroup);
    addAndMakeVisible(logView);
    logView.setReadOnly(true);
    logView.setMultiLine(true);
    logView.setScrollbarsShown(true);

    // Initialize from config
    guardMs.setValue(cfg.get().guardWindowMs.load(), juce::dontSendNotification);
    preRollMs.setValue(cfg.get().preRollMs.load(), juce::dontSendNotification);
    maxQFHz.setValue(cfg.get().maxQFForwardHz.load(), juce::dontSendNotification);
    int pol = cfg.get().fpsPolicy.load();
    int id = (pol == -1 ? 1 : pol == 0 ? 2 : pol == 1 ? 3 : pol);
    fpsPolicy.setSelectedId(id, juce::dontSendNotification);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    g.setColour(juce::Colours::white);
}

void MainComponent::resized()
{
    layoutControls();
}

void MainComponent::layoutControls()
{
    auto r = getLocalBounds().reduced(10);
    title.setBounds(r.removeFromTop(24));

    auto top = r.removeFromTop(80);
    cubaseLabel.setBounds(top.removeFromLeft(80));
    cubaseTC.setBounds(top.removeFromLeft(200));
    cubaseFps.setBounds(top.removeFromLeft(100));

    abletonLabel.setBounds(top.removeFromLeft(80));
    abletonTC.setBounds(top.removeFromLeft(200));
    abletonFps.setBounds(top.removeFromLeft(100));

    auto mid = r.removeFromTop(24);
    leaderLabel.setBounds(mid.removeFromLeft(200));
    stateLabel.setBounds(mid.removeFromLeft(200));
    warningLabel.setBounds(mid);

    auto cfgArea = r.removeFromTop(120);
    configGroup.setBounds(cfgArea);
    cfgArea = cfgArea.reduced(10);
    guardMs.setBounds(cfgArea.removeFromLeft(150)); cfgArea.removeFromLeft(10);
    preRollMs.setBounds(cfgArea.removeFromLeft(150)); cfgArea.removeFromLeft(10);
    maxQFHz.setBounds(cfgArea.removeFromLeft(150)); cfgArea.removeFromLeft(10);
    fpsPolicy.setBounds(cfgArea.removeFromLeft(200));

    logGroup.setBounds(r);
    logView.setBounds(logGroup.getBounds().reduced(10));
}

void MainComponent::timerCallback()
{
    refreshUI();
}

void MainComponent::refreshUI()
{
    auto snap = router.snapshot();
    auto portsSnap = ports.getSnapshot();

    cubaseTC.setText(toString(snap.lastCubase), juce::dontSendNotification);
    abletonTC.setText(toString(snap.lastAbleton), juce::dontSendNotification);
    cubaseFps.setText("fps: " + juce::String((int) snap.cubaseFps), juce::dontSendNotification);
    abletonFps.setText("fps: " + juce::String((int) snap.abletonFps), juce::dontSendNotification);

    juce::String leaderText = "Leader: ";
    if (snap.leader == Leader::Cubase) leaderText += "Cubase";
    else if (snap.leader == Leader::Ableton) leaderText += "Ableton";
    else leaderText += "None";
    leaderLabel.setText(leaderText, juce::dontSendNotification);

    juce::String st = "State: ";
    switch (snap.state)
    {
        case TransportState::Stopped: st += "Stopped"; break;
        case TransportState::Playing: st += "Playing"; break;
        case TransportState::Jogging: st += "Jogging"; break;
    }
    stateLabel.setText(st, juce::dontSendNotification);

    warningLabel.setText(snap.warning, juce::dontSendNotification);
    warningLabel.setColour(juce::Label::textColourId, snap.routingSuspended ? juce::Colours::red : juce::Colours::transparentWhite);

    // Log
    auto logs = log.snapshot();
    juce::StringArray lines;
    for (auto& e : logs)
    {
        auto ts = juce::Time(juce::Time::currentTimeMillis() + (juce::int64)(e.timeMs - juce::Time::getMillisecondCounterHiRes()));
        lines.add(ts.toString(true, true) + " - " + e.text);
    }
    logView.setText(lines.joinIntoString("\n"));
}

} // namespace mtcrouter

