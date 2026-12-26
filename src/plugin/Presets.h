#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <initializer_list>
#include <utility>

// Presets de fábrica (R14, AC-F3, ADR-020; plano 05-08, ADR-031 (3)): programas do AudioProcessor. Cada preset é uma
// lista (ID de PARAMS, valor real; escolhas pelo índice); os parâmetros fora da lista voltam ao padrão de PARAMS. Os
// presets usam a imagem e a amostra padrão (rosto64 e a amostra de teste) [recomendação]. Nenhum ID novo.
namespace ciphra::plugin::presets
{

struct Valor
{
    const char* id;
    float v;
};

struct Preset
{
    const char* nome; // UTF-8
    std::initializer_list<Valor> valores;
};

int quantos() noexcept;
const Preset& preset(int i) noexcept; // i fora da faixa → o primeiro
juce::String nome(int i);

// Message thread: aplica o preset nos parâmetros (setValueNotifyingHost; padrão de PARAMS para os ausentes).
void aplicar(juce::AudioProcessorValueTreeState& apvts, int i);

} // namespace ciphra::plugin::presets
