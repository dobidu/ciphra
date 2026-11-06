// Testes de src/core/comum/ — plano 00-01, AC-2 (infraestrutura de AC-RT1).
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "propriedades.h"

#include "comum/FifoSpsc.h"
#include "comum/Prng.h"
#include "comum/TriploBuffer.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

using namespace ciphra;

namespace
{
constexpr std::uint64_t kOperacoes = 1'000'000; // plano 00-01, AC-2: 10^6 operações
}

// ---------------------------------------------------------------- Prng

TEST_CASE("Prng SplitMix64 bate com a referência", "[comum][prng]")
{
    // Vetores gerados por implementação independente em Python a partir das constantes de
    // splitmix64.c (Vigna, F15); 0xe220a8397b1dcdaf é a 1ª saída para semente 0.
    constexpr std::array<std::uint64_t, 5> s0{0xe220a8397b1dcdafULL, 0x6e789e6aa1b965f4ULL, 0x06c45d188009454fULL,
                                              0xf88bb8a8724c81ecULL, 0x1b39896a51a8749bULL};
    constexpr std::array<std::uint64_t, 5> s1234567{0x599ed017fb08fc85ULL, 0x2c73f08458540fa5ULL,
                                                    0x883ebce5a3f27c77ULL, 0x3fbef740e9177b3fULL,
                                                    0xe3b8346708cb5ecdULL};
    comum::Prng a(0), b(1234567);
    for (std::size_t i = 0; i < 5; ++i)
    {
        REQUIRE(a.proximo() == s0[i]);
        REQUIRE(b.proximo() == s1234567[i]);
    }
}

TEST_CASE("Prng é determinístico e uniforme01 fica em [0,1)", "[comum][prng]")
{
    comum::Prng a(42), b(42);
    double soma = 0.0;
    for (int i = 0; i < 100000; ++i)
    {
        const double u = a.uniforme01();
        REQUIRE(u == b.uniforme01());
        REQUIRE(u >= 0.0);
        REQUIRE(u < 1.0);
        soma += u;
    }
    const double media = soma / 100000.0;
    REQUIRE(media > 0.49);
    REQUIRE(media < 0.51);
    static_assert(comum::Prng(0).proximo() == 0xe220a8397b1dcdafULL, "constexpr");
}

// ---------------------------------------------------------------- guarda de alocação

TEST_CASE("Guarda de alocação conta só a thread RT", "[comum][rt]")
{
    if (!teste::guardaAtiva)
        SKIP("build com sanitizer: guarda de alocação desligada");
    // Chamada direta de ::operator new: ao contrário de uma new-expression, não pode ser
    // elidida pelo otimizador ([expr.new]/10 permite elidir só new-expressions).
    const auto antes = teste::alocacoesRt();
    ::operator delete(::operator new(16)); // thread não marcada
    REQUIRE(teste::alocacoesRt() == antes);
    {
        teste::ScopedThreadRt rt;
        ::operator delete(::operator new(16));
    }
    REQUIRE(teste::alocacoesRt() == antes + 1);
}

// ---------------------------------------------------------------- TriploBuffer

namespace
{
struct Carga
{
    std::uint64_t seq = 0;
    std::vector<std::uint64_t> dados; // capacidade fixada em prepare (SPEC §5)
};
} // namespace

