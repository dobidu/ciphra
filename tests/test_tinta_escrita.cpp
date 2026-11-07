// tinta::Escrita (tinta.modo e troca com crossfade de 50 ms) — plano 04-03, AC-3 e AC-4.
#include "tinta_teste.h"

#include "tinta/Escrita.h"
#include "tinta/EscritaEntalhe.h"
#include "tinta/EscritaPositivo.h"
#include "tinta/EscritaSubstituicao.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace ciphra;
using tinta::ModoEscrita;

namespace
{
constexpr double kPi = 3.14159265358979323846;
const ModoEscrita kModos[4] = {ModoEscrita::Desligada, ModoEscrita::Positivo, ModoEscrita::Entalhe, ModoEscrita::Substituicao};
const char* nome(ModoEscrita m)
{
    switch (m)
    {
    case ModoEscrita::Desligada: return "Desligada";
    case ModoEscrita::Positivo: return "Positivo";
    case ModoEscrita::Entalhe: return "Entalhe";
    default: return "Substituição";
    }
}

std::vector<float> portador(double s)
{
    auto c = teste::lerF32("tinta_portador_0a32s.f32");
    c.resize(static_cast<std::size_t>(s * 48000));
    return c;
}

template <class E>
std::vector<float> render(E& e, const std::vector<float>& x, const std::function<int(int)>& bloco)
{
    std::vector<float> y = x;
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

std::vector<float> renderFixo(ModoEscrita m, comum::TriploBuffer<tinta::ImageTable>* tb, const std::vector<float>& x,
                              const std::function<int(int)>& bloco)
{
    tinta::Escrita e;
    e.setModo(m);
    e.prepare(teste::kFs, 4096, 1);
    e.ligarImagem(tb);
    return render(e, x, bloco);
}

double rms(const std::vector<float>& v, std::size_t a, std::size_t n)
{
    double s = 0.0;
    for (std::size_t k = a; k < a + n; ++k)
        s += static_cast<double>(v[k]) * v[k];
    return std::sqrt(s / static_cast<double>(n));
}
} // namespace

TEST_CASE("04-03 AC-3: Escrita em modo fixo igual ao modo isolado, em qualquer bloco", "[tinta][escrita]")
{
    const auto x = portador(4.0);
    for (int b : {1, 64, 512, -1})
    {
        auto bloco = [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; };
        for (ModoEscrita m : kModos)
        {
            auto tb = teste::publicar(*teste::tabelaRosto());
            const auto y = renderFixo(m, tb.get(), x, bloco);
            auto tb2 = teste::publicar(*teste::tabelaRosto());
            std::vector<float> ref;
            if (m == ModoEscrita::Desligada)
                ref = x;
            else if (m == ModoEscrita::Positivo)
            {
                tinta::EscritaPositivo e;
                e.prepare(teste::kFs, 4096, 1);
                e.ligarImagem(tb2.get());
                e.ligarVeu(true);
                ref = render(e, x, bloco);
            }
            else if (m == ModoEscrita::Entalhe)
            {
                tinta::EscritaEntalhe e;
                e.prepare(teste::kFs, 4096, 1);
                e.ligarImagem(tb2.get());
                ref = render(e, x, bloco);
            }
            else
            {
                tinta::EscritaSubstituicao e;
                e.prepare(teste::kFs, 4096, 1);
                e.ligarImagem(tb2.get());
                ref = render(e, x, bloco);
            }
            double pior = 0.0;
            for (std::size_t k = 0; k < y.size(); ++k)
                pior = std::max(pior, std::fabs(static_cast<double>(y[k]) - ref[k]));
            INFO(nome(m) << ", bloco " << b);
            CHECK(pior <= 1e-6);
            if (b == 512)
                WARN("[medido] Escrita × modo isolado, " << nome(m) << ": max |Δ| = " << pior);
        }
    }
}

TEST_CASE("04-03 AC-4: troca de modo com crossfade de 50 ms nas 12 transições", "[tinta][escrita][troca]")
{
    const auto x = portador(5.0);
    const std::size_t sw = 2 * 48000 + 77; // troca pedida no meio do áudio
    for (ModoEscrita a : kModos)
        for (ModoEscrita b : kModos)
        {
            if (a == b)
                continue;
            auto tb = teste::publicar(*teste::tabelaRosto());
            tinta::Escrita e;
            e.setModo(a);
            e.prepare(teste::kFs, 4096, 1);
            e.ligarImagem(tb.get());
            const int T = e.amostrasDeTroca();
            REQUIRE(T == 2400);

            std::vector<float> y = x;
            std::size_t pos = 0;
            int reiniciosAntes = -1, amostrasEmTroca = 0;
            bool pedido = false, terminou = false;
            while (pos < y.size())
            {
                if (!pedido && pos >= sw)
                {
                    reiniciosAntes = e.reinicializacoesBanco();
                    e.setModo(b);
                    pedido = true;
                }
                // Blocos de 1 amostra na janela da troca (para medir a duração), 256 fora dela.
                const bool janela = pos + 256 > sw && pos < sw + static_cast<std::size_t>(T) + 2;
                const std::size_t n = std::min<std::size_t>(janela ? 1 : 256, y.size() - pos);
                float* canal = y.data() + pos;
                e.process(&canal, 1, static_cast<int>(n));
                pos += n;
                if (pedido && !terminou)
                {
                    if (e.emTroca())
                        amostrasEmTroca += static_cast<int>(n);
                    else
                    {
                        amostrasEmTroca += static_cast<int>(n);
                        terminou = true;
                    }
                }
            }
            INFO(nome(a) << " → " << nome(b));
            CHECK(amostrasEmTroca == T);
            CHECK(e.modo() == b);

            // Banco BP: Entalhe ↔ Substituição sem reinício; não BP → BP reinicia (frio).
            const int novosReinicios = e.reinicializacoesBanco() - reiniciosAntes;
            const bool aBP = a == ModoEscrita::Entalhe || a == ModoEscrita::Substituicao;
            const bool bBP = b == ModoEscrita::Entalhe || b == ModoEscrita::Substituicao;
            if (aBP && bBP)
                CHECK(novosReinicios == 0);
            if (!aBP && bBP)
                CHECK(novosReinicios == 1);

            // Clique: maior |Δy| na troca ≤ 2× o maior no regime (1 s antes e 1 s depois).
            auto dmax = [&](std::size_t i0, std::size_t i1) {
                double d = 0.0;
                for (std::size_t k = i0 + 1; k < i1; ++k)
                    d = std::max(d, std::fabs(static_cast<double>(y[k]) - y[k - 1]));
                return d;
            };
            const double dTroca = dmax(sw - 1, sw + T);
            const double dReg = std::max(dmax(sw - 48000, sw), dmax(sw + T, sw + T + 48000));
            CHECK(dTroca <= 2.0 * dReg);

            // Nível: RMS em janelas de 10 ms na troca ≤ máx(antes, depois) + 1 dB (contrafactuais fixos).
            auto tbA = teste::publicar(*teste::tabelaRosto());
            auto tbB = teste::publicar(*teste::tabelaRosto());
            const auto yA = renderFixo(a, tbA.get(), x, [](int) { return 256; });
            const auto yB = renderFixo(b, tbB.get(), x, [](int) { return 256; });
            double excessoIgual = -100.0, excessoPotencia = -100.0;
            std::vector<float> yP(static_cast<std::size_t>(T));
            for (int k = 0; k < T; ++k)
            {
                const double u = static_cast<double>(k) / T;
                yP[static_cast<std::size_t>(k)] = static_cast<float>(std::cos(0.5 * kPi * u) * yA[sw + k] + std::sin(0.5 * kPi * u) * yB[sw + k]);
            }
            for (std::size_t w = 0; w + 480 <= static_cast<std::size_t>(T); w += 480)
            {
                const double ref = std::max(rms(yA, sw + w, 480), rms(yB, sw + w, 480));
                excessoIgual = std::max(excessoIgual, 20.0 * std::log10(rms(y, sw + w, 480) / ref));
                excessoPotencia = std::max(excessoPotencia, 20.0 * std::log10(rms(yP, w, 480) / ref));
            }
            CHECK(excessoIgual <= 1.0);

            // Troca exata quando o modo novo já estava aquecido (Desligada/Positivo entre si, Entalhe ↔ Substituição).
            if ((aBP && bBP) || (!aBP && !bBP))
            {
                double pior = 0.0;
                for (int k = 0; k < T; ++k)
                {
                    const double g = 0.5 - 0.5 * std::cos(kPi * k / T);
                    pior = std::max(pior, std::fabs(y[sw + k] - ((1.0 - g) * yA[sw + k] + g * yB[sw + k])));
                }
                CHECK(pior <= 1e-6);
            }

            // Saída depois da troca × modo novo fixo (transitório do banco frio quando a não é BP).
            std::string trans;
            for (auto [i0, i1] : {std::pair{2400, 4800}, std::pair{4800, 9600}, std::pair{9600, 19200}, std::pair{19200, 38400}})
            {
                double e2 = 0.0, r2 = 0.0;
                for (std::size_t k = sw + i0; k < sw + i1; ++k)
                {
                    const double d = static_cast<double>(y[k]) - yB[k];
                    e2 += d * d;
                    r2 += static_cast<double>(yB[k]) * yB[k];
                }
                trans += " " + std::to_string(static_cast<int>(1000 * i0 / 48000)) + "–" + std::to_string(static_cast<int>(1000 * i1 / 48000)) +
                         " ms: " + std::to_string(e2 > 0 ? 10.0 * std::log10(e2 / r2) : -400.0) + " dB;";
            }
            WARN("[medido] " << nome(a) << " → " << nome(b) << ": |Δy| troca/regime " << dTroca / dReg << "; excesso de RMS "
                             << excessoIgual << " dB (ganho igual) × " << excessoPotencia << " dB (potência igual); y − fixo(novo):"
                             << trans);
        }
}

TEST_CASE("Escrita: pedido durante a troca vale depois dela (o último vence)", "[tinta][escrita][troca]")
{
    auto tb = teste::publicar(*teste::tabelaRosto());
    tinta::Escrita e;
    e.setModo(ModoEscrita::Entalhe);
    e.prepare(teste::kFs, 512, 1);
    e.ligarImagem(tb.get());
    std::vector<float> y(512, 0.0f);
    float* io = y.data();
    e.process(&io, 1, 512);
    e.setModo(ModoEscrita::Substituicao);
    e.process(&io, 1, 512);
    CHECK(e.emTroca());
    e.setModo(ModoEscrita::Positivo);
    e.setModo(ModoEscrita::Desligada);
    for (int i = 0; i < 4; ++i)
        e.process(&io, 1, 512);
    CHECK(e.modo() == ModoEscrita::Substituicao); // 5·512 = 2560 ≥ 2400: primeira troca terminou neste bloco
    e.process(&io, 1, 512);
    CHECK(e.modo() == ModoEscrita::Desligada);
    CHECK(e.emTroca());
}
