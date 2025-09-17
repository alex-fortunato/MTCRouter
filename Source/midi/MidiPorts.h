#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include "../utils/EventQueues.h"
#include "../utils/Logger.h"

namespace mtcrouter {

struct PortActivity
{
    std::atomic<double> lastInMs { 0.0 };
    std::atomic<double> lastOutMs { 0.0 };
    std::atomic<uint64_t> inCount { 0 };
    std::atomic<uint64_t> outCount { 0 };
};

struct MidiEndpointsSnapshot
{
    bool cubaseInputCreated {};
    bool abletonInputCreated {};
    bool cubaseOutputCreated {};
    bool abletonOutputCreated {};
    double cubaseLastInMs {}, cubaseLastOutMs {};
    double abletonLastInMs {}, abletonLastOutMs {};
    uint64_t cubaseInCount {}, cubaseOutCount {};
    uint64_t abletonInCount {}, abletonOutCount {};
};

class MidiPorts : private juce::MidiInputCallback
{
public:
    MidiPorts(TaggedMidiQueue& queue, Logger& logger);
    ~MidiPorts() override;

    bool createVirtualEndpoints();
    void shutdown();

    // Send to Cubase or Ableton outputs (never back to origin)
    void sendTo(Source dst, const juce::MidiMessage& msg);

    MidiEndpointsSnapshot getSnapshot() const;

private:
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;

    void processIncoming(Source src, const juce::MidiMessage& message);

    TaggedMidiQueue& queue;
    Logger& logger;

    std::unique_ptr<juce::MidiInput> cubaseIn;
    std::unique_ptr<juce::MidiInput> abletonIn;
    std::unique_ptr<juce::MidiOutput> toCubase;
    std::unique_ptr<juce::MidiOutput> toAbleton;

    PortActivity cubaseAct, abletonAct;

    // No weak references needed
};

} // namespace mtcrouter
