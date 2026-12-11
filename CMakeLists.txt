cmake_minimum_required(VERSION 3.25)

# macOS: universal binary (CI passes CMAKE_OSX_ARCHITECTURES as well) and a sane minimum OS.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

project(CrazyDiamondMachine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pamplejuce-style: JUCE lives in a git submodule at ./JUCE
add_subdirectory(JUCE)

string(TIMESTAMP CDM_BUILD_DATE "%Y-%m-%d" UTC)

# ---------------------------------------------------------------------------
# DO NOT CHANGE the plugin code, manufacturer code or bundle ID.
# Changing them breaks every saved DAW project that uses this plugin.
# ---------------------------------------------------------------------------
juce_add_plugin(CrazyDiamondMachine
    PRODUCT_NAME "Crazy Diamond Machine"
    COMPANY_NAME "R.J."
    COMPANY_COPYRIGHT "R.J."
    BUNDLE_ID com.rj.crazydiamondmachine
    PLUGIN_MANUFACTURER_CODE RjDv
    PLUGIN_CODE CrDm
    VERSION ${PROJECT_VERSION}
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

target_sources(CrazyDiamondMachine PRIVATE
    source/PluginProcessor.cpp
    source/PluginEditor.cpp
    source/AboutBox.cpp
    source/layers/Layer.cpp
    source/engines/EngineRegistry.cpp
    source/engines/SineEngine.cpp)

target_include_directories(CrazyDiamondMachine PRIVATE source)

target_compile_definitions(CrazyDiamondMachine
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
    PRIVATE
        CDM_VERSION_STRING="${PROJECT_VERSION}"
        CDM_BUILD_DATE="${CDM_BUILD_DATE}")

target_link_libraries(CrazyDiamondMachine
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
