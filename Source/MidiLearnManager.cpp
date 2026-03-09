#include "MidiLearnManager.h"

// ----------------------------------------------------------------------------
void MidiLearnManager::startLearning()
{
    state     = State::WaitingForCC;
    pendingCC = -1;
}

void MidiLearnManager::stopLearning()
{
    state     = State::Idle;
    pendingCC = -1;
}

bool MidiLearnManager::handleIncomingCC(int ccNumber)
{
    if (state != State::WaitingForCC) return false;
    pendingCC = ccNumber;
    state     = State::WaitingForParam;
    return true;
}

void MidiLearnManager::assignPending(int paramId)
{
    if (pendingCC < 0) return;

    // Remove any old mapping that used this param or this CC.
    clearParam(paramId);
    auto it = ccToParam.find(pendingCC);
    if (it != ccToParam.end())
        paramToCC.erase(it->second);

    ccToParam[pendingCC] = paramId;
    paramToCC[paramId]   = pendingCC;
    pendingCC            = -1;

    // Stay in WaitingForCC so the user can chain-learn more knobs.
    state = State::WaitingForCC;
}

// ----------------------------------------------------------------------------
int MidiLearnManager::getParamForCC(int cc) const
{
    auto it = ccToParam.find(cc);
    return (it != ccToParam.end()) ? it->second : -1;
}

int MidiLearnManager::getCCForParam(int paramId) const
{
    auto it = paramToCC.find(paramId);
    return (it != paramToCC.end()) ? it->second : -1;
}

void MidiLearnManager::clearParam(int paramId)
{
    auto it = paramToCC.find(paramId);
    if (it == paramToCC.end()) return;
    ccToParam.erase(it->second);
    paramToCC.erase(it);
}

void MidiLearnManager::clearAll()
{
    ccToParam.clear();
    paramToCC.clear();
    pendingCC = -1;
}

void MidiLearnManager::setMappings(const std::map<int,int>& mappings)
{
    clearAll();
    for (const auto& [paramId, cc] : mappings)
    {
        paramToCC[paramId] = cc;
        ccToParam[cc] = paramId;
    }
}

// ----------------------------------------------------------------------------
juce::File MidiLearnManager::getFile(const juce::String& synthName) const
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
               .getChildFile("patch present future")
               .getChildFile("MidiLearn")
               .getChildFile(synthName.replaceCharacters("/\\:*?\"<>|", "_________") + ".json");
}

void MidiLearnManager::save(const juce::String& synthName) const
{
    if (synthName.isEmpty()) return;
    auto file = getFile(synthName);
    file.getParentDirectory().createDirectory();

    auto* root     = new juce::DynamicObject();
    auto* mappings = new juce::DynamicObject();
    for (const auto& [paramId, cc] : paramToCC)
        mappings->setProperty(juce::String(paramId), cc);
    root->setProperty("mappings", juce::var(mappings));

    file.replaceWithText(juce::JSON::toString(juce::var(root)));
}

void MidiLearnManager::load(const juce::String& synthName)
{
    clearAll();
    if (synthName.isEmpty()) return;

    auto file = getFile(synthName);
    if (!file.existsAsFile()) return;

    auto parsed = juce::JSON::parse(file.loadFileAsString());
    auto* root  = parsed.getDynamicObject();
    if (root == nullptr) return;

    if (auto* mappings = root->getProperty("mappings").getDynamicObject())
    {
        for (const auto& kv : mappings->getProperties())
        {
            const int paramId  = kv.name.toString().getIntValue();
            const int cc       = static_cast<int>(kv.value);
            paramToCC[paramId] = cc;
            ccToParam[cc]      = paramId;
        }
    }
}
