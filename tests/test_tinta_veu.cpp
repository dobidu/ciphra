// VÉU causal e PINCEL no Positivo — plano 04-03, AC-2 (ADR-018).
#include "espectro_teste.h"
#include "tinta_teste.h"

#include "comum/Prng.h"
#include "tinta/DetectorBanda.h"
#include "tinta/EscritaPositivo.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

using namespace ciphra;

namespace
{
constexpr std::int64_t k16s = 16 * 48000;

// reference/out/metricas_veu.json (veu_ref.py, 2026-11-06, venv numpy 1.26.4, scipy 1.17.1): c = 4, portador de
// 32 s recortado em 16 s. Linhas: SMR −24, −12, 0 dB; colunas: p = 0; 0,5; 1. Pares (ρ₁, ρ₂).
constexpr double kSmr[3] = {-24.0, -12.0, 0.0};
constexpr double kP[3] = {0.0, 0.5, 1.0};
constexpr double kOraculo[3][3][2] = {
    {{0.018233255885708247, 0.07630622435571838}, {0.016271472697687278, 0.08224046729056274}, {0.015258837138374408, 0.08889815881122255}},
    {{0.3074854959000355, 0.348850887951995}, {0.29904683471650617, 0.342334956317678}, {0.29486349474512424, 0.3363830782611965}},
    {{0.8942406404684585, 0.7243756081857353}, {0.9024007452131863, 0.7028287629551695}, {0.8801664143179946, 0.6481436989623739}}};
// SPEC §4.5 (referência não causal, c = 4): ρ₁ / ρ₂ em SMR −24, −12, 0 dB.
constexpr double kSpec[3][2] = {{0.058, 0.126}, {0.284, 0.324}, {0.868, 0.664}};
constexpr double kRmsAnalitico = 0.34268300311658295;
constexpr double kRmsNumerico = 0.34269774782470613;

std::vector<float> renderVeu(const std::vector<float>& portador, double smr, double p, const std::function<int(int)>& bloco)
{
    auto tb = teste::publicar(*teste::tabelaRosto());
    tinta::EscritaPositivo e;
    e.prepare(teste::kFs, 4096, 1);
    e.ligarImagem(tb.get());
    REQUIRE(e.setColunasPorS(4.0));
    e.ligarVeu(true);
    REQUIRE(e.setVeu(smr));
    REQUIRE(e.setPincel(p));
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

std::vector<float> portador16()
{
    auto c = teste::lerF32("tinta_portador_0a32s.f32");
    REQUIRE(c.size() == static_cast<std::size_t>(2 * k16s));
    c.resize(static_cast<std::size_t>(k16s));
    return c;
}
} // namespace

TEST_CASE("DetectorBanda igual a butter(4, banda) do scipy (≤ −100 dB)", "[tinta][veu]")
{
    const auto f = teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs");
    double pior = -400.0;
    for (int fs : {44100, 48000, 96000})
    {
        const auto sos = teste::lerArrayJson("tinta_veu_detector_sos.json", std::to_string(fs));
        REQUIRE(sos.size() == 24);
        tinta::DetectorBanda d;
        REQUIRE(d.configurar(f.front(), f.back(), f[1] - f[0], fs));
        std::array<double, 4> z1{}, z2{};
        comum::Prng prng(3);
        double e2 = 0.0, r2 = 0.0;
        for (int i = 0; i < fs; ++i)
        {
            const double x = 2.0 * prng.uniforme01() - 1.0;
            double y = x;
            for (std::size_t s = 0; s < 4; ++s)
            {
                const double* c = sos.data() + 6 * s; // b0 b1 b2 a0 a1 a2 (DF2T, como sosfilt)
                const double o = c[0] * y + z1[s];
                z1[s] = c[1] * y - c[4] * o + z2[s];
                z2[s] = c[2] * y - c[5] * o;
                y = o;
            }
            const double d2 = d.amostra(x) - y;
            e2 += d2 * d2;
            r2 += y * y;
        }
        const double db = 10.0 * std::log10(std::max(e2, 1e-300) / r2);
        pior = std::max(pior, db);
        INFO("fs " << fs);
        CHECK(db <= -100.0);
    }
    WARN("[medido] DetectorBanda contra butter(4) do scipy: pior " << pior << " dB");
    tinta::DetectorBanda d;
    CHECK_FALSE(d.configurar(3000.0, 2000.0, 11.7, 48000.0));
    CHECK_FALSE(d.configurar(3000.0, 23600.0, 11.7, 48000.0));
    CHECK_FALSE(d.configurar(0.0, 3000.0, 11.7, 48000.0));
}

TEST_CASE("ImageTable::rmsTinta igual ao analítico do oráculo e perto do numérico", "[tinta][veu]")
{
    const auto t = teste::tabelaRosto();
    WARN("[medido] RMS_tinta: C++ " << t->rmsTinta << ", analítico " << kRmsAnalitico << ", numérico " << kRmsNumerico
                                    << " (dif. relativa analítico × numérico " << kRmsAnalitico / kRmsNumerico - 1 << ")");
    CHECK(std::fabs(t->rmsTinta / kRmsAnalitico - 1.0) <= 1e-6);
    CHECK(std::fabs(t->rmsTinta / kRmsNumerico - 1.0) <= 0.01);
}

TEST_CASE("04-03 AC-2: Positivo com VÉU igual ao golden (≤ −100 dB) e independente de bloco", "[tinta][veu]")
{
    const auto portador = portador16();
    const auto golden = teste::lerF32("tinta_veu_rosto64_c4_smr-12_p05_0a16s.f32");
    REQUIRE(golden.size() == portador.size());
    const auto y = renderVeu(portador, -12.0, 0.5, [](int) { return 512; });
    const double db = teste::erroRmsDb(y, golden);
    WARN("[medido] VÉU (SMR −12, p = 0,5, c = 4) contra o golden de 16 s: " << db << " dB");
    CHECK(db <= -100.0);
    double pior = 0.0;
    for (int b : {1, 7, 64, 4096, -1})
    {
        const auto z = renderVeu(portador, -12.0, 0.5, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; });
        for (std::size_t k = 0; k < z.size(); ++k)
            pior = std::max(pior, std::fabs(static_cast<double>(z[k]) - y[k]));
    }
    WARN("[medido] VÉU: max |Δ| entre tamanhos de bloco = " << pior);
    CHECK(pior <= 1e-6);
}

