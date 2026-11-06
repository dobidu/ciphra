// Voz do GOLPE — plano 03-01, AC-1 (Hermite) e AC-2 (oráculo, blocos, fim, fade).
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "golpe_teste.h"

#include "golpe/Hermite.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace ciphra;

TEST_CASE("AC-1: Hermite passa pelos pontos e é exata até grau 2", "[golpe][hermite]")
{
    // η = 0 devolve x0 bit a bit.
    for (double x0 : {0.0, -0.3, 1.0 / 3.0, 1e-30, 12345.678})
        CHECK(golpe::hermite4(9.0, x0, -7.0, 3.0, 0.0) == x0);
    // Polinômios de grau ≤ 2 amostrados em −1, 0, 1, 2 são reproduzidos em todo η.
    double pior = 0.0;
    for (int grau = 0; grau <= 2; ++grau)
        for (double a : {-1.3, 0.3, 2.7})
        {
            auto f = [&](double t) { return std::pow(t + a, grau); };
            for (int k = 0; k < 64; ++k)
            {
                const double eta = k / 64.0;
                const double h = golpe::hermite4(f(-1), f(0), f(1), f(2), eta);
                pior = std::max(pior, std::fabs(h - f(eta)));
            }
        }
    WARN("[medido] pior erro com polinômios de grau ≤ 2: " << pior);
    CHECK(pior <= 1e-12);
    // Grau 3 não é exato (Catmull-Rom; em η = 0,5 o erro some por simetria, então η = 0,25).
    auto c = [](double t) { return t * t * t; };
    CHECK(std::fabs(golpe::hermite4(c(-1), c(0), c(1), c(2), 0.25) - 0.015625) > 1e-3);
}

TEST_CASE("AC-1: r = 1, atraso inteiro e sem filtro reproduz a amostra bit a bit", "[golpe][voz]")
{
    for (int fsa : {48000, 44100})
    {
        const auto a = teste::amostraGolden(fsa);
        for (double atraso : {0.0, 5.0})
        {
            golpe::Voz v;
            v.prepare(fsa);
            golpe::ParamsVoz p; // razão 1, sem filtro, ganho 1
            p.atraso = atraso;
            v.disparar(a.get(), p);
            std::vector<float> y(static_cast<std::size_t>(a->comprimento + 16), 0.0f);
            v.process(y.data(), static_cast<int>(y.size()));
            const int d = static_cast<int>(atraso);
            for (int i = 0; i < d; ++i)
                REQUIRE(y[static_cast<std::size_t>(i)] == 0.0f);
            for (int i = 0; i < a->comprimento; ++i)
                REQUIRE(y[static_cast<std::size_t>(i + d)] == a->x(i));
            CHECK_FALSE(v.ativa());
        }
    }
}

TEST_CASE("AC-2: Voz igual a golpe_ref nos 9 casos (≤ −100 dB)", "[golpe][voz]")
{
    const auto a48 = teste::amostraGolden(48000);
    const auto a44 = teste::amostraGolden(44100);
    const auto& casos = teste::casosVoz();
    for (std::size_t i = 0; i < casos.size(); ++i)
    {
        const auto& c = casos[i];
        const auto ref = teste::lerF32("golpe_voz_c" + std::to_string(i) + ".f32");
        const auto y = teste::renderCaso(c, c.fsAmostra == 44100 ? *a44 : *a48, [](int) { return 512; });
        REQUIRE(y.size() == ref.size());
        const double db = teste::erroRmsDbGolpe(y, ref);
        WARN("[medido] caso " << i << " (fs " << c.fs << ", cents " << c.cents << ", corte " << c.corte
                              << "): erro RMS " << db << " dB");
        CHECK(db <= -100.0);
    }
}

