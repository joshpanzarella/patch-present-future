#include "BundleManager.h"
#include "AppIdentity.h"
#include "FileUtils.h"

namespace
{
juce::String makeTimestamp()
{
    return juce::Time::getCurrentTime().formatted("%Y-%m-%dT%H:%M:%S");
}

juce::var stringVarMapToVar(const std::map<juce::String, juce::var>& map)
{
    auto* obj = new juce::DynamicObject();
    for (const auto& [key, value] : map)
        obj->setProperty(key, value);
    return juce::var(obj);
}

std::map<juce::String, juce::var> parseStringVarMap(const juce::var& value)
{
    std::map<juce::String, juce::var> result;
    if (auto* obj = value.getDynamicObject())
        for (const auto& kv : obj->getProperties())
            result[kv.name.toString()] = kv.value;
    return result;
}

juce::var stringArrayToVar(const juce::StringArray& values)
{
    juce::Array<juce::var> array;
    for (const auto& value : values)
        array.add(value);
    return juce::var(array);
}

juce::StringArray parseStringArray(const juce::var& value)
{
    juce::StringArray result;
    if (auto* array = value.getArray())
        for (const auto& item : *array)
            result.add(item.toString());
    return result;
}

juce::var toVar(const BundleCapabilities& capabilities)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("parameterImport", capabilities.parameterImport);
    obj->setProperty("parameterExport", capabilities.parameterExport);
    obj->setProperty("opaqueStateImport", capabilities.opaqueStateImport);
    obj->setProperty("opaqueStateExport", capabilities.opaqueStateExport);
    obj->setProperty("midiLearn", capabilities.midiLearn);
    return juce::var(obj);
}

BundleCapabilities parseCapabilities(const juce::var& value)
{
    BundleCapabilities result;
    if (auto* obj = value.getDynamicObject())
    {
        result.parameterImport = static_cast<bool>(obj->getProperty("parameterImport"));
        result.parameterExport = static_cast<bool>(obj->getProperty("parameterExport"));
        result.opaqueStateImport = static_cast<bool>(obj->getProperty("opaqueStateImport"));
        result.opaqueStateExport = static_cast<bool>(obj->getProperty("opaqueStateExport"));
        result.midiLearn = static_cast<bool>(obj->getProperty("midiLearn"));
    }
    return result;
}

juce::var toVar(const BundleDeviceIdentity& device)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("type", device.type);
    obj->setProperty("definitionId", device.definitionId);
    obj->setProperty("displayName", device.displayName);
    obj->setProperty("manufacturer", device.manufacturer);
    obj->setProperty("pluginFormat", device.pluginFormat);
    obj->setProperty("pluginId", device.pluginId);
    obj->setProperty("pluginVersion", device.pluginVersion);
    return juce::var(obj);
}

BundleDeviceIdentity parseDeviceIdentity(const juce::var& value)
{
    BundleDeviceIdentity result;
    if (auto* obj = value.getDynamicObject())
    {
        result.type = obj->getProperty("type").toString();
        result.definitionId = obj->getProperty("definitionId").toString();
        result.displayName = obj->getProperty("displayName").toString();
        result.manufacturer = obj->getProperty("manufacturer").toString();
        result.pluginFormat = obj->getProperty("pluginFormat").toString();
        result.pluginId = obj->getProperty("pluginId").toString();
        result.pluginVersion = obj->getProperty("pluginVersion").toString();
    }
    return result;
}

juce::var toVar(const BundleParameterState& state)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("encoding", state.encoding);
    obj->setProperty("values", stringVarMapToVar(state.values));
    if (state.midiMappings.has_value())
        obj->setProperty("midiMappings", stringVarMapToVar(*state.midiMappings));
    return juce::var(obj);
}

std::optional<BundleParameterState> parseParameterState(const juce::var& value)
{
    auto* obj = value.getDynamicObject();
    if (obj == nullptr)
        return std::nullopt;

    BundleParameterState state;
    state.encoding = obj->getProperty("encoding").toString();
    state.values = parseStringVarMap(obj->getProperty("values"));
    if (obj->hasProperty("midiMappings"))
        state.midiMappings = parseStringVarMap(obj->getProperty("midiMappings"));
    return state;
}

juce::var toVar(const BundleOpaqueState& state)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("encoding", state.encoding);
    obj->setProperty("data", state.data);
    return juce::var(obj);
}

