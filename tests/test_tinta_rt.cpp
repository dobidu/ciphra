// RT da Escrita Positivo — plano 02-01, AC-4 (= AC-RT1, AC-RT2).
#include "rt_alloc_guard.h"
#include "tinta_teste.h"

#include "tinta/EscritaPositivo.h"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <chrono>
#include <cmath>
#include <thread>
#include <type_traits>
#include <vector>

using namespace ciphra;

static_assert(noexcept(std::declval<tinta::EscritaPositivo&>().process(nullptr, 0, 0)),
              "process precisa ser noexcept (base 20 A5)");

TEST_CASE("AC-RT1: 0 alocações em process, com troca de ImageTable no meio", "[tinta][rt]")
{
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (int canais : {1, 2})
        {
            auto t1 = teste::tabelaRosto(tinta::Brilho::Linear);
            auto t2 = teste::tabelaRosto(tinta::Brilho::Log); // mesmas linhas, amplitudes outras
            auto tb = teste::publicar(*t1);
            tinta::EscritaPositivo e;
            e.prepare(fs, 4096, canais);
            e.ligarImagem(tb.get());

            std::vector<float> l(4096), r(4096);
            float* io[2] = {l.data(), r.data()};
            constexpr int kBlocos = 10000 / 6 + 1; // ~10 000 blocos somando as 6 combinações
            std::uint64_t antes = 0, depois = 0;
            {
                teste::ScopedThreadRt rt;
                antes = teste::alocacoesRt();
                for (int i = 0; i < kBlocos; ++i)
                {
                    if (i == kBlocos / 2)
                    {
                        // Escritor publica fora do audio thread no código real; aqui na mesma
                        // thread, fora da marcação RT não importa: a cópia é de slot fixo.
                        tb->escrita() = *t2;
                        tb->publicar();
                    }
                    const int n = 1 + (i * 37) % 4096; // tamanho variável
                    e.process(io, canais, n);
                }
                depois = teste::alocacoesRt();
            }
            INFO("fs = " << fs << ", canais = " << canais);
            if constexpr (teste::guardaAtiva)
                CHECK(depois == antes);
            for (int k = 0; k < 4096; ++k)
                REQUIRE(std::isfinite(l[k]));
        }
}

TEST_CASE("AC-RT2: n = 0, buffer nulo e tabela ausente não quebram nem escrevem", "[tinta][rt]")
{
    tinta::EscritaPositivo e;
    e.prepare(48000.0, 512, 2);
    std::vector<float> l(512, 0.5f), r(512, 0.5f);
    float* io[2] = {l.data(), r.data()};

    // Sem tabela ligada.
    e.process(io, 2, 512);
    e.process(nullptr, 2, 512);
    e.process(io, 2, 0);
    // Tabela ligada mas nunca publicada (slot do modelo vazio, R = 0).
    auto tb = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    auto vazio = std::make_unique<tinta::ImageTable>();
    tb->prepare(*vazio);
    e.ligarImagem(tb.get());
    e.process(io, 2, 512);
    for (int k = 0; k < 512; ++k)
    {
        REQUIRE(l[k] == 0.5f);
        REQUIRE(r[k] == 0.5f);
    }
    CHECK(e.amostraAtual() == 3 * 512); // 3 blocos de 512 e um com n = 0

    // Canal nulo é pulado; n acima de maxBlock é limitado.
    tb->escrita() = *teste::tabelaRosto();
    tb->publicar();
    float* io2[2] = {nullptr, r.data()};
    e.process(io2, 2, 100000);
    CHECK(e.amostraAtual() == 3 * 512 + 512);
}

TEST_CASE("AC-RT2: tempo andando sem buffer mantém a tinta na amostra certa", "[tinta][rt]")
{
    // Pular blocos com io nulo reancora os fasores: a saída depois do salto é igual à de um
    // render contínuo nas mesmas amostras absolutas.
    auto tb1 = teste::publicar(*teste::tabelaRosto());
    auto tb2 = teste::publicar(*teste::tabelaRosto());
    tinta::EscritaPositivo a, b;
    for (auto* e : {&a, &b})
        e->prepare(48000.0, 512, 1);
    a.ligarImagem(tb1.get());
    b.ligarImagem(tb2.get());

    const auto ya = teste::renderizar(a, 20 * 512, [](int) { return 512; });
    std::vector<float> yb(20 * 512, 0.0f);
    for (int i = 0; i < 20; ++i)
    {
        float* canal = yb.data() + i * 512;
        b.process(i < 10 ? nullptr : &canal, 1, 512);
    }
    double pior = 0.0;
    for (int k = 10 * 512; k < 20 * 512; ++k)
        pior = std::max(pior, std::fabs(static_cast<double>(ya[k]) - yb[k]));
    CHECK(pior < 1e-6);
}

TEST_CASE("Troca de ImageTable por outra thread durante process (TSan)", "[tinta][rt]")
{
    auto t1 = teste::tabelaRosto(tinta::Brilho::Linear);
    auto t2 = teste::tabelaRosto(tinta::Brilho::Gama);
    auto tb = teste::publicar(*t1);
    tinta::EscritaPositivo e;
    e.prepare(48000.0, 256, 1);
    e.ligarImagem(tb.get());

    std::atomic<bool> parar{false};
    std::thread escritor([&] {
        int i = 0;
        while (!parar.load(std::memory_order_relaxed))
        {
            tb->escrita() = (i++ % 2) ? *t1 : *t2; // FUNDIÇÃO: só o escritor toca no slot dele
            tb->publicar();
            std::this_thread::sleep_for(std::chrono::microseconds(200));
        }
    });
    std::vector<float> buf(256);
    float* canal = buf.data();
    for (int i = 0; i < 2000; ++i)
    {
        std::fill(buf.begin(), buf.end(), 0.0f);
        e.process(&canal, 1, 256);
        for (float v : buf)
            REQUIRE(std::isfinite(v));
    }
    parar = true;
    escritor.join();
}

TEST_CASE("Custo informativo do Positivo (ns por amostra)", "[tinta][rt][custo]")
{
    for (int R : {64, 128})
    {
        std::vector<float> img(static_cast<std::size_t>(R) * 64, 0.5f);
        std::vector<double> fases(R);
        tinta::fasesDeSemente(7, R, fases.data());
        tinta::Chave k = teste::chavePadrao();
        k.linhas = R;
        auto t = std::make_unique<tinta::ImageTable>();
        REQUIRE(tinta::construir(img.data(), R, 64, tinta::Brilho::Linear, k, fases.data(), *t));
        auto tb = teste::publicar(*t);
        tinta::EscritaPositivo e;
        e.prepare(48000.0, 512, 2);
        e.ligarImagem(tb.get());
        std::vector<float> l(512), r(512);
        float* io[2] = {l.data(), r.data()};
        constexpr int kBlocos = 2000;
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < kBlocos; ++i)
            e.process(io, 2, 512);
        const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
        const double porAmostra = ns / (kBlocos * 512.0);
        WARN("[medido] R = " << R << ": " << porAmostra << " ns/amostra, " << porAmostra / R
                                      << " ns/linha/amostra");
        CHECK(porAmostra > 0.0);
    }
}
