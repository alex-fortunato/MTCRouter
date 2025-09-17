#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "../utils/Timecode.h"

namespace mtcrouter {

struct QFAssembleState
{
    int nibbles[8] {};
    int lastType {-1};
    SMPTE lastFull { 0,0,0,0,0, Fps::fps30 };
    bool haveFull { false };
};

class MtcParser
{
public:
    static bool isQuarterFrame(const juce::MidiMessage& m) noexcept;
    static bool isFullFrame(const juce::MidiMessage& m) noexcept;

    // Returns true if a complete full SMPTE is available after incorporating this QF.
    // Sets discontinuity when type order or frame jump indicates a position jump.
    static bool pushQuarterFrame(const juce::MidiMessage& m, QFAssembleState& st, SMPTE& out, bool& discontinuity);

    // Decode a Full-Frame MTC SysEx into SMPTE.
    static bool decodeFullFrame(const juce::MidiMessage& m, SMPTE& out);
    // Encode Full-Frame MTC SysEx for given SMPTE (deviceID 0x7F broadcast).
    static juce::MidiMessage encodeFullFrame(const SMPTE& t);

    // Generate the 8 quarter-frame messages for a given SMPTE. Types 0..7.
    static void buildQuarterFrameBurst(const SMPTE& t, juce::MidiBuffer& outBuffer);
};

} // namespace mtcrouter

