// Superfície Caos com MESA — plano 04-04, AC-1 (= AC-Q5), AC-2 (= AC-Q6), AC-3.
#include "rt_alloc_guard.h"

#include "golden_leitor.h"

#include "queda/Agendador.h"
#include "queda/Caos.h"
#include "queda/Molde.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace ciphra;

namespace
{
// Imagem-degrau de queda_ref.__main__ / gen_golden._imagem_degrau: 32×32, colunas 8..23 = 1.
std::vector<float> degrau()
{
    std::vector<float> img(32 * 32, 0.0f);
    for (int l = 0; l < 32; ++l)
        for (int c = 8; c < 24; ++c)
            img[static_cast<std::size_t>(l) * 32 + static_cast<std::size_t>(c)] = 1.0f;
    return img;
}

queda::PerfilMesa mesaDegrau(double amp = 0.15)
{
    const auto img = degrau();
    queda::PerfilMesa m;
    REQUIRE(m.construir(img.data(), 32, 32, amp));
    return m;
}

// x0 por semente em queda_caos_x0.json ({"x0": {"1": …, "2": …, "3": …}}).
double x0Golden(int semente)
{
    const std::string s = teste::detalhe::lerArquivo("queda_caos_x0.json");
    const auto k = s.find("\"" + std::to_string(semente) + "\":", s.find("\"x0\""));
    REQUIRE(k != std::string::npos);
    return std::strtod(s.c_str() + s.find(':', k) + 1, nullptr);
}

std::string nomeE(double e)
{
    return e == 0.85 ? "0.85" : e == 0.95 ? "0.95" : "0.97";
}
} // namespace

TEST_CASE("PerfilMesa igual a queda_ref.piso_de_imagem (h, h′, p em 101 pontos)", "[caos]")
{
    const auto m = mesaDegrau();
    const auto xs = teste::lerArrayJson("queda_caos_x0.json", "x");
    const auto h = teste::lerArrayJson("queda_caos_x0.json", "h");
    const auto dh = teste::lerArrayJson("queda_caos_x0.json", "dh");
    const auto lum = teste::lerArrayJson("queda_caos_x0.json", "lum");
    REQUIRE(xs.size() == 101);
    double pior = 0.0;
    for (std::size_t i = 0; i < xs.size(); ++i)
    {
        pior = std::max({pior, std::fabs(m.h(xs[i]) - h[i]), std::fabs(m.lum(xs[i]) - lum[i])});
        CHECK(std::fabs(m.h(xs[i]) - h[i]) <= 1e-12);
        CHECK(std::fabs(m.lum(xs[i]) - lum[i]) <= 1e-12);
        // h′ é diferença finita com ε = 1e-5: erro de h (≤ 1e-16) vira ≤ ~1e-11 no quociente.
        CHECK(std::fabs(m.dh(xs[i]) - dh[i]) <= 1e-9 * std::max(1.0, std::fabs(dh[i])));
    }
    WARN("[medido] PerfilMesa × piso_de_imagem: pior |Δh|, |Δp| = " << pior);
}

TEST_CASE("04-04 AC-1 (= AC-Q5): molde Caos igual aos 9 golden de queda_ref", "[caos][AC-Q5]")
{
    const auto mesa = mesaDegrau();
    double piorT = 0.0, piorV = 0.0, piorX = 0.0;
    for (int semente : {1, 2, 3})
        for (double e : {0.85, 0.95, 0.97})
        {
            const auto g = teste::lerGoldenMolde("queda_caos_seed" + std::to_string(semente) + "_e" + nomeE(e) + ".json");
            queda::ParamsCaos p;
            p.eBase = e;
            p.beta = 0.5;
            p.deriva = 0.35;
            queda::Molde m;
            REQUIRE(queda::moldeCaos(p, mesa, x0Golden(semente), m));
            INFO("semente " << semente << ", e " << e);
            REQUIRE(m.n == g.molde.size());
            for (std::size_t i = 0; i < g.molde.size(); ++i)
            {
                const auto& r = g.molde[i];
                const auto& c = m.g[i];
                piorT = std::max(piorT, std::fabs(c.t - r[0]));
                piorV = std::max(piorV, std::fabs(static_cast<double>(c.v) - r[1]));
                piorX = std::max(piorX, std::fabs(static_cast<double>(c.x) - r[2]));
                CHECK(std::fabs(c.t - r[0]) <= 1e-6);
                CHECK(std::fabs(static_cast<double>(c.v) - r[1]) <= 1e-6);
                CHECK(std::fabs(static_cast<double>(c.x) - r[2]) <= 1e-6);
                CHECK(static_cast<int>(c.zona) == static_cast<int>(r[3]));
            }
        }
    WARN("[medido] Caos × golden (9 moldes): max |Δt| = " << piorT << ", |Δv| = " << piorV << ", |Δx| = " << piorX);
}

