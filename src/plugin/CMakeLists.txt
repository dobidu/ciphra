# Adaptador JUCE do CIPHRA. Fase 00: esqueleto que devolve silêncio (plano 00-01, AC-1).
# Palavras-chave de juce_add_plugin conferidas em JUCE 9.0.5,
# extras/Build/CMake/JUCEUtils.cmake (_juce_initialise_target), verificado em 2026-11-05 (FONTES F12).
#
# AU só no macOS (plano 00-02). CIPHRA-Q fica fora até a ADR-003 (FONTES, spike S3).
set(CIPHRA_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CIPHRA_FORMATS AU)
endif()

juce_add_plugin(CIPHRA
    PRODUCT_NAME "${CIPHRA_PRODUCT_NAME}"
    COMPANY_NAME "LAViD"
    PLUGIN_MANUFACTURER_CODE Lavd   # ADR-002 aceita: códigos fixos, não mudar após release
    PLUGIN_CODE Cphr
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${CIPHRA_FORMATS}
)

target_sources(CIPHRA PRIVATE
    CIPHRAProcessor.cpp
    Parametros.cpp
    Ponte.cpp
    Estado.cpp
    SaidaMidi.cpp
    ui/Tema.cpp
    ui/Componentes.cpp
    ui/Paineis.cpp
    ui/Editores.cpp
    lupa/Revelacao.cpp
    lupa/ExportarPng.cpp
    lupa/ArquivoLupa.cpp
    cargas/CargaImagem.cpp
    cargas/CargaAmostra.cpp
    Presets.cpp
)

# Imagem e amostra padrão (plano 05-01, D2): rosto64 procedural (ADR-013) e a amostra de teste do GOLPE.
juce_add_binary_data(CiphraDados
    NAMESPACE CiphraDados
    HEADER_NAME CiphraDados.h
    SOURCES
        ${PROJECT_SOURCE_DIR}/tests/golden/rosto64.f32
        ${PROJECT_SOURCE_DIR}/tests/golden/golpe_amostra_48k.f32
)
# Fontes da UI (plano 05-06, ADR-029): arquivos do google/fonts sem modificação, SIL OFL 1.1 (FONTES).
set(CIPHRA_FONTES_DIR ${PROJECT_SOURCE_DIR}/resources/fontes)
juce_add_binary_data(CiphraFontes
    NAMESPACE CiphraFontes
    HEADER_NAME CiphraFontes.h
    SOURCES
        "${CIPHRA_FONTES_DIR}/archivo-narrow/ArchivoNarrow[wght].ttf"
        "${CIPHRA_FONTES_DIR}/jetbrains-mono/JetBrainsMono[wght].ttf"
        "${CIPHRA_FONTES_DIR}/caveat/Caveat[wght].ttf"
        ${CIPHRA_FONTES_DIR}/ibm-plex-sans-condensed/IBMPlexSansCondensed-Regular.ttf
        ${CIPHRA_FONTES_DIR}/ibm-plex-sans-condensed/IBMPlexSansCondensed-Medium.ttf
        ${CIPHRA_FONTES_DIR}/ibm-plex-sans-condensed/IBMPlexSansCondensed-SemiBold.ttf
        ${CIPHRA_FONTES_DIR}/ibm-plex-mono/IBMPlexMono-Regular.ttf
        ${CIPHRA_FONTES_DIR}/ibm-plex-mono/IBMPlexMono-Medium.ttf
)
# O VST3 é objeto compartilhado: as libs estáticas do núcleo entram nele e precisam de PIC (não muda o FP).
set_target_properties(CiphraDados ciphra_core ciphra_fundicao ciphra_medidor PROPERTIES POSITION_INDEPENDENT_CODE ON)
set_target_properties(CiphraFontes PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(CIPHRA PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/ui)
target_compile_definitions(CIPHRA PUBLIC
    JUCE_WEB_BROWSER=0   # sem WebView na v1 (ciphra_ui_ux.md, restrições)
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(CIPHRA
    PRIVATE
        ciphra_core
        ciphra_fundicao
        ciphra_medidor
        CiphraDados
        CiphraFontes
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# -Wall -Wextra -Wpedantic só nos nossos arquivos; os módulos JUCE ficam com as flags recomendadas do JUCE.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    set_source_files_properties(CIPHRAProcessor.cpp Parametros.cpp Ponte.cpp Estado.cpp SaidaMidi.cpp
                                ui/Tema.cpp ui/Componentes.cpp ui/Paineis.cpp ui/Editores.cpp lupa/Revelacao.cpp lupa/ExportarPng.cpp lupa/ArquivoLupa.cpp cargas/CargaImagem.cpp cargas/CargaAmostra.cpp Presets.cpp
                                PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wpedantic")
endif()

# ---- CIPHRA-Q (ADR-003, ADR-027; plano 05-04): MIDI FX, só QUEDA. AU (aumi) no macOS; VST3 como Fx com MIDI out.
set(CIPHRAQ_FORMATS VST3)
if(APPLE)
    list(APPEND CIPHRAQ_FORMATS AU)
endif()

juce_add_plugin(CIPHRAQ
    PRODUCT_NAME "CIPHRA-Q"
    COMPANY_NAME "LAViD"
    PLUGIN_MANUFACTURER_CODE Lavd   # ADR-002
    PLUGIN_CODE CphQ                # ADR-027: fixo, não mudar após release
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${CIPHRAQ_FORMATS}
)

target_sources(CIPHRAQ PRIVATE
    CIPHRAQProcessor.cpp
    Parametros.cpp
    Ponte.cpp
    Estado.cpp
    SaidaMidi.cpp
    ui/Tema.cpp
    ui/Componentes.cpp
    ui/Paineis.cpp
    ui/Editores.cpp
    lupa/Revelacao.cpp
    lupa/ExportarPng.cpp
    lupa/ArquivoLupa.cpp
    cargas/CargaImagem.cpp
    cargas/CargaAmostra.cpp
    Presets.cpp
)

target_include_directories(CIPHRAQ PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/ui)
target_compile_definitions(CIPHRAQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(CIPHRAQ
    PRIVATE
        ciphra_core
        ciphra_fundicao
        ciphra_medidor
        CiphraDados
        CiphraFontes
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    set_source_files_properties(CIPHRAQProcessor.cpp PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wpedantic")
endif()


# ---- CLAP (ADR-012, ADR-034; plano 06-04): os IDs são fixos depois do release, como os códigos da ADR-002.
# Palavras-chave de clap_juce_extensions_plugin conferidas em cmake/ do commit fixado (FONTES "CLAP (plano 06-04)").
if(CIPHRA_CLAP)
    clap_juce_extensions_plugin(TARGET CIPHRA
        CLAP_ID "cc.npiq.ciphra"
        CLAP_FEATURES instrument drum-machine stereo)
    clap_juce_extensions_plugin(TARGET CIPHRAQ
        CLAP_ID "cc.npiq.ciphra-q"
        CLAP_FEATURES note-effect)
endif()
