#include "DefinitionBackedProfile.h"
#include <set>

namespace
{
int makeInternalParamId(const juce::String& externalId, std::set<int>& used)
{
    auto candidate = static_cast<int>(externalId.hashCode64() & 0x7fffffff);
    if (candidate == 0)
        candidate = 1;

    while (used.count(candidate) != 0)
        candidate = (candidate == 0x7fffffff) ? 1 : (candidate + 1);

    used.insert(candidate);
    return candidate;
}

std::function<juce::String(int)> makeDisplayFormatter(const BundleParameterDefinition& parameter)
{
    const auto kind = parameter.displayKind.trim().toLowerCase();

    if (kind == "approx-frequency-hz")
    {
        return [maxValue = juce::jmax(1, parameter.maxValue)](int value)
        {
            const double norm = juce::jlimit(0.0, 1.0, (double) value / maxValue);
            const double hz = 20.0 * std::pow(1000.0, norm);
            if (hz >= 1000.0)
                return "~" + juce::String(hz / 1000.0, hz >= 10000.0 ? 0 : 1) + "k";
            return "~" + juce::String((int) std::round(hz)) + "hz";
        };
    }

    if (kind == "signed-cents")
    {
        return [center = (parameter.minValue + parameter.maxValue) / 2](int value)
        {
            const int cents = value - center;
            return juce::String(cents > 0 ? "+" : "") + juce::String(cents) + "c";
        };
    }

    if (kind == "signed-semitones")
    {
        return [center = (parameter.minValue + parameter.maxValue) / 2](int value)
        {
            const int semis = value - center;
            return juce::String(semis > 0 ? "+" : "") + juce::String(semis) + " st";
        };
    }

    if (kind == "note-name")
    {
        return [](int value)
        {
            static const char* noteNames[] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
            const int midi = juce::jlimit(0, 127, value);
            return juce::String(noteNames[midi % 12]) + juce::String((midi / 12) - 1);
        };
    }

    if (kind == "percent")
    {
        return [minValue = parameter.minValue, maxValue = juce::jmax(parameter.minValue + 1, parameter.maxValue)](int value)
        {
            const double pct = juce::jmap((double) value, (double) minValue, (double) maxValue, 0.0, 100.0);
            return juce::String((int) std::round(pct)) + "%";
        };
    }

    return {};
}
}

DefinitionBackedProfile::DefinitionBackedProfile(InstrumentDefinitionSnapshot definitionSnapshot)
    : definition(std::move(definitionSnapshot))
{
    std::set<int> usedParamIds;
    std::set<juce::String> seenSections;

    for (const auto& parameter : definition.parameters)
    {
        ParameterDef def {
            makeInternalParamId(parameter.id, usedParamIds),
            parameter.name,
            parameter.section,
            parameter.minValue,
            parameter.maxValue,
            parameter.defaultValue,
            parameter.labels,
            makeDisplayFormatter(parameter)
        };
        internalToExternalParamIds[def.id] = parameter.id;
        externalToInternalParamIds[parameter.id] = def.id;
        parameters.push_back(std::move(def));

        if (parameter.section.isNotEmpty() && seenSections.insert(parameter.section).second)
            sections.push_back(parameter.section);
    }

    for (const auto& page : definition.pages)
    {
        PageDef pageDef;
        pageDef.name = page.name;
        for (const auto& section : page.sections)
            pageDef.sections.push_back(section);
        pages.push_back(std::move(pageDef));
    }

    if (pages.empty())
    {
        for (const auto& section : sections)
            pages.push_back({ section, { section } });
    }
}

juce::String DefinitionBackedProfile::getName() const
{
    return definition.displayName;
}

juce::String DefinitionBackedProfile::getManufacturer() const
{
    return definition.manufacturer;
}

juce::String DefinitionBackedProfile::getDefinitionId() const
{
    return definition.id;
}

const std::vector<ParameterDef>& DefinitionBackedProfile::getParameters() const
{
    return parameters;
}

std::vector<juce::String> DefinitionBackedProfile::getSections() const
{
    return sections;
}

std::vector<PageDef> DefinitionBackedProfile::getPages() const
{
    return pages;
}

bool DefinitionBackedProfile::hasTransportAdapter() const
{
    return false;
}

bool DefinitionBackedProfile::supportsOfflineEditing() const
{
    return true;
}

juce::String DefinitionBackedProfile::encodeParameterId(int paramId) const
{
    auto it = internalToExternalParamIds.find(paramId);
    return it != internalToExternalParamIds.end() ? it->second : juce::String(paramId);
}

std::optional<int> DefinitionBackedProfile::decodeParameterId(const juce::String& encodedId) const
{
    auto it = externalToInternalParamIds.find(encodedId);
    if (it != externalToInternalParamIds.end())
        return it->second;
    return SynthProfile::decodeParameterId(encodedId);
}

juce::MidiMessage DefinitionBackedProfile::buildParameterChange(int, int, int) const
{
    return {};
}

juce::MidiMessage DefinitionBackedProfile::buildDumpRequest(int) const
{
    return {};
}

std::map<int, int> DefinitionBackedProfile::parseSysEx(const juce::MidiMessage&) const
{
    return {};
}

bool DefinitionBackedProfile::isSysExForThisSynth(const juce::MidiMessage&) const
{
    return false;
}
