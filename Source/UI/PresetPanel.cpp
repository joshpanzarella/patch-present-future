#include "PresetPanel.h"
#include "PatchBaseLookAndFeel.h"
#include "../SynthProfile.h"

namespace
{
constexpr auto kRootFolderLabel = "General";
}

PresetPanel::PresetPanel(PresetManager& pm, BundleManager& bm)
    : bundleManager(bm)
    , presetManager(pm)
{
    titleLabel.setText("PRESETS", juce::dontSendNotification);
    titleLabel.getProperties().set("preserveCase", true);
    titleLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(13.0f).withStyle("Bold")));
    titleLabel.setColour(juce::Label::textColourId,
                         juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    synthCombo.onChange = [this]() { refreshFolderCombo(); };
    addAndMakeVisible(synthCombo);

    folderCombo.setEditableText(false);
    folderCombo.onChange = [this]() { refreshList(); };
    addAndMakeVisible(folderCombo);

    presetList.setModel(this);
    presetList.setOutlineThickness(1);
    presetList.setColour(juce::ListBox::outlineColourId,
                         juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    addAndMakeVisible(presetList);

    nameLabel.setText("name:", juce::dontSendNotification);
    nameLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(11.0f)));
    nameLabel.setColour(juce::Label::textColourId,
                        juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
    addAndMakeVisible(nameLabel);

    nameEditor.setMultiLine(false);
    nameEditor.setText("-", juce::dontSendNotification);
    nameEditor.setReturnKeyStartsNewLine(false);
    nameEditor.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(11.0f)));
    nameEditor.setIndents(10, 7);
    addAndMakeVisible(nameEditor);

    saveButton.onClick   = [this]() { saveCurrentPreset();   };
    loadButton.onClick   = [this]() { loadSelectedPreset();  };
    deleteButton.onClick = [this]() { deleteSelectedPreset(); };

    addAndMakeVisible(saveButton);
    addAndMakeVisible(loadButton);
    addAndMakeVisible(deleteButton);

    refreshSynthCombo();
}

// ----------------------------------------------------------------------------
void PresetPanel::setSynth(const juce::String& synthName)
{
    currentSynth = synthName;
    if (synthName.isNotEmpty())
        presetManager.ensureSynthFolder(synthName);
    refreshSynthCombo();
}

void PresetPanel::setConnected(bool connected)
{
    saveButton.setEnabled(connected);
}

juce::String PresetPanel::selectedSynth() const
{
    return synthCombo.getText();
}

juce::String PresetPanel::selectedFolder() const
{
    const auto text = folderCombo.getText();
    if (text == kRootFolderLabel || text.isEmpty())
        return {};
    return text;
}

void PresetPanel::refreshSynthCombo()
{
    const juce::String previous = synthCombo.getText();

    synthCombo.onChange = nullptr;
    synthCombo.clear(juce::dontSendNotification);

    auto names = presetManager.getAllSynthNames();

    if (currentSynth.isNotEmpty() && !names.contains(currentSynth))
        names.add(currentSynth);
    names.sort(true);

    for (int i = 0; i < names.size(); ++i)
        synthCombo.addItem(names[i], i + 1);

    const juce::String toSelect = currentSynth.isNotEmpty() ? currentSynth : previous;
    synthCombo.setSelectedItemIndex(juce::jmax(0, names.indexOf(toSelect)),
                                    juce::dontSendNotification);

    synthCombo.onChange = [this]() { refreshFolderCombo(); };
    refreshFolderCombo();
}

void PresetPanel::refreshFolderCombo()
{
    const juce::String previous = folderCombo.getText();

    folderCombo.onChange = nullptr;
    folderCombo.clear(juce::dontSendNotification);

    folderCombo.addItem(kRootFolderLabel, 1);

    auto folders = presetManager.getFoldersForSynth(selectedSynth());
    for (int i = 0; i < folders.size(); ++i)
        folderCombo.addItem(folders[i], i + 2);

    // Restore previous selection if it still exists, otherwise select root.
    if (previous.isNotEmpty() && previous != kRootFolderLabel && folders.contains(previous))
        folderCombo.setText(previous, juce::dontSendNotification);
    else
        folderCombo.setSelectedItemIndex(0, juce::dontSendNotification);

    folderCombo.onChange = [this]() { refreshList(); };
    refreshList();
}

void PresetPanel::refreshList()
{
    allPresets = presetManager.getPresetsForSynth(selectedSynth());

    const auto folder = selectedFolder();
    presets.clear();
    for (const auto& p : allPresets)
    {
        if (p.folder == folder)
            presets.push_back(p);
    }

    presetList.updateContent();
    presetList.repaint();
}

