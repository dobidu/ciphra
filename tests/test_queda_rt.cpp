// Guarda RT do Agendador — plano 01-02, AC-5 (= AC-RT1, AC-RT2).
#include "rt_alloc_guard.h"

#include "host_simulado.h"

#include "queda/Agendador.h"
#include "queda/Plano.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <memory>
#include <type_traits>
#include <utility>

using namespace ciphra;

static_assert(noexcept(std::declval<queda::Agendador&>().process(
    std::declval<const queda::Transporte&>(), nullptr, 0, 0, nullptr)));

TEST_CASE("Agendador::process sem alocação em 10^4 blocos, todas as combinações (AC-RT1)", "[RT][AC-RT1]")
{
    if (!teste::guardaAtiva)
        SKIP("guarda desligada em build com sanitizer (TSan/ASan substituem operator new)");

    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(0.9, 0.5, 1e-3, *m);
    moldes->prepare(*m); // contrato RT-02: fora do audio thread, antes de process
    moldes->escrita() = *m;
    moldes->publicar();

    auto ag = std::make_unique<queda::Agendador>();
    constexpr int kBloco = 512;
    constexpr int B = 8; // pequeno para exercitar o descarte
    ag->prepare(48000.0, kBloco, B);
    ag->ligarMoldes(moldes.get());

    teste::Roteiro rot;
    rot.loop = queda::Transporte::Loop{0.0, 4.0};
    rot.probSemTimeInSamples = 0.1;
    rot.probSemPosicao = 0.01;
    teste::HostSimulado host(rot);

    auto saidaBuf = std::make_unique<std::array<queda::EventoGolpe, B>>();
    const std::array<queda::EventoNota, 3> notas{{{0, 60, 100}, {100, 62, 90}, {400, 64, 80}}};
    const std::array<double, 3> qs{0.0, 0.7, 1.0};

    int blocos = 0;
    std::int64_t s0 = 0;
    {
        teste::ScopedThreadRt rt;
        const auto antes = teste::alocacoesRt();
        for (int combo = 0; combo < 24; ++combo)
        {
            queda::Parametros p;
            p.gatilho = (combo & 1) ? queda::Gatilho::Transporte : queda::Gatilho::Nota;
            p.sync = (combo & 2) != 0;
            p.inverter = (combo & 4) != 0;
            p.quant = qs[static_cast<std::size_t>(combo / 8)];
            p.padrao = 0x1111;
            p.duracaoPpq = 1.0;
            p.duracaoMs = 300.0;
            p.dtMinMs = 1.0;
            ag->setParametros(p);
            for (int i = 0; i < 420; ++i, ++blocos, s0 += kBloco)
            {
                const auto t = host.proximo(s0, kBloco);
                queda::SaidaEventos saida{saidaBuf->data(), B, 0};
                ag->process(t, (i % 3 == 0) ? notas.data() : nullptr, 3, kBloco, &saida);
            }
        }
        REQUIRE(teste::alocacoesRt() == antes);
    }
    REQUIRE(blocos >= 10000);
    REQUIRE(ag->descartados() > 0); // o orçamento estourou de fato
}

TEST_CASE("process com n = 0 e saída nula não quebra (AC-RT2)", "[RT][AC-RT2]")
{
    auto ag = std::make_unique<queda::Agendador>();
    ag->prepare(48000.0, 256, 113);
    queda::Transporte t;
    ag->process(t, nullptr, 0, 0, nullptr);
    REQUIRE(ag->amostraAtual() == 0);

    // Sem Molde ligado e com saída nula: nota ignorada, nada emitido.
    const queda::EventoNota nota{0, 60, 100};
    ag->process(t, &nota, 1, 256, nullptr);
    REQUIRE(ag->amostraAtual() == 256);
    REQUIRE(ag->rolosAtivos() == 0);

    // Com Molde, saída nula: golpes contados como descartados, sem acesso a ponteiro nulo.
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(0.8, 0.5, 3e-3, *m);
    moldes->prepare(*m);
    ag->ligarMoldes(moldes.get());
    ag->process(t, &nota, 1, 256, nullptr);
    REQUIRE(ag->descartados() >= 1);
    queda::SaidaEventos vazia{nullptr, 10, 0};
    ag->process(t, &nota, 1, 0, &vazia);
    REQUIRE(vazia.n == 0);
}

