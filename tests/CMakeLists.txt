add_executable(ciphra_tests
    test_comum.cpp
)
target_include_directories(ciphra_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests PRIVATE ciphra_core ciphra_warnings Catch2::Catch2WithMain)

include(${Catch2_SOURCE_DIR}/extras/Catch.cmake)
# Prefixo "comum." nos nomes para `ctest -R comum`.
catch_discover_tests(ciphra_tests TEST_PREFIX "comum." DISCOVERY_MODE PRE_TEST)

# QUEDA (fase 01). Executável próprio: cada um tem uma única TU com a implementação do guarda.
add_executable(ciphra_tests_queda
    test_queda_plano.cpp
    test_queda_velocity.cpp
    test_queda_agendador.cpp
    test_queda_rt.cpp
    test_queda_caos.cpp
)
target_include_directories(ciphra_tests_queda PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests_queda PRIVATE ciphra_core ciphra_warnings Catch2::Catch2WithMain)
target_compile_definitions(ciphra_tests_queda PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
catch_discover_tests(ciphra_tests_queda TEST_PREFIX "queda." DISCOVERY_MODE PRE_TEST)

# TINTA (fase 02). Executável próprio, com a sua TU do guarda de alocação (test_tinta_chave.cpp).
add_executable(ciphra_tests_tinta
    test_tinta_chave.cpp
    test_tinta_positivo.cpp
    test_tinta_rt.cpp
    test_tinta_legibilidade.cpp
    test_tinta_bancobp.cpp
    test_tinta_entalhe.cpp
    test_tinta_substituicao.cpp
    test_tinta_veu.cpp
    test_tinta_escrita.cpp
    test_tinta_relogio.cpp
)
target_include_directories(ciphra_tests_tinta PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests_tinta PRIVATE ciphra_core ciphra_warnings Catch2::Catch2WithMain)
target_compile_definitions(ciphra_tests_tinta PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
catch_discover_tests(ciphra_tests_tinta TEST_PREFIX "tinta." DISCOVERY_MODE PRE_TEST)

# GOLPE (fase 03). Executável próprio; a TU do guarda de alocação é test_golpe_voz.cpp.
add_executable(ciphra_tests_golpe
    test_golpe_voz.cpp
    test_golpe_rt.cpp
    test_golpe_niveis.cpp
    test_golpe_pool.cpp
)
target_include_directories(ciphra_tests_golpe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests_golpe PRIVATE ciphra_core ciphra_warnings Catch2::Catch2WithMain)
target_compile_definitions(ciphra_tests_golpe PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
catch_discover_tests(ciphra_tests_golpe TEST_PREFIX "golpe." DISCOVERY_MODE PRE_TEST)

# FUNDIÇÃO (fase 04, plano 04-05). Executável próprio; a TU do guarda de alocação é test_fundicao.cpp.
add_executable(ciphra_tests_fundicao
    test_fundicao.cpp
)
target_include_directories(ciphra_tests_fundicao PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests_fundicao PRIVATE ciphra_fundicao ciphra_core ciphra_warnings Catch2::Catch2WithMain)
target_compile_definitions(ciphra_tests_fundicao PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
catch_discover_tests(ciphra_tests_fundicao TEST_PREFIX "fundicao." DISCOVERY_MODE PRE_TEST)

# ANÁLISE (plano 05-05): Margem de mascaramento e Legibilidade em C++ contra os oráculos.
add_executable(ciphra_tests_analise
    test_analise.cpp
)
target_include_directories(ciphra_tests_analise PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests_analise PRIVATE ciphra_core ciphra_warnings Catch2::Catch2WithMain)
target_compile_definitions(ciphra_tests_analise PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
catch_discover_tests(ciphra_tests_analise TEST_PREFIX "analise." DISCOVERY_MODE PRE_TEST)

# MEDIDOR (plano 05-05): thread do medidor ao vivo; a TU do guarda de alocação é test_medidor.cpp.
add_executable(ciphra_tests_medidor
    test_medidor.cpp
)
target_include_directories(ciphra_tests_medidor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests_medidor PRIVATE ciphra_medidor ciphra_fundicao ciphra_core ciphra_warnings Catch2::Catch2WithMain)
target_compile_definitions(ciphra_tests_medidor PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(ciphra_tests_medidor PRIVATE -Wno-mismatched-new-delete)
endif()
catch_discover_tests(ciphra_tests_medidor TEST_PREFIX "medidor." DISCOVERY_MODE PRE_TEST)

# Render dos estímulos de escuta (plano 04-06), só com as ferramentas ligadas.
if(CIPHRA_BUILD_TOOLS)
    add_executable(ciphra_tests_render test_render.cpp)
    target_include_directories(ciphra_tests_render PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(ciphra_tests_render PRIVATE ciphra_render_lib ciphra_core ciphra_warnings Catch2::Catch2WithMain)
    target_compile_definitions(ciphra_tests_render PRIVATE CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden")
    catch_discover_tests(ciphra_tests_render TEST_PREFIX "render." DISCOVERY_MODE PRE_TEST)
endif()

# Adaptador do plugin (plano 05-01): linka o shared code do juce_add_plugin (target CIPHRA, JUCEUtils.cmake).
if(CIPHRA_BUILD_PLUGIN AND CIPHRA_BUILD_TOOLS)
    add_executable(ciphra_tests_plugin
        test_plugin_params.cpp
        test_plugin_process.cpp
        test_plugin_estado.cpp
        test_plugin_portador.cpp
        test_plugin_tempo.cpp
        test_plugin_medidor.cpp
        test_plugin_ui.cpp
        test_plugin_lupa.cpp
        test_plugin_cargas.cpp
        test_plugin_presets.cpp
        test_plugin_contratos.cpp
        test_plugin_codec.cpp
        test_plugin_clap.cpp
        test_plugin_hosts.cpp
    )
    # Os módulos JUCE entram PRIVATE no CIPHRA: o teste usa os mesmos include dirs e definições
    # (JucePlugin_*, JUCE_MODULE_AVAILABLE_*) do shared code; os objetos vêm da lib estática.
    target_include_directories(ciphra_tests_plugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/plugin
        $<TARGET_PROPERTY:CIPHRA,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ciphra_tests_plugin PRIVATE $<TARGET_PROPERTY:CIPHRA,COMPILE_DEFINITIONS>)
    target_link_libraries(ciphra_tests_plugin PRIVATE CIPHRA ciphra_render_lib ciphra_warnings Catch2::Catch2WithMain)
    target_compile_definitions(ciphra_tests_plugin PRIVATE
        CIPHRA_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
        CIPHRA_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(ciphra_tests_plugin PRIVATE -Wno-mismatched-new-delete)
    endif()
    catch_discover_tests(ciphra_tests_plugin TEST_PREFIX "plugin." DISCOVERY_MODE PRE_TEST)
    # Plano 05-07 (AC-3): o PNG exportado lido por um leitor independente (zlib/struct do Python).
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME plugin.lupa_png_leitor_independente
                 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/png_check.py
                         $<TARGET_FILE:ciphra_tests_plugin> ${CMAKE_CURRENT_BINARY_DIR}/lupa_png_check.png)
        # Plano 06-03 (AC-1 = AC-T6 normativo): render do preset Padrão (caso oculto [.codec]) e depois MP3/AAC 128k
        # com ffmpeg e ρ₁ pelo oráculo (tools/codec/t6_codec.py). Fora da execução padrão (rótulo codec, ~1–2 min);
        # sem ffmpeg ou sem libmp3lame/aac o script sai com 77 → SKIP.
        add_test(NAME ciphra.t6.codec
                 COMMAND sh ${PROJECT_SOURCE_DIR}/tools/codec/t6.sh $<TARGET_FILE:ciphra_tests_plugin>
                         ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/codec/t6_codec.py)
        set_tests_properties(ciphra.t6.codec PROPERTIES LABELS codec SKIP_RETURN_CODE 77 TIMEOUT 600
                             ENVIRONMENT PYTHONUTF8=1) # Windows: print com ρ/Δ em cp1252 (run 52191862673)
        # Plano 06-05 (AC-1): o patch do AC-Q7 do roteiro em host simulado grava o WAV de referência, e o analisador
        # dos hosts reais (tools/hosts/analisar_loop.py) aprova a gravação limpa e reprova as sabotagens.
        add_test(NAME ciphra.hosts.analisador
                 COMMAND sh ${PROJECT_SOURCE_DIR}/tools/hosts/acq7.sh $<TARGET_FILE:ciphra_tests_plugin>
                         ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/hosts/testar_analisador.py
                         ${CMAKE_CURRENT_BINARY_DIR}/hosts)
        set_tests_properties(ciphra.hosts.analisador PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300
                             ENVIRONMENT PYTHONUTF8=1) # Windows: print com ρ/Δ em cp1252 (run 52191862673)
    endif()
endif()

# CIPHRA-Q (plano 05-04): executável próprio (dois targets JUCE não cabem no mesmo binário).
if(CIPHRA_BUILD_PLUGIN)
    # test_plugin_contratos.cpp e test_plugin_clap.cpp entram nos dois executáveis; CIPHRA_CONTRATOS_Q escolhe o processor (plano 06-01).
    add_executable(ciphra_tests_q test_plugin_q.cpp test_plugin_contratos.cpp test_plugin_clap.cpp)
    target_include_directories(ciphra_tests_q PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/plugin
        $<TARGET_PROPERTY:CIPHRAQ,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ciphra_tests_q PRIVATE $<TARGET_PROPERTY:CIPHRAQ,COMPILE_DEFINITIONS>
        CIPHRA_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs" CIPHRA_CONTRATOS_Q=1)
    target_link_libraries(ciphra_tests_q PRIVATE CIPHRAQ ciphra_warnings Catch2::Catch2WithMain)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(ciphra_tests_q PRIVATE -Wno-mismatched-new-delete)
    endif()
    catch_discover_tests(ciphra_tests_q TEST_PREFIX "q." DISCOVERY_MODE PRE_TEST)
endif()

# GCC 11–13: -Wmismatched-new-delete é falso positivo quando operator new/delete substituídos
# (rt_alloc_guard.h, sobre malloc/free) são inlinados no chamador; o #pragma do header não cobre
# o ponto de inlining (visto no CI ubuntu-22.04/gcc 11, plano 00-02). Só no executável de teste.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(ciphra_tests PRIVATE -Wno-mismatched-new-delete)
    target_compile_options(ciphra_tests_queda PRIVATE -Wno-mismatched-new-delete)
    target_compile_options(ciphra_tests_tinta PRIVATE -Wno-mismatched-new-delete)
    target_compile_options(ciphra_tests_golpe PRIVATE -Wno-mismatched-new-delete)
    target_compile_options(ciphra_tests_fundicao PRIVATE -Wno-mismatched-new-delete)
endif()

# Plano 06-06 (AC-2): a tag da Release tem de bater com project(CIPHRA VERSION ...); tag divergente falha.
find_program(CIPHRA_BASH bash)
if(CIPHRA_BASH)
    add_test(NAME ciphra.release.versao_igual
             COMMAND ${CIPHRA_BASH} ${PROJECT_SOURCE_DIR}/scripts/versao_da_tag.sh v${PROJECT_VERSION}-beta.1)
    add_test(NAME ciphra.release.versao_divergente
             COMMAND ${CIPHRA_BASH} ${PROJECT_SOURCE_DIR}/scripts/versao_da_tag.sh v99.0.0)
    set_tests_properties(ciphra.release.versao_divergente PROPERTIES WILL_FAIL TRUE)
endif()

# Plano 06-06 (AC-3, AC-4): pares PT/EN dos docs do tester, links internos e issue forms (PyYAML; sem ele, SKIP).
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME ciphra.docs.pares COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/docs/conferir_docs.py pares links)
    add_test(NAME ciphra.docs.formularios COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/docs/conferir_docs.py formularios)
    set_tests_properties(ciphra.docs.formularios PROPERTIES SKIP_RETURN_CODE 77)
endif()

# Windows: manifesto com code page ativa UTF-8 em todo executável de teste (nomes de teste com acento; plano 06-06).
if(WIN32)
    foreach(alvo ciphra_tests ciphra_tests_queda ciphra_tests_tinta ciphra_tests_golpe ciphra_tests_fundicao
                 ciphra_tests_analise ciphra_tests_medidor ciphra_tests_render ciphra_tests_plugin ciphra_tests_q)
        if(TARGET ${alvo})
            target_sources(${alvo} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/utf8.manifest)
        endif()
    endforeach()
endif()

# MSVC: pilha de 8 MB nos executáveis de teste (igual ao padrão do Linux). Os testes de estado criam até 3
# CIPHRAProcessor (~570 KB cada) como variáveis locais, o que estoura a pilha padrão de 1 MB do Windows (run 52191862673).
# Os hosts criam o processador no heap (createPluginFilter), então o plugin não depende disto.
if(MSVC)
    foreach(alvo ciphra_tests ciphra_tests_queda ciphra_tests_tinta ciphra_tests_golpe ciphra_tests_fundicao
                 ciphra_tests_analise ciphra_tests_medidor ciphra_tests_render ciphra_tests_plugin ciphra_tests_q)
        if(TARGET ${alvo})
            target_link_options(${alvo} PRIVATE /STACK:8388608)
        endif()
    endforeach()
endif()