TEST_CASE("AC-2: independência de bloco {1, 7, 64, 4096, variável}", "[golpe][voz]")
{
    const auto a48 = teste::amostraGolden(48000);
    const auto a44 = teste::amostraGolden(44100);
    double pior = 0.0;
    for (const auto& c : teste::casosVoz())
    {
        const auto& a = c.fsAmostra == 44100 ? *a44 : *a48;
        const auto base = teste::renderCaso(c, a, [](int) { return 512; });
        for (int bloco : {1, 7, 64, 4096, -1})
        {
            const auto y = teste::renderCaso(c, a, [bloco](int i) {
                return bloco > 0 ? bloco : 1 + (i * 131 + 17) % 600; // variável, determinístico
            });
            for (std::size_t k = 0; k < y.size(); ++k)
                pior = std::max(pior, std::fabs(static_cast<double>(y[k]) - base[k]));
        }
    }
    WARN("[medido] max |Δ| entre tamanhos de bloco: " << pior);
    CHECK(pior <= 1e-6);
}

TEST_CASE("AC-2: fim da amostra e fim do fade liberam a voz e silenciam", "[golpe][voz]")
{
    const auto a = teste::amostraGolden(48000);
    golpe::Voz v;
    v.prepare(48000.0);
    golpe::ParamsVoz p;
    p.razao = 2.0;
    v.disparar(a.get(), p);
    std::vector<float> y(8192, 0.0f);
    v.process(y.data(), 8192);
    CHECK_FALSE(v.ativa());
    // p ≥ L + 1 com r = 2 → k ≥ (L + 1)/2: nada escrito depois disso.
    const int fim = (a->comprimento + 1 + 1) / 2;
    for (int k = fim; k < 8192; ++k)
        REQUIRE(y[static_cast<std::size_t>(k)] == 0.0f);
    std::vector<float> z(64, 0.0f);
    v.process(z.data(), 64); // inativa: não escreve
    for (float s : z)
        REQUIRE(s == 0.0f);

    // Fade de 1 ms: 48 amostras a 48 kHz, última = 0, voz livre depois.
    v.disparar(a.get(), golpe::ParamsVoz{});
    std::vector<float> w(1000, 0.0f);
    v.process(w.data(), 500);
    v.soltar();
    CHECK(v.soltando());
    v.process(w.data() + 500, 500);
    CHECK_FALSE(v.ativa());
    CHECK(w[500 + 47] == 0.0f);
    for (int k = 500 + 48; k < 1000; ++k)
        REQUIRE(w[static_cast<std::size_t>(k)] == 0.0f);
    // Rampa: |w[500+j]| ≤ |x[500+j]|·(1 − (j+1)/48).
    for (int j = 0; j < 48; ++j)
        REQUIRE(std::fabs(w[static_cast<std::size_t>(500 + j)]) <=
                std::fabs(a->x(500 + j)) * (1.0 - (j + 1) / 48.0) + 1e-7);
}

TEST_CASE("Disparo inválido não ativa a voz; carregar recusa entradas inválidas", "[golpe][voz]")
{
    const auto a = teste::amostraGolden(48000);
    golpe::Voz v;
    v.prepare(48000.0);
    golpe::ParamsVoz p;
    v.disparar(nullptr, p);
    CHECK_FALSE(v.ativa());
    p.razao = 0.0;
    v.disparar(a.get(), p);
    CHECK_FALSE(v.ativa());
    p.razao = std::nan("");
    v.disparar(a.get(), p);
    CHECK_FALSE(v.ativa());

    auto b = std::make_unique<golpe::Amostra>();
    b->comprimento = 7;
    std::vector<float> d(10, 1.0f);
    CHECK_FALSE(golpe::carregar(nullptr, 10, 48000.0, *b));
    CHECK_FALSE(golpe::carregar(d.data(), 0, 48000.0, *b));
    CHECK_FALSE(golpe::carregar(d.data(), golpe::AMOSTRA_MAX + 1, 48000.0, *b));
    CHECK_FALSE(golpe::carregar(d.data(), 10, 0.0, *b));
    CHECK(b->comprimento == 7);
    REQUIRE(golpe::carregar(d.data(), 10, 48000.0, *b));
    for (int i = -golpe::MARGEM; i < 0; ++i)
        CHECK(b->x(i) == 0.0f);
    for (int i = 10; i < 10 + golpe::MARGEM; ++i)
        CHECK(b->x(i) == 0.0f);
}
