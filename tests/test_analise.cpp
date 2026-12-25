// analise:: no núcleo — plano 05-05, AC-1 (Margem igual ao oráculo) e AC-2 (Legibilidade e Ocultação numa janela).
#include "tinta_teste.h"

#include "analise/Fft.h"
#include "analise/Legibilidade.h"
#include "analise/Margem.h"
#include "comum/Prng.h"
#include "tinta/EscritaSubstituicao.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstring>
#include <initializer_list>
#include <numbers>
#include <string>
#include <vector>

using namespace ciphra;
using analise::Variante;

namespace
{
constexpr double kFs = 48000.0;
constexpr std::size_t k6s = 6 * 48000;
constexpr std::size_t k16s = 16 * 48000;

// AC-T4 (test_tinta_substituicao.cpp; reference/out/metricas_substituicao.json, "AC-T4_causal").
constexpr double kRho1 = 0.8096284952645206;
constexpr double kRho2 = 0.3691272931835388;

// Número após uma sequência de chaves no JSON (cada uma procurada depois da anterior). Os golden usam sort_keys.
double numeroApos(const std::string& s, std::initializer_list<const char*> chaves)
{
    std::size_t p = 0;
    for (const char* c : chaves)
    {
        p = s.find(std::string("\"") + c + "\"", p);
        if (p == std::string::npos)
            throw std::runtime_error(std::string("chave ausente: ") + c);
        p += std::strlen(c) + 2;
    }
    p = s.find(':', p);
    return std::strtod(s.c_str() + p + 1, nullptr);
}

std::vector<double> arrayApos(const std::string& s, const char* objeto, const char* chave)
{
    const auto p = s.find(std::string("\"") + objeto + "\"");
    return teste::detalhe::numeros(teste::detalhe::trechoArray(s.substr(p), chave));
}

std::vector<float> ruidoBranco(std::size_t n, double rms, std::uint64_t semente)
{
    comum::Prng prng(semente);
    std::vector<float> x(n);
    for (std::size_t i = 0; i < n; i += 2) // Box–Muller
    {
        const double u1 = std::max(prng.uniforme01(), 1e-300), u2 = prng.uniforme01();
        const double r = std::sqrt(-2.0 * std::log(u1)) * rms;
        x[i] = static_cast<float>(r * std::cos(2.0 * std::numbers::pi * u2));
        if (i + 1 < n)
            x[i + 1] = static_cast<float>(r * std::sin(2.0 * std::numbers::pi * u2));
    }
    return x;
}

// Imagem do rosto R × C fileira-maior com a fileira 0 = grave (I = rosto[::-1, :]).
std::vector<double> imagemRosto()
{
    const auto img = teste::rosto64();
    std::vector<double> I(64 * 64);
    for (int r = 0; r < 64; ++r)
        for (int c = 0; c < 64; ++c)
            I[static_cast<std::size_t>(r) * 64 + c] = img[static_cast<std::size_t>(63 - r) * 64 + c];
    return I;
}

std::vector<double> posicoes(std::size_t a, std::size_t b, double c)
{
    std::vector<double> p(b - a);
    for (std::size_t i = a; i < b; ++i)
        p[i - a] = static_cast<double>(i) * c / kFs; // relógio com âncora (0, 0): RelogioImagem::posicao
    return p;
}
} // namespace

TEST_CASE("analise::fftRadix2: recusa n que não é potência de 2 e acerta um impulso", "[analise]")
{
    std::vector<std::complex<double>> a(8, {0.0, 0.0});
    a[1] = {1.0, 0.0};
    REQUIRE(analise::fftRadix2(a.data(), a.size()));
    for (std::size_t k = 0; k < 8; ++k)
    {
        const double ang = -2.0 * std::numbers::pi * static_cast<double>(k) / 8.0;
        CHECK(std::abs(a[k] - std::complex<double>(std::cos(ang), std::sin(ang))) <= 1e-15);
    }
    std::vector<std::complex<double>> b(6);
    CHECK_FALSE(analise::fftRadix2(b.data(), b.size()));
}

