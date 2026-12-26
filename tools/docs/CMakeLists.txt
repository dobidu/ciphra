# Capturas da documentação (README): roda o próprio plugin (shared code do juce_add_plugin, como os testes).
add_executable(ciphra_capturas capturas.cpp)
target_include_directories(ciphra_capturas PRIVATE ${PROJECT_SOURCE_DIR}/src/plugin $<TARGET_PROPERTY:CIPHRA,INCLUDE_DIRECTORIES>)
target_compile_definitions(ciphra_capturas PRIVATE $<TARGET_PROPERTY:CIPHRA,COMPILE_DEFINITIONS>)
target_link_libraries(ciphra_capturas PRIVATE CIPHRA ciphra_warnings)

# Editor E6 do CIPHRA-Q (plano 05-06): binário próprio, com o shared code do CIPHRAQ.
add_executable(ciphra_capturas_q capturas_q.cpp)
target_include_directories(ciphra_capturas_q PRIVATE ${PROJECT_SOURCE_DIR}/src/plugin $<TARGET_PROPERTY:CIPHRAQ,INCLUDE_DIRECTORIES>)
target_compile_definitions(ciphra_capturas_q PRIVATE $<TARGET_PROPERTY:CIPHRAQ,COMPILE_DEFINITIONS>)
target_link_libraries(ciphra_capturas_q PRIVATE CIPHRAQ ciphra_warnings)
