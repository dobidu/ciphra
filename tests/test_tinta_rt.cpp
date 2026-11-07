// RT da Escrita Positivo — plano 02-01, AC-4 (= AC-RT1, AC-RT2).
#include "rt_alloc_guard.h"
#include "tinta_teste.h"

#include "comum/Prng.h"
#include "tinta/BancoBP.h"
#include "tinta/EscritaEntalhe.h"
#include "tinta/Escrita.h"
#include "tinta/EscritaPositivo.h"
#include "tinta/EscritaSubstituicao.h"
#include "tinta/PassaBaixaTPT.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <thread>
#include <type_traits>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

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

// ---- plano 04-01: denormais no banco BP (AC-3 = AC-RT4) e RT do Entalhe (AC-4) ----

namespace
{
// Liga/desliga FTZ+DAZ só no teste (base 20 D1; R8: MXCSR 0x8040 em x86, FPCR bit 24 em arm64).
// No plugin isso é juce::ScopedNoDenormals no adaptador (fase 05).
struct FtzEscopo
{
    explicit FtzEscopo(bool ligar)
    {
#if defined(__x86_64__) || defined(_M_X64)
        antes = _mm_getcsr();
        _mm_setcsr(ligar ? (antes | 0x8040u) : (antes & ~0x8040u));
#elif defined(__aarch64__)
        std::uint64_t f;
        asm volatile("mrs %0, fpcr" : "=r"(f));
        antes = f;
        f = ligar ? (f | (1ull << 24)) : (f & ~(1ull << 24));
        asm volatile("msr fpcr, %0" : : "r"(f));
#endif
    }
    ~FtzEscopo()
    {
#if defined(__x86_64__) || defined(_M_X64)
        _mm_setcsr(static_cast<unsigned>(antes));
#elif defined(__aarch64__)
        asm volatile("msr fpcr, %0" : : "r"(antes));
#endif
    }
    std::uint64_t antes = 0;
};
} // namespace

TEST_CASE("04-01 AC-3 (= AC-RT4): impulso + 60 s de silêncio sem estados subnormais, FTZ on/off", "[tinta][rt][denormal]")
{
    std::array<double, tinta::R_MAX> f{}, peso{};
    for (int r = 0; r < tinta::R_MAX; ++r)
    {
        f[static_cast<std::size_t>(r)] = 3000.0 + 11.71875 * r; // 128 linhas, δ padrão
        peso[static_cast<std::size_t>(r)] = 1.0;
    }
    for (double fs : {48000.0, 96000.0})
        for (double B : {1.0, 4.0, 11.71875 / 2})
            for (bool protegido : {false, true})
                for (bool ftz : {true, false})
                {
                    FtzEscopo escopo(ftz);
                    tinta::BancoBP bp;
                    REQUIRE(bp.configurar(f.data(), tinta::R_MAX, B, fs));
                    constexpr int kBloco = 512;
                    const int blocos = static_cast<int>(60.0 * fs / kBloco);
                    std::vector<double> tempo(static_cast<std::size_t>(blocos));
                    volatile double sorvedouro = 0.0;
                    int maxSubnormais = 0;
                    for (int b = 0; b < blocos; ++b)
                    {
                        const auto t0 = std::chrono::steady_clock::now();
                        double acc = 0.0;
                        for (int i = 0; i < kBloco; ++i)
                            acc += bp.amostraPonderada(0, (b == 0 && i == 0) ? 1.0 : 0.0, peso.data());
                        if (protegido)
                            bp.limparEstadosPequenos(0);
                        sorvedouro = sorvedouro + acc;
                        tempo[static_cast<std::size_t>(b)] =
                            std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
                        if (!ftz)
                            maxSubnormais = std::max(maxSubnormais, bp.estadosSubnormais(0));
                    }
                    auto mediana = [&](int a) {
                        std::vector<double> v(tempo.begin() + a, tempo.begin() + a + 200);
                        std::nth_element(v.begin(), v.begin() + 100, v.end());
                        return v[100];
                    };
                    double pior = 0.0;
                    for (int a = 10; a + 200 <= blocos; a += 100)
                        pior = std::max(pior, mediana(a));
                    WARN("[medido] fs " << fs << " B " << B << (protegido ? " com proteção" : " sem proteção") << " FTZ "
                                        << (ftz ? "on" : "off") << ": início " << mediana(10) << " µs, pior janela " << pior
                                        << " µs; estados subnormais (máx.) " << maxSubnormais << " de " << 2 * tinta::R_MAX);
                    // Critério determinístico: com a proteção, nenhum estado subnormal mesmo sem FTZ. O tempo
                    // por bloco fica informativo (no WSL é bimodal, ~65 × ~138 µs, sem relação com denormais).
                    if (protegido && !ftz)
                        CHECK(maxSubnormais == 0);
                }
}