// ----------------------------------------------------------------------------
// ListBoxModel
int PresetPanel::getNumRows()
{
    return static_cast<int>(presets.size());
}

void PresetPanel::paintListBoxItem(int row, juce::Graphics& g,
                                   int width, int height, bool selected)
{
    if (row < 0 || row >= (int)presets.size()) return;

    if (selected)
    {
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT_DIM));
        g.fillRect(0, 0, width, height);
    }

    g.setColour(selected ? juce::Colour(PatchBaseLookAndFeel::COL_TEXT)
                         : juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(12.0f)));

    const auto& preset = presets[static_cast<std::size_t>(row)];
    g.drawText(preset.name.toLowerCase(), 10, 0, width - 12, height, juce::Justification::centredLeft);
}

void PresetPanel::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < (int)presets.size() && onPresetLoaded)
        onPresetLoaded(presets[static_cast<std::size_t>(row)]);
}

void PresetPanel::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
        showContextMenu(row);
}

void PresetPanel::backgroundClicked(const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
        showContextMenu(-1);
}

void PresetPanel::deleteKeyPressed(int /*lastRowSelected*/)
{
    deleteSelectedPreset();
}

void PresetPanel::showContextMenu(int row)
{
    if (selectedSynth().isEmpty()) return;

    const auto currentFolder = selectedFolder();
    const bool hasPreset = (row >= 0 && row < (int)presets.size());

    // Build "Move to" submenu — destinations are all folders except the preset's current one
    juce::StringArray moveDests;
    if (hasPreset)
    {
        const auto& preset = presets[static_cast<std::size_t>(row)];
        if (preset.folder.isNotEmpty())
            moveDests.add({});          // "(Root)" represented as empty string
        for (const auto& f : presetManager.getFoldersForSynth(selectedSynth()))
            if (f != preset.folder)
                moveDests.add(f);
    }

    juce::PopupMenu menu;
    menu.addItem(1, "new folder...");

    if (currentFolder.isNotEmpty())
        menu.addItem(2, "delete folder \"" + currentFolder + "\"...");

    if (hasPreset && moveDests.size() > 0)
    {
        juce::PopupMenu moveMenu;
        for (int i = 0; i < moveDests.size(); ++i)
        {
            const auto label = moveDests[i].isEmpty() ? juce::String("(root)") : moveDests[i];
            moveMenu.addItem(100 + i, label);
        }
        menu.addSeparator();
        menu.addSubMenu("move to", moveMenu);
    }

    menu.addSeparator();
    menu.addItem(10, "export synth bundle...");
    menu.addItem(11, "export instrument definition");
    menu.addItem(12, "import instrument definition...");

    const auto bundleNames = bundleManager.getAllBundleNames();
    if (bundleNames.isEmpty())
        menu.addItem(20, "import bundle", false, false);
    else
    {
        juce::PopupMenu importMenu;
        for (int i = 0; i < bundleNames.size(); ++i)
            importMenu.addItem(200 + i, bundleNames[i]);
        menu.addSubMenu("import bundle", importMenu);
    }

    menu.showMenuAsync(juce::PopupMenu::Options{},
                       [safeThis = juce::Component::SafePointer<PresetPanel>(this),
                        currentFolder, row, moveDests, bundleNames](int result)
    {
        if (safeThis == nullptr) return;

        if (result == 1)
        {
            auto* alert = new juce::AlertWindow("new folder",
                "enter a name for the new folder:", juce::AlertWindow::NoIcon);
            alert->addTextEditor("name", "", "folder name:");
            alert->addButton("create", 1, juce::KeyPress(juce::KeyPress::returnKey));
            alert->addButton("cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            alert->enterModalState(true,
                juce::ModalCallbackFunction::create([safeThis, alert](int r)
                {
                    if (safeThis == nullptr) return;
                    if (r == 1)
                    {
                        const auto name = alert->getTextEditorContents("name").trim();
                        if (name.isNotEmpty())
                        {
                            safeThis->presetManager.createFolder(safeThis->selectedSynth(), name);
                            safeThis->refreshFolderCombo();
                            safeThis->folderCombo.setText(name, juce::sendNotification);
                        }
                    }
                }), true);
        }
        else if (result == 2 && currentFolder.isNotEmpty())
        {
            int presetCount = 0;
            for (const auto& p : safeThis->allPresets)
                if (p.folder == currentFolder) ++presetCount;

            juce::String message = "delete folder \"" + currentFolder + "\"?";
            if (presetCount > 0)
                message += "\nthis will also delete " + juce::String(presetCount)
                           + " preset(s) inside it.";

            juce::AlertWindow::showOkCancelBox(
                juce::AlertWindow::WarningIcon, "delete folder", message,
                "delete", "cancel", nullptr,
                juce::ModalCallbackFunction::create([safeThis, currentFolder](int r)
                {
                    if (safeThis == nullptr) return;
                    if (r == 1)
                    {
                        safeThis->presetManager.deleteFolder(safeThis->selectedSynth(), currentFolder);
                        safeThis->refreshFolderCombo();
                    }
                }));
        }
        else if (result == 10)
        {
            auto* alert = new juce::AlertWindow("export synth bundle",
                "enter a name for the bundle:", juce::AlertWindow::NoIcon);
            alert->addTextEditor("name", safeThis->selectedSynth(), "bundle name:");
            alert->addButton("export", 1, juce::KeyPress(juce::KeyPress::returnKey));
            alert->addButton("cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            alert->enterModalState(true,
                juce::ModalCallbackFunction::create([safeThis, alert](int r)
                {
                    if (safeThis == nullptr || r != 1) return;

                    const auto bundleName = alert->getTextEditorContents("name").trim();
                    if (bundleName.isEmpty()) return;

                    auto* profile = SynthProfileRegistry::getInstance().getProfile(safeThis->selectedSynth());
                    if (profile == nullptr)
                    {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon, "export bundle",
                            "could not resolve the selected synth profile.", "ok");
                        return;
                    }

                    const auto synthPresets = safeThis->presetManager.getPresetsForSynth(safeThis->selectedSynth());
                    if (synthPresets.empty())
                    {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon, "export bundle",
                            "there are no presets to export for this synth.", "ok");
                        return;
                    }

                    if (!safeThis->bundleManager.exportSynthPresetBundle(bundleName, {}, synthPresets, *profile))
                    {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon, "export bundle",
                            "could not save the bundle to disk.", "ok");
                        return;
                    }

                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon, "export bundle",
                        "saved bundle \"" + bundleName + "\".", "ok");
                }), true);
        }
        else if (result == 11)
        {
            auto* profile = SynthProfileRegistry::getInstance().getProfile(safeThis->selectedSynth());
            if (profile == nullptr)
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::WarningIcon, "export definition",
                    "could not resolve the selected synth profile.", "ok");
                return;
            }

            if (!safeThis->bundleManager.exportProfileDefinition(*profile))
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::WarningIcon, "export definition",
                    "could not save the instrument definition to disk.", "ok");
                return;
            }

            if (safeThis->onDefinitionsChanged)
                safeThis->onDefinitionsChanged();

            juce::AlertWindow::showMessageBoxAsync(
                juce::AlertWindow::InfoIcon, "export definition",
                "saved the instrument definition for \"" + safeThis->selectedSynth() + "\".", "ok");
        }
        else if (result == 12)
        {
            safeThis->activeFileChooser = std::make_unique<juce::FileChooser>("import instrument definition", juce::File{}, "*.pdef.json");
            auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
            safeThis->activeFileChooser->launchAsync(chooserFlags,
                [safeThis](const juce::FileChooser& chooser)
                {
                    if (safeThis == nullptr)
                        return;

                    const auto resultFile = chooser.getResult();
                    safeThis->activeFileChooser.reset();
                    if (resultFile == juce::File{})
                        return;

                    if (!safeThis->bundleManager.installDefinitionFile(resultFile))
                    {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon, "import definition",
                            "could not load the selected instrument definition file.", "ok");
                        return;
                    }

                    if (safeThis->onDefinitionsChanged)
                        safeThis->onDefinitionsChanged();

                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon, "import definition",
                        "installed instrument definition \"" + resultFile.getFileName() + "\".", "ok");
                });
        }
        else if (result >= 200 && result < 200 + bundleNames.size())
        {
            const auto bundleName = bundleNames[result - 200];
            const auto bundle = safeThis->bundleManager.loadBundle(bundleName);
            if (!bundle.has_value())
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::WarningIcon, "import bundle",
                    "could not load the selected bundle.", "ok");
                return;
            }

            const int imported = safeThis->bundleManager.importBundleAsPresets(*bundle, safeThis->presetManager);
            safeThis->refreshSynthCombo();

            juce::AlertWindow::showMessageBoxAsync(
                juce::AlertWindow::InfoIcon, "import bundle",
                "imported " + juce::String(imported) + " preset(s) from \"" + bundleName + "\".", "ok");
        }
        else if (result >= 100 && row >= 0 && row < (int)safeThis->presets.size())
        {
            const int destIdx = result - 100;
            if (destIdx < moveDests.size())
            {
                const auto& preset   = safeThis->presets[static_cast<std::size_t>(row)];
                const auto  destFolder = moveDests[destIdx];
                if (safeThis->presetManager.movePreset(preset.name, safeThis->selectedSynth(),
                                                       preset.folder, destFolder))
                    safeThis->refreshFolderCombo();
            }
        }
    });
}

