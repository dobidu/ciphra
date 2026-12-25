// AC-3 do plano 05-05 (= AC-L3): medidor ao vivo no plugin contra o cálculo offline da mesma janela.
// Portador Sidechain = o portador de referência (tinta_portador_0a32s.f32) nos dois canais; Substituição e imagem
// padrão; relógio interno (sem playhead), p(n) = n·c/fs com c = 2.
#include "rt_alloc_guard.h"

#include "CIPHRAProcessor.h"
#include "Parametros.h"
#include "Render.h"
#include "plugin_teste.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <memory>
#include <thread>
#include <vector>

using namespace ciphra;
using namespace std::chrono_literals;
using Relogio = std::chrono::steady_clock;

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

std::vector<float> lerF32(const char* nome)
{
    std::ifstream f(std::string(CIPHRA_GOLDEN_DIR) + "/" + nome, std::ios::binary | std::ios::ate);
    REQUIRE(f.good());
    std::vector<float> v(static_cast<std::size_t>(f.tellg()) / sizeof(float));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(float)));
    return v;
}

std::unique_ptr<CIPHRAProcessor> novo()
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    teste::definir(*p, plugin::id::tintaPortador, static_cast<float>(CIPHRAProcessor::PORTADOR_SIDECHAIN));
    auto layout = p->getBusesLayout();
    layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
    REQUIRE(p->setBusesLayout(layout));
    p->setRateAndBufferSizeDetails(FS, BLOCO);
    p->prepareToPlay(FS, BLOCO);
    REQUIRE(teste::esperarFundicao(*p, 3));
    return p;
}

struct Gravacao
{
    std::vector<float> saida; // média dos canais
    double piorBlocoUs = 0.0, mediaBlocoUs = 0.0;
    std::uint64_t alocacoes = 0;
};

// Toca [0, total) do portador como sidechain. ritmo: espera a FIFO do Medidor baixar de metade (o teste roda mais
// rápido que o tempo real; o Medidor só existe para tempo real).
Gravacao tocar(CIPHRAProcessor& p, const std::vector<float>& x, std::size_t total, bool ritmo)
{
    Gravacao g;
    g.saida.reserve(total);
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    midi.ensureSize(2048);
    double soma = 0.0;
    int blocos = 0;
    for (std::size_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        const int n = static_cast<int>(std::min<std::size_t>(BLOCO, total - s0));
        buf.setSize(2, n, false, false, true);
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(x.data() + s0, n, buf.getWritePointer(ch));
        midi.clear();
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            const auto t0 = Relogio::now();
            p.processBlock(buf, midi);
            const double us = std::chrono::duration<double, std::micro>(Relogio::now() - t0).count();
            g.alocacoes += teste::alocacoesRt() - a0;
            g.piorBlocoUs = std::max(g.piorBlocoUs, us);
            soma += us;
            ++blocos;
        }
        for (int i = 0; i < n; ++i)
            g.saida.push_back(0.5f * (buf.getSample(0, i) + buf.getSample(1, i)));
        while (ritmo && p.medidor().pendentes() > medidor::Medidor::FIFO_N / 2)
            std::this_thread::sleep_for(1ms);
    }
    g.mediaBlocoUs = soma / std::max(blocos, 1);
    return g;
}
} // namespace

