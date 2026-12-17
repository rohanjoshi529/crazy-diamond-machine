cmake_minimum_required(VERSION 3.25)

# macOS: universal binary (CI passes CMAKE_OSX_ARCHITECTURES as well) and a sane minimum OS.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

project(CrazyDiamondMachine VERSION 0.1.0 LANGUAGES C CXX)

enable_testing()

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
    source/engines/SineEngine.cpp
    source/engines/AnalogEngine.cpp
    source/dsp/analog/AnalogSynth.cpp
    source/engines/EmsEngine.cpp
    source/dsp/ems/EmsSynth.cpp
    source/engines/TapesEngine.cpp
    source/dsp/tapes/TapesSynth.cpp
    source/dsp/tapes/TapeSampleLibrary.cpp
    source/engines/ComboKeysEngine.cpp
    source/dsp/combo/ComboSynth.cpp
    source/engines/GuitarEngine.cpp
    source/dsp/guitar/GuitarSynth.cpp
    source/engines/RhythmBoxEngine.cpp
    source/dsp/rhythm/RhythmSynth.cpp
    source/dsp/fx/FxChain.cpp
    source/ui/Theme.cpp
    source/ui/VintageLookAndFeel.cpp
    source/ui/Controls.cpp
    source/ui/EnginePanel.cpp
    source/ui/AnalogPanel.cpp
    source/ui/EmsPanel.cpp
    source/ui/TapesPanel.cpp
    source/ui/ComboPanel.cpp
    source/ui/GuitarPanel.cpp
    source/ui/RhythmPanel.cpp
    source/ui/FxStrip.cpp
    source/ui/MainView.cpp
    source/ui/LayerEnginePage.cpp
    source/ui/PresetBar.cpp
    source/ParameterLayout.cpp
    source/presets/PresetManager.cpp
    source/presets/FactoryPresets.cpp)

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

# ---------------------------------------------------------------------------
# Unit tests (Catch2): the DSP core, plus the parameter layout and presets (no plugin, no editor).
# ---------------------------------------------------------------------------
option(CDM_BUILD_TESTS "Build the unit tests" ON)

if (CDM_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.8.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Catch2)

    juce_add_console_app(Tests PRODUCT_NAME "CrazyDiamondMachineTests")

    target_sources(Tests PRIVATE
        tests/FilterTests.cpp
        tests/OscillatorTests.cpp
        tests/AnalogSynthTests.cpp
        tests/EmsTests.cpp
        tests/TapesTests.cpp
        tests/ComboTests.cpp
        tests/GuitarTests.cpp
        tests/FxTests.cpp
        tests/RhythmTests.cpp
        tests/PresetTests.cpp
        tests/UiTests.cpp
        tests/StabilityTests.cpp
        source/dsp/analog/AnalogSynth.cpp
        source/dsp/ems/EmsSynth.cpp
        source/dsp/tapes/TapesSynth.cpp
        source/dsp/tapes/TapeSampleLibrary.cpp
        source/dsp/combo/ComboSynth.cpp
        source/dsp/guitar/GuitarSynth.cpp
        source/dsp/rhythm/RhythmSynth.cpp
        source/dsp/fx/FxChain.cpp
        # The preset tests build the real parameter layout, so they need the engines' parameter glue.
        source/ParameterLayout.cpp
        source/layers/Layer.cpp
        source/engines/EngineRegistry.cpp
        source/engines/SineEngine.cpp
        source/engines/AnalogEngine.cpp
        source/engines/EmsEngine.cpp
        source/engines/TapesEngine.cpp
        source/engines/ComboKeysEngine.cpp
        source/engines/GuitarEngine.cpp
        source/engines/RhythmBoxEngine.cpp
        source/presets/PresetManager.cpp
        source/presets/FactoryPresets.cpp
        # The stability tests drive the real processor (and so link the editor).
        source/PluginProcessor.cpp
        source/PluginEditor.cpp
        # The UI tests build the whole vintage UI (no plugin, no editor window).
        source/AboutBox.cpp
        source/ui/Theme.cpp
        source/ui/VintageLookAndFeel.cpp
        source/ui/Controls.cpp
        source/ui/EnginePanel.cpp
        source/ui/AnalogPanel.cpp
        source/ui/EmsPanel.cpp
        source/ui/TapesPanel.cpp
        source/ui/ComboPanel.cpp
        source/ui/GuitarPanel.cpp
        source/ui/RhythmPanel.cpp
        source/ui/FxStrip.cpp
        source/ui/MainView.cpp
        source/ui/LayerEnginePage.cpp
        source/ui/PresetBar.cpp)

    target_include_directories(Tests PRIVATE source)
    target_compile_definitions(Tests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 "JucePlugin_Name=\"Crazy Diamond Machine\"")

    target_link_libraries(Tests PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_processors
        Catch2::Catch2WithMain
        juce::juce_recommended_config_flags)

    add_test(NAME UnitTests COMMAND Tests)
    # CPU benchmark (hidden from the default Catch2 run): run with ctest -L benchmark -V.
    add_test(NAME CpuBenchmark COMMAND Tests "[benchmark]")
    set_tests_properties(CpuBenchmark PROPERTIES LABELS benchmark)
endif()