// ----------------------------------------------------------------------------
void PresetPanel::saveCurrentPreset()
{
    if (selectedSynth().isEmpty()) return;

    const auto name = nameEditor.getText().trim();
    if (name.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon, "save preset",
            "please enter a preset name.", "ok");
        return;
    }

    std::map<int,int> params;
    if (getCurrentParameters) params = getCurrentParameters();
    std::map<int,int> midiMappings;
    if (getCurrentMidiMappings) midiMappings = getCurrentMidiMappings();

    Preset p;
    p.name       = name;
    p.synthName  = selectedSynth();
    p.folder     = selectedFolder();
    p.parameters = params;
    p.midiMappings = midiMappings;

    if (presetManager.loadPreset(name, selectedSynth(), p.folder).has_value())
    {
        juce::AlertWindow::showOkCancelBox(
            juce::AlertWindow::QuestionIcon, "overwrite preset",
            "\"" + name + "\" already exists. overwrite it?", "overwrite", "cancel", nullptr,
            juce::ModalCallbackFunction::create(
                [safeThis = juce::Component::SafePointer<PresetPanel>(this), p](int result)
            {
                if (safeThis == nullptr) return;
                if (result == 1)
                {
                    if (safeThis->presetManager.savePreset(p))
                        safeThis->refreshFolderCombo();
                    else
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon, "save preset",
                            "could not save preset to disk.", "ok");
                }
            }));
        return;
    }

    if (presetManager.savePreset(p))
        refreshFolderCombo();
    else
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon, "save preset",
            "could not save preset to disk.", "ok");
}

