#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace ciphra::comum
{

// Triplo buffer de slots fixos: um escritor (FUNDIÇÃO) e um leitor (audio).
// SPEC §5 (Molde, ImageTable, Amostra); base 20 C3 e C6.
//
// Semântica "o mais novo vence": publicações intermediárias que o leitor não chegou
// a ver são substituídas (por projeto). Garantias testadas em tests/test_comum.cpp:
//  - o leitor nunca vê um slot em escrita (sem leitura rasgada);
//  - uma publicação nunca é entregue duas vezes (atualizar() devolve true uma vez por troca);
//  - a última publicação sempre fica visível ao leitor.
//
// Estado num único std::atomic<uint32_t>: bits 0–1 = índice do slot intermediário,
// bit 2 = "novo" (padrão clássico de triple buffer com troca atômica; [recomendação] base 20 C6).
// Nenhuma operação aloca, bloqueia ou faz laço de espera (base 20 A1–A3).
template <typename T>
class TriploBuffer
{
public:
    TriploBuffer() = default;
    TriploBuffer(const TriploBuffer&) = delete;
    TriploBuffer& operator=(const TriploBuffer&) = delete;

    // Fora do audio thread. Copia o modelo para os 3 slots: a capacidade de cada slot
    // (ex.: vetores de tamanho máximo) é fixada aqui e não muda depois.
    void prepare(const T& modelo)
    {
        for (auto& s : slots)
            s = modelo;
        escrita_ = 0;
        leitura_ = 2;
        estado.store(1u, std::memory_order_release);
    }

    // ---- lado do escritor (uma única thread) ----

    // Slot exclusivo do escritor; preencher e depois chamar publicar().
    T& escrita() noexcept { return slots[escrita_]; }

    void publicar() noexcept
    {
        const std::uint32_t antigo =
            estado.exchange(escrita_ | bitNovo, std::memory_order_acq_rel);
        escrita_ = antigo & mascaraIndice;
    }

    // ---- lado do leitor (uma única thread, ex.: início do bloco de áudio) ----

    // Troca para a publicação mais nova, se houver. Devolve true se trocou.
    bool atualizar() noexcept
    {
        if ((estado.load(std::memory_order_relaxed) & bitNovo) == 0)
            return false;
        const std::uint32_t antigo = estado.exchange(leitura_, std::memory_order_acq_rel);
        leitura_ = antigo & mascaraIndice;
        return true;
    }

    const T& leitura() const noexcept { return slots[leitura_]; }

    // Há publicação que o leitor ainda não pegou? Só lê o estado (não troca de slot), para o leitor
    // terminar de usar o slot atual antes de `atualizar()` (ADR-016: troca de Amostra no GOLPE).
    // Acquire, como o exchange de `atualizar()`. Pode mudar de false para true a qualquer momento;
    // de true para false só pelo próprio leitor.
    bool temNovo() const noexcept { return (estado.load(std::memory_order_acquire) & bitNovo) != 0; }

private:
    static constexpr std::uint32_t mascaraIndice = 0x3u;
    static constexpr std::uint32_t bitNovo = 0x4u;

    static_assert(std::atomic<std::uint32_t>::is_always_lock_free); // base 20 C1

    std::array<T, 3> slots{};
    alignas(64) std::atomic<std::uint32_t> estado{1u};
    alignas(64) std::uint32_t escrita_ = 0; // só o escritor
    alignas(64) std::uint32_t leitura_ = 2; // só o leitor
};

} // namespace ciphra::comum