static_assert(noexcept(std::declval<tinta::EscritaEntalhe&>().process(nullptr, 0, 0)));

TEST_CASE("04-01 AC-4: Entalhe sem alocação, com troca de tabela e nulos; custo", "[tinta][rt][entalhe]")
{
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (int canais : {1, 2})
        {
            auto t1 = teste::tabelaRosto(tinta::Brilho::Linear);
            auto t2 = teste::tabelaRosto(tinta::Brilho::Log);
            auto tb = teste::publicar(*t1);
            tinta::EscritaEntalhe e;
            e.prepare(fs, 4096, canais);
            e.ligarImagem(tb.get());
            std::vector<float> l(4096, 0.1f), r(4096, -0.1f);
            float* io[2] = {l.data(), r.data()};
            std::uint64_t antes = 0, depois = 0;
            {
                teste::ScopedThreadRt rt;
                antes = teste::alocacoesRt();
                for (int i = 0; i < 10000 / 6 + 1; ++i)
                {
                    if (i == 700)
                    {
                        tb->escrita() = *t2;
                        tb->publicar();
                    }
                    const int n = 1 + (i * 37) % 4096;
                    e.process(io, canais, n);
                    if (i % 97 == 0)
                    {
                        e.process(nullptr, canais, n);
                        float* meio[2] = {nullptr, r.data()};
                        e.process(meio, canais, n);
                        e.process(io, canais, 0);
                    }
                }
                depois = teste::alocacoesRt();
            }
            if constexpr (teste::guardaAtiva)
                CHECK(depois == antes);
            for (float s : l)
                REQUIRE(std::isfinite(s));
        }

    for (int R : {64, 128})
    {
        auto t = std::make_unique<tinta::ImageTable>();
        std::vector<float> img(static_cast<std::size_t>(R) * 64, 0.5f);
        std::vector<double> fases(static_cast<std::size_t>(R), 0.0);
        tinta::Chave k = teste::chavePadrao();
        k.linhas = R;
        REQUIRE(tinta::construir(img.data(), R, 64, tinta::Brilho::Linear, k, fases.data(), *t));
        auto tb = teste::publicar(*t);
        tinta::EscritaEntalhe e;
        e.prepare(48000.0, 512, 2);
        e.ligarImagem(tb.get());
        std::vector<float> l(512, 0.1f), r(512, 0.1f);
        float* io[2] = {l.data(), r.data()};
        const int blocos = 2000;
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocos; ++b)
            e.process(io, 2, 512);
        const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() /
                          (blocos * 512.0);
        WARN("[medido] Entalhe R = " << R << ", 2 canais: " << ns << " ns/amostra ("
                                     << 100.0 * ns * 48000.0 / 1e9 << " % de um núcleo a 48 kHz)");
    }
}

// ---- plano 04-02: RT da Substituição (AC-4 = AC-RT1, AC-RT2, AC-RT4) ----

static_assert(noexcept(std::declval<tinta::EscritaSubstituicao&>().process(nullptr, 0, 0)));

TEST_CASE("04-02 AC-4: Substituição sem alocação, com troca de tabela e nulos; custo", "[tinta][rt][substituicao]")
{
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (int canais : {1, 2})
        {
            auto t1 = teste::tabelaRosto(tinta::Brilho::Linear);
            auto t2 = teste::tabelaRosto(tinta::Brilho::Log);
            auto tb = teste::publicar(*t1);
            tinta::EscritaSubstituicao e;
            e.prepare(fs, 4096, canais);
            e.ligarImagem(tb.get());
            std::vector<float> l(4096, 0.1f), r(4096, -0.1f);
            float* io[2] = {l.data(), r.data()};
            std::uint64_t antes = 0, depois = 0;
            {
                teste::ScopedThreadRt rt;
                antes = teste::alocacoesRt();
                for (int i = 0; i < 10000 / 6 + 1; ++i)
                {
                    if (i == 700)
                    {
                        tb->escrita() = *t2;
                        tb->publicar();
                    }
                    const int n = 1 + (i * 37) % 4096;
                    // Entrada nova a cada bloco: realimentar a saída na entrada é um laço com ganho > 1 na
                    // banda (a tinta só sai pelo BP depois do transitório de ~1/(π·B)); ver APPLY-LOG 04-02.
                    std::fill(l.begin(), l.end(), 0.1f);
                    std::fill(r.begin(), r.end(), -0.1f);
                    e.process(io, canais, n);
                    if (i % 97 == 0)
                    {
                        e.process(nullptr, canais, n);
                        float* meio[2] = {nullptr, r.data()};
                        e.process(meio, canais, n);
                        e.process(io, canais, 0);
                    }
                }
                depois = teste::alocacoesRt();
            }
            if constexpr (teste::guardaAtiva)
                CHECK(depois == antes);
            for (float s : l)
                REQUIRE(std::isfinite(s));
            for (float s : r)
                REQUIRE(std::isfinite(s));
        }

    for (int R : {64, 128})
    {
        auto t = std::make_unique<tinta::ImageTable>();
        std::vector<float> img(static_cast<std::size_t>(R) * 64, 0.5f);
        std::vector<double> fases(static_cast<std::size_t>(R), 0.0);
        tinta::Chave k = teste::chavePadrao();
        k.linhas = R;
        REQUIRE(tinta::construir(img.data(), R, 64, tinta::Brilho::Linear, k, fases.data(), *t));
        auto tb = teste::publicar(*t);
        tinta::EscritaSubstituicao e;
        e.prepare(48000.0, 512, 2);
        e.ligarImagem(tb.get());
        std::vector<float> l(512, 0.1f), r(512, 0.1f);
        float* io[2] = {l.data(), r.data()};
        const int blocos = 2000;
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocos; ++b)
        {
            std::fill(l.begin(), l.end(), 0.1f);
            std::fill(r.begin(), r.end(), 0.1f);
            e.process(io, 2, 512);
        }
        const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() /
                          (blocos * 512.0);
        WARN("[medido] Substituição R = " << R << ", 2 canais: " << ns << " ns/amostra ("
                                          << 100.0 * ns * 48000.0 / 1e9 << " % de um núcleo a 48 kHz)");
    }
}

