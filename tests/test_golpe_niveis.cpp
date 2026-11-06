// Níveis por oitava da Amostra e aliasing da leitura — plano 03-02, AC-1 e AC-2.
#include "espectro_teste.h"
#include "golpe_teste.h"

#include "golpe/Niveis.h"
#include "golpe/Voz.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <memory>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double kPi = 3.14159265358979323846;

std::vector<float> seno(double f, double fs, int n)
{
    std::vector<float> x(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        x[static_cast<std::size_t>(i)] = static_cast<float>(std::sin(2.0 * kPi * f * i / fs));
    return x;
}

// Nível de um trecho central do nível L em dB relativos a um seno de pico 1 (RMS·√2).
double nivelDb(const golpe::Amostra& a, int L, int margem)
{
    const auto& nv = a.niveis[static_cast<std::size_t>(L)];
    double e = 0.0;
    int cont = 0;
    for (int i = margem; i < nv.comprimento - margem; ++i, ++cont)
        e += static_cast<double>(a.x(L, i)) * a.x(L, i);
    return 10.0 * std::log10(std::max(2.0 * e / cont, 1e-30));
}

struct Espectro
{
    double sar, picoDb;
};

// Mesma métrica de measure_aliasing_golpe.py (A), com Blackman-Harris simétrica de 16 384 pontos
// (o Python usou 32 768; aqui a amostra de 2^17 não cobre 32 768 saídas com r = 4,35),
// seno de pico 1 → 1, banda 20 Hz–20 kHz, sinal = ±8 bins em torno de fe.
Espectro medir(const std::vector<float>& y, double fs, double fe)
{
    constexpr int N = 16384;
    std::vector<std::complex<double>> b(N);
    double somaW = 0.0;
    for (int k = 0; k < N; ++k)
    {
        const double t = 2.0 * kPi * k / (N - 1);
        const double w = 0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t);
        somaW += w;
        b[static_cast<std::size_t>(k)] = {w * y[static_cast<std::size_t>(k)], 0.0};
    }
    teste::fftRadix2(b);
    double ps = 0.0, pa = 0.0, pico = 0.0;
    for (int k = 0; k <= N / 2; ++k)
    {
        const double f = k * fs / N;
        if (f < 20.0 || f > 20000.0)
            continue;
        const double m = std::abs(b[static_cast<std::size_t>(k)]) / (somaW / 2.0);
        if (std::fabs(f - fe) <= 8.0 * fs / N)
            ps += m * m;
        else
        {
            pa += m * m;
            pico = std::max(pico, m);
        }
    }
    return {10.0 * std::log10(std::max(ps, 1e-30) / std::max(pa, 1e-30)), 20.0 * std::log10(std::max(pico, 1e-12))};
}
} // namespace

TEST_CASE("AC-2: comprimentos, margens e recusa de entradas", "[golpe][niveis]")
{
    auto a = std::make_unique<golpe::Amostra>();
    for (double fs : {44100.0, 48000.0})
        for (int n : {1, 5292, 5760, golpe::AMOSTRA_MAX})
        {
            std::vector<float> x(static_cast<std::size_t>(n), 0.5f);
            REQUIRE(golpe::construirNiveis(x.data(), n, fs, *a));
            REQUIRE(a->nNiveis == golpe::NIVEIS_MAX);
            CHECK(a->comprimento == n);
            CHECK(a->fs == fs);
            const int esperado[4] = {2 * n, 2 * n, n, (n + 1) / 2};
            int fim = 0;
            for (int L = 0; L < golpe::NIVEIS_MAX; ++L)
            {
                const auto& nv = a->niveis[static_cast<std::size_t>(L)];
                CHECK(nv.comprimento == esperado[L]);
                CHECK(nv.fs == fs * (L == 0 ? 2.0 : std::pow(2.0, 2 - L)));
                CHECK(nv.inicio >= fim);
                fim = nv.inicio + nv.comprimento + 2 * golpe::MARGEM;
                for (int i = 1; i <= golpe::MARGEM; ++i)
                {
                    CHECK(a->x(L, -i) == 0.0f);
                    CHECK(a->x(L, nv.comprimento - 1 + i) == 0.0f);
                }
            }
            CHECK(fim <= golpe::CAPACIDADE);
        }
    std::vector<float> d(10, 1.0f);
    a->comprimento = 7;
    CHECK_FALSE(golpe::construirNiveis(nullptr, 10, 48000.0, *a));
    CHECK_FALSE(golpe::construirNiveis(d.data(), 0, 48000.0, *a));
    CHECK_FALSE(golpe::construirNiveis(d.data(), golpe::AMOSTRA_MAX + 1, 48000.0, *a));
    CHECK_FALSE(golpe::construirNiveis(d.data(), 10, -1.0, *a));
    CHECK(a->comprimento == 7);
}

