// RT da Voz do GOLPE — plano 03-01, AC-4 (= AC-RT1, AC-RT2).
#include "rt_alloc_guard.h"
#include "golpe_teste.h"

#include "comum/TriploBuffer.h"
#include "golpe/Niveis.h"
#include "golpe/Voz.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <memory>
#include <type_traits>
#include <vector>

using namespace ciphra;

static_assert(noexcept(std::declval<golpe::Voz&>().process(nullptr, 0)), "process precisa ser noexcept (base 20 A5)");
static_assert(noexcept(std::declval<golpe::Voz&>().disparar(nullptr, golpe::ParamsVoz{})));
static_assert(noexcept(std::declval<golpe::Voz&>().soltar()));

TEST_CASE("AC-RT1: 0 alocações com disparos, fim de amostra e fades (Amostra por triplo buffer)", "[golpe][rt]")
{
    auto tb = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    {
        auto vazio = std::make_unique<golpe::Amostra>();
        tb->prepare(*vazio);
    }
    const auto src = teste::amostraGolden(48000);
    tb->escrita() = *src;
    tb->publicar();

    for (double fs : {44100.0, 48000.0, 96000.0})
    {
        std::array<golpe::Voz, 4> vozes;
        for (auto& v : vozes)
            v.prepare(fs);
        std::vector<float> y(4096);
        std::uint64_t antes = 0, depois = 0;
        {
            teste::ScopedThreadRt rt;
            antes = teste::alocacoesRt();
            tb->atualizar();
            const golpe::Amostra* a = &tb->leitura();
            for (int i = 0; i < 3400; ++i)
            {
                const int n = 1 + (i * 53) % 4096;
                auto& v = vozes[static_cast<std::size_t>(i % 4)];
                if (i % 7 == 0)
                {
                    golpe::ParamsVoz p;
                    p.razao = std::pow(2.0, ((i % 61) - 30) / 1200.0) * a->fs / fs;
                    p.atraso = (i % 5) * 3.5;
                    p.corteHz = (i % 3 == 0) ? 0.0 : 200.0 + 50.0 * (i % 200);
                    v.disparar(a, p);
                }
                if (i % 11 == 0)
                    v.soltar();
                for (auto& u : vozes)
                    u.process(y.data(), n);
            }
            depois = teste::alocacoesRt();
        }
        INFO("fs = " << fs);
        if constexpr (teste::guardaAtiva)
            CHECK(depois == antes);
        for (float s : y)
            REQUIRE(std::isfinite(s));
    }
}

TEST_CASE("AC-RT2: n = 0 e saída nula não quebram; saída nula só avança o tempo", "[golpe][rt]")
{
    const auto a = teste::amostraGolden(48000);
    golpe::Voz v, w;
    v.prepare(48000.0);
    w.prepare(48000.0);
    golpe::ParamsVoz p;
    p.razao = 1.5;
    p.corteHz = 3000.0;
    v.disparar(a.get(), p);
    w.disparar(a.get(), p);
    v.process(nullptr, 0);
    v.process(nullptr, -5);
    CHECK(v.amostrasDesdeDisparo() == 0);

    // v: 300 amostras com saída nula, depois 300 normais; w: 600 normais. Os últimos 300 batem.
    std::vector<float> yv(300, 0.0f), yw(600, 0.0f);
    v.process(nullptr, 300);
    v.process(yv.data(), 300);
    w.process(yw.data(), 600);
    for (int k = 0; k < 300; ++k)
        REQUIRE(yv[static_cast<std::size_t>(k)] == yw[static_cast<std::size_t>(300 + k)]);
}

TEST_CASE("Custo da voz (informativo)", "[golpe][rt][custo]")
{
    const auto a = teste::amostraGolden(48000);
    golpe::Voz v;
    v.prepare(48000.0);
    golpe::ParamsVoz p;
    p.razao = std::pow(2.0, 17.0 / 1200.0);
    p.corteHz = 6000.0;
    std::vector<float> y(512);
    std::int64_t amostras = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int rep = 0; rep < 2000; ++rep)
    {
        v.disparar(a.get(), p);
        for (int b = 0; b < 10 && v.ativa(); ++b)
        {
            v.process(y.data(), 512);
            amostras += 512;
        }
    }
    const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
    WARN("[medido] voz Hermite + 1 polo TPT: " << ns / static_cast<double>(amostras) << " ns/amostra");
    CHECK(amostras > 0);
}

// ---- plano 03-02: Amostra com níveis por oitava (AC-3) ----

