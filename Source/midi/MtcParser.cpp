#include "MtcParser.h"

namespace mtcrouter {

bool MtcParser::isQuarterFrame(const juce::MidiMessage& m) noexcept
{
    return m.getRawDataSize() == 2 && m.getRawData()[0] == (juce::uint8)0xF1;
}

bool MtcParser::isFullFrame(const juce::MidiMessage& m) noexcept
{
    if (!m.isSysEx()) return false;
    auto* d = m.getSysExData();
    const int n = m.getSysExDataSize();
    if (n < 10) return false;
    // Universal Real-Time SysEx: F0 7F <dev> 01 01 hr mn sc fr F7
    return d[0] == (juce::uint8)0xF0 && d[1] == (juce::uint8)0x7F && d[3] == (juce::uint8)0x01 && d[4] == (juce::uint8)0x01 && d[n-1] == (juce::uint8)0xF7;
}

bool MtcParser::pushQuarterFrame(const juce::MidiMessage& m, QFAssembleState& st, SMPTE& out, bool& discontinuity)
{
    discontinuity = false;
    if (!isQuarterFrame(m)) return false;
    const int db = m.getRawData()[1];
    const int type = (db >> 4) & 0x07;
    const int nib = db & 0x0F;

    if (st.lastType >= 0 && ((st.lastType + 1) & 7) != type)
        discontinuity = true; // out-of-order => likely jump

    st.nibbles[type] = nib;
    st.lastType = type;

    if (type == 7)
    {
        // We have hour+rate nibble at type 7. Assemble full frame.
        SMPTE t;
        const int frameLS = st.nibbles[0];
        const int frameMS = st.nibbles[1] & 0x1;
        t.frames = (frameMS << 4) | frameLS;

        const int secLS = st.nibbles[2];
        const int secMS = st.nibbles[3] & 0x3;
        t.seconds = (secMS << 4) | secLS;

        const int minLS = st.nibbles[4];
        const int minMS = st.nibbles[5] & 0x3;
        t.minutes = (minMS << 4) | minLS;

        const int hrLS = st.nibbles[6] & 0xF;
        const int hrMSrate = st.nibbles[7] & 0xF; // upper 2 bits are rate
        t.hours = ((hrMSrate & 0x1) << 4) | hrLS; // only 1 bit of hour MS stored in type 7
        const int rateCode = (hrMSrate >> 1) & 0x3;
        t.fps = fpsFromMtcCode(rateCode);

        // Detect discontinuity by large jump between adjacent full frames
        if (st.haveFull)
        {
            const int prev = toTotalFrames(st.lastFull);
            const int cur = toTotalFrames(t);
            if (std::abs(cur - prev) > 2) // >2 frames jump considered discontinuity
                discontinuity = true;
        }

        st.lastFull = t;
        st.haveFull = true;
        out = t;
        return true;
    }

    return false;
}

bool MtcParser::decodeFullFrame(const juce::MidiMessage& m, SMPTE& out)
{
    if (!isFullFrame(m)) return false;
    const auto* d = m.getSysExData();
    const int hr = d[5];
    const int mn = d[6];
    const int sc = d[7];
    const int fr = d[8];

    const int rateCode = (hr >> 5) & 0x3;
    const int hours = hr & 0x1F;

    out.hours = hours;
    out.minutes = mn;
    out.seconds = sc;
    out.frames = fr;
    out.subframes = 0;
    out.fps = fpsFromMtcCode(rateCode);
    return true;
}

juce::MidiMessage MtcParser::encodeFullFrame(const SMPTE& t)
{
    const int rateCode = fpsCodeForMtc(t.fps);
    juce::MidiBuffer buf;
    juce::HeapBlock<juce::uint8> data(10);
    data[0] = 0xF0;
    data[1] = 0x7F;
    data[2] = 0x7F; // device ID broadcast
    data[3] = 0x01; // Sub-ID #1 (MTC)
    data[4] = 0x01; // Sub-ID #2 (Full Time Code)
    data[5] = (juce::uint8)((rateCode << 5) | (t.hours & 0x1F));
    data[6] = (juce::uint8)t.minutes;
    data[7] = (juce::uint8)t.seconds;
    data[8] = (juce::uint8)t.frames;
    data[9] = 0xF7;
    return juce::MidiMessage(data, 10);
}

void MtcParser::buildQuarterFrameBurst(const SMPTE& t, juce::MidiBuffer& outBuffer)
{
    const int frame = t.frames;
    const int sec = t.seconds;
    const int min = t.minutes;
    const int hr = t.hours;
    const int rateCode = fpsCodeForMtc(t.fps);

    const int n[8] = {
        frame & 0xF,
        (frame >> 4) & 0x1,
        sec & 0xF,
        (sec >> 4) & 0x3,
        min & 0xF,
        (min >> 4) & 0x3,
        hr & 0xF,
        ((hr >> 4) & 0x1) | (rateCode << 1)
    };

    for (int i = 0; i < 8; ++i)
    {
        juce::uint8 data[2] = { 0xF1, (juce::uint8) ((i << 4) | (n[i] & 0xF)) };
        outBuffer.addEvent(data, 2, 0);
    }
}

} // namespace mtcrouter

