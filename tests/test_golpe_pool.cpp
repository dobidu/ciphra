// Pool de vozes do GOLPE — plano 03-03, AC-1 a AC-4 (ADR-016).
#include "golpe_teste.h"
#include "host_simulado.h"

#include "comum/TriploBuffer.h"
#include "golpe/Niveis.h"
#include "golpe/PoolVozes.h"
#include "queda/Agendador.h"
#include "queda/Plano.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

using namespace ciphra;

namespace
{
// Amostra de teste do golden (48 kHz) com níveis, publicada num triplo buffer no heap.
std::unique_ptr<comum::TriploBuffer<golpe::Amostra>> amostrasPublicadas(int fsAmostra = 48000)
{
    const auto bruta = teste::amostraGolden(fsAmostra);
    std::vector<float> src(static_cast<std::size_t>(bruta->comprimento));
    for (int i = 0; i < bruta->comprimento; ++i)
        src[static_cast<std::size_t>(i)] = bruta->x(i);
    auto tb = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    {
        auto vazio = std::make_unique<golpe::Amostra>();
        tb->prepare(*vazio);
    }
    REQUIRE(golpe::construirNiveis(src.data(), bruta->comprimento, fsAmostra, tb->escrita()));
    tb->publicar();
    return tb;
}

queda::EventoGolpe evento(int offset, float v)
{
    queda::EventoGolpe e;
    e.offset = offset;
    e.v = v;
    return e;
}

// Agendador real (gatilho Transporte, sync, BPM constante) alimentando o pool; render mono.
std::vector<float> renderComAgendador(std::int64_t total, const std::function<int(int)>& bloco, int repetir = 1)
{
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(0.8, 1.0, 3e-3, *m);
    moldes->prepare(*m);
    moldes->escrita() = *m;
    moldes->publicar();
    auto ag = std::make_unique<queda::Agendador>();
    ag->prepare(48000.0, 4096, 113);
    ag->ligarMoldes(moldes.get());
    queda::Parametros qp;
    qp.gatilho = queda::Gatilho::Transporte;
    qp.sync = true;
    qp.padrao = 0x1111;
    qp.duracaoPpq = 1.0;
    qp.dtMinMs = 3.0;
    ag->setParametros(qp);

    auto amostras = amostrasPublicadas();
    golpe::PoolVozes pool;
    pool.prepare(48000.0, 4096);
    pool.ligarAmostras(amostras.get());
    golpe::ParamsGolpe gp;
    gp.semente = 42;
    pool.setParametros(gp);

    std::vector<float> y;
    for (int rep = 0; rep < repetir; ++rep)
    {
        ag->reset();
        pool.reset();
        teste::HostSimulado host(teste::Roteiro{});
        y.assign(static_cast<std::size_t>(total), 0.0f);
        std::array<queda::EventoGolpe, 113> buf{};
        std::int64_t pos = 0;
        for (int i = 0; pos < total; ++i)
        {
            const int n = static_cast<int>(std::min<std::int64_t>(bloco(i), total - pos));
            const auto t = host.proximo(pos, n);
            queda::SaidaEventos saida{buf.data(), 113, 0};
            ag->process(t, nullptr, 0, n, &saida);
            pool.process(buf.data(), saida.n, y.data() + pos, n);
            pos += n;
        }
    }
    return y;
}
} // namespace

TEST_CASE("AC-1: 33.º golpe rouba a mais antiga; sem slot, descarta e conta", "[golpe][pool]")
{
    auto amostras = amostrasPublicadas();
    golpe::PoolVozes pool;
    pool.prepare(48000.0, 4096);
    pool.ligarAmostras(amostras.get());
    golpe::ParamsGolpe gp;
    gp.varInicioMs = 0.0;
    pool.setParametros(gp);

    std::vector<queda::EventoGolpe> ev;
    for (int i = 0; i < 33; ++i)
        ev.push_back(evento(i * 4, 0.5f));
    std::vector<float> y(4096, 0.0f);
    pool.process(ev.data(), static_cast<int>(ev.size()), y.data(), 140); // 33.º em 128; fade até 176
    CHECK(pool.golpes() == 33);
    CHECK(pool.roubos() == 1);
    CHECK(pool.descartados() == 0);
    CHECK(pool.ativas() == 33); // 32 audíveis + 1 em fade
    pool.process(nullptr, 0, y.data() + 140, 160); // o fade de 48 amostras acaba
    CHECK(pool.ativas() == 32);

    // 20 golpes em 20 amostras: 8 slots de fade enchem; o resto é descartado e contado.
    ev.clear();
    for (int i = 0; i < 20; ++i)
        ev.push_back(evento(i, 0.5f));
    pool.process(ev.data(), static_cast<int>(ev.size()), y.data() + 300, 40);
    CHECK(pool.golpes() == 53);
    CHECK(pool.descartados() > 0);
    CHECK(pool.ativas() <= golpe::PoolVozes::SLOTS);
    WARN("[medido] 20 golpes em 20 amostras com o pool cheio: roubos = " << pool.roubos()
                                                                          << ", descartados = " << pool.descartados());
    for (float s : y)
        REQUIRE(std::isfinite(s));
}