TEST_CASE("03-02 AC-3: 0 alocações e independência de bloco com níveis (r de 0,25 a 4,35)", "[golpe][rt][niveis]")
{
    const auto bruta = teste::amostraGolden(48000);
    std::vector<float> src(static_cast<std::size_t>(bruta->comprimento));
    for (int i = 0; i < bruta->comprimento; ++i)
        src[static_cast<std::size_t>(i)] = bruta->x(i);
    auto a = std::make_unique<golpe::Amostra>();
    REQUIRE(golpe::construirNiveis(src.data(), bruta->comprimento, 48000.0, *a));

    const double razoes[] = {0.25, 0.5, 1.0, 1.0175, 1.0884, 1.5, 2.0, 3.0, 4.3537};
    auto render = [&](double fs, double r, auto bloco) {
        golpe::Voz v;
        v.prepare(fs);
        golpe::ParamsVoz p;
        p.razao = r;
        p.corteHz = 8000.0;
        v.disparar(a.get(), p);
        std::vector<float> y(24000, 0.0f);
        int pos = 0;
        for (int i = 0; pos < 24000; ++i)
        {
            const int n = std::min(bloco(i), 24000 - pos);
            v.process(y.data() + pos, n);
            pos += n;
        }
        return y;
    };
    double pior = 0.0;
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (double r : razoes)
        {
            const auto base = render(fs, r, [](int) { return 512; });
            for (int b : {1, 7, 64, 4096, -1})
            {
                const auto y = render(fs, r, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; });
                for (std::size_t k = 0; k < y.size(); ++k)
                    pior = std::max(pior, std::fabs(static_cast<double>(y[k]) - base[k]));
            }
        }
    WARN("[medido] níveis: max |Δ| entre tamanhos de bloco = " << pior);
    CHECK(pior <= 1e-6);

    std::array<golpe::Voz, 4> vozes;
    for (auto& v : vozes)
        v.prepare(48000.0);
    std::vector<float> y(4096);
    std::uint64_t antes = 0, depois = 0;
    {
        teste::ScopedThreadRt rt;
        antes = teste::alocacoesRt();
        for (int i = 0; i < 10000; ++i)
        {
            auto& v = vozes[static_cast<std::size_t>(i % 4)];
            if (i % 5 == 0)
            {
                golpe::ParamsVoz p;
                p.razao = razoes[static_cast<std::size_t>(i % 9)];
                v.disparar(a.get(), p);
            }
            const int n = 1 + (i * 53) % 4096;
            for (auto& u : vozes)
                u.process(y.data(), n);
        }
        depois = teste::alocacoesRt();
    }
    if constexpr (teste::guardaAtiva)
        CHECK(depois == antes);
}

TEST_CASE("03-02: custo da voz com níveis (informativo)", "[golpe][rt][custo]")
{
    const auto bruta = teste::amostraGolden(48000);
    std::vector<float> src(static_cast<std::size_t>(bruta->comprimento));
    for (int i = 0; i < bruta->comprimento; ++i)
        src[static_cast<std::size_t>(i)] = bruta->x(i);
    auto a = std::make_unique<golpe::Amostra>();
    REQUIRE(golpe::construirNiveis(src.data(), bruta->comprimento, 48000.0, *a));
    golpe::Voz v;
    v.prepare(48000.0);
    golpe::ParamsVoz p;
    p.razao = std::pow(2.0, 17.0 / 1200.0);
    p.corteHz = 6000.0;
    std::vector<float> y(512);
    std::int64_t amostras = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int rep = 0; rep < 2000; ++rep)
    {
        v.disparar(a.get(), p);
        for (int b = 0; b < 10 && v.ativa(); ++b)
        {
            v.process(y.data(), 512);
            amostras += 512;
        }
    }
    const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
    WARN("[medido] voz com níveis (nível " << v.nivel() << "): " << ns / static_cast<double>(amostras) << " ns/amostra");
    const auto t1 = std::chrono::steady_clock::now();
    std::int64_t n2 = 0;
    for (int rep = 0; rep < 200; ++rep)
        if (golpe::construirNiveis(src.data(), bruta->comprimento, 48000.0, *a))
            n2 += bruta->comprimento;
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
    WARN("[medido] construirNiveis: " << ms / 200.0 << " ms para " << bruta->comprimento << " amostras ("
                                     << ms * 1e6 / static_cast<double>(n2) << " ns por amostra original)");
    CHECK(amostras > 0);
}

// ---- plano 03-03: PoolVozes (AC-4) ----
#include "golpe/PoolVozes.h"

#include <atomic>
#include <thread>

static_assert(noexcept(std::declval<golpe::PoolVozes&>().process(nullptr, 0, nullptr, 0)));