TEST_CASE("Margem: bandas, agrupamento e calibração do PEAQ básico (autoteste do oráculo, 1–2)", "[analise][margem]")
{
    analise::Margem m;
    REQUIRE(m.numBandas() == 109);
    const auto& fc = m.fc();
    for (int i = 1; i < 109; ++i)
        CHECK(fc[static_cast<std::size_t>(i)] > fc[static_cast<std::size_t>(i) - 1]);
    // A soma de U por bin dentro de [F_L, F_U] é 1 (mesmos k_int do oráculo).
    const int kIni = static_cast<int>(std::ceil(80.0 * 2048 / kFs)) + 1, kFim = static_cast<int>(18000.0 * 2048 / kFs) - 1;
    for (int k = kIni; k < kFim; ++k)
        CHECK(std::fabs(m.somaAgrupamentoBin(k) - 1.0) <= 1e-9);

    // Calibração (Kabal §2.4): seno de 1019,5 Hz em escala cheia → pico de |G_L·X|² ≈ 92 dB SPL.
    std::vector<double> x(48000);
    for (std::size_t i = 0; i < x.size(); ++i)
        x[i] = std::sin(2.0 * std::numbers::pi * 1019.5 * static_cast<double>(i) / kFs);
    std::vector<std::complex<double>> X(1025);
    double pico = 0.0;
    for (int q = 0; q < 10; ++q)
    {
        m.dftQuadro(x.data() + q * 1024, X.data());
        for (const auto& v : X)
            pico = std::max(pico, std::norm(v));
    }
    const double db = 10.0 * std::log10(pico * std::pow(analise::Margem::ganhoGL(92.0), 2));
    WARN("[medido] calibração: pico " << db << " dB SPL");
    CHECK(std::fabs(db - 92.0) <= 0.1);
    // Kabal §2.4: com A_max = 32768, G_L = 3,504.
    CHECK(std::fabs(analise::Margem::ganhoGL(92.0, 32768.0) - 3.504) <= 5e-4);
}

TEST_CASE("Margem: idêntico sem perturbação; tom em ruído monotônico; borda dos dados (autoteste, 3–5)", "[analise][margem]")
{
    analise::Margem m;
    const auto ruido = ruidoBranco(2 * 48000, std::pow(10.0, -30.0 / 20.0), 404);
    analise::ResultadoMargem r;
    m.calcular(ruido.data(), ruido.data(), ruido.size(), 92.0, r);
    REQUIRE(r.nQuadros > 0);
    for (auto v : {Variante::M, Variante::C})
        CHECK(analise::Margem::movs(r, v).quadrosPerturbados == 0);

    double anteriorM = -1e9, anteriorC = -1e9;
    int pertTopo[2] = {0, 0};
    for (int nivel : {-40, -30, -20, -10, 0})
    {
        std::vector<float> t(ruido.size());
        const double a = std::sqrt(2.0) * std::pow(10.0, -30.0 / 20.0) * std::pow(10.0, nivel / 20.0);
        for (std::size_t i = 0; i < t.size(); ++i)
            t[i] = ruido[i] + static_cast<float>(a * std::sin(2.0 * std::numbers::pi * 3000.0 * static_cast<double>(i) / kFs));
        m.calcular(ruido.data(), t.data(), t.size(), 92.0, r);
        const auto mM = analise::Margem::movs(r, Variante::M), mC = analise::Margem::movs(r, Variante::C);
        INFO("nível " << nivel << " dB: NMR máx. M " << mM.nmrMaxDb << ", C " << mC.nmrMaxDb);
        CHECK(mM.nmrMaxDb > anteriorM);
        CHECK(mC.nmrMaxDb > anteriorC);
        anteriorM = mM.nmrMaxDb;
        anteriorC = mC.nmrMaxDb;
        if (nivel == 0)
        {
            pertTopo[0] = mM.quadrosPerturbados;
            pertTopo[1] = mC.quadrosPerturbados;
        }
    }
    CHECK(pertTopo[0] > 0);
    CHECK(pertTopo[1] > 0);

    std::vector<float> x(48000, 0.0f);
    x.insert(x.end(), ruido.begin(), ruido.end());
    std::size_t b0 = 0, b1 = 0;
    REQUIRE(analise::Margem::bordaDados(x.data(), x.size(), b0, b1));
    CHECK(b0 >= 48000 - 5);
    CHECK(b0 <= 48000);
    std::vector<float> zeros(4096, 0.0f);
    CHECK_FALSE(analise::Margem::bordaDados(zeros.data(), zeros.size(), b0, b1));
    m.calcular(zeros.data(), zeros.data(), zeros.size(), 92.0, r);
    CHECK(r.nQuadros == 0);
    CHECK_FALSE(analise::Margem::numeros(r).valido);
}

