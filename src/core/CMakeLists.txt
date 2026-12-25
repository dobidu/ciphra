# ciphra_core: DSP puro, sem JUCE (CLAUDE.md, "DSP puro em src/core/").
# Não adicionar target_link_libraries para juce:: aqui; o teste nm do 00-01 verifica isto.
add_library(ciphra_core STATIC
    ciphra_core.cpp
    queda/Plano.cpp
    queda/Agendador.cpp
    queda/Caos.cpp
    tinta/ImageTable.cpp
    tinta/BancoOsc.cpp
    tinta/EscritaPositivo.cpp
    tinta/BancoBP.cpp
    tinta/EscritaEntalhe.cpp
    tinta/EscritaSubstituicao.cpp
    tinta/DetectorBanda.cpp
    tinta/Escrita.cpp
    golpe/Voz.cpp
    golpe/Niveis.cpp
    golpe/PoolVozes.cpp
    analise/Legibilidade.cpp
    analise/Margem.cpp
)
target_include_directories(ciphra_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(ciphra_core PUBLIC cxx_std_20)
target_link_libraries(ciphra_core PRIVATE ciphra_warnings)
