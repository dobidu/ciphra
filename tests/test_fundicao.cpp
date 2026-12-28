// FUNDIÇÃO — plano 04-05, AC-1, AC-2, AC-3.
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "Fundicao.h"
#include "ReamostraImagem.h"

#include "comum/Prng.h"
#include "golpe/Niveis.h"
#include "queda/Caos.h"
#include "queda/Plano.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

using namespace ciphra;
using namespace std::chrono_literals;
using Relogio = std::chrono::steady_clock;

namespace
{
struct Bancada
{
    std::unique_ptr<comum::TriploBuffer<queda::Molde>> moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    std::unique_ptr<comum::TriploBuffer<tinta::ImageTable>> imagens = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    std::unique_ptr<comum::TriploBuffer<golpe::Amostra>> amostras = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    fundicao::Fundicao f;

    Bancada()
    {
        moldes->prepare(queda::Molde{});
        auto ti = std::make_unique<tinta::ImageTable>();
        imagens->prepare(*ti);
        auto am = std::make_unique<golpe::Amostra>();
        amostras->prepare(*am);
        f.iniciar(moldes.get(), imagens.get(), amostras.get());
    }
};

// Espera publicação nova (lado leitor) com prazo; devolve o instante em que foi vista.
template <class T>
bool esperar(comum::TriploBuffer<T>& tb, Relogio::time_point& quando, std::chrono::milliseconds prazo = 3000ms)
{
    const auto fim = Relogio::now() + prazo;
    while (Relogio::now() < fim)
    {
        if (tb.temNovo())
        {
            quando = Relogio::now();
            return tb.atualizar();
        }
        std::this_thread::sleep_for(200us);
    }
    return false;
}
template <class T>
bool esperar(comum::TriploBuffer<T>& tb)
{
    Relogio::time_point q;
    return esperar(tb, q);
}

std::vector<float> imagemTeste(int W, int H, std::uint64_t semente)
{
    std::vector<float> img(static_cast<std::size_t>(W) * static_cast<std::size_t>(H));
    comum::Prng prng(semente);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            const double base = (x > W / 4 && x < 3 * W / 4) ? 0.8 : 0.1; // faixa clara (como a imagem-degrau)
            img[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x)] =
                static_cast<float>(std::clamp(base + 0.1 * (prng.uniforme01() - 0.5), 0.0, 1.0));
        }
    return img;
}

bool igual(const queda::Molde& a, const queda::Molde& b)
{
    if (a.n != b.n)
        return false;
    for (int i = 0; i < a.n; ++i)
    {
        const auto &x = a.g[static_cast<std::size_t>(i)], &y = b.g[static_cast<std::size_t>(i)];
        if (x.t != y.t || x.v != y.v || x.x != y.x || x.zona != y.zona)
            return false;
    }
    return true;
}

bool igual(const tinta::ImageTable& a, const tinta::ImageTable& b)
{
    return a.linhas == b.linhas && a.colunas == b.colunas && a.delta == b.delta && a.rmsTinta == b.rmsTinta &&
           a.freq == b.freq && a.fase == b.fase && a.a == b.a;
}

bool igual(const golpe::Amostra& a, const golpe::Amostra& b)
{
    if (a.nNiveis != b.nNiveis || a.comprimento != b.comprimento || a.fs != b.fs)
        return false;
    for (int l = 0; l < a.nNiveis; ++l)
    {
        const auto &x = a.niveis[static_cast<std::size_t>(l)], &y = b.niveis[static_cast<std::size_t>(l)];
        if (x.inicio != y.inicio || x.comprimento != y.comprimento || x.fs != y.fs)
            return false;
    }
    return a.dados == b.dados;
}