TEST_CASE("AC-2: Agendador + pool independentes de bloco e determinísticos após reset", "[golpe][pool]")
{
    const std::int64_t total = 2 * 48000;
    const auto base = renderComAgendador(total, [](int) { return 512; });
    double rms = 0.0;
    for (float s : base)
        rms += static_cast<double>(s) * s;
    REQUIRE(rms > 0.0); // houve golpes tocando
    double pior = 0.0;
    for (int b : {1, 7, 64, 4096, -1})
    {
        const auto y = renderComAgendador(total, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; });
        for (std::size_t k = 0; k < y.size(); ++k)
            pior = std::max(pior, std::fabs(static_cast<double>(y[k]) - base[k]));
    }
    WARN("[medido] Agendador + pool: max |Δ| entre tamanhos de bloco = " << pior);
    CHECK(pior <= 1e-6);
    const auto dupla = renderComAgendador(total, [](int) { return 512; }, 2); // reset() e de novo
    CHECK(dupla == base);
}

TEST_CASE("AC-2: variação depende só de (semente, índice)", "[golpe][pool]")
{
    golpe::ParamsGolpe p;
    const auto a = golpe::variar(p, 7, 0.5, 48000.0);
    const auto b = golpe::variar(p, 7, 0.5, 48000.0);
    const auto c = golpe::variar(p, 8, 0.5, 48000.0);
    CHECK(a.cents == b.cents);
    CHECK(a.atrasoMs == b.atrasoMs);
    CHECK(a.cents != c.cents);
    p.semente = 2;
    CHECK(golpe::variar(p, 7, 0.5, 48000.0).cents != a.cents);
}

TEST_CASE("AC-3: corte, ganho, atraso e cents nas faixas de ADR-016 e PARAMS", "[golpe][pool]")
{
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (double lpBase : {200.0, 12000.0, 20000.0})
            for (double lpVel : {0.0, 0.5, 1.0})
            {
                double anterior = 0.0;
                for (double vp = 1e-4; vp <= 4.0; vp *= 1.1)
                {
                    const double fc = golpe::corteDoGolpe(vp, lpBase, lpVel, fs);
                    REQUIRE(fc >= 200.0);
                    REQUIRE(fc <= std::min(20000.0, 0.45 * fs));
                    REQUIRE(fc >= anterior); // monotônico não decrescente em v·Peso
                    anterior = fc;
                }
                // lp_vel = 0: corte fixo em lp_base (dentro do limite).
                if (lpVel == 0.0)
                    CHECK(golpe::corteDoGolpe(0.01, lpBase, 0.0, fs) == std::clamp(lpBase, 200.0, std::min(20000.0, 0.45 * fs)));
            }
    // Valores da tabela do checkpoint (lp_base = 12 kHz, lp_vel = 0,5, 48 kHz).
    CHECK(std::fabs(golpe::corteDoGolpe(1.0, 12000.0, 0.5, 48000.0) - 12000.0) < 1e-6);
    CHECK(std::fabs(golpe::corteDoGolpe(0.1, 12000.0, 0.5, 48000.0) - 5555.0) < 1.0);
    CHECK(std::fabs(golpe::corteDoGolpe(0.01, 12000.0, 0.5, 48000.0) - 3000.0) < 1e-6);

    golpe::ParamsGolpe p;
    p.afinacaoSt = -24.0;
    p.varCents = 100.0;
    p.varInicioMs = 10.0;
    p.ganhoDb = -6.0;
    p.peso = 4.0;
    for (std::uint64_t k = 0; k < 2000; ++k)
    {
        const auto g = golpe::variar(p, k, 0.25, 48000.0);
        REQUIRE(g.cents >= -2400.0 - 100.0);
        REQUIRE(g.cents <= -2400.0 + 100.0);
        REQUIRE(g.atrasoMs >= 0.0);
        REQUIRE(g.atrasoMs < 10.0);
        REQUIRE(std::fabs(g.ganho - 1.0 * std::pow(10.0, -6.0 / 20.0)) < 1e-12); // v·Peso = 1
    }
}

