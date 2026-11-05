add_executable(ciphra_tests
    test_comum.cpp
)
target_include_directories(ciphra_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_tests PRIVATE ciphra_core ciphra_warnings Catch2::Catch2WithMain)

include(${Catch2_SOURCE_DIR}/extras/Catch.cmake)
# Prefixo "comum." nos nomes para `ctest -R comum`.
catch_discover_tests(ciphra_tests TEST_PREFIX "comum." DISCOVERY_MODE PRE_TEST)
