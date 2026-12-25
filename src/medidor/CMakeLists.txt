# ciphra_medidor: thread do medidor ao vivo (ADR-028, AC-L3), sem JUCE. Plano 05-05.
find_package(Threads REQUIRED)
add_library(ciphra_medidor STATIC
    Medidor.cpp
)
target_include_directories(ciphra_medidor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ciphra_medidor PUBLIC ciphra_core Threads::Threads PRIVATE ciphra_warnings)