void PresetPanel::loadSelectedPreset()
{
    const int row = presetList.getSelectedRow();
    if (row >= 0 && row < (int)presets.size() && onPresetLoaded)
        onPresetLoaded(presets[static_cast<std::size_t>(row)]);
}

void PresetPanel::deleteSelectedPreset()
{
    const int row = presetList.getSelectedRow();
    if (row < 0 || row >= (int)presets.size()) return;

    const auto& preset = presets[static_cast<std::size_t>(row)];
    const auto name    = preset.name;
    const auto synth   = selectedSynth();
    const auto folder  = preset.folder;

    juce::AlertWindow::showOkCancelBox(
        juce::AlertWindow::QuestionIcon, "delete preset",
        "delete \"" + name + "\"?", "delete", "cancel", nullptr,
        juce::ModalCallbackFunction::create(
            [safeThis = juce::Component::SafePointer<PresetPanel>(this), name, synth, folder](int result)
        {
            if (safeThis == nullptr) return;
            if (result == 1)
            {
                safeThis->presetManager.deletePreset(name, synth, folder);
                safeThis->refreshFolderCombo();
            }
        }));
}

// ----------------------------------------------------------------------------
void PresetPanel::resized()
{
    auto area = getLocalBounds().reduced(10);

    titleLabel.setBounds(area.removeFromTop(24));
    area.removeFromTop(8);

    // Synth folder selector
    synthCombo.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);

    // Folder filter / creator
    folderCombo.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);

    // Button row at bottom
    auto buttonRow = area.removeFromBottom(28);
    area.removeFromBottom(8);

    const int bw = (buttonRow.getWidth() - 12) / 3;
    saveButton.setBounds  (buttonRow.removeFromLeft(bw));
    buttonRow.removeFromLeft(6);
    loadButton.setBounds  (buttonRow.removeFromLeft(bw));
    buttonRow.removeFromLeft(6);
    deleteButton.setBounds(buttonRow);

    // Name editor above buttons
    auto nameRow = area.removeFromBottom(28);
    area.removeFromBottom(8);
    nameLabel.setBounds  (nameRow.removeFromLeft(46));
    nameEditor.setBounds (nameRow);

    // List takes remaining space
    presetList.setBounds(area);
}

void PresetPanel::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(6.0f, 4.0f);
    juce::Path cardShape;
    cardShape.addRoundedRectangle(bounds, 12.0f);
    juce::DropShadow(juce::Colours::black.withAlpha(0.22f), 24, { 0, 2 }).drawForPath(g, cardShape);
    juce::DropShadow(juce::Colours::black.withAlpha(0.42f), 10, { 0, 8 }).drawForPath(g, cardShape);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK).brighter(0.08f));
    g.fillRoundedRectangle(bounds, 12.0f);
    g.setColour(juce::Colour(0xFFFFFFFF).withAlpha(0.05f));
    g.drawLine(bounds.getX() + 16.0f, bounds.getY() + 0.75f,
               bounds.getRight() - 16.0f, bounds.getY() + 0.75f, 1.0f);
}
