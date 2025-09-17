#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "../utils/Timecode.h"

namespace mtcrouter {

enum class MmcCommand : uint8_t
{
    Stop = 0x01,
    Play = 0x02,
    DeferredPlay = 0x03,
    Pause = 0x09,
    Locate = 0x44
};

struct MmcLocate
{
    SMPTE position; // hours may optionally embed rate; we normalize to fps here
};

class Mmc
{
public:
    static bool isMMC(const juce::MidiMessage& m) noexcept;
    static bool parse(const juce::MidiMessage& m, MmcCommand& cmd, MmcLocate& locateOut);

    static juce::MidiMessage makeStop();
    static juce::MidiMessage makePlay();
    static juce::MidiMessage makeDeferredPlay();
    static juce::MidiMessage makePause();
    static juce::MidiMessage makeLocate(const SMPTE& t);
};

} // namespace mtcrouter

