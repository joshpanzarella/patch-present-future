cmake_minimum_required(VERSION 3.22)
project(patch-present-future VERSION 1.0.0)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch JUCE
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(patch-present-future-assets
    SOURCES
        Assets/Befaco/BefacoSwitchHoriz_0.svg
        Assets/Befaco/BefacoSwitchHoriz_2.svg
        Assets/Befaco/SwitchNarrow_0.svg
        Assets/Befaco/SwitchNarrow_2.svg
        Assets/VCV/Davies1900hBlack.svg
        Assets/VCV/Davies1900hBlack_bg.svg
)

juce_add_gui_app(patch-present-future
    PRODUCT_NAME        "patch->preset->future."
    COMPANY_NAME        "patch->preset->future."
    BUNDLE_ID           "com.patchpresentfuture.app"
    MICROPHONE_PERMISSION_ENABLED FALSE
)

juce_add_plugin(patch-present-future-plugin
    COMPANY_NAME                "shapetaker"
    BUNDLE_ID                   "com.patchpresentfuture.plugin"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Ppfu
    PLUGIN_CODE                 Pppf
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "patch->preset->future."
)

juce_generate_juce_header(patch-present-future)
juce_generate_juce_header(patch-present-future-plugin)

target_sources(patch-present-future PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/BundleManager.cpp
    Source/ConnectionManager.cpp
    Source/DefinitionBackedProfile.cpp
    Source/MidiLearnManager.cpp
    Source/PresetManager.cpp
    Source/SynthProfileRegistry.cpp
    Source/Synths/JX3P.cpp
    Source/Synths/DX7.cpp
    Source/Synths/CZ101.cpp
    Source/Synths/Prophet10.cpp
    Source/UI/ConnectionPanel.cpp
    Source/UI/ParameterPanel.cpp
    Source/UI/PresetPanel.cpp
    Source/UI/MidiMonitorPanel.cpp
)

target_sources(patch-present-future-plugin PRIVATE
    Source/MainComponent.cpp
    Source/BundleManager.cpp
    Source/ConnectionManager.cpp
    Source/DefinitionBackedProfile.cpp
    Source/MidiLearnManager.cpp
    Source/PresetManager.cpp
    Source/SynthProfileRegistry.cpp
    Source/Synths/JX3P.cpp
    Source/Synths/DX7.cpp
    Source/Synths/CZ101.cpp
    Source/Synths/Prophet10.cpp
    Source/UI/ConnectionPanel.cpp
    Source/UI/ParameterPanel.cpp
    Source/UI/PresetPanel.cpp
    Source/UI/MidiMonitorPanel.cpp
    Source/Plugin/PatchPresentFuturePluginProcessor.cpp
    Source/Plugin/PatchPresentFuturePluginProcessor.h
    Source/Plugin/PatchPresentFuturePluginEditor.cpp
    Source/Plugin/PatchPresentFuturePluginEditor.h
)

target_compile_definitions(patch-present-future PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="patch->preset->future."
    JUCE_APPLICATION_VERSION_STRING="1.0.0"
)

target_compile_definitions(patch-present-future-plugin PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="patch->preset->future."
    JUCE_APPLICATION_VERSION_STRING="1.0.0"
)

target_link_libraries(patch-present-future
    PRIVATE
        patch-present-future-assets
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_processors
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

target_link_libraries(patch-present-future-plugin
    PRIVATE
        patch-present-future-assets
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
