#include "Config.h"

namespace mtcrouter {

static constexpr const char* kSection = "settings";

Config::Config(juce::ApplicationProperties& props)
    : properties(props)
{
}

void Config::load()
{
    auto* pf = properties.getUserSettings();
    if (!pf) return;

    settings.guardWindowMs = pf->getIntValue("guardWindowMs", settings.guardWindowMs.load());
    settings.preRollMs = pf->getIntValue("preRollMs", settings.preRollMs.load());
    settings.maxQFForwardHz = pf->getIntValue("maxQFForwardHz", settings.maxQFForwardHz.load());
    settings.fpsPolicy = pf->getIntValue("fpsPolicy", settings.fpsPolicy.load());
}

void Config::save()
{
    auto* pf = properties.getUserSettings();
    if (!pf) return;

    pf->setValue("guardWindowMs", (int) settings.guardWindowMs.load());
    pf->setValue("preRollMs", (int) settings.preRollMs.load());
    pf->setValue("maxQFForwardHz", (int) settings.maxQFForwardHz.load());
    pf->setValue("fpsPolicy", (int) settings.fpsPolicy.load());

    pf->saveIfNeeded();
}

} // namespace mtcrouter

