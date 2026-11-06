// Legibilidade com a CHAVE — plano 02-02, AC-1 (métrica C++ = tinta_ref) e AC-2 (= AC-T2).
#include "espectro_teste.h"
#include "tinta_teste.h"

#include "tinta/EscritaPositivo.h"
#include "tinta/ImageTable.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace ciphra;

namespace
{
// Valores de tinta_ref.py (legivel/rho), rodado só para leitura em 2026-11-06 no venv
// (numpy 1.26.4, scipy 1.17.1); reference/ sem alteração. Cenário: rosto(64), fs = 48 000,
// N1 = 16384, N2 = 1024 (hop_frac 4), m = 4, f_lo = 3000, semente 7.
//   tinta(img, ..., cols_por_s=2) → 32 s:          ρ₁ = 0,9964353539850219  ρ₂ = 0,7827671434061937
//   tinta(img, ..., cols_por_s=4) → 16 s:          ρ₁ = 0,9938518899076825  ρ₂ = 0,7828163763438921
//   golden 0–16 s (c = 2), dur = 16, C = 32, I[:, :32]: ρ₁ = 0,9964358803109177  ρ₂ = 0,7827164008490531
//   golden[:700001] (exige padding), dur = 700001/fs, C = 29: ρ₁ = 0,9949994430156539
constexpr double kRho1C2 = 0.9964353539850219, kRho2C2 = 0.7827671434061937;
constexpr double kRho1C4 = 0.9938518899076825, kRho2C4 = 0.7828163763438921;
constexpr double kRho1Golden = 0.9964358803109177, kRho2Golden = 0.7827164008490531;
constexpr double kRho1Pad = 0.9949994430156539;
constexpr double kTolMetrica = 1e-3; // AC-1

constexpr int N1 = 16384, N2 = 1024;

// I = img[::-1, :][:, :C] em fileira-maior (fileira 0 = grave), como em tinta_ref.
std::vector<double> imagemEsperada(int C)
{
    const auto img = teste::rosto64();
    std::vector<double> I(static_cast<std::size_t>(teste::kLado) * C);
    for (int r = 0; r < teste::kLado; ++r)
        for (int c = 0; c < C; ++c)
            I[static_cast<std::size_t>(r) * C + c] = img[static_cast<std::size_t>(teste::kLado - 1 - r) * teste::kLado + c];
    return I;
}

std::vector<double> freqsDoGolden() { return teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs"); }

struct Rhos
{
    double r1, r2;
};

Rhos medir(const std::vector<float>& y, double dur, int C)
{
    const auto f = freqsDoGolden();
    const auto I = imagemEsperada(C);
    return {teste::rho(teste::legivel(y, teste::kFs, N1, f, dur, C), I),
            teste::rho(teste::legivel(y, teste::kFs, N2, f, dur, C, 4), I)};
}

// Render completo de rosto(64) a c col/s (64/c segundos), com as fases dadas.
std::vector<float> renderCompleto(double c, const std::vector<double>& fases)
{
    const auto img = teste::rosto64();
    auto t = std::make_unique<tinta::ImageTable>();
    REQUIRE(tinta::construir(img.data(), teste::kLado, teste::kLado, tinta::Brilho::Linear,
                             teste::chavePadrao(), fases.data(), *t));
    auto tb = teste::publicar(*t);
    tinta::EscritaPositivo e;
    e.prepare(teste::kFs, 512, 1);
    e.ligarImagem(tb.get());
    REQUIRE(e.setColunasPorS(c));
    // tinta_ref: n = int(dur·fs), dur = C/c.
    const auto total = static_cast<std::int64_t>(teste::kLado / c * teste::kFs);
    return teste::renderizar(e, total, [](int) { return 512; });
}
} // namespace

TEST_CASE("AC-1: legivel/rho em C++ iguais a tinta_ref no golden de 16 s", "[tinta][legibilidade]")
{
    const auto g = teste::lerF32("tinta_positivo_rosto64_c2_0a16s.f32");
    REQUIRE(g.size() == static_cast<std::size_t>(16 * 48000));
    const auto m = medir(g, 16.0, 32);
    WARN("[medido] golden 16 s: ρ₁ = " << m.r1 << " (Δ " << m.r1 - kRho1Golden << "), ρ₂ = " << m.r2
                                        << " (Δ " << m.r2 - kRho2Golden << ")");
    CHECK(std::fabs(m.r1 - kRho1Golden) <= kTolMetrica);
    CHECK(std::fabs(m.r2 - kRho2Golden) <= kTolMetrica);
}

TEST_CASE("AC-1: padded=True como scipy (comprimento que não fecha o hop)", "[tinta][legibilidade]")
{
    auto g = teste::lerF32("tinta_positivo_rosto64_c2_0a16s.f32");
    g.resize(700001); // (700001 − 16384) mod 2048 = 1633 → precisa de zeros no fim
    const auto f = freqsDoGolden();
    const double r1 = teste::rho(teste::legivel(g, teste::kFs, N1, f, 700001 / teste::kFs, 29), imagemEsperada(29));
    WARN("[medido] golden[:700001]: ρ₁ = " << r1 << " (Δ " << r1 - kRho1Pad << ")");
    CHECK(std::fabs(r1 - kRho1Pad) <= kTolMetrica);
}

TEST_CASE("AC-1/AC-T2: render C++ com as fases do oráculo, c ∈ {2, 4}", "[tinta][legibilidade]")
{
    const auto fases = teste::lerArrayJson("tinta_linhas_rosto64.json", "fases");
    for (double c : {2.0, 4.0})
    {
        const auto y = renderCompleto(c, fases);
        const auto m = medir(y, teste::kLado / c, teste::kLado);
        const double e1 = c == 2.0 ? kRho1C2 : kRho1C4;
        const double e2 = c == 2.0 ? kRho2C2 : kRho2C4;
        WARN("[medido] c = " << c << ", fases do oráculo: ρ₁ = " << m.r1 << " (Δ " << m.r1 - e1 << "), ρ₂ = "
                             << m.r2 << " (Δ " << m.r2 - e2 << ")");
        CHECK(std::fabs(m.r1 - e1) <= kTolMetrica);
        CHECK(std::fabs(m.r2 - e2) <= kTolMetrica);
        CHECK(m.r1 >= 0.98); // AC-T2
    }
}

TEST_CASE("AC-T2: ρ₁ ≥ 0,98 com as fases de produção (fasesDeSemente)", "[tinta][legibilidade]")
{
    std::vector<double> fases(static_cast<std::size_t>(teste::kLado));
    tinta::fasesDeSemente(7, teste::kLado, fases.data()); // tinta.semente_fase = 7 (gen_golden.py)
    for (double c : {2.0, 4.0})
    {
        const auto y = renderCompleto(c, fases);
        const auto m = medir(y, teste::kLado / c, teste::kLado);
        WARN("[medido] c = " << c << ", fases de produção: ρ₁ = " << m.r1 << ", ρ₂ = " << m.r2);
        CHECK(m.r1 >= 0.98);
    }
}
