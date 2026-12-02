#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include "queda/Agendador.h"

#include <array>
#include <atomic>
#include <cstdint>

// MIDI out dos golpes, comum ao CIPHRA e ao CIPHRA-Q (plano 05-04). Audio thread, sem alocação.
// - Orçamento R3a: só escreve o que cabe nos 2048 B que os wrappers reservam (FONTES S2), descontado o que já está
//   no MidiBuffer (MIDI in repassado). Excesso descartado e contado. A capacidade do juce::Array não é pública.
// - Golpe = note-on na amostra do golpe + note-off na amostra seguinte ("one-shot" de percussão) [recomendação] (05-01).
//   Note-off que cai depois do fim do bloco fica pendente e sai na amostra 0 do bloco seguinte, com prioridade:
//   o MIDI out não depende do tamanho de bloco.
// - liberarPendentes também roda em bypass (RT-20): nenhuma nota fica presa.
namespace ciphra::plugin
{

class SaidaMidi
{
public:
    static constexpr int BYTES_RESERVADOS = 2048; // wrappers VST3/AU/AUv3/AAX (FONTES S2, F12)
    static constexpr int BYTES_POR_MENSAGEM = 9;  // 4 (posição) + 2 (tamanho) + 3 (bytes MIDI)
    static constexpr int BYTES_POR_GOLPE = 2 * BYTES_POR_MENSAGEM;
    static constexpr int CAPACIDADE = BYTES_RESERVADOS / BYTES_POR_GOLPE; // = B do R3a (113)

    void reset() noexcept { nPendentes_ = 0; }

    // Note-offs pendentes na amostra 0 (os que couberem; o resto segue pendente).
    void liberarPendentes(juce::MidiBuffer& midi) noexcept;

    // Pendentes primeiro e, se `ligado`, os golpes do bloco (n amostras).
    void escrever(juce::MidiBuffer& midi, const queda::EventoGolpe* eventos, int nEventos, int n, bool ligado) noexcept;

    std::uint64_t descartados() const noexcept { return descartados_.load(std::memory_order_relaxed); }
    int pendentes() const noexcept { return nPendentes_; }

private:
    std::array<std::uint8_t, CAPACIDADE> pendentes_{};
    int nPendentes_ = 0;
    std::atomic<std::uint64_t> descartados_{0};
};

} // namespace ciphra::plugin
