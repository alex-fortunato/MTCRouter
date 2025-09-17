#include "MidiPorts.h"
#include "MtcParser.h"

namespace mtcrouter {

MidiPorts::MidiPorts(TaggedMidiQueue& q, Logger& lg)
    : queue(q), logger(lg)
{
}

MidiPorts::~MidiPorts()
{
    shutdown();
}

bool MidiPorts::createVirtualEndpoints()
{
#if JUCE_MAC
    // Create CoreMIDI virtual endpoints via JUCE. These appear to other apps as
    // new MIDI ports. DAWs should be configured to send/receive to these names.
    // Inputs here are virtual sources the DAWs send to.
    cubaseIn = juce::MidiInput::createNewDevice("Cubase to Router", this);
    abletonIn = juce::MidiInput::createNewDevice("Ableton to Router", this);

    // Outputs are virtual destinations the DAWs receive from.
    toCubase = juce::MidiOutput::createNewDevice("Router to Cubase");
    toAbleton = juce::MidiOutput::createNewDevice("Router to Ableton");

    if (cubaseIn) cubaseIn->start();
    if (abletonIn) abletonIn->start();

    logger.push("Created virtual MIDI endpoints");
    return cubaseIn != nullptr && abletonIn != nullptr && toCubase != nullptr && toAbleton != nullptr;
#else
    jassertfalse; // macOS only per requirements
    return false;
#endif
}

void MidiPorts::shutdown()
{
    if (cubaseIn) cubaseIn->stop();
    if (abletonIn) abletonIn->stop();
    cubaseIn.reset();
    abletonIn.reset();
    toCubase.reset();
    toAbleton.reset();
}

void MidiPorts::handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message)
{
    // Tag messages by source based on identity of callback
    Source src = (source == cubaseIn.get()) ? Source::Cubase : Source::Ableton;
    processIncoming(src, message);
}

void MidiPorts::processIncoming(Source src, const juce::MidiMessage& message)
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (src == Source::Cubase)
    {
        cubaseAct.lastInMs = now;
        cubaseAct.inCount++;
    }
    else
    {
        abletonAct.lastInMs = now;
        abletonAct.inCount++;
    }

    TaggedMidi ev{ message, src, message.getTimeStamp() > 0 ? message.getTimeStamp() * 1000.0 : now };
    if (!queue.push(ev))
    {
        // Drop oldest semantics could be added, but for now log overflow once in a while
        logger.push("Event queue overflow; dropping MIDI");
    }
}

void MidiPorts::sendTo(Source dst, const juce::MidiMessage& msg)
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (dst == Source::Cubase)
    {
        if (toCubase)
        {
            toCubase->sendMessageNow(msg);
            cubaseAct.lastOutMs = now;
            cubaseAct.outCount++;
        }
    }
    else
    {
        if (toAbleton)
        {
            toAbleton->sendMessageNow(msg);
            abletonAct.lastOutMs = now;
            abletonAct.outCount++;
        }
    }
}

MidiEndpointsSnapshot MidiPorts::getSnapshot() const
{
    MidiEndpointsSnapshot s;
    s.cubaseInputCreated = cubaseIn != nullptr;
    s.abletonInputCreated = abletonIn != nullptr;
    s.cubaseOutputCreated = toCubase != nullptr;
    s.abletonOutputCreated = toAbleton != nullptr;
    s.cubaseLastInMs = cubaseAct.lastInMs.load();
    s.cubaseLastOutMs = cubaseAct.lastOutMs.load();
    s.abletonLastInMs = abletonAct.lastInMs.load();
    s.abletonLastOutMs = abletonAct.lastOutMs.load();
    s.cubaseInCount = cubaseAct.inCount.load();
    s.cubaseOutCount = cubaseAct.outCount.load();
    s.abletonInCount = abletonAct.inCount.load();
    s.abletonOutCount = abletonAct.outCount.load();
    return s;
}

} // namespace mtcrouter
