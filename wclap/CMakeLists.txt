# Guitar Strum Sequencer as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs no submodules.
cmake_minimum_required(VERSION 3.25)
project(guitar-strum-sequencer-wclap VERSION 1.1.1 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="Guitar Strum Sequencer" JucePlugin_Desc="Guitar Strum Sequencer" JucePlugin_Manufacturer="GuitarTools"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=1 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/Source")
set(BUNDLE "${CMAKE_BINARY_DIR}/guitar-strum-sequencer.wclap")

add_library(guitar_strum_processor OBJECT "${SRC}/PluginProcessor.cpp" "${SRC}/GuitarVoicer.cpp" "${SRC}/StepSequencer.cpp"
    "${SRC}/StrumEngine.cpp")
target_include_directories(guitar_strum_processor PUBLIC "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}")
target_compile_definitions(guitar_strum_processor PUBLIC
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:GUITAR_STRUM_HEADLESS=1>)
target_compile_options(guitar_strum_processor PRIVATE -w)
target_link_libraries(guitar_strum_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    add_executable(guitar_strum_editor editor.cpp "${SRC}/PluginEditor.cpp" "${SRC}/UI/StepSequencerComponent.cpp"
        "${SRC}/UI/ControlPanelComponent.cpp" "${SRC}/UI/CustomLookAndFeel.cpp" "${SRC}/UI/FretboardComponent.cpp" ${WEB_FONTS})
    target_compile_options(guitar_strum_editor PRIVATE -w)
    target_link_libraries(guitar_strum_editor PRIVATE guitar_strum_processor)
    circuit_forge_editor(guitar_strum_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(guitar_strum_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(guitar_strum_module PRIVATE guitar_strum_processor)
    circuit_forge_module(guitar_strum_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET guitar_strum_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()