// Construções diretas pelas funções do núcleo (o que a FUNDIÇÃO deve publicar).
std::unique_ptr<tinta::ImageTable> imageTableDireta(const std::vector<float>& img, int W, int H, const fundicao::PedidoImagem& p)
{
    const int R = p.chave.linhas, C = std::min(W, tinta::C_MAX);
    std::vector<float> rc(static_cast<std::size_t>(R) * static_cast<std::size_t>(C)), tmp;
    REQUIRE(fundicao::reamostrarImagem(img.data(), W, H, rc.data(), C, R, tmp));
    std::array<double, tinta::R_MAX> fases{};
    tinta::fasesDeSemente(p.sementeFase, R, fases.data());
    auto t = std::make_unique<tinta::ImageTable>();
    REQUIRE(tinta::construir(rc.data(), R, C, p.brilho, p.chave, fases.data(), *t));
    return t;
}
} // namespace

TEST_CASE("ReamostraImagem: identidade e média preservada", "[fundicao]")
{
    std::vector<float> tmp;
    const auto img = imagemTeste(64, 48, 3);
    std::vector<float> out(64 * 48);
    REQUIRE(fundicao::reamostrarImagem(img.data(), 64, 48, out.data(), 64, 48, tmp));
    CHECK(out == img);
    double pior = 0.0;
    for (auto [W, H, C, R] : {std::array<int, 4>{300, 2000, 1024, 64}, std::array<int, 4>{2000, 300, 1024, 128},
                              std::array<int, 4>{37, 23, 64, 64}, std::array<int, 4>{640, 480, 32, 16}})
    {
        const auto src = imagemTeste(W, H, 5);
        std::vector<float> dst(static_cast<std::size_t>(C) * static_cast<std::size_t>(R));
        REQUIRE(fundicao::reamostrarImagem(src.data(), W, H, dst.data(), C, R, tmp));
        double ms = 0.0, md = 0.0;
        for (float v : src)
            ms += v;
        for (float v : dst)
            md += v;
        ms /= static_cast<double>(src.size());
        md /= static_cast<double>(dst.size());
        pior = std::max(pior, std::fabs(ms - md));
        CHECK(std::fabs(ms - md) <= 1e-6);
        for (float v : dst)
            CHECK((v >= 0.0f && v <= 1.0f));
    }
    WARN("[medido] ReamostraImagem: pior |Δ média| = " << pior);
    CHECK_FALSE(fundicao::reamostrarImagem(nullptr, 4, 4, tmp.data(), 2, 2, tmp));
}

