// Banco de passa-bandas SVF TPT — plano 04-01, AC-1.
#include "tinta_teste.h"

#include "comum/Prng.h"
#include "espectro_teste.h"
#include "tinta/BancoBP.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double kPi = 3.14159265358979323846;

// Oráculo de reference/bancobp_ref.sos_bp: biquad da bilinear pré-distorcida em f_r, forma direta II
// transposta em double (mesma H(z) do SVF TPT; realização diferente).
struct Biquad
{
    double b0, b2, a1, a2, z1 = 0.0, z2 = 0.0;
    Biquad(double f0, double B, double fs)
    {
        const double k = B / f0, g = std::tan(kPi * f0 / fs), a0 = 1.0 + k * g + g * g;
        b0 = k * g / a0;
        b2 = -k * g / a0;
        a1 = 2.0 * (g * g - 1.0) / a0;
        a2 = (1.0 - k * g + g * g) / a0;
    }
    double operator()(double x)
    {
        const double y = b0 * x + z1;
        z1 = -a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

std::vector<double> freqsPadrao()
{
    const auto t = teste::tabelaRosto();
    return std::vector<double>(t->freq.begin(), t->freq.begin() + t->linhas);
}

// Amplitude de um seno de frequência conhecida por mínimos quadrados (seno e cosseno).
double amplitude(const std::vector<double>& y, int ini, double f, double fs)
{
    double ss = 0, cc = 0, sc = 0, ys = 0, yc = 0;
    for (std::size_t n = static_cast<std::size_t>(ini); n < y.size(); ++n)
    {
        const double s = std::sin(2 * kPi * f * static_cast<double>(n) / fs);
        const double c = std::cos(2 * kPi * f * static_cast<double>(n) / fs);
        ss += s * s;
        cc += c * c;
        sc += s * c;
        ys += y[n] * s;
        yc += y[n] * c;
    }
    const double det = ss * cc - sc * sc;
    const double A = (ys * cc - yc * sc) / det, B = (yc * ss - ys * sc) / det;
    return std::hypot(A, B);
}
} // namespace

TEST_CASE("AC-1: BancoBP igual ao oráculo bancobp_ref (≤ −100 dB por linha)", "[tinta][bancobp]")
{
    const auto f = freqsPadrao();
    const int R = static_cast<int>(f.size());
    double pior = -400.0;
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (double B : {1.0, 4.0, 0.5 * 4 * 48000.0 / 16384})
        {
            tinta::BancoBP bp;
            REQUIRE(bp.configurar(f.data(), R, B, fs));
            std::vector<Biquad> ref;
            for (double fr : f)
                ref.emplace_back(fr, B, fs);
            comum::Prng prng(11);
            const int n = static_cast<int>(fs);
            std::vector<double> e2(static_cast<std::size_t>(R), 0.0), r2(static_cast<std::size_t>(R), 0.0);
            std::vector<double> saida(static_cast<std::size_t>(R));
            for (int i = 0; i < n; ++i)
            {
                const double x = 2.0 * prng.uniforme01() - 1.0;
                bp.amostraPorLinha(0, x, saida.data());
                for (int r = 0; r < R; ++r)
                {
                    const double o = ref[static_cast<std::size_t>(r)](x);
                    const double d = saida[static_cast<std::size_t>(r)] - o;
                    e2[static_cast<std::size_t>(r)] += d * d;
                    r2[static_cast<std::size_t>(r)] += o * o;
                }
            }
            for (int r = 0; r < R; ++r)
            {
                const double db = 10.0 * std::log10(std::max(e2[static_cast<std::size_t>(r)], 1e-300) / r2[static_cast<std::size_t>(r)]);
                pior = std::max(pior, db);
                INFO("fs " << fs << " B " << B << " linha " << r);
                CHECK(db <= -100.0);
            }
        }
    WARN("[medido] pior erro de linha contra o oráculo: " << pior << " dB");
}

TEST_CASE("AC-1: ganho 1 em f_r e largura de −3 dB da bilinear", "[tinta][bancobp]")
{
    const auto f = freqsPadrao();
    double piorGanho = 0.0, piorLargura = 0.0, piorDesvioB = 0.0;
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (double B : {1.0, 4.0})
            for (int r : {0, 63})
            {
                const double fr = f[static_cast<std::size_t>(r)];
                // Ganho: seno em f_r por 6 s (transitório e^(−π·B·t) < 1e-7), ajuste nos últimos 0,5 s.
                tinta::BancoBP bp;
                REQUIRE(bp.configurar(&fr, 1, B, fs));
                const int n = static_cast<int>(6 * fs);
                std::vector<double> y(static_cast<std::size_t>(n));
                double s = 0.0;
                for (int i = 0; i < n; ++i)
                {
                    bp.amostraPorLinha(0, std::sin(2 * kPi * fr * i / fs), &s);
                    y[static_cast<std::size_t>(i)] = s;
                }
                const double g = amplitude(y, n - static_cast<int>(0.5 * fs), fr, fs);
                piorGanho = std::max(piorGanho, std::fabs(g - 1.0));
                CHECK(std::fabs(g - 1.0) <= 1e-6);

                // Largura: resposta ao impulso, |H| por FFT com resolução ≤ 0,025 Hz (N ≥ 40·fs),
                // bordas de −3 dB interpoladas linearmente.
                tinta::BancoBP bi;
                REQUIRE(bi.configurar(&fr, 1, B, fs));
                std::size_t N = 1;
                while (static_cast<double>(N) < 40.0 * fs)
                    N <<= 1;
                std::vector<std::complex<double>> h(N);
                for (std::size_t i = 0; i < N; ++i)
                {
                    bi.amostraPorLinha(0, i == 0 ? 1.0 : 0.0, &s);
                    h[i] = {s, 0.0};
                }
                teste::fftRadix2(h);
                const double df = fs / static_cast<double>(N);
                auto mag = [&](std::size_t k) { return std::abs(h[k]); };
                const auto kc = static_cast<std::size_t>(std::lround(fr / df));
                const double alvo = std::sqrt(0.5);
                std::size_t k1 = kc, k2 = kc;
                while (mag(k1) > alvo)
                    --k1;
                while (mag(k2) > alvo)
                    ++k2;
                const double e1 = (static_cast<double>(k1) + (alvo - mag(k1)) / (mag(k1 + 1) - mag(k1))) * df;
                const double e2 = (static_cast<double>(k2) - (alvo - mag(k2)) / (mag(k2 - 1) - mag(k2))) * df;
                const double medida = e2 - e1;
                // Previsão da bilinear: bordas analógicas ω = (±k + √(k² + 4))/2 (em unidades de ω0),
                // digitais f = fs/π·atan(ω·g).
                const double k = B / fr, gg = std::tan(kPi * fr / fs);
                const double wa1 = (-k + std::sqrt(k * k + 4)) / 2, wa2 = (k + std::sqrt(k * k + 4)) / 2;
                const double prev = fs / kPi * (std::atan(wa2 * gg) - std::atan(wa1 * gg));
                piorLargura = std::max(piorLargura, std::fabs(medida / prev - 1.0));
                piorDesvioB = std::max(piorDesvioB, std::fabs(medida / B - 1.0));
                INFO("fs " << fs << " B " << B << " f_r " << fr << ": largura " << medida << " Hz, prevista " << prev);
                CHECK(std::fabs(medida / prev - 1.0) <= 0.005);
            }
    WARN("[medido] |ganho − 1| ≤ " << piorGanho << "; largura × bilinear ≤ " << 100 * piorLargura
                                    << " %; largura × B ≤ " << 100 * piorDesvioB << " %");
}

TEST_CASE("BancoBP recusa linhas acima de 0,49·fs e B ≤ 0", "[tinta][bancobp]")
{
    tinta::BancoBP bp;
    const double ok[2] = {1000.0, 2000.0};
    CHECK(bp.configurar(ok, 2, 4.0, 48000.0));
    CHECK(bp.linhas() == 2);
    const double alta[2] = {1000.0, 23600.0};
    CHECK_FALSE(bp.configurar(alta, 2, 4.0, 48000.0));
    CHECK(bp.linhas() == 0);
    CHECK_FALSE(bp.configurar(ok, 2, 0.0, 48000.0));
    CHECK_FALSE(bp.configurar(nullptr, 2, 4.0, 48000.0));
}
