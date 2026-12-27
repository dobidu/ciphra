cmake_minimum_required(VERSION 3.25)

# Nome do produto num único lugar: ADR-002 (nome) ainda é proposta (docs/DECISIONS.md).
set(CIPHRA_PRODUCT_NAME "CIPHRA" CACHE STRING "Nome do produto (ADR-002)")

project(CIPHRA VERSION 0.9.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(CIPHRA_BUILD_PLUGIN "Constrói o alvo de plugin (requer JUCE)" ON)
option(CIPHRA_BUILD_TESTS "Constrói os testes Catch2" ON)
option(CIPHRA_BUILD_TOOLS "Constrói as ferramentas offline (tools/render)" ON)
option(CIPHRA_TSAN "Compila núcleo e testes com ThreadSanitizer (clang/gcc)" OFF)
option(CIPHRA_CLAP "Formato CLAP via clap-juce-extensions (ADR-012, ADR-034; plano 06-04)" ON)
option(CIPHRA_VALIDADORES "Alvos CTest do pluginval e do validator do VST3 SDK (rede na configuração; plano 06-01)" OFF)

# Versões pinadas e verificadas: docs/FONTES.md (F12–F14).
set(CIPHRA_JUCE_TAG "9.0.5")
set(CIPHRA_CATCH2_TAG "v3.16.1")

include(cmake/CPM.cmake)

# Avisos aplicados só ao nosso código (JUCE e Catch2 ficam com as flags próprias).
add_library(ciphra_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(ciphra_warnings INTERFACE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(ciphra_warnings INTERFACE /W4 /permissive-)
endif()

if(CIPHRA_TSAN)
    add_compile_options(-fsanitize=thread -g -O1)
    add_link_options(-fsanitize=thread)
    # O runtime do TSan já substitui operator new/delete (tests/rt_alloc_guard.h).
    add_compile_definitions(CIPHRA_SANITIZER_SUBSTITUI_NEW=1)
endif()

add_subdirectory(src/core)
add_subdirectory(src/fundicao)
add_subdirectory(src/medidor)
if(CIPHRA_BUILD_TOOLS)
    add_subdirectory(tools/render)
endif()

if(CIPHRA_BUILD_PLUGIN)
    CPMAddPackage(
        NAME JUCE
        GITHUB_REPOSITORY juce-framework/JUCE
        GIT_TAG ${CIPHRA_JUCE_TAG}
    )
    if(CIPHRA_CLAP)
        # HEAD de main em 2026-12-26 (sem tag recente; a 0.26.0 é de 2022). Traz CLAP 1.2.10, CI com JUCE 9 e
        # o rescan de parâmetros depois de carregar estado. Licença MIT. FONTES "CLAP (plano 06-04)".
        CPMAddPackage(
            NAME clap-juce-extensions
            GITHUB_REPOSITORY free-audio/clap-juce-extensions
            GIT_TAG b37119e4ddf7da3cc386370ae51831c6b37c0333
            GIT_SUBMODULES "clap-libs/clap" "clap-libs/clap-helpers"
            DOWNLOAD_ONLY YES
        )
        add_subdirectory(${clap-juce-extensions_SOURCE_DIR} ${CMAKE_BINARY_DIR}/clap-juce-extensions EXCLUDE_FROM_ALL)
    endif()
    add_subdirectory(src/plugin)
    if(CIPHRA_BUILD_TOOLS)
        add_subdirectory(tools/docs) # capturas do README (roda o plugin)
    endif()
endif()

if(CIPHRA_BUILD_TESTS)
    CPMAddPackage(
        NAME Catch2
        GITHUB_REPOSITORY catchorg/Catch2
        GIT_TAG ${CIPHRA_CATCH2_TAG}
    )
    enable_testing()
    add_subdirectory(tests)
endif()

# Benchmark de pior caso (plano 06-02, AC-P1; base 17 T5). Precisa do shared code do plugin.
if(CIPHRA_BUILD_PLUGIN AND NOT CIPHRA_TSAN)
    add_subdirectory(benchmarks)
endif()

# Validadores de formato (plano 06-01): opt-in, precisam dos alvos de plugin.
if(CIPHRA_VALIDADORES)
    if(NOT CIPHRA_BUILD_PLUGIN)
        message(FATAL_ERROR "CIPHRA_VALIDADORES=ON exige CIPHRA_BUILD_PLUGIN=ON")
    endif()
    enable_testing()
    include(cmake/Validators.cmake)
endif()