TEST_CASE("TriploBuffer: sem leitura rasgada, sem duplicação, última publicação visível", "[comum][triplo]")
{
    comum::TriploBuffer<Carga> tb;
    Carga modelo;
    modelo.dados.assign(64, 0);
    tb.prepare(modelo);

    std::atomic<std::uint64_t> alocRt{0};
    std::atomic<bool> rasgado{false}, duplicado{false};
    std::atomic<std::uint64_t> ultimoVisto{0}, entregas{0};

    std::thread leitor([&] {
        teste::ScopedThreadRt rt;
        const auto antes = teste::alocacoesRt();
        std::uint64_t ultimo = 0;
        while (ultimo < kOperacoes)
        {
            if (!tb.atualizar())
                continue;
            const Carga& c = tb.leitura();
            for (auto v : c.dados)
                if (v != c.seq)
                    rasgado = true;
            if (c.seq <= ultimo)
                duplicado = true;
            ultimo = c.seq;
            entregas.fetch_add(1, std::memory_order_relaxed);
        }
        ultimoVisto = ultimo;
        alocRt = teste::alocacoesRt() - antes;
    });

    std::thread escritor([&] {
        for (std::uint64_t s = 1; s <= kOperacoes; ++s)
        {
            Carga& c = tb.escrita();
            c.seq = s;
            for (auto& v : c.dados) // escreve sem realocar
                v = s;
            tb.publicar();
        }
    });

    escritor.join();
    leitor.join();

    REQUIRE_FALSE(rasgado.load());
    REQUIRE_FALSE(duplicado.load());
    REQUIRE(ultimoVisto.load() == kOperacoes);
    REQUIRE(entregas.load() >= 1);
    REQUIRE(alocRt.load() == 0);
    // Sem publicação nova, atualizar() não entrega de novo.
    REQUIRE_FALSE(tb.atualizar());
}

// ---------------------------------------------------------------- FifoSpsc

TEST_CASE("FifoSpsc DescartarMaisNovo: ordem preservada e recebidos + descartes = enviados", "[comum][fifo]")
{
    auto fifo = std::make_unique<comum::FifoSpsc<std::uint64_t, 1024>>();
    std::atomic<bool> fim{false}, foraDeOrdem{false};
    std::atomic<std::uint64_t> recebidos{0}, alocRt{0};
    std::uint64_t enviadosOk = 0;

    std::thread consumidor([&] {
        teste::ScopedThreadRt rt;
        const auto antes = teste::alocacoesRt();
        std::uint64_t ultimo = 0, v = 0, n = 0;
        for (;;)
        {
            if (fifo->consumir(v))
            {
                if (v <= ultimo)
                    foraDeOrdem = true;
                ultimo = v;
                ++n;
            }
            else if (fim.load(std::memory_order_acquire) && fifo->tamanhoAproximado() == 0)
                break;
        }
        recebidos = n;
        alocRt = teste::alocacoesRt() - antes;
    });

    for (std::uint64_t s = 1; s <= kOperacoes; ++s)
        if (fifo->enviar(s))
            ++enviadosOk;
    fim.store(true, std::memory_order_release);
    consumidor.join();

    REQUIRE_FALSE(foraDeOrdem.load());
    REQUIRE(recebidos.load() == enviadosOk);
    REQUIRE(enviadosOk + fifo->descartes() == kOperacoes);
    REQUIRE(alocRt.load() == 0);
}

TEST_CASE("FifoSpsc DescartarMaisNovo: cheia descarta o novo sem bloquear", "[comum][fifo]")
{
    comum::FifoSpsc<int, 4> f;
    for (int i = 0; i < 4; ++i)
        REQUIRE(f.enviar(i));
    REQUIRE_FALSE(f.enviar(99));
    REQUIRE(f.descartes() == 1);
    int v = -1;
    for (int i = 0; i < 4; ++i)
    {
        REQUIRE(f.consumir(v));
        REQUIRE(v == i);
    }
    REQUIRE_FALSE(f.consumir(v));
}

TEST_CASE("FifoSpsc Coalescer: só o último vale e ele sempre chega", "[comum][fifo]")
{
    using Fifo = comum::FifoSpsc<std::uint64_t, 8, comum::Politica::Coalescer>;
    auto fifo = std::make_unique<Fifo>();
    std::atomic<bool> chegouUltimo{false}, foraDeOrdem{false};
    std::atomic<std::uint64_t> alocRt{0};

    std::thread consumidor([&] {
        teste::ScopedThreadRt rt;
        const auto antes = teste::alocacoesRt();
        std::uint64_t ultimo = 0, v = 0;
        while (ultimo < kOperacoes)
        {
            if (fifo->consumirUltimo(v))
            {
                if (v <= ultimo)
                    foraDeOrdem = true;
                ultimo = v;
            }
        }
        alocRt = teste::alocacoesRt() - antes;
        chegouUltimo = true;
    });

    {
        teste::ScopedThreadRt rt; // o produtor também é RT (pedidos vindos do audio, SPEC §5)
        for (std::uint64_t s = 1; s <= kOperacoes; ++s)
            fifo->enviar(s);
        while (!chegouUltimo.load(std::memory_order_acquire))
            fifo->bombear(); // em produção: uma chamada por bloco
    }
    consumidor.join();

    REQUIRE_FALSE(foraDeOrdem.load());
    REQUIRE(chegouUltimo.load());
    REQUIRE(alocRt.load() == 0);
}

