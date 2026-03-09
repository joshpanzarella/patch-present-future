#include "SynthProfile.h"
#include "Synths/JX3P.h"
#include "Synths/DX7.h"
#include "Synths/CZ101.h"
#include "Synths/Prophet10.h"

SynthProfileRegistry& SynthProfileRegistry::getInstance()
{
    static SynthProfileRegistry instance;
    return instance;
}

SynthProfileRegistry::SynthProfileRegistry()
{
    profiles.push_back(std::make_unique<JX3PProfile>());
    profiles.push_back(std::make_unique<DX7Profile>());
    profiles.push_back(std::make_unique<CZ101Profile>());
    profiles.push_back(std::make_unique<Prophet10Profile>());
}

SynthProfile* SynthProfileRegistry::getProfile(const juce::String& name) const
{
    for (const auto& p : profiles)
        if (p->getName() == name) return p.get();
    return nullptr;
}

juce::StringArray SynthProfileRegistry::getProfileNames() const
{
    juce::StringArray names;
    for (const auto& p : profiles)
        names.add(p->getName());
    return names;
}
