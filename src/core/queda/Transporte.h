#pragma once

#include <cstdint>
#include <optional>
#include <type_traits>

namespace ciphra::queda
{

// Espelho mínimo de juce::AudioPlayHead::PositionInfo no núcleo, sem JUCE (CLAUDE.md, "DSP puro").
// SPEC §3.5: descreve o tempo no INÍCIO do bloco; todo campo pode faltar (F7).
// Na JUCE 9.0.5 getIsPlaying/getIsLooping devolvem bool, não Optional (FONTES S4), por isso
// `tocando` e `emLoop` são bool. O adaptador (fase 05) preenche isto uma vez por bloco.
struct Transporte
{
    struct Loop
    {
        double inicioPpq = 0.0;
        double fimPpq = 0.0;
    };

    // false quando o host não deu PositionInfo neste bloco (getPosition() vazio).
    bool disponivel = false;

    std::optional<std::int64_t> timeInSamples;
    std::optional<double> ppq;
    std::optional<double> bpm;
    std::optional<double> ppqUltimoCompasso;
    std::optional<int> compassoNum; // fórmula de compasso; ausente → 4/4 (SPEC não fixa; ver README-Queda)
    std::optional<int> compassoDen;
    std::optional<Loop> loop;

    bool tocando = false;
    bool emLoop = false;
};

// Copiado por valor a cada bloco no audio thread: não pode ter construtor/destrutor não trivial.
static_assert(std::is_trivially_copyable_v<Transporte>);

} // namespace ciphra::queda
