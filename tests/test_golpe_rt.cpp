// RT da Voz do GOLPE — plano 03-01, AC-4 (= AC-RT1, AC-RT2).
#include "rt_alloc_guard.h"
#include "golpe_teste.h"

#include "comum/TriploBuffer.h"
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
