#pragma once

#include <juce_core/juce_core.h>
#include "../utils/Timecode.h"

namespace mtcrouter {

// Simple PLL-like smoother and rate limiter for QF forwarding.
// We estimate the quarter-frame inter-arrival time and low-pass filter it
// to suppress micro-jitter. Forwarding is capped by maxQFForwardHz to avoid
// feedback thrash and keep downstream lock stable.
class Smoother
{
public:
    void reset(Fps fps, int maxHz)
    {
        baseRateHz = qfRateForFps(fps);
        maxForwardHz = juce::jmax(1, maxHz);
        expectedPeriodMs = 1000.0 / baseRateHz;
        lastForwardMs = 0.0;
        avgPeriodMs = expectedPeriodMs;
        seeded = false;
    }

    // Call on each incoming QF arrival time (ms).
    void observe(double nowMs)
    {
        if (!seeded)
        {
            lastArrivalMs = nowMs;
            seeded = true;
            return;
        }
        const double dt = nowMs - lastArrivalMs;
        lastArrivalMs = nowMs;
        // Exponential moving average to suppress micro-jitter.
        const double alpha = 0.1;
        avgPeriodMs = (1.0 - alpha) * avgPeriodMs + alpha * dt;
        avgPeriodMs = juce::jlimit(expectedPeriodMs * 0.5, expectedPeriodMs * 1.5, avgPeriodMs);
    }

    // Whether we should forward a QF now, considering max forward rate.
    bool shouldForward(double nowMs) const
    {
        const double minPeriod = 1000.0 / (double) maxForwardHz;
        return (nowMs - lastForwardMs) >= minPeriod;
    }

    void didForward(double nowMs) { lastForwardMs = nowMs; }

    double getAvgPeriodMs() const { return avgPeriodMs; }

private:
    double baseRateHz { 240.0 };
    int maxForwardHz { 120 };
    double expectedPeriodMs { 1000.0 / 240.0 };
    double avgPeriodMs { expectedPeriodMs };
    double lastArrivalMs { 0.0 };
    double lastForwardMs { 0.0 };
    bool seeded { false };
};

} // namespace mtcrouter
