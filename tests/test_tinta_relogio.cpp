// Tempo da tinta (ADR-026, plano 05-03): relógio da imagem, fora/loop, rampa de w, saltos e troca de CHAVE.
#include "rt_alloc_guard.h"
#include "tinta_teste.h"

#include "tinta/Escrita.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <functional>
#include <memory>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;
constexpr int PRE = 48000; // 1 s antes da imagem (relógio externo dos golden)

// Tabela das 16 primeiras colunas do rosto(64), CHAVE padrão (relogio_ref, gen_golden).
std::unique_ptr<tinta::ImageTable> tabela16(int linhas = 64)
{
    const auto img = teste::rosto64();
    std::vector<float> sub(static_cast<std::size_t>(linhas) * 16);
    for (int r = 0; r < linhas; ++r)
        for (int c = 0; c < 16; ++c)
            sub[static_cast<std::size_t>(r * 16 + c)] = img[static_cast<std::size_t>(r * 64 + c)];
    const auto fases = teste::lerArrayJson("tinta_linhas_rosto64.json", "fases");
    auto k = teste::chavePadrao();
    k.linhas = linhas;
    auto t = std::make_unique<tinta::ImageTable>();
    REQUIRE(tinta::construir(sub.data(), linhas, 16, tinta::Brilho::Linear, k, fases.data(), *t));
    return t;
}

struct Cenario
{
    bool externo = true;
    bool loop = false;
    double c = 4.0;
    std::function<void(tinta::Escrita&, std::int64_t s0, comum::TriploBuffer<tinta::ImageTable>&)> antesDoBloco;
    std::function<double(std::int64_t s0)> posicao; // relógio externo
};

struct Resultado
{
    std::vector<float> x, y;
    double wMin = 1.0;
    bool finito = true;
    std::uint64_t alocacoes = 0;
};

Resultado rodar(const std::vector<float>& portador, std::int64_t total, const Cenario& cen,
                const std::function<int(int)>& bloco, tinta::ModoEscrita modo = tinta::ModoEscrita::Substituicao)
{
    auto t = tabela16();
    auto tb = teste::publicar(*t);
    auto e = std::make_unique<tinta::Escrita>();
    e->setModo(modo);
    e->prepare(FS, 4096, 1);
    e->ligarImagem(tb.get());
    REQUIRE(e->setColunasPorS(cen.c));
    REQUIRE(e->setBanda(4.0));
    e->setLoop(cen.loop);
    Resultado r;
    r.x.assign(portador.begin(), portador.begin() + total);
    r.y = r.x;
    std::int64_t s0 = 0;
    for (int i = 0; s0 < total; ++i)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(bloco(i), total - s0));
        if (cen.antesDoBloco)
            cen.antesDoBloco(*e, s0, *tb);
        e->setRelogioExterno(cen.externo);
        if (cen.externo)
            e->setPosicaoImagem(cen.posicao ? cen.posicao(s0) : static_cast<double>(s0 - PRE) * cen.c / FS);
        float* io = r.y.data() + s0;
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            e->process(&io, 1, n);
            r.alocacoes += teste::alocacoesRt() - a0;
        }
        if (e->ganhoTinta() >= 0.0)
            r.wMin = std::min(r.wMin, e->ganhoTinta());
        s0 += n;
    }
    for (float v : r.y)
        r.finito = r.finito && std::isfinite(v);
    return r;
}

// Maior variação entre amostras consecutivas da contribuição da tinta d = y − x (o portador mascararia degraus).
double maxDeltaTinta(const Resultado& r, std::int64_t de = 1, std::int64_t ate = -1)
{
    if (ate < 0)
        ate = static_cast<std::int64_t>(r.y.size());
    double m = 0.0;
    for (std::int64_t n = std::max<std::int64_t>(1, de); n < ate; ++n)
    {
        const double d1 = static_cast<double>(r.y[n]) - r.x[n];
        const double d0 = static_cast<double>(r.y[n - 1]) - r.x[n - 1];
        m = std::max(m, std::abs(d1 - d0));
    }
    return m;
}

