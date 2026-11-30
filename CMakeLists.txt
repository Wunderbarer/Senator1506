cmake_minimum_required(VERSION 3.22)

# Universal Binary fuer macOS (Apple Silicon + Intel)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS Architekturen")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS Mindestversion")

project(Senator1506 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: C++-Laufzeit fest einbinden, damit Plugin und Standalone
# auch ohne installiertes "Visual C++ Redistributable" starten
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(SENATOR_FORMATS VST3 AU Standalone)
else()
    set(SENATOR_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Senator1506
    COMPANY_NAME                "CSSynth"
    PRODUCT_NAME                "Senator 1506"
    BUNDLE_ID                   "com.cssynth.senator1506"
    PLUGIN_MANUFACTURER_CODE    Cssn
    PLUGIN_CODE                 Sn15
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Synth
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    FORMATS                     ${SENATOR_FORMATS})

target_sources(Senator1506 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/TtsRenderer.cpp
    Source/VoiceLibrary.cpp
    Source/dsp/Syllabifier.cpp
    Source/dsp/SpeechClip.cpp
    Source/dsp/SpeechSynth.cpp)

target_include_directories(Senator1506 PRIVATE Source)

# Quelltexte sind UTF-8 (Umlaute in der Oberflaeche)
if(MSVC)
    target_compile_options(Senator1506 PRIVATE /utf-8)
endif()

target_compile_definitions(Senator1506 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)

target_link_libraries(Senator1506
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
