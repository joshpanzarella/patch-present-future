#include "SynthProfile.h"
#include "BundleManager.h"
#include "DefinitionBackedProfile.h"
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
    builtInProfiles.push_back(std::make_unique<JX3PProfile>());
    builtInProfiles.push_back(std::make_unique<DX7Profile>());
    builtInProfiles.push_back(std::make_unique<CZ101Profile>());
    builtInProfiles.push_back(std::make_unique<Prophet10Profile>());
    loadExternalDefinitions();
}

SynthProfile* SynthProfileRegistry::getProfile(const juce::String& name) const
{
    for (const auto& p : builtInProfiles)
        if (p->getName() == name) return p.get();
    for (const auto& p : externalProfiles)
        if (p->getName() == name) return p.get();
    return nullptr;
}

SynthProfile* SynthProfileRegistry::getProfileByDefinitionId(const juce::String& definitionId) const
{
    for (const auto& p : builtInProfiles)
        if (p->getDefinitionId() == definitionId) return p.get();
    for (const auto& p : externalProfiles)
        if (p->getDefinitionId() == definitionId) return p.get();
    return nullptr;
}

juce::StringArray SynthProfileRegistry::getProfileNames() const
{
    juce::StringArray names;
    for (const auto& p : builtInProfiles)
        names.add(p->getName());
    for (const auto& p : externalProfiles)
        names.add(p->getName());
    return names;
}

void SynthProfileRegistry::loadExternalDefinitions()
{
    externalProfiles.clear();

    BundleManager bundleManager;
    const auto definitions = bundleManager.loadAllDefinitions();
    for (const auto& definition : definitions)
    {
        const auto duplicateBuiltIn = std::any_of(
            builtInProfiles.begin(), builtInProfiles.end(),
            [&definition](const auto& profile) { return profile->getDefinitionId() == definition.id; });

        if (!duplicateBuiltIn)
            externalProfiles.push_back(std::make_unique<DefinitionBackedProfile>(definition));
    }
}

void SynthProfileRegistry::reloadExternalDefinitions()
{
    loadExternalDefinitions();
}
