// Modo Substituição — plano 04-02, AC-2 e AC-3 (= AC-T4).
#include "espectro_teste.h"
#include "tinta_teste.h"

#include "comum/Prng.h"
#include "tinta/EscritaSubstituicao.h"
#include "tinta/PassaBaixaTPT.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <functional>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr std::int64_t k16s = 16 * 48000;

// Métricas do oráculo causal com fases de Schroeder (ADR-017; reference/out/metricas_substituicao.json,
// "AC-T4_causal"), gravadas por reference/substituicao_ref.py em 2026-11-06 (plano 04-03; venv numpy 1.26.4,
// scipy 1.17.1), portador de 32 s. Com as fases de semente (04-02): 0,8072 / 0,4418 / −1,9174 dB.
constexpr double kRho1 = 0.8096284952645206;
constexpr double kRho2 = 0.3691272931835388;
constexpr double kDeltaEfft = -1.922602659297433; // dB, soma de bins, FFT de 2^21 pontos
constexpr std::size_t kNfftBanda = std::size_t{1} << 21;

// Oráculo da LP: scipy.signal.butter(2, fc) pela bilinear com pré-distorção no corte, forma direta II
// transposta em double.
struct ButterLp
{
    double b0, b1, b2, a1, a2, z1 = 0.0, z2 = 0.0;
    ButterLp(double fc, double fs)
    {
        const double K = std::tan(kPi * fc / fs), s2 = std::sqrt(2.0), a0 = 1.0 + s2 * K + K * K;
        b0 = K * K / a0;
        b1 = 2.0 * b0;
        b2 = b0;
        a1 = 2.0 * (K * K - 1.0) / a0;
        a2 = (1.0 - s2 * K + K * K) / a0;
    }
    double operator()(double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

std::vector<float> renderSubst(const std::vector<float>& portador, const std::function<int(int)>& bloco)
{
    auto tb = teste::publicar(*teste::tabelaRosto());
    tinta::EscritaSubstituicao e;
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

// Energia nos bins da FFT de nfft pontos (zero-padding) entre fLo e fHi (substituicao_ref.delta_e_fft).
double energiaBanda(const std::vector<float>& x, double fs, double fLo, double fHi)
{
    std::vector<std::complex<double>> a(kNfftBanda);
    for (std::size_t i = 0; i < x.size(); ++i)
        a[i] = {static_cast<double>(x[i]), 0.0};
    teste::fftRadix2(a);
    double e = 0.0;
    for (std::size_t k = 0; k <= kNfftBanda / 2; ++k)
    {
        const double f = static_cast<double>(k) * fs / static_cast<double>(kNfftBanda);
        if (f >= fLo && f <= fHi)
            e += std::norm(a[k]);
    }
    return e;
}
} // namespace

TEST_CASE("fasesSchroeder igual a bancobp_ref.fases_schroeder (ADR-017)", "[tinta][substituicao]")
{
    std::vector<double> f(64);
    tinta::fasesSchroeder(64, f.data());
    for (int r = 0; r < 64; ++r)
    {
        double ref = std::fmod(-kPi * r * (r - 1) / 64.0, 2 * kPi);
        if (ref < 0)
            ref += 2 * kPi;
        CHECK(std::fabs(f[static_cast<std::size_t>(r)] - ref) <= 1e-12);
        CHECK(f[static_cast<std::size_t>(r)] >= 0.0);
        CHECK(f[static_cast<std::size_t>(r)] < 2 * kPi);
    }
}

TEST_CASE("PassaBaixaTPT igual a butter(2, fc) (≤ −100 dB) e recusa fora da faixa", "[tinta][substituicao]")
{
    double pior = -400.0;
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (double fc : {11.71875 / 4, 100.0, 5000.0})
        {
            tinta::PassaBaixaTPT lp;
            REQUIRE(lp.configurar(fc, fs));
            ButterLp ref(fc, fs);
            comum::Prng prng(5);
            double e2 = 0.0, r2 = 0.0;
            for (int i = 0; i < static_cast<int>(fs); ++i)
            {
                const double x = 2.0 * prng.uniforme01() - 1.0;
                const double o = ref(x);
                const double d = lp.amostra(0, x) - o;
                e2 += d * d;
                r2 += o * o;
            }
            const double db = 10.0 * std::log10(std::max(e2, 1e-300) / r2);
            pior = std::max(pior, db);
            INFO("fs " << fs << " fc " << fc);
            CHECK(db <= -100.0);
        }
    WARN("[medido] PassaBaixaTPT contra butter(2): pior " << pior << " dB");
    tinta::PassaBaixaTPT lp;
    CHECK_FALSE(lp.configurar(0.0, 48000.0));
    CHECK_FALSE(lp.configurar(23600.0, 48000.0));
    CHECK_FALSE(lp.configurado());
}

TEST_CASE("04-02 AC-2: Substituição igual ao golden (≤ −100 dB) e independente de bloco", "[tinta][substituicao]")
{
    auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const auto golden = teste::lerF32("tinta_substituicao_rosto64_c2_B4_0a16s.f32");
    REQUIRE(portador.size() == static_cast<std::size_t>(2 * k16s));
    REQUIRE(golden.size() == static_cast<std::size_t>(k16s));
    portador.resize(static_cast<std::size_t>(k16s));

    const auto y = renderSubst(portador, [](int) { return 512; });
    const double db = teste::erroRmsDb(y, golden);
    WARN("[medido] Substituição contra o golden de 16 s: " << db << " dB");
    CHECK(db <= -100.0);

    double pior = 0.0;
    for (int b : {1, 7, 64, 4096, -1})
    {
        const auto z = renderSubst(portador, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; });
        for (std::size_t k = 0; k < z.size(); ++k)
            pior = std::max(pior, std::fabs(static_cast<double>(z[k]) - y[k]));
    }
    WARN("[medido] Substituição: max |Δ| entre tamanhos de bloco = " << pior);
    CHECK(pior <= 1e-6);
}

TEST_CASE("04-02 AC-3 (= AC-T4): Substituição legível com a CHAVE e oculta no comum, 32 s", "[tinta][substituicao][legibilidade]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    REQUIRE(portador.size() == static_cast<std::size_t>(2 * k16s));
    const auto y = renderSubst(portador, [](int) { return 512; });

    const auto f = teste::lerArrayJson("tinta_linhas_rosto64.json", "freqs");
    const auto img = teste::rosto64();
    constexpr int C = 64;
    std::vector<double> I(64 * C);
    for (int r = 0; r < 64; ++r)
        for (int c = 0; c < C; ++c)
            I[static_cast<std::size_t>(r) * C + c] = img[static_cast<std::size_t>(63 - r) * 64 + c];
    const double r1 = teste::rho(teste::legivel(y, 48000.0, 16384, f, 32.0, C), I);
    const double r2 = teste::rho(teste::legivel(y, 48000.0, 1024, f, 32.0, C, 4), I);

    const double fLo = f.front() - 20.0, fHi = f.back() + 20.0;
    const double dE = 10.0 * std::log10(energiaBanda(y, 48000.0, fLo, fHi) / energiaBanda(portador, 48000.0, fLo, fHi));

    WARN("[medido] Substituição 32 s: ρ₁ = " << r1 << " (Δ " << r1 - kRho1 << "), ρ₂ = " << r2 << " (Δ " << r2 - kRho2
                                             << "), ΔE banda (FFT) = " << dE << " dB (Δ " << dE - kDeltaEfft << ")");
    CHECK(r1 >= 0.78);
    CHECK(r2 <= 0.50);
    CHECK(std::fabs(dE) <= 3.0);
    CHECK(std::fabs(r1 - kRho1) <= 1e-3);
    CHECK(std::fabs(r2 - kRho2) <= 1e-3);
    CHECK(std::fabs(dE - kDeltaEfft) <= 0.05);
}

TEST_CASE("Substituição: setBanda e setColunasPorS recusam fora das faixas de PARAMS", "[tinta][substituicao]")
{
    tinta::EscritaSubstituicao e;
    CHECK_FALSE(e.setBanda(0.5));
    CHECK(e.setBanda(1.0));
    CHECK(e.setBanda(11.71875));
    CHECK_FALSE(e.setBanda(12.0));
    CHECK_FALSE(e.setColunasPorS(0.2));
    CHECK(e.setColunasPorS(2.0));
}