TEST_CASE("FifoSpsc Coalescer: pendente é substituído pelo mais novo", "[comum][fifo]")
{
    comum::FifoSpsc<int, 2, comum::Politica::Coalescer> f;
    REQUIRE(f.enviar(1));
    REQUIRE(f.enviar(2));
    REQUIRE_FALSE(f.enviar(3)); // vira pendente
    REQUIRE_FALSE(f.enviar(4)); // substitui o pendente
    int v = 0;
    REQUIRE(f.consumirUltimo(v));
    REQUIRE(v == 2);
    f.bombear();
    REQUIRE(f.consumirUltimo(v));
    REQUIRE(v == 4);
    REQUIRE_FALSE(f.consumirUltimo(v));
}

// ---------------------------------------------------------------- propriedades.h

namespace
{
// Módulo trivial (ganho) só para exercitar o template da base 17 §3.
struct Ganho
{
    float g = 0.5f;
};
struct AdaptadorGanho
{
    using Modulo = Ganho;
    static void prepare(Ganho&, double, int, int) {}
    static void reset(Ganho&) {}
    static void process(Ganho& m, float* const* canais, int numCanais, int n) noexcept
    {
        if (canais == nullptr || n <= 0)
            return;
        for (int c = 0; c < numCanais; ++c)
        {
            if (canais[c] == nullptr)
                continue;
            for (int i = 0; i < n; ++i)
            {
                const float v = canais[c][i] * m.g;
                canais[c][i] = (v > 1.0e6f) ? 1.0e6f : (v < -1.0e6f ? -1.0e6f : v);
            }
        }
    }
};
} // namespace

TEST_CASE("propriedades.h roda sobre um módulo linear", "[comum][propriedades]")
{
    Ganho g;
    teste::ConfigPropriedades cfg;
    cfg.linear = true;
    teste::verificarPropriedades<AdaptadorGanho>(g, cfg);
}

TEST_CASE("TriploBuffer::temNovo: avisa sem trocar de slot (ADR-016)", "[comum][triplo]")
{
    comum::TriploBuffer<Carga> tb;
    Carga modelo;
    modelo.dados.assign(8, 0);
    tb.prepare(modelo);
    CHECK_FALSE(tb.temNovo());
    tb.escrita().seq = 1;
    tb.publicar();
    CHECK(tb.temNovo());
    CHECK(tb.leitura().seq == 0); // temNovo não troca
    CHECK(tb.temNovo());
    REQUIRE(tb.atualizar());
    CHECK(tb.leitura().seq == 1);
    CHECK_FALSE(tb.temNovo());

    // Com escritor em outra thread: depois de temNovo() == true, atualizar() entrega publicação nova.
    std::atomic<bool> fim{false};
    std::thread escritor([&] {
        for (std::uint64_t s = 2; s < 20002; ++s)
        {
            tb.escrita().seq = s;
            tb.publicar();
        }
        fim = true;
    });
    std::uint64_t ultimo = 1;
    bool falhou = false;
    while (!fim.load() || tb.temNovo())
        if (tb.temNovo())
        {
            if (!tb.atualizar() || tb.leitura().seq <= ultimo)
                falhou = true;
            ultimo = tb.leitura().seq;
        }
    escritor.join();
    CHECK_FALSE(falhou);
    CHECK(ultimo == 20001);
}
