#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace ciphra::comum
{

// Política de transbordo obrigatória (base 20 C5): o produtor nunca espera.
enum class Politica
{
    // FIFO cheia: o item novo é descartado e contado. Uso: golpes e blocos para a UI (SPEC §5, base 20 C6).
    DescartarMaisNovo,
    // Só o último pedido vale. FIFO cheia: o item fica guardado em um "pendente" local do
    // produtor (substituído pelo seguinte) e é reenviado em enviar()/bombear().
    // O consumidor usa consumirUltimo(). Uso: pedidos de reconstrução à FUNDIÇÃO (SPEC §5).
    Coalescer
};

// FIFO lock-free de um produtor e um consumidor, anel de tamanho potência de 2.
// Índices monotônicos de 64 bits com acquire/release (base 20 C2). Sem alocação: o anel é
// membro (std::array). T trivialmente copiável para que cópia não aloque nem lance.
template <typename T, std::size_t N, Politica P = Politica::DescartarMaisNovo>
class FifoSpsc
{
    static_assert(N >= 2 && (N & (N - 1)) == 0, "N deve ser potência de 2");
    static_assert(std::is_trivially_copyable_v<T>, "T deve ser trivialmente copiável (base 20 A1)");
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free); // base 20 C1

public:
    static constexpr std::size_t capacidade = N;

    // ---- produtor ----

    // Devolve true se o item entrou no anel agora.
    bool enviar(const T& item) noexcept
    {
        if constexpr (P == Politica::Coalescer)
        {
            temPendente = false; // o item novo substitui qualquer pendente
            if (empurrar(item))
                return true;
            pendente = item;
            temPendente = true;
            descartes_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        else
        {
            if (empurrar(item))
                return true;
            descartes_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
    }

    // Coalescer: tenta reenviar o pendente. Chamar uma vez por bloco no produtor.
    void bombear() noexcept
    {
        if constexpr (P == Politica::Coalescer)
        {
            if (temPendente && empurrar(pendente))
                temPendente = false;
        }
    }

    // ---- consumidor ----

    bool consumir(T& saida) noexcept
    {
        const std::uint64_t t = cauda.load(std::memory_order_relaxed);
        if (t == cabeca.load(std::memory_order_acquire))
            return false;
        saida = anel[t & (N - 1)];
        cauda.store(t + 1, std::memory_order_release);
        return true;
    }

    // Consome até o instante da chamada e devolve só o último item. Devolve false se estava vazia.
    // Limitado: fotografa a cabeça uma vez, então lê no máximo N itens mesmo com o produtor ativo
    // (sem laço ilimitado; base 20 A3).
    bool consumirUltimo(T& saida) noexcept
    {
        const std::uint64_t t = cauda.load(std::memory_order_relaxed);
        const std::uint64_t h = cabeca.load(std::memory_order_acquire);
        if (t == h)
            return false;
        saida = anel[(h - 1) & (N - 1)];
        cauda.store(h, std::memory_order_release);
        return true;
    }

    // Leituras aproximadas (diagnóstico/UI).
    std::size_t tamanhoAproximado() const noexcept
    {
        // Lê a cauda antes da cabeça: como cauda ≤ cabeça em qualquer instante e ambas só crescem,
        // a cabeça lida depois é ≥ a cauda lida antes, então a diferença nunca dá underflow (RT-01).
        const std::uint64_t t = cauda.load(std::memory_order_acquire);
        const std::uint64_t h = cabeca.load(std::memory_order_acquire);
        return static_cast<std::size_t>(h - t);
    }
    std::uint64_t descartes() const noexcept { return descartes_.load(std::memory_order_relaxed); }

private:
    bool empurrar(const T& item) noexcept
    {
        const std::uint64_t h = cabeca.load(std::memory_order_relaxed);
        if (h - cauda.load(std::memory_order_acquire) >= N)
            return false;
        anel[h & (N - 1)] = item;
        cabeca.store(h + 1, std::memory_order_release);
        return true;
    }

    std::array<T, N> anel{};
    alignas(64) std::atomic<std::uint64_t> cabeca{0}; // escrito só pelo produtor
    alignas(64) std::atomic<std::uint64_t> cauda{0};  // escrito só pelo consumidor
    alignas(64) std::atomic<std::uint64_t> descartes_{0};
    T pendente{};             // só o produtor (Coalescer)
    bool temPendente = false; // só o produtor (Coalescer)
};

} // namespace ciphra::comum