std::optional<BundleOpaqueState> parseOpaqueState(const juce::var& value)
{
    auto* obj = value.getDynamicObject();
    if (obj == nullptr)
        return std::nullopt;

    BundleOpaqueState state;
    state.encoding = obj->getProperty("encoding").toString();
    state.data = obj->getProperty("data").toString();
    return state;
}

juce::var toVar(const BundleEntryMetadata& metadata)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("tags", stringArrayToVar(metadata.tags));
    obj->setProperty("notes", metadata.notes);
    obj->setProperty("source", metadata.source);
    obj->setProperty("favorite", metadata.favorite);
    return juce::var(obj);
}

BundleEntryMetadata parseMetadata(const juce::var& value)
{
    BundleEntryMetadata result;
    if (auto* obj = value.getDynamicObject())
    {
        result.tags = parseStringArray(obj->getProperty("tags"));
        result.notes = obj->getProperty("notes").toString();
        result.source = obj->getProperty("source").toString();
        result.favorite = static_cast<bool>(obj->getProperty("favorite"));
    }
    return result;
}

juce::var toVar(const BundlePresetState& preset)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("name", preset.name);
    obj->setProperty("folder", preset.folder);
    if (preset.parameterState.has_value())
        obj->setProperty("parameterState", toVar(*preset.parameterState));
    if (preset.opaqueState.has_value())
        obj->setProperty("opaqueState", toVar(*preset.opaqueState));
    return juce::var(obj);
}

BundlePresetState parsePresetState(const juce::var& value)
{
    BundlePresetState result;
    if (auto* obj = value.getDynamicObject())
    {
        result.name = obj->getProperty("name").toString();
        result.folder = obj->getProperty("folder").toString();
        result.parameterState = parseParameterState(obj->getProperty("parameterState"));
        result.opaqueState = parseOpaqueState(obj->getProperty("opaqueState"));
    }
    return result;
}

juce::var toVar(const BundleEntry& entry)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("id", entry.id);
    obj->setProperty("device", toVar(entry.device));
    obj->setProperty("preset", toVar(entry.preset));
    obj->setProperty("metadata", toVar(entry.metadata));
    return juce::var(obj);
}

BundleEntry parseEntry(const juce::var& value)
{
    BundleEntry result;
    if (auto* obj = value.getDynamicObject())
    {
        result.id = obj->getProperty("id").toString();
        result.device = parseDeviceIdentity(obj->getProperty("device"));
        result.preset = parsePresetState(obj->getProperty("preset"));
        result.metadata = parseMetadata(obj->getProperty("metadata"));
    }
    return result;
}

juce::var toVar(const BundlePageDefinition& page)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("name", page.name);
    obj->setProperty("sections", stringArrayToVar(page.sections));
    return juce::var(obj);
}

BundlePageDefinition parsePageDefinition(const juce::var& value)
{
    BundlePageDefinition result;
    if (auto* obj = value.getDynamicObject())
    {
        result.name = obj->getProperty("name").toString();
        result.sections = parseStringArray(obj->getProperty("sections"));
    }
    return result;
}

juce::var toVar(const BundleParameterDefinition& parameter)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("id", parameter.id);
    obj->setProperty("name", parameter.name);
    obj->setProperty("section", parameter.section);
    obj->setProperty("type", parameter.type);
    obj->setProperty("storageType", parameter.storageType);
    obj->setProperty("min", parameter.minValue);
    obj->setProperty("max", parameter.maxValue);
    obj->setProperty("default", parameter.defaultValue);
    obj->setProperty("labels", stringArrayToVar(parameter.labels));
    if (parameter.displayKind.isNotEmpty())
    {
        auto* displayObj = new juce::DynamicObject();
        displayObj->setProperty("kind", parameter.displayKind);
        obj->setProperty("display", juce::var(displayObj));
    }
    return juce::var(obj);
}

BundleParameterDefinition parseParameterDefinition(const juce::var& value)
{
    BundleParameterDefinition result;
    if (auto* obj = value.getDynamicObject())
    {
        result.id = obj->getProperty("id").toString();
        result.name = obj->getProperty("name").toString();
        result.section = obj->getProperty("section").toString();
        result.type = obj->getProperty("type").toString();
        result.storageType = obj->getProperty("storageType").toString();
        result.minValue = static_cast<int>(obj->getProperty("min"));
        result.maxValue = static_cast<int>(obj->getProperty("max"));
        result.defaultValue = static_cast<int>(obj->getProperty("default"));
        result.labels = parseStringArray(obj->getProperty("labels"));
        if (auto* displayObj = obj->getProperty("display").getDynamicObject())
            result.displayKind = displayObj->getProperty("kind").toString();
    }
    return result;
}

