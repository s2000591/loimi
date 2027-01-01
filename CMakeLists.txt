# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.24)
project(Loimi VERSION 0.16.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj /Zc:__cplusplus)
endif()
enable_testing()
add_executable(PatternTest tests/PatternTest.cpp)
add_test(NAME patterns COMMAND PatternTest)
add_executable(TrackerTest tests/TrackerTest.cpp)
add_test(NAME tracker COMMAND TrackerTest)
add_executable(ArrangementTest tests/ArrangementTest.cpp)
add_test(NAME arrangement COMMAND ArrangementTest)
add_executable(RollTest tests/RollTest.cpp)
add_test(NAME roll COMMAND RollTest)
add_executable(EnvelopeTest tests/EnvelopeTest.cpp)
add_test(NAME envelope COMMAND EnvelopeTest)
add_executable(MidiTakeTest tests/MidiTakeTest.cpp)
add_test(NAME midi_take COMMAND MidiTakeTest)
add_executable(PlacementTest tests/PlacementTest.cpp)
add_test(NAME placement COMMAND PlacementTest)
add_executable(WorkspaceTest tests/WorkspaceTest.cpp)
add_test(NAME workspace COMMAND WorkspaceTest)
add_executable(PlaybackTest tests/PlaybackTest.cpp)
add_test(NAME playback COMMAND PlaybackTest)
add_executable(MeterTest tests/MeterTest.cpp)
add_test(NAME meter COMMAND MeterTest)
add_executable(StabilityTest tests/StabilityTest.cpp)
add_test(NAME stability COMMAND StabilityTest)
option(LOIMI_PATTERNS_ONLY "Test the timeline without audio dependencies" OFF)
if(LOIMI_PATTERNS_ONLY)
    return()
endif()
set(TE_ADD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(vendor/tracktion_engine)
juce_add_gui_app(Loimi PRODUCT_NAME "Loimi" COMPANY_NAME "Loimi" BUNDLE_ID fi.loimi.bench)
target_sources(Loimi PRIVATE Source/Main.cpp Source/ProcessStats.cpp)
if(WIN32)
    target_link_libraries(Loimi PRIVATE Psapi)
endif()
target_compile_definitions(Loimi PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_ASIO=1
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1 TRACKTION_ENABLE_TIMESTRETCH_SOUNDTOUCH=1)
target_link_libraries(Loimi PRIVATE tracktion::tracktion_engine tracktion::tracktion_core
    tracktion::tracktion_graph juce::juce_audio_utils juce::juce_audio_processors
    juce::juce_audio_devices)

# Optional private test fixture. It is never linked to or shipped with Loimi.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/muuntaja/Source/Plugin.cpp")
    juce_add_plugin(Muuntaja COMPANY_NAME "s2000591" PLUGIN_MANUFACTURER_CODE S2k5
        PLUGIN_CODE Mntj IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS VST3 PRODUCT_NAME "Muuntaja")
    target_sources(Muuntaja PRIVATE vendor/muuntaja/Source/Plugin.cpp)
    target_compile_definitions(Muuntaja PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(Muuntaja PRIVATE juce::juce_audio_utils)
    add_test(NAME muuntaja COMMAND Loimi --check
        "${CMAKE_BINARY_DIR}/Muuntaja_artefacts/$<CONFIG>/VST3/Muuntaja.vst3")
    set_tests_properties(muuntaja PROPERTIES TIMEOUT 120)
    add_test(NAME reload COMMAND Loimi --reload "${CMAKE_BINARY_DIR}/Muuntaja_artefacts/$<CONFIG>/VST3/Muuntaja.vst3")
    set_tests_properties(reload PROPERTIES DEPENDS muuntaja TIMEOUT 120)
    juce_add_plugin(HalfGain COMPANY_NAME "Loimi" PLUGIN_MANUFACTURER_CODE Loim
        PLUGIN_CODE Lhgn FORMATS VST3 PRODUCT_NAME "HalfGain")
    target_sources(HalfGain PRIVATE tests/HalfGain.cpp)
    target_compile_definitions(HalfGain PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(HalfGain PRIVATE juce::juce_audio_processors)
    juce_add_plugin(DualOut COMPANY_NAME "Loimi" PLUGIN_MANUFACTURER_CODE Loim
        PLUGIN_CODE Lduo IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS VST3 PRODUCT_NAME "DualOut")
    target_sources(DualOut PRIVATE tests/DualOut.cpp)
    target_compile_definitions(DualOut PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(DualOut PRIVATE juce::juce_audio_processors)
    add_test(NAME editor COMMAND Loimi --editor-test
        "${CMAKE_BINARY_DIR}/Muuntaja_artefacts/$<CONFIG>/VST3/Muuntaja.vst3"
        "${CMAKE_BINARY_DIR}/HalfGain_artefacts/$<CONFIG>/VST3/HalfGain.vst3"
        "${CMAKE_BINARY_DIR}/DualOut_artefacts/$<CONFIG>/VST3/DualOut.vst3")
    set_tests_properties(editor PROPERTIES DEPENDS reload TIMEOUT 180)
endif()
