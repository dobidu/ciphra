// Modo Entalhe — plano 04-01, AC-2.
#include "espectro_teste.h"
#include "tinta_teste.h"

#include "tinta/EscritaEntalhe.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace ciphra;

namespace
{
constexpr std::int64_t k16s = 16 * 48000;

// ρ do oráculo (bancobp_ref.entalhe + tinta_ref.legivel/rho, sinal invertido como gravura_ref: a
// imagem é escura), sobre o golden de 16 s, C = 32, I[:, :32]. Rodado só para leitura em 2026-11-06
// (venv numpy 1.26.4, scipy 1.17.1).
constexpr double kRho1 = 0.541942814861102;
constexpr double kRho2 = -0.003264357054200635;

std::vector<float> renderEntalhe(const std::vector<float>& portador, const std::function<int(int)>& bloco)
{
    auto tb = teste::publicar(*teste::tabelaRosto());
    tinta::EscritaEntalhe e;
    e.prepare(teste::kFs, 4096, 1);
    e.ligarImagem(tb.get());
    REQUIRE(e.setColunasPorS(teste::kColunasPorS));
    REQUIRE(e.setBanda(4.0));
    std::vector<float> y = portador;
    std::int64_t pos = 0;
    for (int i = 0; pos < static_cast<std::int64_t>(y.size()); ++i)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(bloco(i), static_cast<std::int64_t>(y.size()) - pos));
        float* canal = y.data() + pos;
        e.process(&canal, 1, n);
        pos += n;
    }
    return y;
}
} // namespace

TEST_CASE("AC-2: Entalhe igual ao golden de bancobp_ref (≤ −100 dB) e independente de bloco", "[tinta][entalhe]")
{
    // Portador de 32 s desde o plano 04-02; o Entalhe usa os 16 s iniciais (iguais aos do 04-01).
    auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const auto golden = teste::lerF32("tinta_entalhe_rosto64_c2_B4_0a16s.f32");
    REQUIRE(portador.size() == static_cast<std::size_t>(2 * k16s));
    portador.resize(static_cast<std::size_t>(k16s));
    REQUIRE(golden.size() == portador.size());

    const auto y = renderEntalhe(portador, [](int) { return 512; });
    const double db = teste::erroRmsDb(y, golden);
    WARN("[medido] Entalhe contra o golden de 16 s: " << db << " dB");
    CHECK(db <= -100.0);

    double pior = 0.0;
    for (int b : {1, 7, 64, 4096, -1})
    {
        const auto z = renderEntalhe(portador, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; });
        for (std::size_t k = 0; k < z.size(); ++k)
            pior = std::max(pior, std::fabs(static_cast<double>(z[k]) - y[k]));
    }
    WARN("[medido] Entalhe: max |Δ| entre tamanhos de bloco = " << pior);
    CHECK(pior <= 1e-6);

    // ρ com a métrica C++ do 02-02 (imagem escura → sinal invertido).
    const auto f = teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs");
    const auto img = teste::rosto64();
    std::vector<double> I(64 * 32);
    for (int r = 0; r < 64; ++r)
        for (int c = 0; c < 32; ++c)
            I[static_cast<std::size_t>(r) * 32 + c] = img[static_cast<std::size_t>(63 - r) * 64 + c];
    const double r1 = -teste::rho(teste::legivel(y, 48000.0, 16384, f, 16.0, 32), I);
    const double r2 = -teste::rho(teste::legivel(y, 48000.0, 1024, f, 16.0, 32, 4), I);
    WARN("[medido] Entalhe 16 s: ρ₁ = " << r1 << " (Δ " << r1 - kRho1 << "), ρ₂ = " << r2 << " (Δ " << r2 - kRho2 << ")");
    CHECK(std::fabs(r1 - kRho1) <= 1e-3);
    CHECK(std::fabs(r2 - kRho2) <= 1e-3);
}

TEST_CASE("Entalhe: setBanda e setColunasPorS recusam fora das faixas de PARAMS", "[tinta][entalhe]")
{
    tinta::EscritaEntalhe e;
    CHECK_FALSE(e.setBanda(0.5));
    CHECK(e.setBanda(1.0));
    CHECK(e.setBanda(11.71875)); // δ_max/2
    CHECK_FALSE(e.setBanda(12.0));
    CHECK_FALSE(e.setColunasPorS(0.2));
    CHECK(e.setColunasPorS(2.0));
}
