# Capturas da documentação (README): roda o próprio plugin (shared code do juce_add_plugin, como os testes).
add_executable(ciphra_capturas capturas.cpp)
target_include_directories(ciphra_capturas PRIVATE ${PROJECT_SOURCE_DIR}/src/plugin $<TARGET_PROPERTY:CIPHRA,INCLUDE_DIRECTORIES>)
target_compile_definitions(ciphra_capturas PRIVATE $<TARGET_PROPERTY:CIPHRA,COMPILE_DEFINITIONS>)
target_link_libraries(ciphra_capturas PRIVATE CIPHRA ciphra_warnings)