TEST_CASE("05-05 AC-3 (= AC-L3): medidor ao vivo bate com o offline da mesma janela", "[plugin][medidor]")
{
    auto p = novo();
    const auto x = lerF32("tinta_portador_0a32s.f32");
    const std::size_t total = 20 * 48000;
    REQUIRE(x.size() >= total);
    p->ligarMedidor(true); // como o editor faria (sem editor no teste)
    const auto g = tocar(*p, x, total, true);
    CHECK(g.alocacoes == 0);

    // Espera a thread drenar tudo e ficar quieta. A última janela publicada termina no último múltiplo de 0,5 s de
    // áudio que a thread viu (ou antes, se juntou passos): o offline usa o fim publicado.
    const auto prazo = Relogio::now() + 60000ms;
    auto ultimo = p->medidor().calculos();
    auto desde = Relogio::now();
    while (Relogio::now() < prazo)
    {
        std::this_thread::sleep_for(10ms);
        const auto c = p->medidor().calculos();
        if (c != ultimo || p->medidor().pendentes() > 0)
        {
            ultimo = c;
            desde = Relogio::now();
        }
        else if (c > 0 && Relogio::now() - desde >= 1500ms)
            break;
    }
    const auto n = p->numerosMedidor();
    REQUIRE(n.valido);
    REQUIRE(n.rhoValido);
    REQUIRE(n.margemValida);
    REQUIRE(n.fimJanela >= 8 * 48000);
    REQUIRE(n.fimJanela <= static_cast<std::int64_t>(total));
    CHECK(static_cast<std::int64_t>(total) - n.fimJanela < 24000); // menos de 0,5 s ficou sem cálculo
    CHECK(p->medidor().descartados() == 0);

    // Offline: analise:: na janela [fim − 8 s, fim) da saída gravada, referência = o portador (sidechain), com a
    // ImageTable que a FUNDIÇÃO publica do padrão (render::tabelaRosto, como test_plugin_portador).
    const std::size_t a = static_cast<std::size_t>(n.fimJanela) - 8 * 48000;
    std::vector<double> pos(8 * 48000);
    for (std::size_t i = 0; i < pos.size(); ++i)
        pos[i] = static_cast<double>(a + i) * 2.0 / FS;
    auto tabela = render::tabelaRosto(lerF32("rosto64.f32"));
    analise::Legibilidade leg;
    analise::Margem margem;
    medidor::Numeros off;
    medidor::Medidor::calcularJanela(x.data() + a, g.saida.data() + a, pos.data(), pos.size(), FS, 16384, false,
                                     tabela.get(), leg, &margem, off);
    WARN("[medido] plugin, janela que termina em " << n.fimJanela << ": ρ₁ " << n.rho1 << " (offline " << off.rho1 << "), ρ₂ " << n.rho2 << " ("
                                                  << off.rho2 << "), Margem p5 " << n.margemP5Db << " dB ("
                                                  << off.margemP5Db << "), fração " << n.fracaoPerturbada << " ("
                                                  << off.fracaoPerturbada << "); cálculo " << p->medidor().ultimoCustoMs()
                                                  << " ms; processBlock média " << g.mediaBlocoUs << " µs");
    CHECK(std::fabs(n.rho1 - off.rho1) <= 0.02);
    CHECK(std::fabs(n.rho2 - off.rho2) <= 0.02);
    CHECK(std::fabs(n.margemP5Db - off.margemP5Db) <= 1.0);
    CHECK(std::fabs(n.fracaoPerturbada - off.fracaoPerturbada) <= 0.02);
    // Sanidade: a Substituição padrão é legível com a CHAVE e oculta no comum (AC-T4: 0,81 / 0,37 na imagem inteira).
    CHECK(n.rho1 >= 0.7);
    CHECK(n.rho2 <= 0.5);
}

TEST_CASE("05-05 AC-3: medidor desligado não calcula nem recebe nada; ligar e desligar pelo editor", "[plugin][medidor]")
{
    auto p = novo();
    const auto x = lerF32("tinta_portador_0a32s.f32");
    REQUIRE_FALSE(p->medidor().ligado());
    const auto gOff = tocar(*p, x, 10 * 48000, false);
    std::this_thread::sleep_for(30ms);
    CHECK(p->medidor().calculos() == 0);
    CHECK(p->medidor().pendentes() == 0);
    CHECK(p->medidor().amostrasProduzidas() == 10 * 48000);
    CHECK(gOff.alocacoes == 0);

    p->ligarMedidor(true);
    const auto gOn = tocar(*p, x, 10 * 48000, true);
    WARN("[medido] processBlock(512) médio: desligado " << gOff.mediaBlocoUs << " µs, ligado " << gOn.mediaBlocoUs
                                                       << " µs (pior " << gOff.piorBlocoUs << " / " << gOn.piorBlocoUs << ")");
    p->ligarMedidor(false);
    CHECK_FALSE(p->medidor().ligado());

    // Editor: liga enquanto existe; dois editores, desliga só com o último (contagem).
    {
        std::unique_ptr<juce::AudioProcessorEditor> e1(p->createEditor());
        CHECK(p->medidor().ligado());
        {
            std::unique_ptr<juce::AudioProcessorEditor> e2(p->createEditor());
            CHECK(p->medidor().ligado());
        }
        CHECK(p->medidor().ligado());
    }
    CHECK_FALSE(p->medidor().ligado());
}

TEST_CASE("05-05 AC-3: FIFO do medidor cheia descarta e conta, sem afetar o áudio (base 20 C5)", "[plugin][medidor]")
{
    auto p = novo();
    const auto x = lerF32("tinta_portador_0a32s.f32");
    const std::size_t total = 8 * 48000;
    const auto ref = tocar(*p, x, total, false); // medidor desligado: a saída de referência
    auto q = novo();
    q->medidorParaTeste().parar(); // ninguém drena (de propósito)
    q->ligarMedidor(true);
    const auto g = tocar(*q, x, total, false);
    CHECK(q->medidor().descartados() > 0);
    CHECK(q->medidor().pendentes() == medidor::Medidor::FIFO_N);
    CHECK(g.alocacoes == 0);
    // A saída não muda com o Medidor (bit a bit): o processBlock só copia.
    CHECK(g.saida == ref.saida);
}
