// Testes do molde Plano — plano 01-01, AC-1 (= AC-Q1, com a ADR-015) e AC-3.
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "golden_leitor.h"

#include "queda/Molde.h"
#include "queda/Plano.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

using namespace ciphra;

namespace
{
constexpr double kDtMin = 0.003; // queda_ref.DT_MIN_S, PARAMS queda.dt_min padrão

std::string nomeGolden(double e, double L)
{
    // Mesmo formato de gen_golden.py: e em repr Python, L inteiro quando inteiro.
    char buf[64];
    if (L == std::floor(L))
        std::snprintf(buf, sizeof buf, "queda_plano_e%g_L%d.json", e, static_cast<int>(L));
    else
        std::snprintf(buf, sizeof buf, "queda_plano_e%g_L%g.json", e, L);
    return buf;
}

// ADR-015: número de golpes = k_max + 1 = clamp(⌊x⌋ + 2, 1, 256), x = ln(Δt_min/(L(1−e)))/ln e.
int contagemAdr015(double e, double L, double dtMin)
{
    const double dt0 = L * (1.0 - e);
    if (dt0 < dtMin)
        return 1;
    const double x = std::log(dtMin / dt0) / std::log(e);
    return std::clamp(static_cast<int>(std::floor(x)) + 2, 1, static_cast<int>(queda::K_MAX));
}
} // namespace

TEST_CASE("Molde Plano bate com o golden em amostras (AC-Q1)", "[queda][plano]")
{
    const double e = GENERATE(0.3, 0.8, 0.95);
    const double L = GENERATE(0.25, 1.0, 2.0);
    const double fs = GENERATE(44100.0, 48000.0, 96000.0);
    INFO("e = " << e << ", L = " << L << " s, fs = " << fs);

    const auto golden = teste::lerGoldenMolde(nomeGolden(e, L));
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(e, L, kDtMin, *m);

    // contagem: golden, ADR-015
    REQUIRE(m->n == golden.molde.size());
    REQUIRE(m->n == contagemAdr015(e, L, kDtMin));

    for (std::size_t k = 0; k < m->n; ++k)
    {
        const auto& g = golden.molde[k];
        // SPEC §3.1: n_k = round(t_k · fs), t_k = L · t_norm
        const double nCpp = std::nearbyint(m->g[k].t * L * fs);
        const double nRef = std::nearbyint(g[0] * L * fs);
        INFO("k = " << k);
        REQUIRE(std::abs(nCpp - nRef) <= 1.0);                        // ±1 amostra (AC-Q1)
        REQUIRE(std::abs(m->g[k].t - g[0]) <= 1.0e-12);              // folga numérica
        REQUIRE(std::abs(static_cast<double>(m->g[k].v) - g[1]) <= 1.0e-6); // v em float
        REQUIRE(m->g[k].x == static_cast<float>(g[2]));
        REQUIRE(m->g[k].zona == static_cast<int>(g[3]));
    }
}

TEST_CASE("Recorrência e^k tem erro relativo < 1e-12 vs std::pow em 256 passos", "[queda][plano]")
{
    double piorErro = 0.0;
    for (double e = 0.05; e <= 0.98 + 1e-12; e += 0.01)
    {
        double ek = 1.0;
        for (int k = 0; k < queda::K_MAX; ++k)
        {
            const double ref = std::pow(e, k);
            if (ref > 0.0 && std::isnormal(ref))
                piorErro = std::max(piorErro, std::abs(ek - ref) / ref);
            ek *= e;
        }
    }
    INFO("pior erro relativo = " << piorErro);
    REQUIRE(piorErro < 1.0e-12);
}

TEST_CASE("moldePlano não aloca e respeita K_MAX e pré-condições (AC-3)", "[queda][plano][rt]")
{
    auto m = std::make_unique<queda::Molde>();
    {
        teste::ScopedThreadRt rt;
        const auto antes = teste::alocacoesRt();
        for (int i = 0; i < 1000; ++i)
            queda::moldePlano(0.05 + 0.93 * (i / 999.0), 0.02 + 4.0 * (i / 999.0), kDtMin, *m);
        if (teste::guardaAtiva)
            REQUIRE(teste::alocacoesRt() == antes);
    }

    queda::moldePlano(0.98, 4.0, 1.0e-6, *m); // série longa: corta em K_MAX
    REQUIRE(m->n == queda::K_MAX);

    queda::moldePlano(0.5, 0.004, kDtMin, *m); // L(1−e) = 2 ms < Δt_min: 1 golpe
    REQUIRE(m->n == 1);
    REQUIRE(m->n == contagemAdr015(0.5, 0.004, kDtMin));

    queda::moldePlano(1.0, 1.0, kDtMin, *m); // e fora de (0,1)
    REQUIRE(m->n == 0);
    queda::moldePlano(0.8, 0.0, kDtMin, *m); // L inválido
    REQUIRE(m->n == 0);
}