TEST_CASE("AC-2: passagem ±0,01 dB abaixo de 0,8·corte e rejeição ≥ 90 dB acima de 1,2·corte", "[golpe][niveis]")
{
    const double fs = 48000.0;
    const int n = 48000;
    auto a = std::make_unique<golpe::Amostra>();
    double piorPassagem = 0.0, piorRejeicao = -400.0;
    // Cortes do nível L em Hz (fs_a/2^(L+1)); no nível 0 a rejeição é a das imagens (fs_a − f).
    for (int L = 0; L < golpe::NIVEIS_MAX; ++L)
    {
        const double corte = fs / std::pow(2.0, L + 1);
        const int margem = golpe::TAPS_NIVEL[L] + golpe::TAPS_NIVEL[0];
        for (double frac : {0.1, 0.4, 0.8})
        {
            const auto x = seno(frac * corte, fs, n);
            REQUIRE(golpe::construirNiveis(x.data(), n, fs, *a));
            const double db = nivelDb(*a, L, margem);
            piorPassagem = std::max(piorPassagem, std::fabs(db));
            INFO("L = " << L << ", f = " << frac * corte);
            CHECK(std::fabs(db) <= 0.01);
        }
        if (L == 0)
        {
            // Imagem de f em fs_a − f: subtrai o seno ideal na taxa 2·fs_a e mede o resto.
            for (double frac : {0.1, 0.5, 0.8})
            {
                const double f = frac * corte;
                const auto x = seno(f, fs, n);
                REQUIRE(golpe::construirNiveis(x.data(), n, fs, *a));
                double e = 0.0;
                int cont = 0;
                for (int m = margem; m < 2 * n - margem; ++m, ++cont)
                {
                    const double ideal = std::sin(2.0 * kPi * f * m / (2.0 * fs));
                    const double d = a->x(0, m) - ideal;
                    e += d * d;
                }
                const double db = 10.0 * std::log10(std::max(2.0 * e / cont, 1e-30));
                piorRejeicao = std::max(piorRejeicao, db);
                INFO("imagem de " << f << " Hz: " << db << " dB");
                CHECK(db <= -90.0);
            }
            continue;
        }
        for (double frac : {1.2, 1.5, 1.9})
        {
            const double f = frac * corte;
            if (f >= fs / 2)
                continue;
            const auto x = seno(f, fs, n);
            REQUIRE(golpe::construirNiveis(x.data(), n, fs, *a));
            const double db = nivelDb(*a, L, margem);
            piorRejeicao = std::max(piorRejeicao, db);
            INFO("L = " << L << ", f = " << f);
            CHECK(db <= -90.0);
        }
    }
    WARN("[medido] pior |passagem| = " << piorPassagem << " dB; pior rejeição = " << piorRejeicao << " dB");
}

