# Validadores de formato como alvos CTest (plano 06-01, AC-1/AC-2; base 17 §5).
# Opt-in: -DCIPHRA_VALIDADORES=ON. Precisa de rede na configuração (download do pluginval, clone do VST3 SDK).
# Versões, origem e SHA-256: docs/FONTES.md, seção "Validadores (plano 06-01)", verificado em 2026-12-26.
#
#   ciphra.pluginval.CIPHRA / ciphra.pluginval.CIPHRA-Q        pluginval 1.0.4, nível 10, com o editor (xvfb no Linux)
#   ciphra.vst3validator.CIPHRA / ciphra.vst3validator.CIPHRA-Q validator do VST3 SDK v3.8.1_build_84 (MIT)
#   ciphra.clapvalidator.CIPHRA / ciphra.clapvalidator.CIPHRA-Q clap-validator 0.4.1 (plano 06-04; só com CIPHRA_CLAP)
#
# Os testes rodam sobre os .vst3 do build (JUCE_PLUGIN_ARTEFACT_FILE): reconstrua antes de chamar o ctest.

include_guard(GLOBAL)
include(ExternalProject)

# ---- pluginval -----------------------------------------------------------------------------------------------
# 1.0.4 é a última estável (2024-12-04); a 2.0 está em beta (v2.0.0-beta3, 2026-10-14). Pela skill
# plugin-test-harness, só passar ao módulo CMake da 2.0 quando ela sair estável.
set(CIPHRA_PLUGINVAL_VERSAO "1.0.4")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(_pv_zip "pluginval_Linux.zip")
    set(_pv_sha256 "c01c49d8063965c4c2dea8324468336768f5c9139e0b1caebde14c2400b55352") # [medido] 2026-12-26
    set(_pv_exe "pluginval")
else()
    # macOS/Windows: hash não medido ainda (fase 06-04). Sem hash fixado não baixamos.
    message(WARNING "CIPHRA_VALIDADORES: pluginval só tem hash fixado para Linux; alvos pluginval omitidos [pendente]")
    set(_pv_zip "")
endif()

set(_val_dir "${CMAKE_BINARY_DIR}/_validadores")

if(_pv_zip)
    set(_pv_arquivo "${_val_dir}/pluginval-${CIPHRA_PLUGINVAL_VERSAO}-${_pv_zip}")
    if(NOT EXISTS "${_val_dir}/pluginval-${CIPHRA_PLUGINVAL_VERSAO}/${_pv_exe}")
        file(DOWNLOAD
            "https://github.com/Tracktion/pluginval/releases/download/v${CIPHRA_PLUGINVAL_VERSAO}/${_pv_zip}"
            "${_pv_arquivo}"
            EXPECTED_HASH SHA256=${_pv_sha256}
            TLS_VERIFY ON
            STATUS _pv_status)
        list(GET _pv_status 0 _pv_codigo)
        if(NOT _pv_codigo EQUAL 0)
            message(FATAL_ERROR "Download do pluginval falhou: ${_pv_status}")
        endif()
        file(ARCHIVE_EXTRACT INPUT "${_pv_arquivo}" DESTINATION "${_val_dir}/pluginval-${CIPHRA_PLUGINVAL_VERSAO}")
    endif()
    set(CIPHRA_PLUGINVAL "${_val_dir}/pluginval-${CIPHRA_PLUGINVAL_VERSAO}/${_pv_exe}")
endif()

# ---- validator do VST3 SDK -----------------------------------------------------------------------------------
# O JUCE 9.0.5 traz só parte do SDK (sem public.sdk/samples): o validator vem do repositório da Steinberg.
# ExternalProject (e não CPM/add_subdirectory) para isolar as opções globais SMTG_* do nosso build.
# O editorhost exige gtkmm-3.0 no Linux e não tem opção própria: o PATCH remove só o CMakeLists dele;
# o audiohost fica, porque os testes do validator incluem um header dele (miditovst.h).
set(CIPHRA_VST3SDK_TAG "v3.8.1_build_84")
ExternalProject_Add(vst3sdk_validator
    GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
    GIT_TAG ${CIPHRA_VST3SDK_TAG}
    GIT_SHALLOW ON
    GIT_SUBMODULES base pluginterfaces public.sdk cmake
    GIT_PROGRESS OFF
    PREFIX "${_val_dir}/vst3sdk"
    UPDATE_COMMAND ""
    PATCH_COMMAND ${CMAKE_COMMAND} -E rm -f <SOURCE_DIR>/public.sdk/samples/vst-hosting/editorhost/CMakeLists.txt
    CMAKE_ARGS
        -DCMAKE_BUILD_TYPE=Release
        -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF
        -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF
        -DSMTG_RUN_VST_VALIDATOR=OFF
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --config Release --target validator
    INSTALL_COMMAND ""
    BUILD_BYPRODUCTS "<BINARY_DIR>/bin/Release/validator"
)
ExternalProject_Get_Property(vst3sdk_validator BINARY_DIR)
if(WIN32)
    set(CIPHRA_VST3_VALIDATOR "${BINARY_DIR}/bin/Release/validator.exe")
else()
    set(CIPHRA_VST3_VALIDATOR "${BINARY_DIR}/bin/Release/validator")