TEST_CASE("AC-4: troca de Amostra solta todas as vozes e só atualiza com o pool vazio", "[golpe][pool]")
{
    auto amostras = amostrasPublicadas(48000);
    golpe::PoolVozes pool;
    pool.prepare(48000.0, 512);
    pool.ligarAmostras(amostras.get());
    golpe::ParamsGolpe gp;
    gp.varInicioMs = 0.0;
    pool.setParametros(gp);
    std::vector<float> y(512, 0.0f);

    std::array<queda::EventoGolpe, 4> ev{evento(0, 1.0f), evento(10, 0.5f), evento(20, 0.5f), evento(30, 0.5f)};
    pool.process(ev.data(), 4, y.data(), 64);
    REQUIRE(pool.ativas() == 4);
    const golpe::Amostra* antiga = &amostras->leitura();

    // Nova Amostra (44,1 kHz) publicada com vozes tocando.
    const auto nova = teste::amostraGolden(44100);
    std::vector<float> src(static_cast<std::size_t>(nova->comprimento));
    for (int i = 0; i < nova->comprimento; ++i)
        src[static_cast<std::size_t>(i)] = nova->x(i);
    REQUIRE(golpe::construirNiveis(src.data(), nova->comprimento, 44100.0, amostras->escrita()));
    amostras->publicar();

    // Bloco 1: troca pendente, vozes soltam; leitura continua na antiga; golpe novo é descartado (RT-12).
    std::array<queda::EventoGolpe, 1> um{evento(5, 1.0f)};
    const auto descartadosAntes = pool.descartados();
    pool.process(um.data(), 1, y.data(), 16); // 16 < 48 amostras de fade
    CHECK(pool.trocaPendente());
    CHECK(&amostras->leitura() == antiga);
    CHECK(pool.ativas() == 4);
    CHECK(pool.descartados() == descartadosAntes + 1);
    pool.process(nullptr, 0, y.data(), 16);
    CHECK(pool.trocaPendente()); // fade ainda não acabou
    CHECK(&amostras->leitura() == antiga);
    pool.process(nullptr, 0, y.data(), 64); // fade acaba neste bloco
    CHECK(pool.ativas() == 0);
    CHECK(pool.trocaPendente());
    pool.process(nullptr, 0, y.data(), 16); // início do bloco: pool vazio → atualizar()
    CHECK_FALSE(pool.trocaPendente());
    CHECK(amostras->leitura().fs == 44100.0);
}

TEST_CASE("AC-4 (RT-12): troca acontece em ≤ 1 ms + 1 bloco mesmo com golpe a cada 10 amostras", "[golpe][pool]")
{
    auto amostras = amostrasPublicadas(48000);
    golpe::PoolVozes pool;
    pool.prepare(48000.0, 64);
    pool.ligarAmostras(amostras.get());
    golpe::ParamsGolpe gp;
    pool.setParametros(gp);
    std::vector<float> y(64, 0.0f);
    std::array<queda::EventoGolpe, 7> ev{};
    for (int k = 0; k < 7; ++k)
        ev[static_cast<std::size_t>(k)] = evento(k * 10, 0.8f);
    for (int i = 0; i < 20; ++i)
        pool.process(ev.data(), 7, y.data(), 64); // pool cheio de vozes
    REQUIRE(pool.ativas() > 0);

    const auto nova = teste::amostraGolden(44100);
    std::vector<float> src(static_cast<std::size_t>(nova->comprimento));
    for (int i = 0; i < nova->comprimento; ++i)
        src[static_cast<std::size_t>(i)] = nova->x(i);
    REQUIRE(golpe::construirNiveis(src.data(), nova->comprimento, 44100.0, amostras->escrita()));
    amostras->publicar();

    int blocos = 0;
    for (; blocos < 100 && amostras->leitura().fs != 44100.0; ++blocos)
        pool.process(ev.data(), 7, y.data(), 64);
    WARN("[medido] troca com golpes a cada 10 amostras: " << blocos << " blocos de 64");
    // Fade de 48 amostras (1 ms) cabe em 1 bloco de 64; a troca acontece no início do 2.º ou 3.º.
    CHECK(blocos <= 3);
}