const auto b512 = [](int) { return 512; };
constexpr std::int64_t EVENTO = 183 * 512; // ≈ 1,95 s, limite de bloco de 512
} // namespace

TEST_CASE("05-03 AC-2: relógio externo, fora → dentro → fora, igual ao golden e sem tinta fora", "[tinta][relogio]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const auto golden = teste::lerF32("tinta_relogio_fora_c4_0a7s.f32");
    const auto total = static_cast<std::int64_t>(golden.size());
    Cenario cen;
    const auto r = rodar(portador, total, cen, b512);
    const double db = teste::erroRmsDb(r.y, golden);
    WARN("[medido] relógio externo fora/dentro contra o golden: " << db << " dB");
    CHECK(db <= -90.0);
    CHECK(r.alocacoes == 0);
    // Fora da imagem a saída é a entrada, bit a bit: antes (p < 0) e depois do fim + 50 ms (p ≥ 16).
    for (std::int64_t n = 0; n < PRE; ++n)
        REQUIRE(r.y[static_cast<std::size_t>(n)] == r.x[static_cast<std::size_t>(n)]);
    const std::int64_t fim = PRE + 16 * 12000 + 2400 + 32;
    for (std::int64_t n = fim; n < total; ++n)
        REQUIRE(r.y[static_cast<std::size_t>(n)] == r.x[static_cast<std::size_t>(n)]);
    // Independência de bloco.
    double pior = 0.0;
    for (int b : {7, 64, 4096, -1})
    {
        const auto z = rodar(portador, total, cen, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; });
        for (std::size_t k = 0; k < z.y.size(); ++k)
            pior = std::max(pior, std::fabs(static_cast<double>(z.y[k]) - r.y[k]));
    }
    WARN("[medido] relógio externo: max |Δ| entre tamanhos de bloco = " << pior);
    CHECK(pior <= 1e-6);
}

TEST_CASE("05-03 AC-2: loop repete a imagem com transição contínua (golden)", "[tinta][relogio]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const auto golden = teste::lerF32("tinta_relogio_loop_c4_0a10s.f32");
    Cenario cen;
    cen.loop = true;
    const auto r = rodar(portador, static_cast<std::int64_t>(golden.size()), cen, b512);
    const double db = teste::erroRmsDb(r.y, golden);
    WARN("[medido] loop contra o golden: " << db << " dB");
    CHECK(db <= -90.0);
    // Depois de entrar, w fica em 1 (a volta C → 0 não é saída da imagem).
    CHECK(r.y.back() != r.x.back());
}

TEST_CASE("05-03 AC-3: relógio interno, mudança de c contínua (golden)", "[tinta][relogio]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const auto golden = teste::lerF32("tinta_relogio_interno_c2a4_0a6s.f32");
    constexpr std::int64_t n1 = 281 * 512;
    Cenario cen;
    cen.externo = false;
    cen.c = 2.0;
    cen.antesDoBloco = [](tinta::Escrita& e, std::int64_t s0, comum::TriploBuffer<tinta::ImageTable>&) {
        if (s0 == n1)
            REQUIRE(e.setColunasPorS(4.0));
    };
    const auto r = rodar(portador, static_cast<std::int64_t>(golden.size()), cen, b512);
    const double db = teste::erroRmsDb(r.y, golden);
    WARN("[medido] relógio interno c 2 → 4 contra o golden: " << db << " dB");
    CHECK(db <= -90.0);
    // Mudar c no relógio interno não salta: nenhuma rampa antes de sair da imagem (p = 16 em ≈ 5,5 s).
    const auto antesDoFim = rodar(portador, 5 * 48000, cen, b512);
    CHECK(antesDoFim.wMin == 1.0);
}

