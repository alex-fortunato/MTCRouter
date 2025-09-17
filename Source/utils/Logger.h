#pragma once

#include <juce_core/juce_core.h>

namespace mtcrouter {

struct LogEvent
{
    juce::String text;
    double timeMs {};
};

class Logger
{
public:
    explicit Logger(size_t capacity = 200)
        : max(capacity) {}

    void push(juce::String text)
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const juce::ScopedLock sl(lock);
        if (events.size() >= max)
            events.remove(0);
        events.add(LogEvent{ std::move(text), now });
    }

    juce::Array<LogEvent> snapshot() const
    {
        const juce::ScopedLock sl(lock);
        return events; // copy
    }

private:
    size_t max;
    mutable juce::CriticalSection lock;
    juce::Array<LogEvent> events;
};

} // namespace mtcrouter

