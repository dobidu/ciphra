// ciphra_render (estímulos de escuta) — plano 04-06, AC-2.
#include "espectro_teste.h"
#include "golden_leitor.h"

#include "Render.h"

#include "golpe/Niveis.h"
#include "tinta/EscritaSubstituicao.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <memory>
#include <vector>

using namespace ciphra;

namespace
{
std::unique_ptr<golpe::Amostra> amostraTeste()
{
    const auto x = teste::lerF32("golpe_amostra_48k.f32");
    auto a = std::make_unique<golpe::Amostra>();
    REQUIRE(golpe::construirNiveis(x.data(), static_cast<int>(x.size()), render::FS, *a));
    return a;
}
} // namespace

TEST_CASE("04-06 AC-2: render determinístico, Substituição igual ao modo isolado, tinta na banda", "[render]")
{
    const auto amostra = amostraTeste();
    const auto tabela = render::tabelaRosto(teste::lerF32("rosto64.f32"));
    render::ParamsPortador pp;
    pp.segundos = 8.0;
    const auto p1 = render::renderPortador(pp, *amostra);
    const auto p2 = render::renderPortador(pp, *amostra);
    CHECK(p1 == p2);
    const render::ParamsTinta pt;
    const auto t1 = render::aplicarTinta(p1, *tabela, pt);
    CHECK(t1 == render::aplicarTinta(p2, *tabela, pt));

    // Mesmo portador pelo modo isolado (fases de Schroeder nos dois, ADR-017).
    auto tb = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    tb->prepare(*tabela);
    tb->escrita() = *tabela;
    tb->publicar();
    tinta::EscritaSubstituicao s;
    s.prepare(render::FS, render::BLOCO, 1);
    s.ligarImagem(tb.get());
    std::vector<float> ref = p1;
    for (std::size_t s0 = 0; s0 < ref.size(); s0 += render::BLOCO)
    {
        const int n = static_cast<int>(std::min<std::size_t>(render::BLOCO, ref.size() - s0));
        float* c = ref.data() + s0;
        s.process(&c, 1, n);
    }
    double pior = 0.0, pico = 0.0;
    for (std::size_t k = 0; k < ref.size(); ++k)
    {
        pior = std::max(pior, std::fabs(static_cast<double>(t1[k]) - ref[k]));
        REQUIRE(std::isfinite(p1[k]));
        REQUIRE(std::isfinite(t1[k]));
        pico = std::max(pico, static_cast<double>(std::fabs(p1[k])));
    }
    CHECK(pior <= 1e-6);
    CHECK(pico > 0.01); // o portador soa

    // A diferença (tinta − puro) fica perto da banda da CHAVE: fração de energia em [f_0 − 20, f_{R−1} + 20] Hz ± margem.
    std::vector<std::complex<double>> d(std::size_t{1} << 19);
    for (std::size_t k = 0; k < p1.size(); ++k)
        d[k] = {static_cast<double>(t1[k]) - p1[k], 0.0};
    teste::fftRadix2(d);
    const double fLo = tabela->freq[0] - 20.0, fHi = tabela->freq[63] + 20.0;
    double eBanda = 0.0, eTotal = 0.0;
    const double margens[4] = {100.0, 300.0, 1000.0, 3000.0};
    double eMargem[4] = {0, 0, 0, 0};
    for (std::size_t k = 1; k < d.size() / 2; ++k)
    {
        const double f = static_cast<double>(k) * render::FS / static_cast<double>(d.size()), e = std::norm(d[k]);
        eTotal += e;
        if (f >= fLo && f <= fHi)
            eBanda += e;
        for (int j = 0; j < 4; ++j)
            if (f >= fLo - margens[j] && f <= fHi + margens[j])
                eMargem[j] += e;
    }
    WARN("[medido] fração da diferença em banda ±100/300/1000/3000 Hz: " << eMargem[0] / eTotal << " / " << eMargem[1] / eTotal
                                                                       << " / " << eMargem[2] / eTotal << " / " << eMargem[3] / eTotal);
    double eDif = 0.0, ePort = 0.0;
    for (std::size_t k = 0; k < p1.size(); ++k)
    {
        const double dd = static_cast<double>(t1[k]) - p1[k];
        eDif += dd * dd;
        ePort += static_cast<double>(p1[k]) * p1[k];
    }
    WARN("[medido] render 8 s: Escrita × EscritaSubstituicao max |Δ| = " << pior << "; pico do portador " << pico
                                                                          << "; energia da diferença na banda " << 100.0 * eBanda / eTotal
                                                                          << " %; diferença/portador " << 10.0 * std::log10(eDif / ePort) << " dB");
    // Os BP de 2.ª ordem têm saias largas: a Substituição também mexe no portador perto da banda (04-06, D2).
    CHECK(eMargem[2] / eTotal >= 0.95); // ±1 kHz
}
