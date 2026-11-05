// Testes do modo Positivo — plano 02-01, AC-2 (= AC-T3) e AC-3 (fasor).
#include "tinta_teste.h"

#include "comum/Prng.h"
#include "tinta/EscritaPositivo.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace ciphra;

namespace
{
constexpr std::int64_t k16s = 16 * 48000;

struct Montagem
{
    std::unique_ptr<comum::TriploBuffer<tinta::ImageTable>> tb;
    tinta::EscritaPositivo e;

    explicit Montagem(int maxBlock = 4096)
    {
        tb = teste::publicar(*teste::tabelaRosto());
        e.prepare(teste::kFs, maxBlock, 1);
        e.ligarImagem(tb.get());
        REQUIRE(e.setColunasPorS(teste::kColunasPorS));
    }
};

double maxAbsDif(const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
        d = std::max(d, std::fabs(static_cast<double>(a[i]) - b[i]));
    return d;
}
} // namespace

TEST_CASE("AC-T3: Positivo igual a tinta_ref.tinta em 16 s (≤ −80 dB), blocos de 512", "[tinta][positivo]")
{
    const auto golden = teste::lerF32("tinta_positivo_rosto64_c2_0a16s.f32");
    REQUIRE(golden.size() == static_cast<std::size_t>(k16s));

    Montagem m;
    const auto y = teste::renderizar(m.e, k16s, [](int) { return 512; });
    const double db = teste::erroRmsDb(y, golden);
    WARN("[medido] erro RMS contra o golden de 16 s, blocos de 512: " << db << " dB");
    CHECK(db <= -80.0);
}

TEST_CASE("AC-T3: independência de bloco {1, 7, 64, 4096, variável}", "[tinta][positivo]")
{
    const auto golden = teste::lerF32("tinta_positivo_rosto64_c2_0a16s.f32");
    Montagem base;
    const auto y512 = teste::renderizar(base.e, k16s, [](int) { return 512; });

    for (int bloco : {1, 7, 64, 4096, -1})
    {
        Montagem m;
        comum::Prng prng(12345); // tamanho variável com semente explícita
        const auto y = teste::renderizar(m.e, k16s, [&](int) {
            return bloco > 0 ? bloco : 1 + static_cast<int>(prng.proximo() % 4096);
        });
        const double dif = maxAbsDif(y, y512);
        const double db = teste::erroRmsDb(y, golden);
        WARN("[medido] bloco " << bloco << ": max |Δ| contra 512 = " << dif << ", erro RMS = " << db
                                        << " dB");
        CHECK(dif <= 1e-6);
        CHECK(db <= -80.0);
    }
}

TEST_CASE("AC-3: |z| a menos de 1e-6 de 1 depois de 10 min", "[tinta][positivo][lento]")
{
    Montagem m;
    std::vector<float> buf(4096);
    float* canal = buf.data();
    const std::int64_t total = static_cast<std::int64_t>(600) * 48000;
    for (std::int64_t pos = 0; pos < total; pos += 4096)
    {
        std::fill(buf.begin(), buf.end(), 0.0f);
        m.e.process(&canal, 1, 4096);
    }
    double pior = 0.0;
    for (int r = 0; r < m.e.banco().linhas(); ++r)
        pior = std::max(pior, std::fabs(m.e.banco().modulo(r) - 1.0));
    WARN("[medido] max ||z| − 1| depois de 10 min = " << pior);
    CHECK(m.e.banco().linhas() == 64);
    CHECK(pior < 1e-6);
}

TEST_CASE("c acima de δ/2 da tabela é limitado a δ/2 no process", "[tinta][positivo]")
{
    const std::int64_t total = 2 * 48000;
    Montagem a, b;
    REQUIRE(a.e.setColunasPorS(8.0));      // aceito (≤ δ_max/2) mas acima de δ/2 = 5,859375
    REQUIRE(b.e.setColunasPorS(5.859375)); // δ/2 da CHAVE padrão
    const auto ya = teste::renderizar(a.e, total, [](int) { return 512; });
    const auto yb = teste::renderizar(b.e, total, [](int) { return 512; });
    CHECK(maxAbsDif(ya, yb) == 0.0);
}

TEST_CASE("Positivo soma no buffer (y = x + tinta) e respeita o ganho", "[tinta][positivo]")
{
    const std::int64_t total = 48000;
    Montagem a, b;
    const auto tinta = teste::renderizar(a.e, total, [](int) { return 256; });

    // Entrada não nula: a saída é entrada + tinta; com G = 0,5 a tinta cai pela metade.
    b.e.setGanho(0.5);
    std::vector<float> y(total);
    for (std::int64_t i = 0; i < total; ++i)
        y[i] = 0.25f * std::sin(0.01f * static_cast<float>(i));
    const auto x = y;
    for (std::int64_t pos = 0; pos < total; pos += 256)
    {
        float* canal = y.data() + pos;
        b.e.process(&canal, 1, 256);
    }
    double pior = 0.0;
    for (std::int64_t i = 0; i < total; ++i)
        pior = std::max(pior, std::fabs((y[i] - x[i]) - 0.5 * tinta[i]));
    CHECK(pior < 1e-6);
}