TEST_CASE("05-03 AC-1: relógio interno padrão = comportamento anterior (posição n·c/fs)", "[tinta][relogio]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    Cenario cen;
    cen.externo = false;
    // Dentro da imagem (16 colunas a c = 4 = 4 s): w = 1 o tempo todo, nada muda em relação ao 04-03.
    const auto r = rodar(portador, 4 * 48000 - 4800, cen, b512);
    CHECK(r.wMin == 1.0);
    CHECK(r.alocacoes == 0);
}

TEST_CASE("05-03 AC-3: salto do relógio externo passa pela rampa (sem degrau)", "[tinta][relogio]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const std::int64_t total = 6 * 48000;
    Cenario base;
    base.loop = true;
    const auto r0 = rodar(portador, total, base, b512);
    Cenario salto = base;
    salto.posicao = [](std::int64_t s0) {
        const double p = static_cast<double>(s0 - PRE) * 4.0 / FS;
        return s0 >= 3 * 48000 ? p - 5.0 : p; // volta 5 colunas aos 3 s (loop do host)
    };
    const auto r1 = rodar(portador, total, salto, b512);
    CHECK(r1.finito);
    CHECK(r1.wMin == 0.0); // a rampa desceu até 0 para adotar a posição nova
    const std::int64_t ev = 3 * 48000;
    const double m0 = maxDeltaTinta(r0, ev - 4800, ev + 14400), m1 = maxDeltaTinta(r1, ev - 4800, ev + 14400);
    WARN("[medido] max |Δ(y − x)|: sem salto " << m0 << ", com salto " << m1);
    CHECK(m1 <= 2.0 * m0);
    CHECK(r1.alocacoes == 0);
}

TEST_CASE("05-03 AC-4: troca de CHAVE e de B passam pela rampa; mesma CHAVE não", "[tinta][relogio][chave]")
{
    const auto portador = teste::lerF32("tinta_portador_0a32s.f32");
    const std::int64_t total = 4 * 48000;
    Cenario base;
    base.externo = false;
    base.loop = true;
    const auto r0 = rodar(portador, total, base, b512);

    auto t48 = tabela16(48); // R = 48: CHAVE diferente
    auto mesmaChave = tabela16(64);
    for (int caso = 0; caso < 3; ++caso)
    {
        INFO("caso " << caso << " (0 = CHAVE nova, 1 = B novo, 2 = só imagem nova)");
        Cenario cen = base;
        cen.antesDoBloco = [&, caso](tinta::Escrita& e, std::int64_t s0, comum::TriploBuffer<tinta::ImageTable>& tb) {
            if (s0 != EVENTO)
                return;
            if (caso == 0)
            {
                e.avisarChaveNova();
                tb.escrita() = *t48;
                tb.publicar();
            }
            else if (caso == 1)
                REQUIRE(e.setBanda(3.0));
            else
            {
                auto t = *mesmaChave;
                for (auto& a : t.a)
                    a *= 0.5f; // outra imagem, mesma CHAVE
                tb.escrita() = t;
                tb.publicar();
            }
        };
        for (auto modo : {tinta::ModoEscrita::Substituicao, tinta::ModoEscrita::Positivo})
        {
            const auto r = rodar(portador, total, cen, b512, modo);
            CHECK(r.finito);
            CHECK(r.alocacoes == 0);
            if (caso == 2 || (caso == 1 && modo == tinta::ModoEscrita::Positivo))
                CHECK(r.wMin == 1.0); // sem rampa: só imagem nova; B não mexe no Positivo
            else
                CHECK(r.wMin == 0.0);
            if (modo == tinta::ModoEscrita::Substituicao)
            {
                const double m0 = maxDeltaTinta(r0, EVENTO - 4800, EVENTO + 14400);
                const double m1 = maxDeltaTinta(r, EVENTO - 4800, EVENTO + 14400);
                WARN("[medido] caso " << caso << ": max |Δ(y − x)| " << m1 << " (sem troca " << m0 << ")");
                CHECK(m1 <= 2.0 * m0);
            }
        }
    }
}