TEST_CASE("04-05 AC-1: FUNDIÇÃO publica o mesmo que as funções do núcleo", "[fundicao]")
{
    Bancada b;
    // Molde Plana.
    fundicao::PedidoMolde pm;
    pm.e = 0.83;
    pm.L_s = 0.75;
    REQUIRE(b.f.pedirMolde(pm));
    REQUIRE(esperar(*b.moldes));
    queda::Molde ref;
    queda::moldePlano(0.83, 0.75, 0.003, ref);
    CHECK(igual(b.moldes->leitura(), ref));

    // ImageTable 64×64 e 300×2000 (C = 1024).
    for (auto [W, H] : {std::array<int, 2>{64, 64}, std::array<int, 2>{2000, 300}})
    {
        const auto img = imagemTeste(W, H, static_cast<std::uint64_t>(W));
        fundicao::PedidoImagem pi;
        pi.chave.linhas = 64;
        pi.sementeFase = 11;
        REQUIRE(b.f.pedirImagem(pi));
        REQUIRE(b.f.carregarImagem(img.data(), W, H));
        REQUIRE(esperar(*b.imagens));
        const auto direta = imageTableDireta(img, W, H, pi);
        INFO("imagem " << W << "×" << H);
        CHECK(b.imagens->leitura().colunas == std::min(W, tinta::C_MAX));
        CHECK(igual(b.imagens->leitura(), *direta));
    }

    // Molde Caos com a MESA da imagem atual (2000×300 → 64 × 1024).
    {
        const auto img = imagemTeste(2000, 300, 2000);
        fundicao::PedidoMolde pc;
        pc.modo = fundicao::PedidoMolde::Modo::Caos;
        pc.e = 0.95;
        pc.beta = 0.5;
        pc.semente = 42;
        REQUIRE(b.f.pedirMolde(pc));
        REQUIRE(esperar(*b.moldes));
        std::vector<float> rc(64 * 1024), tmp;
        REQUIRE(fundicao::reamostrarImagem(img.data(), 2000, 300, rc.data(), 1024, 64, tmp));
        queda::PerfilMesa mesa;
        REQUIRE(mesa.construir(rc.data(), 64, 1024, pc.amp));
        queda::ParamsCaos par;
        par.eBase = 0.95;
        par.beta = 0.5;
        queda::Molde refC;
        REQUIRE(queda::moldeCaos(par, mesa, queda::x0DeSemente(42), refC));
        CHECK(igual(b.moldes->leitura(), refC));
        WARN("[medido] FUNDIÇÃO: molde Caos publicado com " << b.moldes->leitura().n << " golpes");
    }

    // Amostra com níveis.
    {
        std::vector<float> x(4800);
        comum::Prng prng(9);
        for (std::size_t i = 0; i < x.size(); ++i)
            x[i] = static_cast<float>((2.0 * prng.uniforme01() - 1.0) * std::exp(-static_cast<double>(i) / 800.0));
        REQUIRE(b.f.carregarAmostra(x.data(), 4800, 44100.0));
        REQUIRE(esperar(*b.amostras));
        auto refA = std::make_unique<golpe::Amostra>();
        REQUIRE(golpe::construirNiveis(x.data(), 4800, 44100.0, *refA));
        CHECK(igual(b.amostras->leitura(), *refA));
    }

    // Recusas: CHAVE inválida e Plana fora de PARAMS não publicam e são contadas.
    const auto antes = b.f.contadores().recusados;
    fundicao::PedidoImagem ruim;
    ruim.chave.n1 = 1000;
    REQUIRE(b.f.pedirImagem(ruim));
    fundicao::PedidoMolde ruimM;
    ruimM.e = 1.5;
    REQUIRE(b.f.pedirMolde(ruimM));
    std::this_thread::sleep_for(200ms);
    CHECK_FALSE(b.imagens->temNovo());
    CHECK_FALSE(b.moldes->temNovo());
    CHECK(b.f.contadores().recusados == antes + 2);
    CHECK_FALSE(b.f.carregarImagem(nullptr, 4, 4));
    CHECK_FALSE(b.f.carregarAmostra(nullptr, 4, 48000.0));
}

