# ciphra_fundicao: thread de trabalho (SPEC §2, §5; ADR-010), sem JUCE. Plano 04-05.
find_package(Threads REQUIRED)
add_library(ciphra_fundicao STATIC
    Fundicao.cpp
    ReamostraImagem.cpp
)
target_include_directories(ciphra_fundicao PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_fundicao PUBLIC ciphra_core Threads::Threads PRIVATE ciphra_warnings)
