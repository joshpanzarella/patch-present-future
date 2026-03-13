#pragma once

#include <JuceHeader.h>

// Replaces characters that are unsafe in file/directory names with underscores.
inline juce::String sanitizeFilename(const juce::String& s)
{
    return s.replaceCharacters("/\\:*?\"<>|", "_________");
}

inline void copyMissingFilesRecursively(const juce::File& source, const juce::File& destination)
{
    if (source.isDirectory())
    {
        destination.createDirectory();
        for (const auto& child : source.findChildFiles(juce::File::findFilesAndDirectories, false))
            copyMissingFilesRecursively(child, destination.getChildFile(child.getFileName()));
        return;
    }

    if (source.existsAsFile() && !destination.existsAsFile())
    {
        destination.getParentDirectory().createDirectory();
        source.copyFileTo(destination);
    }
}
