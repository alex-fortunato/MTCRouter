#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

namespace mtcrouter {

struct Settings
{
    std::atomic<int> guardWindowMs { 800 };
    std::atomic<int> preRollMs { 1000 };
    std::atomic<int> maxQFForwardHz { 120 };

    // FPS override control when mismatch occurs.
    // -1 = auto; 0=Use Cubase; 1=Use Ableton; 24,25,29,30 explicit
    std::atomic<int> fpsPolicy { -1 };
};

class Config
{
public:
    explicit Config(juce::ApplicationProperties& props);

    Settings& get() noexcept { return settings; }
    const Settings& get() const noexcept { return settings; }

    void load();
    void save();

private:
    juce::ApplicationProperties& properties;
    Settings settings;
};

} // namespace mtcrouter
