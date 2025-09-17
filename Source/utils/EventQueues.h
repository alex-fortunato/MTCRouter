#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_audio_basics/juce_audio_basics.h>

namespace mtcrouter {

enum class Source : uint8_t { Cubase = 0, Ableton = 1 };

struct TaggedMidi
{
    juce::MidiMessage msg;
    Source source {};
    double timestampMs {}; // from JUCE MidiMessage timestamp or hi-res clock
};

// Single-producer single-consumer lock-free ring based on AbstractFifo.
class TaggedMidiQueue
{
public:
    explicit TaggedMidiQueue(size_t capacity)
        : fifo((int)capacity), buffer(capacity) {}

    bool push(const TaggedMidi& ev)
    {
        int start1, size1, start2, size2;
        fifo.prepareToWrite(1, start1, size1, start2, size2);
        if (size1 <= 0)
            return false; // full
        buffer[(size_t)start1] = ev;
        fifo.finishedWrite(size1);
        return true;
    }

    int pop(TaggedMidi* out, int maxToRead)
    {
        int start1, size1, start2, size2;
        fifo.prepareToRead(maxToRead, start1, size1, start2, size2);
        int read = 0;
        for (int i = 0; i < size1; ++i)
            out[read++] = buffer[(size_t)start1 + (size_t)i];
        for (int i = 0; i < size2; ++i)
            out[read++] = buffer[(size_t)start2 + (size_t)i];
        fifo.finishedRead(read);
        return read;
    }

    [[nodiscard]] bool empty() const noexcept { return fifo.getNumReady() == 0; }
    [[nodiscard]] int size() const noexcept { return fifo.getNumReady(); }

private:
    juce::AbstractFifo fifo;
    std::vector<TaggedMidi> buffer;
};

} // namespace mtcrouter