TEST_CASE("04-05 AC-2: rajada coalescida em 1 construção, debounce de 50 ms, lado audio sem alocação", "[fundicao]")
{
    Bancada b;
    const auto c0 = b.f.contadores();
    Relogio::time_point ultimo;
    double piorPedirUs = 0.0;
    std::uint64_t antes = 0, depois = 0;
    {
        teste::ScopedThreadRt rt; // "audio thread": pedidos e leituras dos triplos buffers
        antes = teste::alocacoesRt();
        const auto t0 = Relogio::now();
        for (int i = 0; i < 1000; ++i)
        {
            fundicao::PedidoMolde p;
            p.e = 0.5 + 0.4 * i / 999.0;
            const auto a = Relogio::now();
            b.f.pedirMolde(p);
            b.f.bombear();
            piorPedirUs = std::max(piorPedirUs, std::chrono::duration<double, std::micro>(Relogio::now() - a).count());
            b.moldes->atualizar();
            (void)b.moldes->leitura().n;
            // 1000 pedidos em ~20 ms
            while (Relogio::now() < t0 + std::chrono::microseconds(20 * (i + 1)))
            {
            }
        }
        ultimo = Relogio::now();
        // Bombear até a fila aceitar o pendente (um bloco a cada ~1 ms). Espera ativa, como no laço acima: no Windows
        // sleep_for(1ms) dura ~15,6 ms (resolução do timer) e os 20 blocos viravam ~313 ms dentro do atraso medido
        // (run 52191862673, plano 06-06).
        for (int k = 0; k < 20; ++k)
        {
            b.f.bombear();
            const auto fimBloco = Relogio::now() + 1ms;
            while (Relogio::now() < fimBloco)
            {
            }
        }
        depois = teste::alocacoesRt();
    }
    if constexpr (teste::guardaAtiva)
        CHECK(depois == antes);
    Relogio::time_point quando;
    REQUIRE(esperar(*b.moldes, quando));
    const double atrasoMs = std::chrono::duration<double, std::milli>(quando - ultimo).count();
    queda::Molde ref;
    queda::moldePlano(0.9, 1.0, 0.003, ref);
    CHECK(igual(b.moldes->leitura(), ref)); // só a última configuração vale
    std::this_thread::sleep_for(150ms);
    const auto c = b.f.contadores();
    CHECK(c.construidos - c0.construidos == 1);
    WARN("[medido] rajada de 1000 pedidos em 20 ms: " << c.pedidos - c0.pedidos << " drenados, " << c.coalescidos - c0.coalescidos
                                                      << " coalescidos, " << c.descartadosFifo << " pendentes substituídos na FIFO, "
                                                      << c.construidos - c0.construidos << " construção; publicação "
                                                      << atrasoMs << " ms depois do último pedido; pior pedir+bombear "
                                                      << piorPedirUs << " µs");
    CHECK(atrasoMs >= 50.0);
    // Teto = contrato: debounce de 50 ms + espera máxima de 200 ms (decisão do 04-05, STATE 2026-11-07).
    // O valor típico (polling de 5 ms: 50 + 2·5 + folga) fica como aviso: no runner macOS do GitHub o agendador
    // mediu 135,7 ms (run 52059850309, 06-06), sem violar o contrato.
    CHECK(atrasoMs <= 50.0 + 200.0);
    if (atrasoMs > 50.0 + 2 * 5.0 + 20.0)
        WARN("[medido] publicação acima do típico de 80 ms (agendador do SO): " << atrasoMs << " ms");
}

TEST_CASE("04-05 AC-2: parar com pedidos pendentes termina sem deadlock", "[fundicao]")
{
    for (int i = 0; i < 5; ++i)
    {
        Bancada b;
        fundicao::PedidoMolde p;
        b.f.pedirMolde(p);
        const auto img = imagemTeste(256, 256, 1);
        b.f.carregarImagem(img.data(), 256, 256);
        const auto t0 = Relogio::now();
        b.f.parar();
        b.f.parar(); // idempotente
        const double ms = std::chrono::duration<double, std::milli>(Relogio::now() - t0).count();
        CHECK(ms < 200.0);
        CHECK_FALSE(b.moldes->temNovo()); // debounce não venceu: nada publicado
    }
}