TEST_CASE("04-04 AC-2 (= AC-Q6): física do Caos — sem saída para dentro do piso, extremos, ≥ 5 golpes", "[caos][AC-Q6]")
{
    const auto mesa = mesaDegrau();
    auto validar = [](const queda::Molde& m, const queda::DiagCaos& d) {
        REQUIRE(m.n >= 1);
        CHECK(m.g[0].t == 0.0);
        if (m.n > 1)
            CHECK(m.g[m.n - 1].t == 1.0);
        for (int i = 0; i < m.n; ++i)
        {
            CHECK(d.vnSaida[static_cast<std::size_t>(i)] >= 0.0); // nunca aponta para dentro do piso
            CHECK(m.g[static_cast<std::size_t>(i)].v > 0.0f);
            CHECK(m.g[static_cast<std::size_t>(i)].v <= 1.0f);
            if (i > 0)
                CHECK(m.g[static_cast<std::size_t>(i)].t > m.g[static_cast<std::size_t>(i - 1)].t);
        }
    };
    // Sementes do golden (β = 0,5): ≥ 5 golpes (ACCEPTANCE AC-Q6, ref 7–58).
    for (int semente : {1, 2, 3})
        for (double e : {0.85, 0.95, 0.97})
        {
            queda::ParamsCaos p;
            p.eBase = e;
            p.beta = 0.5;
            queda::Molde m;
            queda::DiagCaos d;
            REQUIRE(queda::moldeCaos(p, mesa, x0Golden(semente), m, &d));
            INFO("semente " << semente << ", e " << e);
            validar(m, d);
            CHECK(m.n >= 5);
        }
    // Padrão de PARAMS (β = 0,2) e 200 sementes de x0DeSemente: física sempre; contagem registrada.
    for (double beta : {0.2, 0.5})
        for (double e : {0.85, 0.95, 0.97})
        {
            std::vector<int> ns;
            int menos5 = 0, vstop = 0;
            for (std::uint64_t s = 0; s < 200; ++s)
            {
                queda::ParamsCaos p;
                p.eBase = e;
                p.beta = beta;
                queda::Molde m;
                queda::DiagCaos d;
                REQUIRE(queda::moldeCaos(p, mesa, queda::x0DeSemente(s), m, &d));
                validar(m, d);
                ns.push_back(m.n);
                menos5 += m.n < 5 ? 1 : 0;
                vstop += d.parada == queda::ParadaCaos::VStop ? 1 : 0;
                if (d.parada != queda::ParadaCaos::VStop || m.n < 5)
                    WARN("[medido] Caos β " << beta << ", e " << e << ", semente " << s << ": " << m.n << " golpes, parada "
                                            << static_cast<int>(d.parada) << " (0 v_stop, 1 K_MAX, 2 rolando, 3 abaixo, 4 eventos)");
            }
            std::sort(ns.begin(), ns.end());
            WARN("[medido] Caos β " << beta << ", e " << e << ", 200 sementes (x0DeSemente): golpes mín " << ns.front()
                                    << ", mediana " << ns[100] << ", máx " << ns.back() << ", < 5: " << menos5
                                    << ", parada por v_stop: " << vstop << "/200");
        }
}