endif()
# Constrói junto com o "all" quando CIPHRA_VALIDADORES=ON.
set_target_properties(vst3sdk_validator PROPERTIES EXCLUDE_FROM_ALL FALSE)

# ---- clap-validator (plano 06-04) ---------------------------------------------------------------------------
# 0.4.1 é o release mais novo (2026-07-22; FONTES F17). O zip traz um .tar.gz com o binário.
set(CIPHRA_CLAPVAL_VERSAO "0.4.1")
set(CIPHRA_CLAP_VALIDATOR "")
if(CIPHRA_CLAP)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(_cv_zip "clap-validator-0.4.1-127-g152b982-ubuntu-22.04.zip")
        set(_cv_sha256 "49edadcfb407ea0dd946ce418300e853fbd2660fa4b0d00e4f19ff8eef24ad90") # F17, conferido em 2026-12-26
        set(_cv_dir "${_val_dir}/clap-validator-${CIPHRA_CLAPVAL_VERSAO}")
        if(NOT EXISTS "${_cv_dir}/clap-validator")
            file(DOWNLOAD
                "https://github.com/free-audio/clap-validator/releases/download/${CIPHRA_CLAPVAL_VERSAO}/${_cv_zip}"
                "${_val_dir}/${_cv_zip}"
                EXPECTED_HASH SHA256=${_cv_sha256}
                TLS_VERIFY ON
                STATUS _cv_status)
            list(GET _cv_status 0 _cv_codigo)
            if(NOT _cv_codigo EQUAL 0)
                message(FATAL_ERROR "Download do clap-validator falhou: ${_cv_status}")
            endif()
            file(ARCHIVE_EXTRACT INPUT "${_val_dir}/${_cv_zip}" DESTINATION "${_cv_dir}/zip")
            file(GLOB _cv_tar "${_cv_dir}/zip/*.tar.gz")
            file(ARCHIVE_EXTRACT INPUT "${_cv_tar}" DESTINATION "${_cv_dir}")
            file(CHMOD "${_cv_dir}/clap-validator" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ
                 GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
        endif()
        set(CIPHRA_CLAP_VALIDATOR "${_cv_dir}/clap-validator")
    else()
        message(WARNING "CIPHRA_VALIDADORES: clap-validator só tem hash fixado para Linux; alvos omitidos [pendente 06-05]")
    endif()
endif()

# ---- testes --------------------------------------------------------------------------------------------------
# Headless no Linux: xvfb-run -a dá um display ao editor (pluginval com testes de GUI; base 17 §5).
set(_tela "")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_program(CIPHRA_XVFB_RUN xvfb-run)
    if(NOT CIPHRA_XVFB_RUN)
        message(FATAL_ERROR "CIPHRA_VALIDADORES no Linux precisa de xvfb-run (pacote xvfb)")
    endif()
    set(_tela ${CIPHRA_XVFB_RUN} -a)
endif()

function(_ciphra_validar alvo nome)
    # A propriedade do JUCE traz genexes aninhadas (LIBRARY_OUTPUT_DIRECTORY, JUCE_PRODUCT_NAME): GENEX_EVAL.
    set(_vst3 "$<GENEX_EVAL:$<TARGET_PROPERTY:${alvo}_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
    if(CIPHRA_PLUGINVAL)
        # Nível 10 sem exceções (skill plugin-test-harness: abaixo de 10 só com justificativa no TESTING.md).
        # --validate-in-process: falha aparece com pilha no mesmo processo; --timeout-ms 300000: o nível 10
        # repete os testes de áudio em várias fs e blocos, e o CIPHRA prepara a FUNDIÇÃO a cada prepareToPlay.
        add_test(NAME ciphra.pluginval.${nome}
            COMMAND ${_tela} "${CIPHRA_PLUGINVAL}" --strictness-level 10 --validate-in-process
                    --timeout-ms 300000 --output-dir "${_val_dir}/logs" --validate "${_vst3}")
        set_tests_properties(ciphra.pluginval.${nome} PROPERTIES TIMEOUT 1800 LABELS validadores)
    endif()
    add_test(NAME ciphra.vst3validator.${nome}
        COMMAND ${_tela} "${CIPHRA_VST3_VALIDATOR}" "${_vst3}")
    set_tests_properties(ciphra.vst3validator.${nome} PROPERTIES TIMEOUT 900 LABELS validadores)
    if(CIPHRA_CLAP_VALIDATOR)
        # Fora do processo (padrão do validador): uma falha do plugin não derruba o validador.
        set(_clap "$<GENEX_EVAL:$<TARGET_PROPERTY:${alvo}_CLAP,JUCE_PLUGIN_ARTEFACT_FILE>>")
        add_test(NAME ciphra.clapvalidator.${nome}
            COMMAND ${_tela} "${CIPHRA_CLAP_VALIDATOR}" validate "${_clap}")
        set_tests_properties(ciphra.clapvalidator.${nome} PROPERTIES TIMEOUT 900 LABELS validadores)
    endif()
endfunction()

_ciphra_validar(CIPHRA CIPHRA)
_ciphra_validar(CIPHRAQ CIPHRA-Q)
