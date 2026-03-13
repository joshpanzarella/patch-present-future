#pragma once

#include <JuceHeader.h>
#include "FileUtils.h"

namespace AppIdentity
{
inline const juce::String& displayName()
{
    static const juce::String name { "patch->preset->future." };
    return name;
}

inline const juce::String& storageFolderName()
{
    static const juce::String name { "patch-preset-future" };
    return name;
}

inline juce::File getAppDataRoot()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile(storageFolderName());
}

inline juce::StringArray legacyStorageFolderNames()
{
    return { "patch present future", "patch base" };
}

inline void migrateLegacySubdirectoryIfNeeded(const juce::String& childName)
{
    const auto root = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    const auto destination = getAppDataRoot().getChildFile(childName);

    for (const auto& legacyName : legacyStorageFolderNames())
    {
        const auto source = root.getChildFile(legacyName).getChildFile(childName);
        if (source.exists())
            copyMissingFilesRecursively(source, destination);
    }
}
}