TEST_CASE("nivelPara: menor nível com dobra fora da banda audível", "[golpe][niveis]")
{
    // fs = 48 kHz: limite 28 kHz → r ≤ 1,167 (L0), 1,944 (L1), 3,889 (L2), 7,78 (L3).
    // fs = 44,1 kHz: limite 24,1 kHz → r ≤ 1,093 (L0), 1,822 (L1), 3,643 (L2).
    CHECK(golpe::nivelPara(0.25, 48000.0, 4) == 0);
    CHECK(golpe::nivelPara(1.0175, 48000.0, 4) == 0);  // +30 cents: banda cheia
    CHECK(golpe::nivelPara(1.0884, 44100.0, 4) == 0);  // 48 → 44,1 kHz sem afinação
    CHECK(golpe::nivelPara(1.1, 44100.0, 4) == 1);
    CHECK(golpe::nivelPara(2.0, 48000.0, 4) == 2);     // +12 st
    CHECK(golpe::nivelPara(4.3537, 44100.0, 4) == 3);  // +24 st, 48 → 44,1
    CHECK(golpe::nivelPara(20.0, 48000.0, 4) == 3);
    CHECK(golpe::nivelPara(3.0, 48000.0, 1) == 0);     // caminho bruto
    CHECK(golpe::nivelPara(1.5, 96000.0, 4) == 0);     // 96 kHz: limite 76 kHz → r ≤ 1,58 (L0)
    CHECK(golpe::nivelPara(3.0, 96000.0, 4) == 2);
}

TEST_CASE("AC-1: dobra ≤ −60 dBFS e SAR ≥ 40 dB com f0 e fe ≤ 10 kHz (C++, depois da mitigação)", "[golpe][niveis][aliasing]")
{
    struct Taxas
    {
        double fsa, fs;
    };
    auto a = std::make_unique<golpe::Amostra>();
    double piorDobra = -400.0, piorSar = 400.0;
    for (const Taxas t : {Taxas{48000, 48000}, Taxas{44100, 48000}, Taxas{48000, 44100}})
        for (double f0 : {1000.0, 2000.0, 5000.0, 10000.0, 15000.0, 19000.0})
        {
            const int ns = golpe::AMOSTRA_MAX; // cobre r até 4,4 com 0,05 s + 16 384 amostras de saída
            const auto x = seno(f0, t.fsa, ns);
            REQUIRE(golpe::construirNiveis(x.data(), ns, t.fsa, *a));
            for (double cents : {0.0, 30.0, -30.0, 100.0, -100.0, 1200.0, -1200.0, 2400.0, -2400.0})
            {
                golpe::Voz v;
                v.prepare(t.fs);
                golpe::ParamsVoz p;
                p.razao = std::pow(2.0, cents / 1200.0) * t.fsa / t.fs;
                v.disparar(a.get(), p);
                const int a0 = static_cast<int>(0.05 * t.fs);
                std::vector<float> y(static_cast<std::size_t>(a0 + 16384), 0.0f);
                v.process(y.data(), static_cast<int>(y.size()));
                const int disponivel = static_cast<int>(ns / p.razao) - 8;
                if (disponivel < a0 + 16384)
                    FAIL("amostra curta para o caso");
                const std::vector<float> trecho(y.begin() + a0, y.end());
                const double fe = f0 * std::pow(2.0, cents / 1200.0);
                const auto m = medir(trecho, t.fs, fe);
                INFO("fs_a " << t.fsa << " fs " << t.fs << " cents " << cents << " f0 " << f0 << " (nível " << v.nivel()
                             << "): SAR " << m.sar << " dB, pico " << m.picoDb << " dBFS");
                if (fe >= t.fs / 2)
                {
                    piorDobra = std::max(piorDobra, m.picoDb);
                    CHECK(m.picoDb <= -60.0);
                }
                else if (fe <= 10000.0 && f0 <= 10000.0)
                {
                    piorSar = std::min(piorSar, m.sar);
                    CHECK(m.sar >= 40.0);
                }
                WARN("[medido] fs_a " << t.fsa << " fs " << t.fs << " cents " << cents << " f0 " << f0 << " L "
                                      << v.nivel() << " SAR " << m.sar << " pico " << m.picoDb);
            }
        }
    WARN("[medido] pior dobra = " << piorDobra << " dBFS; pior SAR (fe ≤ 10 kHz) = " << piorSar << " dB");
}
