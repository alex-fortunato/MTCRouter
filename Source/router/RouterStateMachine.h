#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "../utils/EventQueues.h"
#include "../utils/Timecode.h"
#include "../utils/Logger.h"
#include "../utils/Config.h"
#include "../midi/MtcParser.h"
#include "Smoother.h"
#include "../midi/MidiPorts.h"

namespace mtcrouter {

enum class TransportState { Stopped, Playing, Jogging };
enum class Leader { None, Cubase, Ableton };

struct RouterSnapshot
{
    TransportState state { TransportState::Stopped };
    Leader leader { Leader::None };
    SMPTE lastCubase {}; SMPTE lastAbleton {};
    Fps cubaseFps { Fps::fps30 }, abletonFps { Fps::fps30 };
    bool fpsMismatch { false };
    bool routingSuspended { false };
    juce::String warning;
    uint64_t cubaseMsgCount {}, abletonMsgCount {};
};

class RouterStateMachine
{
public:
    RouterStateMachine(MidiPorts& ports, Config& config, Logger& log);

    void processEvent(const TaggedMidi& ev);
    void periodic(double nowMs);

    RouterSnapshot snapshot() const;

private:
    struct SourceState
    {
        SMPTE lastPos { 0,0,0,0,0, Fps::fps30 };
        Fps fps { Fps::fps30 };
        QFAssembleState qf;
        uint64_t msgCount { 0 };
        double lastQfMs { 0.0 };
        double lastLocateMs { 0.0 };
        int steadyQFCount { 0 }; // Count of consecutive QFs without discontinuity
    };

    bool isLeader(Source s) const { return (leader == Leader::Cubase && s == Source::Cubase) || (leader == Leader::Ableton && s == Source::Ableton); }
    Source followerOfLeader() const { return (leader == Leader::Cubase) ? Source::Ableton : Source::Cubase; }

    void detectTransportState(Source src, double nowMs, bool hadDiscontinuity);
    void handleMTC(Source src, const juce::MidiMessage& msg);
    void fireLocateToFollower(const SMPTE& pos);

    bool routingAllowed() const;
    Fps effectiveFpsForRouting() const;

    MidiPorts& ports;
    Config& cfg;
    Logger& logger;

    TransportState state { TransportState::Stopped };
    Leader leader { Leader::None };
    double leaderSetMs { 0.0 };

    SourceState cubase, ableton;

    // Pre-roll management
    bool preRollActive { false };
    double preRollEndMs { 0.0 };
    SMPTE preRollPos {};

    // MTC-based transport detection
    double playingTimeoutMs { 500.0 }; // No MTC for this long = stopped
    int steadyQFThreshold { 8 }; // Need this many steady QFs to consider "playing"

    // QF smoother for leader stream
    Smoother smoother;
};

class RouterWorker : public juce::Thread
{
public:
    RouterWorker(TaggedMidiQueue& q, RouterStateMachine& machine)
        : juce::Thread("RouterWorker"), queue(q), sm(machine)
    {
        // Start at a relatively high priority to minimise MIDI jitter.
        startThread(juce::Thread::Priority::high);
    }

    ~RouterWorker() override { stopThread(1000); }

    void run() override
    {
        std::vector<TaggedMidi> batch;
        batch.resize(128);
        while (! threadShouldExit())
        {
            int n = queue.pop(batch.data(), (int) batch.size());
            double now = juce::Time::getMillisecondCounterHiRes();
            for (int i = 0; i < n; ++i)
                sm.processEvent(batch[(size_t)i]);
            sm.periodic(now);
            if (n == 0)
                wait(1);
        }
    }

private:
    TaggedMidiQueue& queue;
    RouterStateMachine& sm;
};

} // namespace mtcrouter