juce::var toVar(const InstrumentDefinitionSnapshot& definition)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("schema", definition.schema);
    obj->setProperty("definitionVersion", definition.definitionVersion);
    obj->setProperty("id", definition.id);
    obj->setProperty("displayName", definition.displayName);
    obj->setProperty("manufacturer", definition.manufacturer);
    obj->setProperty("kind", definition.kind);
    obj->setProperty("capabilities", toVar(definition.capabilities));

    juce::Array<juce::var> pageArray;
    for (const auto& page : definition.pages)
        pageArray.add(toVar(page));
    auto* uiObj = new juce::DynamicObject();
    uiObj->setProperty("pages", juce::var(pageArray));
    obj->setProperty("ui", juce::var(uiObj));

    juce::Array<juce::var> parameterArray;
    for (const auto& parameter : definition.parameters)
        parameterArray.add(toVar(parameter));
    obj->setProperty("parameters", juce::var(parameterArray));
    return juce::var(obj);
}

InstrumentDefinitionSnapshot parseDefinition(const juce::var& value)
{
    InstrumentDefinitionSnapshot result;
    if (auto* obj = value.getDynamicObject())
    {
        result.schema = obj->getProperty("schema").toString();
        result.definitionVersion = static_cast<int>(obj->getProperty("definitionVersion"));
        result.id = obj->getProperty("id").toString();
        result.displayName = obj->getProperty("displayName").toString();
        result.manufacturer = obj->getProperty("manufacturer").toString();
        result.kind = obj->getProperty("kind").toString();
        result.capabilities = parseCapabilities(obj->getProperty("capabilities"));

        if (auto* uiObj = obj->getProperty("ui").getDynamicObject())
            if (auto* pages = uiObj->getProperty("pages").getArray())
                for (const auto& page : *pages)
                    result.pages.push_back(parsePageDefinition(page));

        if (auto* parameters = obj->getProperty("parameters").getArray())
            for (const auto& parameter : *parameters)
                result.parameters.push_back(parseParameterDefinition(parameter));
    }
    return result;
}

juce::var toVar(const ManifestBundle& bundle)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("schema", bundle.schema);
    obj->setProperty("manifestVersion", bundle.manifestVersion);
    obj->setProperty("name", bundle.name);
    obj->setProperty("createdAt", bundle.createdAt);
    obj->setProperty("updatedAt", bundle.updatedAt);
    obj->setProperty("author", bundle.author);

    juce::Array<juce::var> entries;
    for (const auto& entry : bundle.entries)
        entries.add(toVar(entry));
    obj->setProperty("entries", juce::var(entries));

    juce::Array<juce::var> definitions;
    for (const auto& definition : bundle.definitions)
        definitions.add(toVar(definition));
    obj->setProperty("definitions", juce::var(definitions));
    return juce::var(obj);
}

std::optional<ManifestBundle> parseBundle(const juce::var& value)
{
    auto* obj = value.getDynamicObject();
    if (obj == nullptr)
        return std::nullopt;

    ManifestBundle bundle;
    bundle.schema = obj->getProperty("schema").toString();
    bundle.manifestVersion = static_cast<int>(obj->getProperty("manifestVersion"));
    bundle.name = obj->getProperty("name").toString();
    bundle.createdAt = obj->getProperty("createdAt").toString();
    bundle.updatedAt = obj->getProperty("updatedAt").toString();
    bundle.author = obj->getProperty("author").toString();

    if (auto* entries = obj->getProperty("entries").getArray())
        for (const auto& entry : *entries)
            bundle.entries.push_back(parseEntry(entry));

    if (auto* definitions = obj->getProperty("definitions").getArray())
        for (const auto& definition : *definitions)
            bundle.definitions.push_back(parseDefinition(definition));

    return bundle;
}