TEST_CASE("04-04 AC-3: molde Caos pelo Agendador, independente de bloco e sem alocação", "[caos][agendador]")
{
    const auto mesa = mesaDegrau();
    queda::ParamsCaos p;
    p.eBase = 0.97;
    p.beta = 0.5;
    queda::Molde molde;
    REQUIRE(queda::moldeCaos(p, mesa, x0Golden(2), molde)); // 28 golpes

    // Função pura: ordenação e piso Δt_min com q e inversão.
    for (bool inv : {false, true})
        for (double q : {0.0, 0.7})
        {
            queda::Agenda a;
            queda::agendarMolde(molde, 1.0, q, 1.0 / 32, inv, 0.003, a);
            REQUIRE(a.n >= 1);
            for (int i = 1; i < a.n; ++i)
                CHECK(a.t[static_cast<std::size_t>(i)] - a.t[static_cast<std::size_t>(i - 1)] >= 0.003 - 1e-12);
        }

    // Tempo real: gatilho por nota, sem host (contador interno), L = 1000 ms, blocos variados.
    auto rodar = [&](int bloco, bool inv, double q, bool contarAloc) {
        auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
        moldes->prepare(molde);
        moldes->escrita() = molde;
        moldes->publicar();
        auto ag = std::make_unique<queda::Agendador>();
        ag->prepare(48000.0, 4096, 1 << 12);
        ag->ligarMoldes(moldes.get());
        queda::Parametros par;
        par.sync = false;
        par.duracaoMs = 1000.0;
        par.inverter = inv;
        par.quant = q;
        ag->setParametros(par);
        std::vector<queda::EventoGolpe> buf(1 << 12);
        std::vector<std::pair<std::int64_t, int>> ev;
        ev.reserve(4096);
        const std::int64_t total = 3 * 48000;
        std::uint64_t antes = 0, depois = 0;
        {
            teste::ScopedThreadRt rt;
            antes = teste::alocacoesRt();
            int i = 0;
            for (std::int64_t s0 = 0; s0 < total; ++i)
            {
                const int n = static_cast<int>(std::min<std::int64_t>(bloco > 0 ? bloco : 1 + (i * 131 + 17) % 600, total - s0));
                queda::EventoNota nota{};
                int nNotas = 0;
                for (std::int64_t alvo : {std::int64_t{1234}, std::int64_t{1234 + 60000}})
                    if (alvo >= s0 && alvo < s0 + n)
                    {
                        nota = {static_cast<int>(alvo - s0), 60, 100};
                        nNotas = 1;
                    }
                queda::Transporte t{};
                queda::SaidaEventos saida{buf.data(), static_cast<int>(buf.size()), 0};
                ag->process(t, nNotas ? &nota : nullptr, nNotas, n, &saida);
                for (int k = 0; k < saida.n; ++k)
                    ev.emplace_back(s0 + buf[static_cast<std::size_t>(k)].offset, buf[static_cast<std::size_t>(k)].velocity);
                s0 += n;
            }
            depois = teste::alocacoesRt();
        }
        if (contarAloc)
        {
            if constexpr (teste::guardaAtiva)
                CHECK(depois == antes);
        }
        return ev;
    };
    for (bool inv : {false, true})
        for (double q : {0.0, 0.7})
        {
            const auto ref = rodar(4096, inv, q, true);
            INFO("inv " << inv << ", q " << q);
            REQUIRE(ref.size() >= 2 * 10u);
            for (std::size_t k = 1; k < ref.size(); ++k)
                CHECK(ref[k].first >= ref[k - 1].first);
            for (int b : {1, 7, 64, 512, -1})
                CHECK(rodar(b, inv, q, false) == ref);
        }
}

TEST_CASE("04-04 AC-3: recusas e custo de pior caso do moldeCaos", "[caos][custo]")
{
    const auto img = degrau();
    queda::PerfilMesa mesa;
    CHECK_FALSE(mesa.construir(nullptr, 32, 32, 0.15));
    CHECK_FALSE(mesa.construir(img.data(), 0, 32, 0.15));
    CHECK_FALSE(mesa.construir(img.data(), 32, 0, 0.15));
    CHECK_FALSE(mesa.construir(img.data(), 32, 32, -0.1));
    queda::Molde m;
    queda::ParamsCaos p;
    CHECK_FALSE(queda::moldeCaos(p, mesa, 0.5, m)); // perfil não construído
    CHECK(m.n == 0);
    REQUIRE(mesa.construir(img.data(), 32, 32, 0.15));
    for (double e : {0.04, 0.99})
    {
        p.eBase = e;
        CHECK_FALSE(queda::moldeCaos(p, mesa, 0.5, m));
    }
    p = {};
    p.zonas = 9;
    CHECK_FALSE(queda::moldeCaos(p, mesa, 0.5, m));
    p = {};
    p.deriva = 1.5;
    CHECK_FALSE(queda::moldeCaos(p, mesa, 0.5, m));

    // Pior caso: v_stop = 0 e restituição alta → corre até K_MAX golpes ou 4·K_MAX eventos.
    p = {};
    p.eBase = 0.98;
    p.beta = 0.0;
    p.deriva = 1.0;
    p.vStop = 0.0;
    queda::DiagCaos d;
    double piorUs = 0.0;
    for (int r = 0; r < 20; ++r)
    {
        const auto t0 = std::chrono::steady_clock::now();
        REQUIRE(queda::moldeCaos(p, mesa, 0.5, m, &d));
        piorUs = std::max(piorUs, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count());
    }
    WARN("[medido] moldeCaos pior caso (v_stop = 0, e = 0,98, deriva 1): " << m.n << " golpes, " << d.eventos
                                                                          << " eventos, parada " << static_cast<int>(d.parada)
                                                                          << "; pior tempo " << piorUs << " µs");
    CHECK(d.eventos <= 4 * queda::K_MAX);
}
