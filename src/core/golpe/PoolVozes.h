#pragma once

#include "Amostra.h"
#include "Variacao.h"
#include "Voz.h"
#include "comum/TriploBuffer.h"
#include "queda/Agendador.h"

#include <array>
#include <atomic>
#include <cstdint>

namespace ciphra::golpe
{

// Pool de vozes do GOLPE (SPEC §3.6; ADR-016). Plano 03-03.
//  - 32 vozes audíveis; o 33.º golpe rouba a mais antiga, que recebe fade de 1 ms num dos 8 slots
//    extras de fade. Sem slot livre, o golpe é descartado e contado (base 20 C5).
//  - Disparo sample-accurate no offset do EventoGolpe (o bloco é segmentado nos disparos).
//  - Variação por golpe pela semente e pelo índice do golpe desde o reset (Variacao.h).
//  - Troca de Amostra (ADR-016 item 4, com a emenda RT-12): com publicação nova, todas as vozes
//    soltam (fade de 1 ms) e golpes novos são descartados e contados; `atualizar()` no início do
//    primeiro bloco com o pool vazio (≤ 1 ms + 1 bloco), porque o slot antigo volta ao escritor.
class PoolVozes
{
public:
    static constexpr int VOZES = 32;      // SPEC §3.6
    static constexpr int SLOTS_FADE = 8;  // [recomendação]: roubos dentro de 1 ms são raros
    static constexpr int SLOTS = VOZES + SLOTS_FADE;

    void prepare(double fs, int maxBlock) noexcept;
    void reset() noexcept;

    // Só em prepare, com o processamento parado (mesmo contrato do RT-06).
    void ligarAmostras(comum::TriploBuffer<Amostra>* amostras) noexcept { amostras_ = amostras; }
    // Audio thread, no início do bloco (contrato do adaptador, como RT-06/RT-07).
    void setParametros(const ParamsGolpe& p) noexcept { par_ = p; }

    // Audio thread. Soma a voz interna em `saida` (mono; nula → só avança). Eventos ordenados por
    // offset (como o Agendador entrega); offset fora de [0, n) é limitado à faixa.
    void process(const queda::EventoGolpe* eventos, int nEventos, float* saida, int n) noexcept;

    [[nodiscard]] int ativas() const noexcept;      // vozes tocando (inclui as em fade)
    [[nodiscard]] std::uint64_t golpes() const noexcept { return indice_; }
    [[nodiscard]] std::uint64_t roubos() const noexcept { return roubos_.load(std::memory_order_relaxed); }
    [[nodiscard]] std::uint64_t descartados() const noexcept { return descartados_.load(std::memory_order_relaxed); }
    [[nodiscard]] bool trocaPendente() const noexcept { return trocaPendente_; }

private:
    void disparar(const queda::EventoGolpe& e) noexcept;
    void tocar(float* saida, int n) noexcept;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    ParamsGolpe par_{};
    comum::TriploBuffer<Amostra>* amostras_ = nullptr;
    bool trocaPendente_ = false;

    std::array<Voz, SLOTS> vozes_{};
    std::array<std::uint64_t, SLOTS> ordem_{}; // índice do golpe de cada slot (roubo: menor)
    std::uint64_t indice_ = 0;                 // golpes recebidos desde o reset

    static_assert(std::atomic<std::uint64_t>::is_always_lock_free); // base 20 C1
    std::atomic<std::uint64_t> roubos_{0};
    std::atomic<std::uint64_t> descartados_{0};
};

} // namespace ciphra::golpe