TEST_CASE("Agendador: custo por bloco e por golpe (informativo, README-Queda)", "[RT][custo]")
{
    // Pior caso do plano: 4 rolos densos (Δt_min = 1 ms) redisparados, transporte com loop.
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(0.98, 0.2, 1e-3, *m);
    moldes->prepare(*m);
    moldes->escrita() = *m;
    moldes->publicar();

    auto ag = std::make_unique<queda::Agendador>();
    constexpr int kBloco = 512;
    ag->prepare(48000.0, kBloco, 113);
    ag->ligarMoldes(moldes.get());
    queda::Parametros p;
    p.sync = false;
    p.duracaoMs = 200.0;
    p.dtMinMs = 1.0;
    p.quant = 0.3;
    ag->setParametros(p);

    teste::Roteiro rot;
    teste::HostSimulado host(rot);
    auto buf = std::make_unique<std::array<queda::EventoGolpe, 113>>();
    const std::array<queda::EventoNota, 4> notas{{{0, 60, 100}, {1, 61, 100}, {2, 62, 100}, {3, 63, 100}}};

    constexpr int kBlocos = 20000;
    std::int64_t golpes = 0, s0 = 0;
    double piorNs = 0.0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < kBlocos; ++i, s0 += kBloco)
    {
        const auto t = host.proximo(s0, kBloco);
        queda::SaidaEventos saida{buf->data(), 113, 0};
        const auto a = std::chrono::steady_clock::now();
        ag->process(t, (i % 19 == 0) ? notas.data() : nullptr, 4, kBloco, &saida);
        const auto b = std::chrono::steady_clock::now();
        piorNs = std::max(piorNs, std::chrono::duration<double, std::nano>(b - a).count());
        golpes += saida.n;
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double total = std::chrono::duration<double, std::nano>(t1 - t0).count();
    WARN("Agendador: " << total / kBlocos << " ns/bloco médio (inclui host simulado), pior "
                       << piorNs << " ns; " << (golpes ? total / static_cast<double>(golpes) : 0.0)
                       << " ns/golpe; " << golpes << " golpes em " << kBlocos << " blocos de " << kBloco);
    REQUIRE(golpes > 0);
}

TEST_CASE("Host com PPQ NaN ou BPM absurdo é tratado como campo ausente (RT-04)", "[RT][AC-RT2]")
{
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(0.8, 0.5, 3e-3, *m);
    moldes->prepare(*m);
    auto ag = std::make_unique<queda::Agendador>();
    ag->prepare(48000.0, 512, 113);
    ag->ligarMoldes(moldes.get());
    queda::Parametros p;
    p.gatilho = queda::Gatilho::Transporte;
    ag->setParametros(p);
    std::array<queda::EventoGolpe, 113> buf{};
    queda::Transporte t;
    t.disponivel = true;
    t.tocando = true;
    t.timeInSamples = 0;
    t.ppq = 0.0;
    t.bpm = 120.0;
    queda::SaidaEventos s{buf.data(), 113, 0};
    ag->process(t, nullptr, 0, 512, &s);
    const double ruins[][2] = {{std::nan(""), 120.0}, {1.0, 0.0}, {1.0, 1e-300}, {1.0, 1e300}, {1e308, 120.0}, {1e12, 120.0}};
    for (const auto& r : ruins)
    {
        t.ppq = r[0];
        t.bpm = r[1];
        s.n = 0;
        ag->process(t, nullptr, 0, 512, &s);
        for (int i = 0; i < s.n; ++i)
        {
            REQUIRE(buf[static_cast<std::size_t>(i)].offset >= 0);
            REQUIRE(buf[static_cast<std::size_t>(i)].offset < 512);
        }
    }
}
