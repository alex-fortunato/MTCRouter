#pragma once

#include <juce_core/juce_core.h>

namespace mtcrouter {

enum class Fps : uint8_t { fps24 = 24, fps25 = 25, fps2997 = 29, fps30 = 30 };

struct SMPTE
{
    int hours {};
    int minutes {};
    int seconds {};
    int frames {};
    int subframes {}; // 0..99 typical for MMC, 0..3 or 0..7 for SMPTE subframes not used here
    Fps fps { Fps::fps30 };
};

inline juce::String toString(const SMPTE& t)
{
    return juce::String::formatted("%02d:%02d:%02d:%02d", t.hours, t.minutes, t.seconds, t.frames);
}

inline double qfRateForFps(Fps fps)
{
    const double f = (fps == Fps::fps2997 ? 29.97 : (double) (int)fps);
    return f * 8.0; // 8 quarter-frame msgs per frame
}

inline int fpsCodeForMtc(Fps fps)
{
    switch (fps)
    {
        case Fps::fps24: return 0; // 00 = 24
        case Fps::fps25: return 1; // 01 = 25
        case Fps::fps2997: return 2; // 10 = 29.97 drop-frame
        case Fps::fps30: return 3; // 11 = 30
    }
    return 3;
}

inline Fps fpsFromMtcCode(int code)
{
    switch (code & 0x3)
    {
        case 0: return Fps::fps24;
        case 1: return Fps::fps25;
        case 2: return Fps::fps2997;
        case 3: return Fps::fps30;
    }
    return Fps::fps30;
}

inline bool operator==(const SMPTE& a, const SMPTE& b)
{
    return a.hours == b.hours && a.minutes == b.minutes && a.seconds == b.seconds && a.frames == b.frames && a.subframes == b.subframes && a.fps == b.fps;
}

inline bool operator!=(const SMPTE& a, const SMPTE& b) { return !(a == b); }

inline int toTotalFrames(const SMPTE& t)
{
    const int fpsI = (t.fps == Fps::fps2997 ? 30 : (int) t.fps);
    return (((t.hours * 60 + t.minutes) * 60 + t.seconds) * fpsI) + t.frames;
}

} // namespace mtcrouter

