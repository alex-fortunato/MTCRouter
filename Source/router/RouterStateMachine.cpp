#include "RouterStateMachine.h"

namespace mtcrouter {

RouterStateMachine::RouterStateMachine(MidiPorts& p, Config& c, Logger& log)
    : ports(p), cfg(c), logger(log)
{
}

bool RouterStateMachine::routingAllowed() const
{
    const auto& s = cfg.get();
    // FPS policy: -1 auto. If mismatch and auto, suspend routing.
    const bool mismatch = cubase.fps != ableton.fps;
    if (mismatch && s.fpsPolicy.load() == -1)
        return false;
    return true;
}

Fps RouterStateMachine::effectiveFpsForRouting() const
{
    const int pol = cfg.get().fpsPolicy.load();
    if (pol == -1)
    {
        // Auto: if equal, return that; else default to Cubase to keep deterministic (though routingAllowed() will suspend).
        if (cubase.fps == ableton.fps) return cubase.fps;
        return cubase.fps;
    }
    if (pol == 0) return cubase.fps; // use Cubase
    if (pol == 1) return ableton.fps; // use Ableton
    if (pol == 24) return Fps::fps24;
    if (pol == 25) return Fps::fps25;
    if (pol == 29) return Fps::fps2997;
    if (pol == 30) return Fps::fps30;
    return cubase.fps;
}

void RouterStateMachine::processEvent(const TaggedMidi& ev)
{
    if (MtcParser::isQuarterFrame(ev.msg) || MtcParser::isFullFrame(ev.msg))
        return handleMTC(ev.source, ev.msg);
}

void RouterStateMachine::detectTransportState(Source src, double nowMs, bool hadDiscontinuity)
{
    auto& sstate = (src == Source::Cubase) ? cubase : ableton;
    const int guardMs = cfg.get().guardWindowMs.load();

    // Reset steady count on discontinuity
    if (hadDiscontinuity)
    {
        sstate.steadyQFCount = 0;
        // If we're playing and get discontinuity, switch to jogging
        if (state == TransportState::Playing)
        {
            state = TransportState::Jogging;
            logger.push("Transport switched to Jogging due to discontinuity");
        }
    }
    else
    {
        // Increment steady count for this source
        sstate.steadyQFCount++;
    }

    // Elect leader if needed
    if (leader == Leader::None || nowMs - leaderSetMs > (double) guardMs)
    {
        // Source with steady QF stream becomes leader
        if (sstate.steadyQFCount >= steadyQFThreshold)
        {
            Leader newLeader = (src == Source::Cubase) ? Leader::Cubase : Leader::Ableton;
            if (leader != newLeader)
            {
                leader = newLeader;
                leaderSetMs = nowMs;
                logger.push("Leader elected via MTC: " + juce::String(leader == Leader::Cubase ? "Cubase" : "Ableton"));
            }
        }
    }

    // Detect playing state: leader with steady QF stream
    if (isLeader(src) && sstate.steadyQFCount >= steadyQFThreshold)
    {
        if (state != TransportState::Playing)
        {
            state = TransportState::Playing;
            smoother.reset(sstate.fps, cfg.get().maxQFForwardHz.load());
            logger.push("Transport started playing (MTC-detected)");
        }
    }
}

void RouterStateMachine::handleMTC(Source src, const juce::MidiMessage& msg)
{
    auto& sstate = (src == Source::Cubase) ? cubase : ableton;
    sstate.msgCount++;
    const double now = juce::Time::getMillisecondCounterHiRes();

    if (MtcParser::isFullFrame(msg))
    {
        SMPTE t;
        if (MtcParser::decodeFullFrame(msg, t))
        {
            sstate.lastPos = t;
            sstate.fps = t.fps;
            sstate.lastQfMs = now;
            sstate.steadyQFCount = 0; // Reset on full frame

            // Always trigger transport detection for full frames
            detectTransportState(src, now, true); // Full frame = discontinuity

            if (isLeader(src))
            {
                fireLocateToFollower(t);
            }
        }
        return;
    }

    if (MtcParser::isQuarterFrame(msg))
    {
        SMPTE t;
        bool disc = false;
        if (MtcParser::pushQuarterFrame(msg, sstate.qf, t, disc))
        {
            sstate.lastPos = t;
            sstate.fps = t.fps;
            sstate.lastQfMs = now;
        }

        // Always detect transport state on quarter frames
        detectTransportState(src, now, disc);

        // Handle discontinuities (jogging/scrubbing)
        if (disc && isLeader(src))
        {
            const double minPeriod = 1000.0 / (double) cfg.get().maxQFForwardHz.load();
            if (now - sstate.lastLocateMs >= minPeriod)
            {
                fireLocateToFollower(sstate.lastPos);
                sstate.lastLocateMs = now;
            }
        }

        // Forward QF during playing state
        if (state == TransportState::Playing && isLeader(src) && routingAllowed())
        {
            smoother.observe(now);
            if (smoother.shouldForward(now))
            {
                ports.sendTo(followerOfLeader(), msg);
                smoother.didForward(now);
            }
        }
        return;
    }
}

void RouterStateMachine::fireLocateToFollower(const SMPTE& pos)
{
    if (!routingAllowed()) return;
    // Send MTC Full-Frame + QF burst for preRoll (no MMC)
    const Source dst = followerOfLeader();
    SMPTE routed = pos;
    routed.fps = effectiveFpsForRouting();
    ports.sendTo(dst, MtcParser::encodeFullFrame(routed));

    preRollPos = routed;
    preRollActive = true;
    preRollEndMs = juce::Time::getMillisecondCounterHiRes() + (double) cfg.get().preRollMs.load();
    // Reset smoother for new fps and throttle
    smoother.reset(routed.fps, cfg.get().maxQFForwardHz.load());
    logger.push("LOCATE -> FF -> starting pre-roll QF");
}

void RouterStateMachine::periodic(double nowMs)
{
    // Check for transport timeout (no MTC = stopped)
    if (state == TransportState::Playing && leader != Leader::None)
    {
        auto& leaderState = (leader == Leader::Cubase) ? cubase : ableton;
        if (nowMs - leaderState.lastQfMs > playingTimeoutMs)
        {
            state = TransportState::Stopped;
            leader = Leader::None;
            logger.push("Transport stopped (MTC timeout)");
        }
    }

    // Reset steady counts for inactive sources
    if (nowMs - cubase.lastQfMs > playingTimeoutMs)
        cubase.steadyQFCount = 0;
    if (nowMs - ableton.lastQfMs > playingTimeoutMs)
        ableton.steadyQFCount = 0;

    // Pre-roll emission: send QF for fixed position at throttled max rate until preRollEndMs.
    // This helps the follower lock its MTC decoder even while transport remains Stopped.
    if (preRollActive)
    {
        if (nowMs >= preRollEndMs)
        {
            preRollActive = false;
        }
        else if (smoother.shouldForward(nowMs) && routingAllowed())
        {
            juce::MidiBuffer burst;
            MtcParser::buildQuarterFrameBurst(preRollPos, burst);
            for (const auto meta : burst)
                ports.sendTo(followerOfLeader(), meta.getMessage());
            smoother.didForward(nowMs);
        }
    }
}

RouterSnapshot RouterStateMachine::snapshot() const
{
    RouterSnapshot s;
    s.state = state;
    s.leader = leader;
    s.lastCubase = cubase.lastPos;
    s.lastAbleton = ableton.lastPos;
    s.cubaseFps = cubase.fps; s.abletonFps = ableton.fps;
    s.fpsMismatch = cubase.fps != ableton.fps;
    s.routingSuspended = !routingAllowed();
    if (s.fpsMismatch && s.routingSuspended)
        s.warning = "FPS mismatch; routing suspended (choose a policy).";
    s.cubaseMsgCount = cubase.msgCount;
    s.abletonMsgCount = ableton.msgCount;
    return s;
}

} // namespace mtcrouter
