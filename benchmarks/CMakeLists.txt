# Benchmark de pior caso (plano 06-02; ACCEPTANCE AC-P1; base 17 T5). Roda o shared code do juce_add_plugin, como
# os testes do plugin (tests/CMakeLists.txt) e tools/docs.
add_executable(CIPHRA_bench bench.cpp)
target_include_directories(CIPHRA_bench PRIVATE ${PROJECT_SOURCE_DIR}/src/plugin $<TARGET_PROPERTY:CIPHRA,INCLUDE_DIRECTORIES>)
target_compile_definitions(CIPHRA_bench PRIVATE $<TARGET_PROPERTY:CIPHRA,COMPILE_DEFINITIONS>
    CIPHRA_GOLDEN_DIR="${PROJECT_SOURCE_DIR}/tests/golden"
    CIPHRA_BUILD_TYPE="$<CONFIG>"
    CIPHRA_CXX_FLAGS="${CMAKE_CXX_FLAGS} $<$<CONFIG:Release>:${CMAKE_CXX_FLAGS_RELEASE}>$<$<CONFIG:RelWithDebInfo>:${CMAKE_CXX_FLAGS_RELWITHDEBINFO}>$<$<CONFIG:Debug>:${CMAKE_CXX_FLAGS_DEBUG}>")
target_link_libraries(CIPHRA_bench PRIVATE CIPHRA ciphra_warnings)

# Fumaça: só exige saída 0 e JSON válido. Nenhum limiar de tempo em teste automático (tempo é ruidoso; o AC-P1 é
# julgado pela rodada completa, TESTING.md T6).
if(CIPHRA_BUILD_TESTS)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME ciphra.bench.fumaca
                 COMMAND ${CMAKE_COMMAND} -E env sh -c
                         "$<TARGET_FILE:CIPHRA_bench> --rapido --json bench_fumaca.json && ${Python3_EXECUTABLE} -m json.tool bench_fumaca.json > /dev/null"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(ciphra.bench.fumaca PROPERTIES LABELS bench TIMEOUT 600)
    endif()
endif()