TEST_CASE("05-05 AC-1: Margem em C++ igual a mascaramento_ref (portador × Substituição, 6 s)", "[analise][margem]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const auto subst = teste::lerF32("tinta_substituicao_rosto64_c2_B4_0a16s.f32");
    REQUIRE(portador.size() >= k6s);
    REQUIRE(subst.size() >= k6s);
    const std::string g = teste::detalhe::lerArquivo("analise_margem_par.json");

    analise::Margem m;
    analise::ResultadoMargem r;
    const auto t0 = std::chrono::steady_clock::now();
    m.calcular(portador.data(), subst.data(), k6s, 92.0, r);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    WARN("[medido] Margem de 6 s (281 quadros): " << ms << " ms");

    REQUIRE(r.nQuadros == static_cast<int>(numeroApos(g, {"n_quadros"})));
    for (auto [v, nome] : {std::pair{Variante::M, "M"}, std::pair{Variante::C, "C"}})
    {
        const auto ref = arrayApos(g, nome, "nmr_max_quadro_db");
        REQUIRE(ref.size() == static_cast<std::size_t>(r.nQuadros));
        double pior = 0.0;
        for (int q = 0; q < r.nQuadros; ++q)
            pior = std::max(pior, std::fabs(r.nmrMaxQuadroDb(v, q) - ref[static_cast<std::size_t>(q)]));
        const auto banda = arrayApos(g, nome, "nmr_db_quadro_140");
        REQUIRE(banda.size() == 109);
        double piorBanda = 0.0;
        for (int i = 0; i < 109; ++i)
            piorBanda = std::max(piorBanda, std::fabs(r.nmrDb(v, 140, i) - banda[static_cast<std::size_t>(i)]));
        const auto mv = analise::Margem::movs(r, v);
        const double dTot = mv.totalNmrDb - numeroApos(g, {nome, "total_nmr_db"});
        const double dRel = mv.relDistFrames - numeroApos(g, {nome, "rel_dist_frames"});
        WARN("[medido] variante " << nome << ": max |Δ NMR máx./quadro| = " << pior << " dB; banda (quadro 140) "
                                  << piorBanda << " dB; Δ Total NMR_B = " << dTot << " dB; Δ RelDistFrames_B = " << dRel);
        CHECK(pior <= 0.05);
        CHECK(piorBanda <= 0.05);
        CHECK(std::fabs(dTot) <= 0.01);
        CHECK(std::fabs(dRel) <= 0.001);
        CHECK(mv.quadrosPerturbados == static_cast<int>(numeroApos(g, {nome, "quadros_perturbados"})));
    }
    // Números do medidor (ADR-028) iguais aos de analise_ref.margem_medidor.
    const auto num = analise::Margem::numeros(r);
    REQUIRE(num.valido);
    CHECK(std::fabs(num.p5Db - numeroApos(g, {"medidor", "pior", "p5_db"})) <= 0.05);
    CHECK(std::fabs(num.fracao - numeroApos(g, {"medidor", "pior", "fracao"})) <= 0.001);
    WARN("[medido] medidor: Margem p5 " << num.p5Db << " dB, fração perturbada " << num.fracao);
}

TEST_CASE("05-05 AC-2: ρ₁ e ρ₂ da imagem inteira (32 s) iguais ao AC-T4", "[analise][legibilidade]")
{
    // Mesmo render do AC-T4 (test_tinta_substituicao.cpp, renderSubst com blocos de 512).
    auto y = teste::lerF32("tinta_portador_0a32s.f32");
    REQUIRE(y.size() == 2 * k16s);
    auto tb = teste::publicar(*teste::tabelaRosto());
    tinta::EscritaSubstituicao e;
    e.prepare(kFs, 4096, 1);
    e.ligarImagem(tb.get());
    REQUIRE(e.setColunasPorS(2.0));
    REQUIRE(e.setBanda(4.0));
    for (std::size_t p = 0; p < y.size(); p += 512)
    {
        float* canal = y.data() + p;
        e.process(&canal, 1, static_cast<int>(std::min<std::size_t>(512, y.size() - p)));
    }
    const auto f = teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs");
    const auto I = imagemRosto();
    const auto pos = posicoes(0, y.size(), 2.0);

    analise::Legibilidade leg;
    analise::Leitura l;
    const auto t0 = std::chrono::steady_clock::now();
    REQUIRE(leg.ler(y.data(), y.size(), kFs, 16384, 8, f.data(), 64, pos.data(), false, 64, l));
    const double r1 = analise::Legibilidade::rho(l, I.data());
    const double ms1 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    REQUIRE(leg.ler(y.data(), y.size(), kFs, 1024, 4, f.data(), 64, pos.data(), false, 64, l));
    const double r2 = analise::Legibilidade::rho(l, I.data());
    for (int c = 0; c < 64; ++c)
        CHECK(l.conta[static_cast<std::size_t>(c)] > 0);
    WARN("[medido] 32 s: ρ₁ = " << r1 << " (Δ " << r1 - kRho1 << "), ρ₂ = " << r2 << " (Δ " << r2 - kRho2 << "); ρ₁ em "
                                << ms1 << " ms");
    CHECK(std::fabs(r1 - kRho1) <= 1e-3);
    CHECK(std::fabs(r2 - kRho2) <= 1e-3);
}

