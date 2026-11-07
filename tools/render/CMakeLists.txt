# Ferramenta offline de render dos estímulos de escuta (plano 04-06). Só o núcleo; sem JUCE.
add_library(ciphra_render_lib STATIC Render.cpp)
target_include_directories(ciphra_render_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_render_lib PUBLIC ciphra_core PRIVATE ciphra_warnings)

add_executable(ciphra_render ciphra_render.cpp)
target_link_libraries(ciphra_render PRIVATE ciphra_render_lib ciphra_warnings)
target_compile_definitions(ciphra_render PRIVATE CIPHRA_GOLDEN_DIR="${PROJECT_SOURCE_DIR}/tests/golden")