TEST_CASE("04-02 AC-4 (= AC-RT4): Substituição, impulso + 60 s de silêncio sem estados subnormais com FTZ off",
          "[tinta][rt][substituicao][denormal]")
{
    FtzEscopo semFtz(false);
    for (double fs : {48000.0, 96000.0})
    {
        auto tb = teste::publicar(*teste::tabelaRosto());
        tinta::EscritaSubstituicao e;
        e.prepare(fs, 512, 2);
        e.ligarImagem(tb.get());
        std::vector<float> l(512), r(512);
        float* io[2] = {l.data(), r.data()};
        const int blocos = static_cast<int>(60.0 * fs / 512);
        int maxBP = 0, maxLP = 0;
        for (int b = 0; b < blocos; ++b)
        {
            std::fill(l.begin(), l.end(), 0.0f);
            std::fill(r.begin(), r.end(), 0.0f);
            if (b == 0)
                l[0] = r[0] = 1.0f;
            e.process(io, 2, 512);
            for (int ch = 0; ch < 2; ++ch)
            {
                maxBP = std::max(maxBP, e.banco().estadosSubnormais(ch));
                maxLP = std::max(maxLP, e.passaBaixa().estadosSubnormais(ch));
            }
        }
        WARN("[medido] Substituição fs " << fs << ", FTZ off, 60 s: estados subnormais máx. BP " << maxBP << ", LP " << maxLP);
        CHECK(maxBP == 0);
        CHECK(maxLP == 0);
    }

    // Informativo: a LP de Ē sem a proteção, mesma excitação (o quadrado do impulso filtrado).
    tinta::PassaBaixaTPT lp;
    REQUIRE(lp.configurar(11.71875 / 4, 48000.0));
    int sub = 0;
    for (int i = 0; i < 60 * 48000; ++i)
    {
        lp.amostra(0, i == 0 ? 1.0 : 0.0);
        if (i % 512 == 511)
            sub = std::max(sub, lp.estadosSubnormais(0));
    }
    WARN("[medido] PassaBaixaTPT sem proteção, impulso + 60 s, FTZ off: estados subnormais máx. " << sub << " de 2");
}

// ---- plano 04-03: RT da Escrita (AC-5) ----

static_assert(noexcept(std::declval<tinta::Escrita&>().process(nullptr, 0, 0)));