TEST_CASE("04-03 AC-2: ρ do VÉU por SMR × PINCEL contra o oráculo e a SPEC §4.5", "[tinta][veu][legibilidade]")
{
    const auto portador = portador16();
    const auto f = teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs");
    const auto img = teste::rosto64();
    std::vector<double> I(64 * 64);
    for (int r = 0; r < 64; ++r)
        for (int c = 0; c < 64; ++c)
            I[static_cast<std::size_t>(r) * 64 + c] = img[static_cast<std::size_t>(63 - r) * 64 + c];
    for (int a = 0; a < 3; ++a)
        for (int b = 0; b < 3; ++b)
        {
            const auto y = renderVeu(portador, kSmr[a], kP[b], [](int) { return 512; });
            const double r1 = teste::rho(teste::legivel(y, 48000.0, 16384, f, 16.0, 64), I);
            const double r2 = teste::rho(teste::legivel(y, 48000.0, 1024, f, 16.0, 64, 4), I);
            WARN("[medido] VÉU c = 4, SMR " << kSmr[a] << ", p = " << kP[b] << ": ρ₁ = " << r1 << " (Δ "
                                         << r1 - kOraculo[a][b][0] << "), ρ₂ = " << r2 << " (Δ " << r2 - kOraculo[a][b][1] << ")");
            CHECK(std::fabs(r1 - kOraculo[a][b][0]) <= 1e-3);
            CHECK(std::fabs(r2 - kOraculo[a][b][1]) <= 1e-3);
            if (b == 2) // p = 1: comparável à referência não causal da SPEC §4.5
            {
                CHECK(std::fabs(r1 - kSpec[a][0]) <= 0.05);
                CHECK(std::fabs(r2 - kSpec[a][1]) <= 0.05);
            }
        }
}

TEST_CASE("VÉU: silêncio dá tinta nula; setVeu/setPincel recusam fora de PARAMS", "[tinta][veu]")
{
    auto tb = teste::publicar(*teste::tabelaRosto());
    tinta::EscritaPositivo e;
    e.prepare(teste::kFs, 512, 1);
    e.ligarImagem(tb.get());
    e.ligarVeu(true);
    std::vector<float> y(512, 0.0f);
    float* io = y.data();
    double maxAbs = 0.0;
    for (int b = 0; b < 200; ++b)
    {
        std::fill(y.begin(), y.end(), 0.0f);
        e.process(&io, 1, 512);
        for (float s : y)
        {
            REQUIRE(std::isfinite(s));
            maxAbs = std::max(maxAbs, static_cast<double>(std::fabs(s)));
        }
    }
    CHECK(maxAbs == 0.0);
    CHECK_FALSE(e.setVeu(-37.0));
    CHECK_FALSE(e.setVeu(6.5));
    CHECK(e.setVeu(-36.0));
    CHECK(e.setVeu(6.0));
    CHECK_FALSE(e.setPincel(-0.1));
    CHECK_FALSE(e.setPincel(1.1));
    CHECK(e.setPincel(0.0));
    CHECK(e.setPincel(1.0));
}
