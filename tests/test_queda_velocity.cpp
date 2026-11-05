// Testes de velocity — plano 01-01, AC-2 (= AC-Q8).
#include "golden_leitor.h"

#include "queda/Molde.h"
#include "queda/Plano.h"
#include "queda/Velocity.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <memory>

using namespace ciphra;

TEST_CASE("Velocity é monotônica não crescente em k e fica em [1,127] (AC-Q8)", "[queda][velocity]")
{
    const double peso = GENERATE(0.25, 1.0, 4.0);
    const double gama = GENERATE(0.25, 1.0, 4.0);
    const double faixa = GENERATE(12.0, 36.0, 60.0);
    const double e = GENERATE(0.3, 0.8, 0.95);
    INFO("Peso " << peso << ", γ " << gama << ", D " << faixa << ", e " << e);

    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(e, 2.0, 0.003, *m);
    int anterior = 128;
    for (std::size_t k = 0; k < m->n; ++k)
    {
        const int vel = queda::velocidadeMidi(m->g[k].v, peso, gama, faixa);
        REQUIRE(vel >= 1);
        REQUIRE(vel <= 127);
        REQUIRE(vel <= anterior);
        anterior = vel;
    }
}

TEST_CASE("Velocity bate com vel_midi do golden (Peso 1, γ 1, D 36)", "[queda][velocity]")
{
    for (const char* nome : {"queda_plano_e0.3_L0.25.json", "queda_plano_e0.3_L1.json", "queda_plano_e0.3_L2.json",
                             "queda_plano_e0.8_L0.25.json", "queda_plano_e0.8_L1.json", "queda_plano_e0.8_L2.json",
                             "queda_plano_e0.95_L0.25.json", "queda_plano_e0.95_L1.json", "queda_plano_e0.95_L2.json"})
    {
        const auto g = teste::lerGoldenMolde(nome);
        REQUIRE(g.velMidi.size() == g.molde.size());
        for (std::size_t k = 0; k < g.molde.size(); ++k)
        {
            INFO(nome << " k = " << k);
            // v em double (como no oráculo) e v em float (como o Molde guarda)
            REQUIRE(queda::velocidadeMidi(g.molde[k][1]) == g.velMidi[k]);
            REQUIRE(queda::velocidadeMidi(static_cast<float>(g.molde[k][1])) == g.velMidi[k]);
        }
    }
}

TEST_CASE("Velocity: custo por chamada (informativo, plano 01-01)", "[queda][velocity][custo]")
{
    volatile int soma = 0;
    constexpr int kN = 1'000'000;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < kN; ++i)
        soma = soma + queda::velocidadeMidi(1.0 - (i % 1000) * 0.000999, 1.0, 1.0, 36.0);
    const auto t1 = std::chrono::steady_clock::now();
    const double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / kN;
    WARN("velocidadeMidi: " << ns << " ns/chamada (" << kN << " chamadas)");
    REQUIRE(soma > 0);
}
