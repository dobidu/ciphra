# Spike S1 (plano 00-02): clap-juce-extensions compila com JUCE 9.0.5?
# DESCARTÁVEL e fora do build principal (o CLAP só entra depois do ADR-012).
# Uso: cmake -S spikes/clap -B build-spike-clap -G Ninja && cmake --build build-spike-clap --target CIPHRA_spike_CLAP
cmake_minimum_required(VERSION 3.25)
project(CIPHRA_spike_clap VERSION 0.0.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/CPM.cmake)

CPMAddPackage(NAME JUCE GITHUB_REPOSITORY juce-framework/JUCE GIT_TAG 9.0.5)
# main HEAD em 2026-11-05 (não há tag recente; a tag 0.26.0 é de 2022). FONTES F16.
CPMAddPackage(
    NAME clap-juce-extensions
    GITHUB_REPOSITORY free-audio/clap-juce-extensions
    GIT_TAG 7adee3a1bd4684d4caa5601100e364abccff4b4d
    GIT_SUBMODULES "clap-libs/clap" "clap-libs/clap-helpers"
    DOWNLOAD_ONLY YES
)
add_subdirectory(${clap-juce-extensions_SOURCE_DIR} ${CMAKE_BINARY_DIR}/cje EXCLUDE_FROM_ALL)

juce_add_plugin(CIPHRA_spike
    PRODUCT_NAME "CIPHRA spike"
    COMPANY_NAME "LAViD"
    PLUGIN_MANUFACTURER_CODE Lavd
    PLUGIN_CODE Cpsk
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    FORMATS VST3
)
target_sources(CIPHRA_spike PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../../src/plugin/CIPHRAProcessor.cpp)
target_include_directories(CIPHRA_spike PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../../src/plugin)
target_compile_definitions(CIPHRA_spike PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(CIPHRA_spike PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

clap_juce_extensions_plugin(TARGET CIPHRA_spike
    CLAP_ID "br.ufpb.lavid.ciphra-spike"
    CLAP_FEATURES instrument drum-machine)
