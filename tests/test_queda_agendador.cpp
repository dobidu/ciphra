// Testes do Agendador — plano 01-02, AC-1 (= AC-Q2), AC-2 (= AC-Q3/Q4), AC-3 (= AC-Q7), AC-4 (R3a).
// A guarda de alocação é implementada em test_queda_plano.cpp (uma TU por executável).
#include "rt_alloc_guard.h"

#include "host_simulado.h"

#include "queda/Agendador.h"
#include "queda/Molde.h"
#include "queda/Plano.h"
#include "queda/Velocity.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

using namespace ciphra;
using queda::Gatilho;

namespace
{
// Gerado em 2026-11-05 por: python3 (reference/queda_ref.py, somente leitura)
//   m = molde_plano(0.8, 0.5, dt); agendar(m, 0.5, q=qq, grade_s=0.5/16, inverter=inv, dt_min_s=dt)
// Cada caso: {dt_min_s, inverter, q, n, {t_s...}, {v...}}.
struct CasoAgendarRef { double dt; bool inv; double q; int n; double t[32]; double v[32]; };
const CasoAgendarRef kAgendarRef[] = {
    {0.003, false, 0.0, 17, {0.0, 0.09999999999999998, 0.17999999999999994, 0.24399999999999994, 0.29519999999999996, 0.33615999999999996, 0.3689279999999999, 0.39514239999999995, 0.41611391999999997, 0.43289113599999995, 0.44631290879999996, 0.45705032704, 0.465640261632, 0.4725122093056, 0.47800976744448, 0.48240781395558396, 0.4859262511644672}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.1677721600000001, 0.13421772800000006, 0.10737418240000006, 0.08589934592000005, 0.06871947673600004, 0.054975581388800036, 0.043980465111040035, 0.03518437208883203, 0.028147497671065624}},
    {0.003, false, 0.3, 17, {0.0, 0.09812499999999998, 0.18224999999999994, 0.24579999999999996, 0.29101499999999997, 0.338437, 0.3707495999999999, 0.39847467999999997, 0.41315474399999996, 0.4342737952, 0.44366903616, 0.46056022892799997, 0.4665731831424, 0.47138354651392, 0.475231837211136, 0.47831046976890873, 0.49014837581512705}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.1677721600000001, 0.13421772800000006, 0.10737418240000006, 0.08589934592000005, 0.06871947673600004, 0.054975581388800036, 0.043980465111040035, 0.03518437208883203, 0.028147497671065624}},
    {0.003, false, 0.7, 14, {0.0, 0.09562499999999999, 0.18524999999999997, 0.24819999999999998, 0.285435, 0.34147299999999997, 0.37317839999999997, 0.40291772, 0.409209176, 0.4361173408, 0.44014387264, 0.465240098112, 0.46987866279168, 0.49577787534934015}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.1677721600000001, 0.13421772800000006, 0.10737418240000006, 0.08589934592000005, 0.054975581388800036, 0.028147497671065624}},
    {0.003, false, 1.0, 11, {0.0, 0.09375, 0.1875, 0.25, 0.28125, 0.34375, 0.375, 0.40625, 0.4375, 0.46875, 0.5}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.13421772800000006, 0.08589934592000005, 0.028147497671065624}},
    {0.003, true, 0.0, 17, {0.014073748835532807, 0.017592186044416036, 0.021990232555520017, 0.027487790694399994, 0.03435973836799999, 0.04294967296000002, 0.05368709120000004, 0.06710886400000005, 0.08388608000000003, 0.10485760000000005, 0.13107200000000008, 0.16384000000000004, 0.20480000000000004, 0.25600000000000006, 0.32000000000000006, 0.4, 0.5}, {0.028147497671065624, 0.03518437208883203, 0.043980465111040035, 0.054975581388800036, 0.06871947673600004, 0.08589934592000005, 0.10737418240000006, 0.13421772800000006, 0.1677721600000001, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.003, true, 0.3, 17, {0.009851624184872964, 0.021689530231091225, 0.024768162788864012, 0.028616453486079996, 0.033426816857599996, 0.03943977107200001, 0.056330963840000026, 0.06572620480000003, 0.08684525600000001, 0.10152532000000003, 0.12925040000000004, 0.161563, 0.20898500000000003, 0.25420000000000004, 0.31775000000000003, 0.401875, 0.5}, {0.028147497671065624, 0.03518437208883203, 0.043980465111040035, 0.054975581388800036, 0.06871947673600004, 0.08589934592000005, 0.10737418240000006, 0.13421772800000006, 0.1677721600000001, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.003, true, 0.7, 13, {0.004222124650659843, 0.034759901888, 0.05985612736000001, 0.06388265920000001, 0.090790824, 0.09708228, 0.12682160000000003, 0.15852700000000003, 0.214565, 0.2518, 0.31475000000000003, 0.40437500000000004, 0.5}, {0.028147497671065624, 0.08589934592000005, 0.10737418240000006, 0.13421772800000006, 0.1677721600000001, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.003, true, 1.0, 11, {0.0, 0.03125, 0.0625, 0.09375, 0.125, 0.15625, 0.21875, 0.25, 0.3125, 0.40625, 0.5}, {0.028147497671065624, 0.08589934592000005, 0.13421772800000006, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.01, false, 0.0, 12, {0.0, 0.09999999999999998, 0.17999999999999994, 0.24399999999999994, 0.29519999999999996, 0.33615999999999996, 0.3689279999999999, 0.39514239999999995, 0.41611391999999997, 0.43289113599999995, 0.44631290879999996, 0.45705032704}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.1677721600000001, 0.13421772800000006, 0.10737418240000006, 0.08589934592000005}},
    {0.01, false, 0.3, 11, {0.0, 0.09812499999999998, 0.18224999999999994, 0.24579999999999996, 0.29101499999999997, 0.338437, 0.3707495999999999, 0.39847467999999997, 0.41315474399999996, 0.4342737952, 0.46056022892799997}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.1677721600000001, 0.13421772800000006, 0.08589934592000005}},
    {0.01, false, 0.7, 10, {0.0, 0.09562499999999999, 0.18524999999999997, 0.24819999999999998, 0.285435, 0.34147299999999997, 0.37317839999999997, 0.40291772, 0.4361173408, 0.465240098112}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.13421772800000006, 0.08589934592000005}},
    {0.01, false, 1.0, 10, {0.0, 0.09375, 0.1875, 0.25, 0.28125, 0.34375, 0.375, 0.40625, 0.4375, 0.46875}, {1.0, 0.8, 0.6400000000000001, 0.5120000000000001, 0.4096000000000001, 0.3276800000000001, 0.2621440000000001, 0.20971520000000007, 0.13421772800000006, 0.08589934592000005}},
    {0.01, true, 0.0, 12, {0.04294967296000002, 0.05368709120000004, 0.06710886400000005, 0.08388608000000003, 0.10485760000000005, 0.13107200000000008, 0.16384000000000004, 0.20480000000000004, 0.25600000000000006, 0.32000000000000006, 0.4, 0.5}, {0.08589934592000005, 0.10737418240000006, 0.13421772800000006, 0.1677721600000001, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.01, true, 0.3, 11, {0.03943977107200001, 0.06572620480000003, 0.08684525600000001, 0.10152532000000003, 0.12925040000000004, 0.161563, 0.20898500000000003, 0.25420000000000004, 0.31775000000000003, 0.401875, 0.5}, {0.08589934592000005, 0.13421772800000006, 0.1677721600000001, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.01, true, 0.7, 10, {0.034759901888, 0.06388265920000001, 0.09708228, 0.12682160000000003, 0.15852700000000003, 0.214565, 0.2518, 0.31475000000000003, 0.40437500000000004, 0.5}, {0.08589934592000005, 0.13421772800000006, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
    {0.01, true, 1.0, 10, {0.03125, 0.0625, 0.09375, 0.125, 0.15625, 0.21875, 0.25, 0.3125, 0.40625, 0.5}, {0.08589934592000005, 0.13421772800000006, 0.20971520000000007, 0.2621440000000001, 0.3276800000000001, 0.4096000000000001, 0.5120000000000001, 0.6400000000000001, 0.8, 1.0}},
};

constexpr double kFs = 48000.0;
constexpr int kOrcamentoFolgado = 1 << 16;

struct Saido
{
    std::int64_t s; // amostra absoluta
    int nota;
    int vel;
    bool operator==(const Saido& o) const { return s == o.s && nota == o.nota && vel == o.vel; }
};

struct NotaAbs
{
    std::int64_t s;
    std::uint8_t nota;
};

struct Cenario
{
    queda::Parametros par{};
    teste::Roteiro rot{};
    std::vector<NotaAbs> notas;
    std::int64_t total = 0;
    double e = 0.8;            // restituição do molde Plano
    double LmoldeS = 0.5;      // L em segundos para construir o molde (FUNDIÇÃO, fora daqui)
    int orcamento = kOrcamentoFolgado;
};

struct Resultado
{
    std::vector<Saido> ev;
    std::vector<int> porBloco;
    std::uint64_t descartados = 0;
    std::uint64_t atrasados = 0;
    int rolosNoFim = 0;
};

Resultado rodar(const Cenario& c, int bloco)
{
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto m = std::make_unique<queda::Molde>();
    queda::moldePlano(c.e, c.LmoldeS, c.par.dtMinMs * 1e-3, *m);
    moldes->prepare(*m);
    moldes->escrita() = *m;
    moldes->publicar();

    auto ag = std::make_unique<queda::Agendador>();
    ag->prepare(kFs, bloco, c.orcamento);
    ag->ligarMoldes(moldes.get());
    ag->setParametros(c.par);

    teste::HostSimulado host(c.rot);
    std::vector<queda::EventoGolpe> buf(static_cast<std::size_t>(std::max(c.orcamento, 1)));
    std::vector<queda::EventoNota> notasBloco;
    Resultado r;
    std::size_t in = 0;
    for (std::int64_t s0 = 0; s0 < c.total; s0 += bloco)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(bloco, c.total - s0));
        notasBloco.clear();
        while (in < c.notas.size() && c.notas[in].s < s0 + n)
        {
            notasBloco.push_back({static_cast<int>(c.notas[in].s - s0), c.notas[in].nota, 100});
            ++in;
        }
        const queda::Transporte t = host.proximo(s0, n);
        queda::SaidaEventos saida{buf.data(), static_cast<int>(buf.size()), 0};
        ag->process(t, notasBloco.data(), static_cast<int>(notasBloco.size()), n, &saida);
        r.porBloco.push_back(saida.n);
        for (int i = 0; i < saida.n; ++i)
        {
            const auto& e = buf[static_cast<std::size_t>(i)];
            REQUIRE(e.offset >= 0);
            REQUIRE(e.offset < n);
            r.ev.push_back({s0 + e.offset, e.nota, e.velocity});
        }
    }
    r.descartados = ag->descartados();
    r.atrasados = ag->atrasados();
    r.rolosNoFim = ag->rolosAtivos();
    return r;
}

bool semDuplicata(const std::vector<Saido>& ev)
{
    for (std::size_t i = 1; i < ev.size(); ++i)
        if (ev[i].s == ev[i - 1].s && ev[i].nota == ev[i - 1].nota)
            return false;
    return true;
}

// Maior número de golpes numa janela de `janela` amostras (detector de rajada).
int maxNaJanela(const std::vector<Saido>& ev, std::int64_t janela)
{
    int m = 0;
    std::size_t a = 0;
    for (std::size_t b = 0; b < ev.size(); ++b)
    {
        while (ev[b].s - ev[a].s >= janela)
            ++a;
        m = std::max(m, static_cast<int>(b - a + 1));
    }
    return m;
}

const double kBlocos[] = {1, 7, 64, 512, 4096};
} // namespace

// ------------------------------------------------------------------------------------------
// Tarefa 1: host simulado
// ------------------------------------------------------------------------------------------
TEST_CASE("Host simulado: PPQ contínuo, loop e degrau de BPM", "[host]")
{
    SECTION("PPQ contínuo sem eventos")
    {
        teste::Roteiro r;
        teste::HostSimulado h(r);
        for (std::int64_t s = 0; s < 48000; s += 480)
        {
            const auto t = h.proximo(s, 480);
            REQUIRE(t.disponivel);
            REQUIRE(*t.timeInSamples == s);
            REQUIRE(std::abs(*t.ppq - static_cast<double>(s) * 120.0 / (60.0 * kFs)) < 1e-12);
        }
    }
    SECTION("loop volta ao início")
    {
        teste::Roteiro r;
        r.loop = queda::Transporte::Loop{0.0, 4.0};
        teste::HostSimulado h(r);
        double ppqAnt = -1.0;
        int voltas = 0;
        for (std::int64_t s = 0; s < 4 * 96000; s += 512)
        {
            const auto t = h.proximo(s, 512);
            REQUIRE(*t.ppq >= 0.0);
            REQUIRE(*t.ppq < 4.0);
            if (*t.ppq < ppqAnt)
                ++voltas;
            ppqAnt = *t.ppq;
        }
        REQUIRE(voltas == 3); // 4 compassos de 2 s a 120 BPM → 3 voltas
    }
    SECTION("degrau de BPM no bloco certo")
    {
        teste::Roteiro r;
        r.bpm = 90.0;
        r.degrauAmostra = 1000;
        r.degrauBpm = 150.0;
        teste::HostSimulado h(r);
        REQUIRE(*h.proximo(0, 512).bpm == 90.0);
        REQUIRE(*h.proximo(512, 512).bpm == 90.0); // começa antes de 1000
        REQUIRE(*h.proximo(1024, 512).bpm == 150.0);
    }
    SECTION("ausências determinísticas pela semente")
    {
        teste::Roteiro r;
        r.probSemTimeInSamples = 0.1;
        r.probSemPosicao = 0.01;
        r.semente = 7;
        teste::HostSimulado a(r), b(r);
        int semTis = 0, semPos = 0;
        for (std::int64_t s = 0; s < 10000 * 64; s += 64)
        {
            const auto ta = a.proximo(s, 64);
            const auto tb = b.proximo(s, 64);
            REQUIRE(ta.disponivel == tb.disponivel);
            semPos += ta.disponivel ? 0 : 1;
            semTis += (ta.disponivel && !ta.timeInSamples) ? 1 : 0;
        }
        REQUIRE(semPos > 50);
        REQUIRE(semPos < 200);
        REQUIRE(semTis > 800);
        REQUIRE(semTis < 1200);
    }
}

// ------------------------------------------------------------------------------------------
// agendarMolde contra queda_ref.agendar (ordem e fusão; AC-2)
// ------------------------------------------------------------------------------------------
TEST_CASE("agendarMolde bate com queda_ref.agendar", "[agendar][AC-Q4]")
{
    for (const auto& c : kAgendarRef)
    {
        queda::Molde m;
        queda::moldePlano(0.8, 0.5, c.dt, m);
        queda::Agenda a;
        queda::agendarMolde(m, 0.5, c.q, 0.5 / 16, c.inv, c.dt, a);
        INFO("dt=" << c.dt << " inv=" << c.inv << " q=" << c.q);
        REQUIRE(a.n == c.n);
        for (int i = 0; i < c.n; ++i)
        {
            REQUIRE(std::abs(a.t[static_cast<std::size_t>(i)] - c.t[i]) <= 1e-9);
            REQUIRE(std::abs(a.v[static_cast<std::size_t>(i)] - c.v[i]) <= 1e-6); // v em float
        }
    }
}

// ------------------------------------------------------------------------------------------
// AC-1 (= AC-Q2): independência de bloco
// ------------------------------------------------------------------------------------------
TEST_CASE("Lista de golpes idêntica em blocos de 1, 7, 64, 512 e 4096 (AC-Q2)", "[AC-Q2]")
{
    const std::int64_t quatroCompassos = 4 * 96000; // 4 compassos a 120 BPM, 48 kHz

    struct Config
    {
        const char* nome;
        Gatilho g;
        bool sync, inv;
        double q;
    };
    const Config configs[] = {
        {"nota sync", Gatilho::Nota, true, false, 0.0},
        {"nota sync inv q=0,7", Gatilho::Nota, true, true, 0.7},
        {"nota livre q=1", Gatilho::Nota, false, false, 1.0},
        {"transporte", Gatilho::Transporte, true, false, 0.0},
        {"transporte inv q=0,3", Gatilho::Transporte, true, true, 0.3},
    };
    for (const auto& cfg : configs)
    {
        Cenario c;
        c.total = quatroCompassos;
        c.par.gatilho = cfg.g;
        c.par.sync = cfg.sync;
        c.par.inverter = cfg.inv;
        c.par.quant = cfg.q;
        c.par.duracaoPpq = 2.0; // meio compasso
        c.par.duracaoMs = 700.0;
        c.par.padrao = 0x0101;  // passos 1 e 9
        c.LmoldeS = 1.0;
        for (int k = 0; k < 4; ++k) // um rolo por compasso, em offsets "tortos"
            c.notas.push_back({k * 96000 + 1234 + 17 * k, static_cast<std::uint8_t>(60 + k)});

        const Resultado ref = rodar(c, 4096);
        INFO(cfg.nome);
        REQUIRE(ref.ev.size() > (cfg.q == 1.0 ? 20u : 40u)); // q = 1 funde na grade de 62,5 ms
        REQUIRE(ref.descartados == 0);
        for (double b : kBlocos)
        {
            const Resultado r = rodar(c, static_cast<int>(b));
            INFO("bloco " << b);
            REQUIRE(r.descartados == 0);
            REQUIRE(r.ev == ref.ev);
        }
    }
}

// ------------------------------------------------------------------------------------------
// AC-2 (= AC-Q3, AC-Q4): inversão e quantização
// ------------------------------------------------------------------------------------------
TEST_CASE("Inversão: último golpe em T + L e intervalos espelhados (AC-Q3)", "[AC-Q3]")
{
    const bool sync = GENERATE(true, false);
    Cenario c;
    c.total = 3 * 48000;
    c.par.gatilho = Gatilho::Nota;
    c.par.sync = sync;
    c.par.duracaoPpq = 2.0;   // 1 s a 120 BPM
    c.par.duracaoMs = 1000.0;
    c.LmoldeS = 1.0;
    const std::int64_t T = 12345;
    c.notas.push_back({T, 60});

    const Resultado dir = rodar(c, 256);
    c.par.inverter = true;
    const Resultado inv = rodar(c, 256);

    REQUIRE(dir.ev.size() == inv.ev.size());
    REQUIRE(dir.ev.size() > 5);
    const std::int64_t L = 48000;
    REQUIRE(std::llabs(inv.ev.back().s - (T + L)) <= 1);
    REQUIRE(dir.ev.front().s == T);
    const std::size_t n = dir.ev.size();
    for (std::size_t i = 1; i < n; ++i)
    {
        const std::int64_t dDir = dir.ev[i].s - dir.ev[i - 1].s;
        const std::int64_t dInv = inv.ev[n - i].s - inv.ev[n - i - 1].s;
        REQUIRE(std::llabs(dDir - dInv) <= 1);
    }
    // v espelhado: o golpe mais forte é o último no invertido.
    REQUIRE(inv.ev.back().vel == dir.ev.front().vel);
}

TEST_CASE("Quantização: monotonia, piso Δt_min, grade e fusão do oráculo (AC-Q4)", "[AC-Q4]")
{
    const double q = GENERATE(0.0, 0.3, 0.7, 1.0);
    const bool inv = GENERATE(false, true);
    Cenario c;
    c.total = 2 * 48000;
    c.par.gatilho = Gatilho::Nota;
    c.par.sync = true;
    c.par.duracaoPpq = 2.0;
    c.par.quant = q;
    c.par.inverter = inv;
    c.par.gradePpq = 0.125; // 1/32 → 3000 amostras a 120 BPM / 48 kHz
    c.LmoldeS = 1.0;
    const std::int64_t T = 777;
    c.notas.push_back({T, 60});
    const Resultado r = rodar(c, 512);
    INFO("q=" << q << " inv=" << inv);
    REQUIRE(r.ev.size() > 3);
    const auto dtMin = static_cast<std::int64_t>(std::llround(c.par.dtMinMs * 1e-3 * kFs));
    for (std::size_t i = 1; i < r.ev.size(); ++i)
    {
        REQUIRE(r.ev[i].s > r.ev[i - 1].s);
        REQUIRE(r.ev[i].s - r.ev[i - 1].s >= dtMin - 1);
    }
    if (q == 1.0)
        for (const auto& e : r.ev)
        {
            const std::int64_t rel = (e.s - T) % 3000;
            REQUIRE((rel <= 1 || rel >= 2999));
        }
}

TEST_CASE("Agendador em tempo real bate com queda_ref.agendar (ordem, fusão, velocity)", "[AC-Q4]")
{
    for (const auto& ref : kAgendarRef)
    {
        Cenario c;
        c.total = 48000;
        c.par.gatilho = Gatilho::Nota;
        c.par.sync = false;
        c.par.duracaoMs = 500.0;
        c.par.quant = ref.q;
        c.par.inverter = ref.inv;
        c.par.dtMinMs = ref.dt * 1e3;
        c.par.gradePpq = 0.0625; // 0,03125 s a 120 BPM = 0,5/16 do oráculo
        c.LmoldeS = 0.5;
        const std::int64_t T = 1000;
        c.notas.push_back({T, 64});
        const Resultado r = rodar(c, 333);
        INFO("dt=" << ref.dt << " inv=" << ref.inv << " q=" << ref.q);
        REQUIRE(static_cast<int>(r.ev.size()) == ref.n);
        for (int i = 0; i < ref.n; ++i)
        {
            const auto& e = r.ev[static_cast<std::size_t>(i)];
            REQUIRE(std::llabs(e.s - (T + std::llround(ref.t[i] * kFs))) <= 1);
            REQUIRE(e.vel == queda::velocidadeMidi(static_cast<float>(ref.v[i])));
            REQUIRE(e.nota == 64);
        }
    }
}

// ------------------------------------------------------------------------------------------
// AC-3 (= AC-Q7): transporte
// ------------------------------------------------------------------------------------------
namespace
{
Cenario cenarioTransporte()
{
    Cenario c;
    c.par.gatilho = Gatilho::Transporte;
    c.par.sync = true;
    c.par.padrao = 0x0001; // um rolo por compasso
    c.par.duracaoPpq = 3.0;
    c.LmoldeS = 1.5;
    return c;
}
} // namespace

TEST_CASE("Campos ausentes não mudam a saída (AC-Q7, S4)", "[AC-Q7]")
{
    const auto g = GENERATE(Gatilho::Transporte, Gatilho::Nota);
    Cenario c = cenarioTransporte();
    c.par.gatilho = g;
    c.total = 8 * 96000;
    for (int k = 0; k < 8; ++k)
        c.notas.push_back({k * 96000 + 500, 60});
    const Resultado limpo = rodar(c, 512);
    c.rot.probSemTimeInSamples = 0.10;
    c.rot.probSemPosicao = 0.01;
    c.rot.semente = 42;
    const Resultado sujo = rodar(c, 512);
    REQUIRE(limpo.ev.size() > 50);
    REQUIRE(sujo.ev == limpo.ev);
}

TEST_CASE("Loop de 1 compasso com rolo atravessando o ponto de loop (AC-Q7)", "[AC-Q7]")
{
    const bool inv = GENERATE(false, true);
    Cenario c = cenarioTransporte();
    c.par.inverter = inv;
    c.par.duracaoPpq = inv ? 4.0 : 6.0; // direto: 1,5 compasso, atravessa o loop
    c.LmoldeS = inv ? 2.0 : 3.0;
    c.rot.loop = queda::Transporte::Loop{0.0, 4.0};
    c.total = 6 * 96000;
    // Bloco de 480 divide 96000 (1 compasso a 120 BPM): o host volta exatamente em PPQ 0.
    const Resultado r = rodar(c, 480);
    INFO("inv=" << inv);
    REQUIRE(semDuplicata(r.ev));
    REQUIRE(maxNaJanela(r.ev, 144) <= 2); // sem rajada: ≤ 2 golpes em Δt_min (3 ms)
    std::vector<std::vector<std::int64_t>> voltas(6);
    for (const auto& e : r.ev)
        voltas[static_cast<std::size_t>(e.s / 96000)].push_back(e.s % 96000);
    REQUIRE(voltas[1].size() > 5);
    for (int k = 2; k < 5; ++k)
    {
        INFO("volta " << k);
        REQUIRE(voltas[static_cast<std::size_t>(k)].size() == voltas[1].size());
        for (std::size_t i = 0; i < voltas[1].size(); ++i)
            REQUIRE(std::llabs(voltas[static_cast<std::size_t>(k)][i] - voltas[1][i]) <= 1);
    }
}

TEST_CASE("Salto de PPQ para trás: sem duplicata nem rajada, rolo seguinte no PPQ certo (AC-Q7)", "[AC-Q7]")
{
    Cenario c = cenarioTransporte();
    c.rot.saltoAmostra = 2 * 96000 + 100; // no meio do 3º compasso (bloco seguinte)
    c.rot.saltoPpq = 1.0;
    c.total = 6 * 96000;
    const Resultado r = rodar(c, 512);
    REQUIRE(semDuplicata(r.ev));
    REQUIRE(maxNaJanela(r.ev, 144) <= 2);
    // Depois do salto (bloco 192512, PPQ 1,0), o próximo compasso começa em PPQ 4,0:
    // 3 PPQ depois = 72000 amostras → amostra 264512. Tem de haver um golpe exatamente lá
    // (primeiro golpe do rolo direto cai em t = 0).
    const std::int64_t sSalto = ((2 * 96000 + 100 + 511) / 512) * 512;
    const std::int64_t esperado = sSalto + 72000;
    const bool achou = std::any_of(r.ev.begin(), r.ev.end(),
                                   [&](const Saido& e) { return std::llabs(e.s - esperado) <= 1; });
    REQUIRE(achou);
    // Nenhum golpe "atrasado" do compasso interrompido sai depois do salto em rajada.
    REQUIRE(r.rolosNoFim <= 1);
}

TEST_CASE("Degrau de BPM 90 → 150: rolo seguinte no PPQ e no tempo novo (AC-Q7)", "[AC-Q7]")
{
    Cenario c = cenarioTransporte();
    c.rot.bpm = 90.0;
    c.rot.degrauAmostra = 200000; // 1 compasso a 90 BPM = 128000 amostras
    c.rot.degrauBpm = 150.0;
    c.par.duracaoPpq = 2.0;
    c.LmoldeS = 0.8;
    c.total = 600000;
    const Resultado r = rodar(c, 512);
    REQUIRE(semDuplicata(r.ev));
    REQUIRE(maxNaJanela(r.ev, 144) <= 2);

    // Mapa do host: degrau no bloco 200192 (primeiro ≥ 200000), PPQ ali = 200192·90/(60·fs).
    const std::int64_t sDeg = ((200000 + 511) / 512) * 512;
    const double ppqDeg = static_cast<double>(sDeg) * 90.0 / (60.0 * kFs);
    const double alvo = std::ceil(ppqDeg / 4.0) * 4.0; // próximo compasso
    const std::int64_t sAlvo = sDeg + std::llround((alvo - ppqDeg) * 60.0 * kFs / 150.0);
    // Golpes desse rolo: sAlvo + round(t_k · L) com L = 2 PPQ a 150 BPM = 38400 amostras.
    queda::Molde m;
    queda::moldePlano(c.e, c.LmoldeS, 3e-3, m);
    queda::Agenda a;
    queda::agendarMolde(m, 2.0, 0.0, c.par.gradePpq, false, 3e-3 * 150.0 / 60.0, a);
    for (int i = 0; i < a.n; ++i)
    {
        const std::int64_t s = sAlvo + std::llround(a.t[static_cast<std::size_t>(i)] * 60.0 * kFs / 150.0);
        const bool achou = std::any_of(r.ev.begin(), r.ev.end(),
                                       [&](const Saido& e) { return std::llabs(e.s - s) <= 1; });
        INFO("golpe " << i << " em " << s);
        REQUIRE(achou);
    }
}

TEST_CASE("Transporte adverso combinado e parada: nada preso (AC-Q7)", "[AC-Q7]")
{
    Cenario c = cenarioTransporte();
    c.rot.loop = queda::Transporte::Loop{0.0, 4.0};
    c.rot.bpm = 90.0;
    c.rot.degrauAmostra = 300000;
    c.rot.degrauBpm = 150.0;
    c.rot.probSemTimeInSamples = 0.10;
    c.rot.probSemPosicao = 0.01;
    c.rot.semente = 3;
    c.rot.pararAmostra = 700000;
    c.total = 800000;
    const int bloco = GENERATE(64, 512, 4096);
    const Resultado r = rodar(c, bloco);
    INFO("bloco " << bloco);
    REQUIRE(r.ev.size() > 20);
    REQUIRE(semDuplicata(r.ev));
    REQUIRE(maxNaJanela(r.ev, 144) <= 2);
    REQUIRE(r.rolosNoFim == 0);
    REQUIRE(r.ev.back().s < 700000 + 4096);
}

// ------------------------------------------------------------------------------------------
// AC-4 (R3a): orçamento de eventos por bloco
// ------------------------------------------------------------------------------------------
TEST_CASE("Orçamento B: no máximo B golpes por bloco, excedente contado (R3a)", "[R3a]")
{
    // Pior caso do plano: 4 rolos a Δt_min num bloco de 4096.
    Cenario c;
    c.par.gatilho = Gatilho::Nota;
    c.par.sync = false;
    c.par.duracaoMs = 200.0;
    c.par.dtMinMs = 1.0;
    c.e = 0.98;
    c.LmoldeS = 0.2;
    c.total = 4 * 4096;
    for (int k = 0; k < 4; ++k)
        c.notas.push_back({k, 60});
    c.orcamento = kOrcamentoFolgado;
    const Resultado livre = rodar(c, 4096);

    const int B = GENERATE(113, 16);
    c.orcamento = B;
    const Resultado r = rodar(c, 4096);
    INFO("B=" << B);
    const int maxBloco = *std::max_element(livre.porBloco.begin(), livre.porBloco.end());
    REQUIRE(maxBloco > 113); // o cenário estoura de fato o orçamento derivado de 2048 B
    std::uint64_t esperado = 0;
    for (std::size_t i = 0; i < r.porBloco.size(); ++i)
    {
        REQUIRE(r.porBloco[i] <= B);
        REQUIRE(r.porBloco[i] == std::min(B, livre.porBloco[i]));
        esperado += static_cast<std::uint64_t>(livre.porBloco[i] - r.porBloco[i]);
    }
    REQUIRE(r.descartados == esperado);
    // Descarta os mais novos: os emitidos são exatamente os primeiros de cada bloco.
    std::size_t iLivre = 0, iR = 0;
    for (std::size_t b = 0; b < r.porBloco.size(); ++b)
    {
        for (int k = 0; k < r.porBloco[b]; ++k)
            REQUIRE(r.ev[iR + static_cast<std::size_t>(k)] == livre.ev[iLivre + static_cast<std::size_t>(k)]);
        iR += static_cast<std::size_t>(r.porBloco[b]);
        iLivre += static_cast<std::size_t>(livre.porBloco[b]);
    }
}