namespace
{
std::vector<float> amostraBruta(int fs)
{
    const auto a = teste::amostraGolden(fs);
    std::vector<float> v(static_cast<std::size_t>(a->comprimento));
    for (int i = 0; i < a->comprimento; ++i)
        v[static_cast<std::size_t>(i)] = a->x(i);
    return v;
}
} // namespace

TEST_CASE("03-03 AC-4: pool com 32+ vozes, troca de Amostra, 0 alocações em 10 000 blocos", "[golpe][rt][pool]")
{
    const auto s48 = amostraBruta(48000);
    const auto s44 = amostraBruta(44100);
    auto tb = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    {
        auto vazio = std::make_unique<golpe::Amostra>();
        tb->prepare(*vazio);
    }
    REQUIRE(golpe::construirNiveis(s48.data(), static_cast<int>(s48.size()), 48000.0, tb->escrita()));
    tb->publicar();

    golpe::PoolVozes pool;
    pool.prepare(48000.0, 4096);
    pool.ligarAmostras(tb.get());
    golpe::ParamsGolpe gp;
    gp.afinacaoSt = 7.0;
    gp.varCents = 100.0;
    gp.varInicioMs = 10.0;
    pool.setParametros(gp);

    std::vector<queda::EventoGolpe> ev(64);
    std::vector<float> y(4096);
    int maxAtivas = 0;
    std::uint64_t antes = 0, depois = 0;
    {
        teste::ScopedThreadRt rt;
        antes = teste::alocacoesRt();
        for (int i = 0; i < 10000; ++i)
        {
            const int n = 1 + (i * 53) % 4096;
            int ne = 0;
            for (int k = 0; k < 64 && k * 37 < n; ++k, ++ne)
            {
                ev[static_cast<std::size_t>(k)].offset = k * 37;
                ev[static_cast<std::size_t>(k)].v = 0.1f + 0.01f * static_cast<float>(k % 80);
            }
            if (i % 997 == 0)
            {
                // Troca de Amostra: no código real o escritor é outra thread (teste TSan abaixo).
                const auto& s = (i / 997) % 2 ? s44 : s48;
                golpe::construirNiveis(s.data(), static_cast<int>(s.size()), (i / 997) % 2 ? 44100.0 : 48000.0,
                                       tb->escrita());
                tb->publicar();
            }
            pool.process(ev.data(), ne, y.data(), n);
            maxAtivas = std::max(maxAtivas, pool.ativas());
        }
        depois = teste::alocacoesRt();
    }
    WARN("[medido] pool: golpes " << pool.golpes() << ", roubos " << pool.roubos() << ", descartados "
                                  << pool.descartados() << ", máximo de vozes ativas " << maxAtivas);
    if constexpr (teste::guardaAtiva)
        CHECK(depois == antes);
    CHECK(maxAtivas <= golpe::PoolVozes::SLOTS);
    CHECK(pool.roubos() > 0);
    for (float s : y)
        REQUIRE(std::isfinite(s));
}

TEST_CASE("03-03 AC-4: troca de Amostra com escritor em outra thread (TSan)", "[golpe][rt][pool][tsan]")
{
    const auto s48 = amostraBruta(48000);
    auto tb = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    {
        auto vazio = std::make_unique<golpe::Amostra>();
        tb->prepare(*vazio);
    }
    REQUIRE(golpe::construirNiveis(s48.data(), static_cast<int>(s48.size()), 48000.0, tb->escrita()));
    tb->publicar();

    golpe::PoolVozes pool;
    pool.prepare(48000.0, 256);
    pool.ligarAmostras(tb.get());
    pool.setParametros(golpe::ParamsGolpe{});

    std::atomic<bool> fim{false};
    std::thread escritor([&] {
        int k = 0;
        while (!fim.load(std::memory_order_relaxed))
        {
            auto& w = tb->escrita();
            golpe::construirNiveis(s48.data(), static_cast<int>(s48.size()), (k++ % 2) ? 44100.0 : 48000.0, w);
            tb->publicar();
        }
    });
    std::array<queda::EventoGolpe, 4> ev{};
    for (int k = 0; k < 4; ++k)
    {
        ev[static_cast<std::size_t>(k)].offset = k * 60;
        ev[static_cast<std::size_t>(k)].v = 0.7f;
    }
    std::vector<float> y(256);
    for (int i = 0; i < 3000; ++i)
        pool.process(ev.data(), 4, y.data(), 256);
    fim = true;
    escritor.join();
    for (float s : y)
        REQUIRE(std::isfinite(s));
}
