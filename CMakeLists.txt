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
    PRODUCT_NAME        "PATCH PRESENT FUTURE"
    COMPANY_NAME        "Patch Present Future"
    BUNDLE_ID           "com.patchpresentfuture.app"
    MICROPHONE_PERMISSION_ENABLED FALSE
)

juce_generate_juce_header(patch-present-future)

target_sources(patch-present-future PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/BundleManager.cpp
    Source/ConnectionManager.cpp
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

target_compile_definitions(patch-present-future PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="PATCH PRESENT FUTURE"
    JUCE_APPLICATION_VERSION_STRING="1.0.0"
)

target_link_libraries(patch-present-future
    PRIVATE
        patch-present-future-assets
        juce::juce_audio_basics
        juce::juce_audio_devices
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