TEST_CASE("04-03 AC-5: Escrita sem alocação com trocas de modo, de tabela e nulos", "[tinta][rt][escrita]")
{
    const tinta::ModoEscrita modos[4] = {tinta::ModoEscrita::Desligada, tinta::ModoEscrita::Positivo,
                                         tinta::ModoEscrita::Entalhe, tinta::ModoEscrita::Substituicao};
    for (double fs : {44100.0, 48000.0, 96000.0})
        for (int canais : {1, 2})
        {
            auto t1 = teste::tabelaRosto(tinta::Brilho::Linear);
            auto t2 = teste::tabelaRosto(tinta::Brilho::Log);
            auto tb = teste::publicar(*t1);
            tinta::Escrita e;
            e.prepare(fs, 4096, canais);
            e.ligarImagem(tb.get());
            std::vector<float> l(4096), r(4096);
            float* io[2] = {l.data(), r.data()};
            comum::Prng prng(9);
            std::uint64_t antes = 0, depois = 0;
            {
                teste::ScopedThreadRt rt;
                antes = teste::alocacoesRt();
                for (int i = 0; i < 10000 / 6 + 1; ++i)
                {
                    if (i == 700)
                    {
                        tb->escrita() = *t2;
                        tb->publicar();
                    }
                    if (i % 23 == 0)
                        e.setModo(modos[(i / 23) % 4]);
                    for (int k = 0; k < 4096; ++k)
                    {
                        l[static_cast<std::size_t>(k)] = static_cast<float>(0.2 * (2.0 * prng.uniforme01() - 1.0));
                        r[static_cast<std::size_t>(k)] = l[static_cast<std::size_t>(k)];
                    }
                    const int n = 1 + (i * 37) % 4096;
                    e.process(io, canais, n);
                    if (i % 97 == 0)
                    {
                        e.process(nullptr, canais, n);
                        float* meio[2] = {nullptr, r.data()};
                        e.process(meio, canais, n);
                        e.process(io, canais, 0);
                    }
                }
                depois = teste::alocacoesRt();
            }
            if constexpr (teste::guardaAtiva)
                CHECK(depois == antes);
            for (float s : l)
                REQUIRE(std::isfinite(s));
            for (float s : r)
                REQUIRE(std::isfinite(s));
        }
}

TEST_CASE("04-03 AC-5 (= AC-RT4): Escrita, impulso + 60 s de silêncio sem subnormais com FTZ off", "[tinta][rt][escrita][denormal]")
{
    FtzEscopo semFtz(false);
    for (tinta::ModoEscrita m : {tinta::ModoEscrita::Positivo, tinta::ModoEscrita::Substituicao})
    {
        auto tb = teste::publicar(*teste::tabelaRosto());
        tinta::Escrita e;
        e.setModo(m);
        e.prepare(48000.0, 512, 2);
        e.ligarImagem(tb.get());
        std::vector<float> l(512), r(512);
        float* io[2] = {l.data(), r.data()};
        int maxSub = 0;
        for (int b = 0; b < static_cast<int>(60.0 * 48000 / 512); ++b)
        {
            std::fill(l.begin(), l.end(), 0.0f);
            std::fill(r.begin(), r.end(), 0.0f);
            if (b == 0)
                l[0] = r[0] = 1.0f;
            e.process(io, 2, 512);
            maxSub = std::max(maxSub, e.estadosSubnormais());
        }
        WARN("[medido] Escrita modo " << static_cast<int>(m) << ", FTZ off, 60 s: estados subnormais máx. " << maxSub);
        CHECK(maxSub == 0);
    }
}

TEST_CASE("04-03 AC-5: custo da Escrita (regime e pior caso em troca Entalhe ↔ Substituição)", "[tinta][rt][escrita][custo]")
{
    for (int R : {64, 128})
    {
        auto t = std::make_unique<tinta::ImageTable>();
        std::vector<float> img(static_cast<std::size_t>(R) * 64, 0.5f);
        std::vector<double> fases(static_cast<std::size_t>(R), 0.0);
        tinta::Chave k = teste::chavePadrao();
        k.linhas = R;
        REQUIRE(tinta::construir(img.data(), R, 64, tinta::Brilho::Linear, k, fases.data(), *t));
        auto tb = teste::publicar(*t);
        for (int caso = 0; caso < 3; ++caso) // 0: Substituição; 1: Positivo; 2: troca contínua E ↔ S
        {
            tinta::Escrita e;
            e.setModo(caso == 1 ? tinta::ModoEscrita::Positivo : tinta::ModoEscrita::Substituicao);
            e.prepare(48000.0, 512, 2);
            e.ligarImagem(tb.get());
            std::vector<float> l(512), r(512);
            float* io[2] = {l.data(), r.data()};
            const int blocos = 2000;
            double ns = 0.0;
            for (int b = 0; b < blocos; ++b)
            {
                if (caso == 2 && b % 5 == 0) // 5 × 512 > 2400: sempre há uma troca em curso
                    e.setModo(b % 10 == 0 ? tinta::ModoEscrita::Entalhe : tinta::ModoEscrita::Substituicao);
                std::fill(l.begin(), l.end(), 0.1f);
                std::fill(r.begin(), r.end(), 0.1f);
                const auto t0 = std::chrono::steady_clock::now();
                e.process(io, 2, 512);
                ns += std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
            }
            ns /= blocos * 512.0;
            const char* nomes[3] = {"Substituição", "Positivo (VÉU)", "troca E ↔ S"};
            WARN("[medido] Escrita R = " << R << ", 2 canais, " << nomes[caso] << ": " << ns << " ns/amostra ("
                                         << 100.0 * ns * 48000.0 / 1e9 << " % de um núcleo a 48 kHz)");
        }
    }
}
