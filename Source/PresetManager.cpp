#include "PresetManager.h"
#include "AppIdentity.h"
#include "FileUtils.h"

PresetManager::PresetManager()
{
    migrateLegacyPresetsIfNeeded();
    getPresetsDirectory().createDirectory();
}

juce::File PresetManager::getPresetsDirectory() const
{
    return AppIdentity::getAppDataRoot().getChildFile("Presets");
}

juce::File PresetManager::getLegacyPresetsDirectory() const
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
               .getChildFile("patch base")
               .getChildFile("Presets");
}

juce::File PresetManager::getPresetFile(const juce::String& synthName,
                                        const juce::String& folder,
                                        const juce::String& name) const
{
    auto dir = getPresetsDirectory().getChildFile(sanitizeFilename(synthName));
    if (folder.isNotEmpty())
        dir = dir.getChildFile(sanitizeFilename(folder));
    return dir.getChildFile(sanitizeFilename(name) + ".json");
}

void PresetManager::migrateLegacyPresetsIfNeeded() const
{
    AppIdentity::migrateLegacySubdirectoryIfNeeded("Presets");
}

// ----------------------------------------------------------------------------
bool PresetManager::savePreset(const Preset& preset)
{
    auto file = getPresetFile(preset.synthName, preset.folder, preset.name);
    file.getParentDirectory().createDirectory();

    auto* root = new juce::DynamicObject();
    root->setProperty("name",  preset.name);
    root->setProperty("synth", preset.synthName);

    auto* paramsObj = new juce::DynamicObject();
    for (const auto& [id, value] : preset.parameters)
        paramsObj->setProperty(juce::String(id), value);
    root->setProperty("parameters", juce::var(paramsObj));

    if (preset.midiMappings.has_value())
    {
        auto* mappingsObj = new juce::DynamicObject();
        for (const auto& [paramId, cc] : *preset.midiMappings)
            mappingsObj->setProperty(juce::String(paramId), cc);
        root->setProperty("midiMappings", juce::var(mappingsObj));
    }

    return file.replaceWithText(juce::JSON::toString(juce::var(root)));
}

bool PresetManager::deletePreset(const juce::String& name,
                                 const juce::String& synthName,
                                 const juce::String& folder)
{
    return getPresetFile(synthName, folder, name).deleteFile();
}

// ----------------------------------------------------------------------------
static std::optional<Preset> parsePresetFile(const juce::File& file)
{
    auto parsed = juce::JSON::parse(file.loadFileAsString());
    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr) return std::nullopt;

    Preset p;
    p.name      = obj->getProperty("name").toString();
    p.synthName = obj->getProperty("synth").toString();

    if (auto* params = obj->getProperty("parameters").getDynamicObject())
        for (const auto& kv : params->getProperties())
            p.parameters[kv.name.toString().getIntValue()] = static_cast<int>(kv.value);

    if (auto midiMappingsVar = obj->getProperty("midiMappings"); midiMappingsVar.isObject())
    {
        std::map<int,int> mappings;
        if (auto* mappingsObj = midiMappingsVar.getDynamicObject())
        {
            for (const auto& kv : mappingsObj->getProperties())
                mappings[kv.name.toString().getIntValue()] = static_cast<int>(kv.value);
        }
        p.midiMappings = std::move(mappings);
    }

    return p;
}

std::vector<Preset> PresetManager::getPresetsForSynth(const juce::String& synthName) const
{
    std::vector<Preset> results;

    auto synthDir = getPresetsDirectory().getChildFile(sanitizeFilename(synthName));

    // Root-level presets (no folder)
    auto rootFiles = synthDir.findChildFiles(juce::File::findFiles, false, "*.json");
    rootFiles.sort();
    for (auto& f : rootFiles)
        if (auto preset = parsePresetFile(f))
            results.push_back(std::move(*preset));  // folder field stays empty

    // Subfolder presets
    auto subDirs = synthDir.findChildFiles(juce::File::findDirectories, false);
    subDirs.sort();
    for (auto& d : subDirs)
    {
        auto subFiles = d.findChildFiles(juce::File::findFiles, false, "*.json");
        subFiles.sort();
        for (auto& f : subFiles)
            if (auto preset = parsePresetFile(f))
            {
                preset->folder = d.getFileName();
                results.push_back(std::move(*preset));
            }
    }

    return results;
}

juce::StringArray PresetManager::getFoldersForSynth(const juce::String& synthName) const
{
    juce::StringArray names;
    auto synthDir = getPresetsDirectory().getChildFile(sanitizeFilename(synthName));
    auto subDirs = synthDir.findChildFiles(juce::File::findDirectories, false);
    subDirs.sort();
    for (auto& d : subDirs)
        names.add(d.getFileName());
    return names;
}

std::optional<Preset> PresetManager::loadPreset(const juce::String& name,
                                                 const juce::String& synthName,
                                                 const juce::String& folder) const
{
    auto file = getPresetFile(synthName, folder, name);
    if (!file.existsAsFile()) return std::nullopt;
    return parsePresetFile(file);
}

juce::StringArray PresetManager::getAllSynthNames() const
{
    juce::StringArray names;
    auto dirs = getPresetsDirectory().findChildFiles(juce::File::findDirectories, false);
    dirs.sort();
    for (auto& d : dirs)
        names.add(d.getFileName());
    return names;
}

void PresetManager::ensureSynthFolder(const juce::String& synthName)
{
    getPresetsDirectory().getChildFile(sanitizeFilename(synthName)).createDirectory();
}

void PresetManager::createFolder(const juce::String& synthName,
                                 const juce::String& folderName)
{
    getPresetsDirectory()
        .getChildFile(sanitizeFilename(synthName))
        .getChildFile(sanitizeFilename(folderName))
        .createDirectory();
}

bool PresetManager::deleteFolder(const juce::String& synthName,
                                 const juce::String& folderName)
{
    return getPresetsDirectory()
        .getChildFile(sanitizeFilename(synthName))
        .getChildFile(sanitizeFilename(folderName))
        .deleteRecursively();
}

bool PresetManager::movePreset(const juce::String& name, const juce::String& synthName,
                                const juce::String& fromFolder, const juce::String& toFolder)
{
    auto src = getPresetFile(synthName, fromFolder, name);
    auto dst = getPresetFile(synthName, toFolder,   name);
    dst.getParentDirectory().createDirectory();
    return src.moveFileTo(dst);
}