InstrumentDefinitionSnapshot buildDefinitionSnapshot(const SynthProfile& profile)
{
    InstrumentDefinitionSnapshot definition;
    definition.id = profile.getDefinitionId();
    definition.displayName = profile.getName();
    definition.manufacturer = profile.getManufacturer();
    definition.kind = profile.hasTransportAdapter() ? "hardware" : "definition";
    definition.capabilities.parameterImport = true;
    definition.capabilities.parameterExport = true;
    definition.capabilities.midiLearn = true;

    for (const auto& page : profile.getPages())
    {
        BundlePageDefinition snapshot;
        snapshot.name = page.name;
        for (const auto& section : page.sections)
            snapshot.sections.add(section);
        definition.pages.push_back(std::move(snapshot));
    }

    for (const auto& parameter : profile.getParameters())
    {
        BundleParameterDefinition snapshot;
        snapshot.id = juce::String(parameter.id);
        snapshot.name = parameter.name;
        snapshot.section = parameter.section;
        snapshot.type = parameter.valueLabels.isEmpty() ? "continuous" : "discrete";
        snapshot.storageType = "int";
        snapshot.minValue = parameter.minValue;
        snapshot.maxValue = parameter.maxValue;
        snapshot.defaultValue = parameter.defaultValue;
        snapshot.labels = parameter.valueLabels;
        snapshot.displayKind = parameter.displayText ? "runtime-formatted" : (parameter.valueLabels.isEmpty() ? "numeric" : "label");
        definition.parameters.push_back(std::move(snapshot));
    }

    return definition;
}
}

BundleManager::BundleManager()
{
    AppIdentity::migrateLegacySubdirectoryIfNeeded("Bundles");
    AppIdentity::migrateLegacySubdirectoryIfNeeded("Definitions");
    getBundlesDirectory().createDirectory();
    getDefinitionsDirectory().createDirectory();
}

juce::File BundleManager::getBundlesDirectory() const
{
    return AppIdentity::getAppDataRoot().getChildFile("Bundles");
}

juce::File BundleManager::getBundleFile(const juce::String& name) const
{
    return getBundlesDirectory().getChildFile(sanitizeFilename(name) + ".pbundle.json");
}

juce::File BundleManager::getDefinitionsDirectory() const
{
    return AppIdentity::getAppDataRoot().getChildFile("Definitions");
}

juce::File BundleManager::getDefinitionFile(const juce::String& id) const
{
    return getDefinitionsDirectory().getChildFile(sanitizeFilename(id) + ".pdef.json");
}

bool BundleManager::saveBundle(const ManifestBundle& bundle)
{
    auto file = getBundleFile(bundle.name);
    file.getParentDirectory().createDirectory();
    return file.replaceWithText(juce::JSON::toString(toVar(bundle), true));
}

std::optional<ManifestBundle> BundleManager::loadBundle(const juce::String& name) const
{
    return loadBundleFile(getBundleFile(name));
}

std::optional<ManifestBundle> BundleManager::loadBundleFile(const juce::File& file) const
{
    if (!file.existsAsFile())
        return std::nullopt;
    return parseBundle(juce::JSON::parse(file.loadFileAsString()));
}

bool BundleManager::saveDefinition(const InstrumentDefinitionSnapshot& definition) const
{
    if (definition.id.isEmpty())
        return false;

    auto file = getDefinitionFile(definition.id);
    file.getParentDirectory().createDirectory();
    return file.replaceWithText(juce::JSON::toString(toVar(definition), true));
}

std::optional<InstrumentDefinitionSnapshot> BundleManager::loadDefinition(const juce::String& id) const
{
    return loadDefinitionFile(getDefinitionFile(id));
}

std::optional<InstrumentDefinitionSnapshot> BundleManager::loadDefinitionFile(const juce::File& file) const
{
    if (!file.existsAsFile())
        return std::nullopt;

    auto parsed = juce::JSON::parse(file.loadFileAsString());
    if (!parsed.isObject())
        return std::nullopt;

    auto definition = parseDefinition(parsed);
    if (definition.schema != "patch-present/instrument-definition-v1")
        return std::nullopt;

    if (definition.id.isEmpty())
        definition.id = makeStableDefinitionId(definition.manufacturer, definition.displayName);

    if (definition.displayName.isEmpty() || definition.parameters.empty())
        return std::nullopt;

    return definition;
}

std::vector<InstrumentDefinitionSnapshot> BundleManager::loadAllDefinitions() const
{
    std::vector<InstrumentDefinitionSnapshot> definitions;
    auto files = getDefinitionsDirectory().findChildFiles(juce::File::findFiles, false, "*.pdef.json");
    files.sort();
    for (const auto& file : files)
        if (auto definition = loadDefinitionFile(file))
            definitions.push_back(std::move(*definition));
    return definitions;
}

juce::StringArray BundleManager::getAllBundleNames() const
{
    juce::StringArray names;
    auto files = getBundlesDirectory().findChildFiles(juce::File::findFiles, false, "*.pbundle.json");
    files.sort();
    for (const auto& file : files)
        names.add(file.getFileNameWithoutExtension().upToLastOccurrenceOf(".pbundle", false, false));
    return names;
}