TEST_CASE("04-05 AC-3: concorrência audio × UI × FUNDIÇÃO por 2 s (TSan) e determinismo", "[fundicao][stress]")
{
    Bancada b;
    std::atomic<bool> fim{false};
    std::atomic<int> leiturasMolde{0}, leiturasImagem{0}, leiturasAmostra{0};
    std::atomic<int> incoerentes{0};
    std::thread audio([&] {
        comum::Prng prng(1);
        int bloco = 0;
        while (!fim.load(std::memory_order_acquire))
        {
            if (bloco % 7 == 0)
            {
                fundicao::PedidoMolde p;
                p.modo = (bloco / 7) % 3 == 0 ? fundicao::PedidoMolde::Modo::Caos : fundicao::PedidoMolde::Modo::Plana;
                p.e = 0.6 + 0.35 * prng.uniforme01();
                p.semente = prng.proximo() % 1000;
                b.f.pedirMolde(p);
            }
            if (bloco % 13 == 0)
            {
                fundicao::PedidoImagem p;
                p.chave.linhas = 16 + static_cast<int>(prng.proximo() % 113);
                b.f.pedirImagem(p);
            }
            b.f.bombear();
            if (b.moldes->atualizar())
            {
                const auto& m = b.moldes->leitura();
                leiturasMolde.fetch_add(1);
                bool ok = m.n >= 1 && m.n <= queda::K_MAX && m.g[0].t == 0.0;
                for (int i = 1; ok && i < m.n; ++i)
                    ok = m.g[static_cast<std::size_t>(i)].t >= m.g[static_cast<std::size_t>(i - 1)].t;
                if (!ok)
                    incoerentes.fetch_add(1);
            }
            if (b.imagens->atualizar())
            {
                const auto& t = b.imagens->leitura();
                leiturasImagem.fetch_add(1);
                const bool ok = t.linhas >= tinta::R_MIN && t.linhas <= tinta::R_MAX && t.colunas >= 1 &&
                                std::fabs((t.freq[1] - t.freq[0]) - t.delta) < 1e-9 && t.rmsTinta >= 0.0;
                if (!ok)
                    incoerentes.fetch_add(1);
            }
            if (b.amostras->atualizar())
            {
                const auto& a = b.amostras->leitura();
                leiturasAmostra.fetch_add(1);
                if (a.nNiveis != golpe::NIVEIS_MAX || a.comprimento < 1)
                    incoerentes.fetch_add(1);
            }
            ++bloco;
            std::this_thread::sleep_for(500us); // bloco de ~0,5 ms
        }
    });
    std::thread ui([&] {
        comum::Prng prng(2);
        std::vector<float> x(2400);
        for (int k = 0; !fim.load(std::memory_order_acquire); ++k)
        {
            const int W = 32 + static_cast<int>(prng.proximo() % 600), H = 16 + static_cast<int>(prng.proximo() % 300);
            const auto img = imagemTeste(W, H, prng.proximo());
            b.f.carregarImagem(img.data(), W, H);
            for (auto& v : x)
                v = static_cast<float>(prng.uniforme01() - 0.5);
            b.f.carregarAmostra(x.data(), static_cast<int>(x.size()), 48000.0);
            std::this_thread::sleep_for(std::chrono::milliseconds(60 + k % 50));
        }
    });
    std::this_thread::sleep_for(2s);
    fim.store(true, std::memory_order_release);
    audio.join();
    ui.join();
    b.f.parar();
    const auto c = b.f.contadores();
    WARN("[medido] stress 2 s: leituras molde/imagem/amostra " << leiturasMolde.load() << "/" << leiturasImagem.load() << "/"
                                                               << leiturasAmostra.load() << "; pedidos " << c.pedidos << ", coalescidos "
                                                               << c.coalescidos << ", construídos " << c.construidos << ", recusados "
                                                               << c.recusados << ", pendentes substituídos " << c.descartadosFifo);
    CHECK(incoerentes.load() == 0);
    CHECK(leiturasMolde.load() >= 5); // mudança contínua: ESPERA_MAX garante construções (2 s / 200 ms ≈ 10)
    CHECK(leiturasImagem.load() >= 5);
    CHECK(leiturasAmostra.load() >= 1);

    // Determinismo: a mesma sequência de pedidos (com espera pela publicação) dá as mesmas publicações.
    auto rodar = [](queda::Molde& m, tinta::ImageTable& t) {
        Bancada x;
        const auto img = imagemTeste(320, 200, 77);
        fundicao::PedidoImagem pi;
        pi.chave.linhas = 96;
        x.f.pedirImagem(pi);
        x.f.carregarImagem(img.data(), 320, 200);
        REQUIRE(esperar(*x.imagens));
        fundicao::PedidoMolde pm;
        pm.modo = fundicao::PedidoMolde::Modo::Caos;
        pm.semente = 5;
        x.f.pedirMolde(pm);
        REQUIRE(esperar(*x.moldes));
        m = x.moldes->leitura();
        t = x.imagens->leitura();
    };
    auto m1 = std::make_unique<queda::Molde>(), m2 = std::make_unique<queda::Molde>();
    auto t1 = std::make_unique<tinta::ImageTable>(), t2 = std::make_unique<tinta::ImageTable>();
    rodar(*m1, *t1);
    rodar(*m2, *t2);
    CHECK(igual(*m1, *m2));
    CHECK(igual(*t1, *t2));
}
