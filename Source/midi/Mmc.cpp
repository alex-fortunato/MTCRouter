#include "Mmc.h"

namespace mtcrouter {

static inline bool isUniversalRealtimeSysEx(const juce::MidiMessage& m)
{
    if (!m.isSysEx()) return false;
    const auto* d = m.getSysExData();
    const int n = m.getSysExDataSize();
    return n >= 6 && d[0] == (juce::uint8)0xF0 && d[1] == (juce::uint8)0x7F && d[n-1] == (juce::uint8)0xF7 && d[3] == (juce::uint8)0x06;
}

bool Mmc::isMMC(const juce::MidiMessage& m) noexcept
{
    return isUniversalRealtimeSysEx(m);
}

bool Mmc::parse(const juce::MidiMessage& m, MmcCommand& cmd, MmcLocate& locateOut)
{
    if (!isMMC(m)) return false;
    const auto* d = m.getSysExData();
    const int n = m.getSysExDataSize();
    if (n < 6) return false;
    const juce::uint8 command = d[4];
    cmd = (MmcCommand) command;
    if (cmd == MmcCommand::Locate)
    {
        // Expected: F0 7F <dev> 06 44 06 01 hr mn sc fr sf F7 (common)
        // Some DAWs omit sf; tolerate 5..7 bytes of time payload.
        int idx = 5;
        if (idx + 2 < n && d[idx] == 0x06 && d[idx+1] == 0x01)
            idx += 2;
        if (idx + 4 >= n) return true; // malformed, but treat as locate without position

        int hr = d[idx++];
        const int mn = d[idx++];
        const int sc = d[idx++];
        const int fr = d[idx++];
        int sf = 0;
        if (idx < n - 1) sf = d[idx++];

        // Some devices encode rate in hour's top bits (like MTC). If present, extract.
        const int rateCode = (hr >> 5) & 0x3;
        const int hours = hr & 0x1F;
        SMPTE t { hours, mn, sc, fr, sf, fpsFromMtcCode(rateCode) };
        locateOut.position = t;
    }
    return true;
}

static juce::MidiMessage makeMMCWithoutData(MmcCommand c)
{
    juce::uint8 d[6] = { 0xF0, 0x7F, 0x7F, 0x06, (juce::uint8) c, 0xF7 };
    return juce::MidiMessage(d, 6);
}

juce::MidiMessage Mmc::makeStop() { return makeMMCWithoutData(MmcCommand::Stop); }
juce::MidiMessage Mmc::makePlay() { return makeMMCWithoutData(MmcCommand::Play); }
juce::MidiMessage Mmc::makeDeferredPlay() { return makeMMCWithoutData(MmcCommand::DeferredPlay); }
juce::MidiMessage Mmc::makePause() { return makeMMCWithoutData(MmcCommand::Pause); }

juce::MidiMessage Mmc::makeLocate(const SMPTE& t)
{
    // F0 7F 7F 06 44 06 01 hr mn sc fr sf F7
    juce::uint8 d[12];
    int i = 0;
    d[i++] = 0xF0; d[i++] = 0x7F; d[i++] = 0x7F; d[i++] = 0x06; d[i++] = 0x44; d[i++] = 0x06; d[i++] = 0x01;
    const int rateCode = fpsCodeForMtc(t.fps);
    d[i++] = (juce::uint8) ((rateCode << 5) | (t.hours & 0x1F));
    d[i++] = (juce::uint8) t.minutes;
    d[i++] = (juce::uint8) t.seconds;
    d[i++] = (juce::uint8) t.frames;
    d[i++] = (juce::uint8) juce::jlimit(0, 99, t.subframes);
    juce::MidiMessage msg(d, i);
    return msg;
}

} // namespace mtcrouter