InstrumentDefinitionSnapshot BundleManager::buildDefinitionSnapshot(const SynthProfile& profile) const
{
    return ::buildDefinitionSnapshot(profile);
}

ManifestBundle BundleManager::buildSynthPresetBundle(const juce::String& bundleName,
                                                     const juce::String& author,
                                                     const std::vector<Preset>& presets,
                                                     const SynthProfile& profile) const
{
    ManifestBundle bundle;
    bundle.name = bundleName;
    bundle.author = author;
    bundle.createdAt = makeTimestamp();
    bundle.updatedAt = bundle.createdAt;
    bundle.definitions.push_back(buildDefinitionSnapshot(profile));

    const auto definitionId = profile.getDefinitionId();
    for (const auto& preset : presets)
    {
        BundleEntry entry;
        entry.id = juce::Uuid().toString();
        entry.device.type = "hardware";
        entry.device.definitionId = definitionId;
        entry.device.displayName = profile.getName();
        entry.device.manufacturer = profile.getManufacturer();
        entry.preset.name = preset.name;
        entry.preset.folder = preset.folder;

        BundleParameterState state;
        for (const auto& [id, value] : preset.parameters)
            state.values[profile.encodeParameterId(id)] = value;
        if (preset.midiMappings.has_value())
        {
            std::map<juce::String, juce::var> mappings;
            for (const auto& [paramId, cc] : *preset.midiMappings)
                mappings[profile.encodeParameterId(paramId)] = cc;
            state.midiMappings = std::move(mappings);
        }
        entry.preset.parameterState = std::move(state);
        bundle.entries.push_back(std::move(entry));
    }

    return bundle;
}

bool BundleManager::exportSynthPresetBundle(const juce::String& bundleName,
                                            const juce::String& author,
                                            const std::vector<Preset>& presets,
                                            const SynthProfile& profile)
{
    return saveBundle(buildSynthPresetBundle(bundleName, author, presets, profile));
}

bool BundleManager::exportProfileDefinition(const SynthProfile& profile) const
{
    return saveDefinition(buildDefinitionSnapshot(profile));
}

bool BundleManager::installDefinitionFile(const juce::File& file) const
{
    auto definition = loadDefinitionFile(file);
    if (!definition.has_value())
        return false;
    return saveDefinition(*definition);
}

int BundleManager::importBundleAsPresets(const ManifestBundle& bundle,
                                         PresetManager& presetManager) const
{
    int imported = 0;

    for (const auto& entry : bundle.entries)
    {
        if (entry.device.type != "hardware" || !entry.preset.parameterState.has_value())
            continue;

        Preset preset;
        preset.name = entry.preset.name;
        preset.folder = entry.preset.folder;
        preset.synthName = entry.device.displayName.isNotEmpty()
            ? entry.device.displayName
            : entry.device.definitionId;

        auto* profile = SynthProfileRegistry::getInstance().getProfileByDefinitionId(entry.device.definitionId);
        if (profile == nullptr && preset.synthName.isNotEmpty())
            profile = SynthProfileRegistry::getInstance().getProfile(preset.synthName);

        bool compatible = true;
        for (const auto& [paramId, value] : entry.preset.parameterState->values)
        {
            if (!value.isInt() && !value.isInt64() && !value.isDouble() && !value.isBool())
            {
                compatible = false;
                break;
            }
            const auto decodedParamId = profile != nullptr ? profile->decodeParameterId(paramId)
                                                           : decodeNumericParameterId(paramId);
            if (!decodedParamId.has_value())
            {
                compatible = false;
                break;
            }
            preset.parameters[*decodedParamId] = static_cast<int>(value);
        }

        if (!compatible)
            continue;

        if (entry.preset.parameterState->midiMappings.has_value())
        {
            std::map<int, int> mappings;
            for (const auto& [paramId, cc] : *entry.preset.parameterState->midiMappings)
            {
                if (!cc.isInt() && !cc.isInt64() && !cc.isDouble() && !cc.isBool())
                {
                    compatible = false;
                    break;
                }
                const auto decodedParamId = profile != nullptr ? profile->decodeParameterId(paramId)
                                                               : decodeNumericParameterId(paramId);
                if (!decodedParamId.has_value())
                {
                    compatible = false;
                    break;
                }
                mappings[*decodedParamId] = static_cast<int>(cc);
            }

            if (!compatible)
                continue;

            preset.midiMappings = std::move(mappings);
        }

        if (presetManager.savePreset(preset))
            ++imported;
    }

    return imported;
}