TEST_CASE("05-05 AC-2: ρ₁ e ρ₂ numa janela de 8 s iguais a analise_ref (colunas que passaram)", "[analise][legibilidade]")
{
    const auto y = teste::lerF32("tinta_substituicao_rosto64_c2_B4_0a16s.f32");
    REQUIRE(y.size() == k16s);
    const std::string g = teste::detalhe::lerArquivo("analise_rho_janela.json");
    const auto jan = teste::lerArrayJson("analise_rho_janela.json", "janela_amostras");
    REQUIRE(jan.size() == 2);
    const auto a = static_cast<std::size_t>(jan[0]), b = static_cast<std::size_t>(jan[1]);
    const auto f = teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs");
    const auto I = imagemRosto();
    const auto pos = posicoes(a, b, 2.0);

    analise::Legibilidade leg;
    analise::Leitura l1, l2;
    REQUIRE(leg.ler(y.data() + a, b - a, kFs, 16384, 8, f.data(), 64, pos.data(), false, 64, l1));
    REQUIRE(leg.ler(y.data() + a, b - a, kFs, 1024, 4, f.data(), 64, pos.data(), false, 64, l2));
    const auto k1 = teste::lerArrayJson("analise_rho_janela.json", "conta1");
    const auto k2 = teste::lerArrayJson("analise_rho_janela.json", "conta2");
    for (int c = 0; c < 64; ++c)
    {
        CHECK(l1.conta[static_cast<std::size_t>(c)] == static_cast<int>(k1[static_cast<std::size_t>(c)]));
        CHECK(l2.conta[static_cast<std::size_t>(c)] == static_cast<int>(k2[static_cast<std::size_t>(c)]));
    }
    const double r1 = analise::Legibilidade::rho(l1, I.data()), r2 = analise::Legibilidade::rho(l2, I.data());
    const double g1 = numeroApos(g, {"rho1"}), g2 = numeroApos(g, {"rho2"});
    WARN("[medido] janela [4 s, 12 s): ρ₁ = " << r1 << " (Δ " << r1 - g1 << "), ρ₂ = " << r2 << " (Δ " << r2 - g2 << ")");
    CHECK(std::fabs(r1 - g1) <= 1e-3);
    CHECK(std::fabs(r2 - g2) <= 1e-3);
}

TEST_CASE("Legibilidade: loop toma p mod C; fora da imagem e entradas inválidas não contam", "[analise][legibilidade]")
{
    const auto ruido = ruidoBranco(4 * 48000, 0.1, 9);
    const double f[2] = {3000.0, 3011.71875};
    analise::Legibilidade leg;
    analise::Leitura l;
    // C = 4 colunas a c = 2: 4 s percorrem p de 0 a 8 → com loop, cada coluna recebe as duas voltas.
    const auto pos = posicoes(0, ruido.size(), 2.0);
    REQUIRE(leg.ler(ruido.data(), ruido.size(), kFs, 1024, 4, f, 2, pos.data(), true, 4, l));
    for (int c = 0; c < 4; ++c)
        CHECK(l.conta[static_cast<std::size_t>(c)] > 0);
    REQUIRE(leg.ler(ruido.data(), ruido.size(), kFs, 1024, 4, f, 2, pos.data(), false, 4, l));
    int total = 0;
    for (int c = 0; c < 4; ++c)
        total += l.conta[static_cast<std::size_t>(c)];
    CHECK(total < 4 * 48000 / 256 / 2 + 4); // sem loop, só os 2 primeiros segundos estão dentro (0 ≤ p < 4)
    std::vector<double> neg(ruido.size(), -1.0);
    REQUIRE(leg.ler(ruido.data(), ruido.size(), kFs, 1024, 4, f, 2, neg.data(), true, 4, l));
    for (int c = 0; c < 4; ++c)
        CHECK(l.conta[static_cast<std::size_t>(c)] == 0);
    std::vector<double> I(8, 1.0);
    CHECK(analise::Legibilidade::rho(l, I.data()) == 0.0);
    CHECK_FALSE(leg.ler(ruido.data(), 100, kFs, 1024, 4, f, 2, pos.data(), false, 4, l));
    CHECK_FALSE(leg.ler(ruido.data(), ruido.size(), kFs, 1000, 4, f, 2, pos.data(), false, 4, l));
}
