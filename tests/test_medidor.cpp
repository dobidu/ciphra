// Medidor ao vivo — plano 05-05, AC-3 (FIFO, descarte, liga/desliga) e AC-4 (sem bloquear o produtor; TSan).
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "tinta_teste.h"

#include "Fundicao.h"
#include "Medidor.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <thread>
#include <vector>

using namespace ciphra;
using namespace std::chrono_literals;
using Relogio = std::chrono::steady_clock;

namespace
{
constexpr double kFs = 48000.0;

struct Bancada
{
    std::unique_ptr<comum::TriploBuffer<tinta::ImageTable>> imagens = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    std::unique_ptr<tinta::ImageTable> tabela = teste::tabelaRosto();
    std::unique_ptr<medidor::Medidor> m = std::make_unique<medidor::Medidor>();
    std::vector<float> portador = teste::lerF32("tinta_portador_0a32s.f32");
    std::vector<float> saida = teste::lerF32("tinta_substituicao_rosto64_c2_B4_0a16s.f32");

    explicit Bancada(bool iniciar = true)
    {
        auto vazio = std::make_unique<tinta::ImageTable>();
        imagens->prepare(*vazio);
        imagens->escrita() = *tabela;
        imagens->publicar();
        m->prepare(kFs, 512);
        if (iniciar)
            m->iniciar(imagens.get(), 2ms);
    }

    // Toca [a, b) da Substituição de 16 s em blocos de 512, com o relógio p(n) = n·c/fs, c = 2. `ritmo`: espera a
    // FIFO baixar de metade (o teste corre muito mais rápido que o tempo real).
    void tocar(std::size_t a, std::size_t b, bool ritmo = true)
    {
        for (std::size_t i = a; i < b; i += 512)
        {
            const int n = static_cast<int>(std::min<std::size_t>(512, b - i));
            m->empurrar(portador.data() + i, saida.data() + i, n, static_cast<double>(i) * 2.0 / kFs, 2.0 / kFs, false, 16384);
            while (ritmo && m->pendentes() > medidor::Medidor::FIFO_N / 2)
                std::this_thread::sleep_for(1ms);
        }
    }

    bool esperarCalculos(std::uint64_t k, std::chrono::milliseconds prazo = 20000ms) const
    {
        const auto fim = Relogio::now() + prazo;
        while (Relogio::now() < fim)
        {
            if (m->calculos() >= k)
                return true;
            std::this_thread::sleep_for(2ms);
        }
        return false;
    }
};
} // namespace

TEST_CASE("Medidor: desligado não calcula nem copia; só conta as amostras", "[medidor]")
{
    Bancada b;
    REQUIRE_FALSE(b.m->ligado());
    b.tocar(0, 10 * 48000);
    std::this_thread::sleep_for(50ms);
    CHECK(b.m->calculos() == 0);
    CHECK(b.m->pendentes() == 0);
    CHECK(b.m->amostrasProduzidas() == 10 * 48000);
    CHECK_FALSE(b.m->numeros().valido);
}

TEST_CASE("05-05 AC-3: Medidor ligado publica a janela de 8 s igual ao cálculo offline da mesma janela", "[medidor]")
{
    Bancada b;
    b.m->ligar(true);
    const std::size_t total = 12 * 48000;
    b.tocar(0, total);
    // Espera drenar tudo e a thread ficar quieta; o offline usa o fim publicado (o último cálculo só sai com 0,5 s
    // novos de áudio, então a janela final pode terminar antes do total).
    REQUIRE(b.esperarCalculos(1));
    auto ultimo = b.m->calculos();
    auto desde = Relogio::now();
    const auto prazo = Relogio::now() + 60000ms;
    while (Relogio::now() < prazo)
    {
        std::this_thread::sleep_for(10ms);
        const auto c = b.m->calculos();
        if (c != ultimo || b.m->pendentes() > 0)
        {
            ultimo = c;
            desde = Relogio::now();
        }
        else if (Relogio::now() - desde >= 1500ms)
            break;
    }
    const auto n = b.m->numeros();
    REQUIRE(n.valido);
    REQUIRE(n.rhoValido);
    REQUIRE(n.margemValida);
    REQUIRE(n.fimJanela >= 8 * 48000);
    REQUIRE(n.fimJanela <= static_cast<std::int64_t>(total));
    CHECK(static_cast<std::int64_t>(total) - n.fimJanela < 24000);
    // O teste empurra muito mais rápido que o tempo real: a thread drena vários passos de 0,5 s de uma vez e calcula só
    // a janela mais nova (por projeto: nunca atrasar). Em tempo real cada passo é calculado.
    CHECK(b.m->calculos() >= 1);

    // Offline: analise:: na mesma janela [fim − 8 s, fim).
    const std::size_t a = static_cast<std::size_t>(n.fimJanela) - 8 * 48000;
    std::vector<double> pos(8 * 48000);
    for (std::size_t i = 0; i < pos.size(); ++i)
        pos[i] = static_cast<double>(a + i) * 2.0 / kFs;
    analise::Legibilidade leg;
    analise::Margem margem;
    medidor::Numeros off;
    medidor::Medidor::calcularJanela(b.portador.data() + a, b.saida.data() + a, pos.data(), pos.size(), kFs, 16384, false,
                                     b.tabela.get(), leg, &margem, off);
    WARN("[medido] Medidor: ρ₁ " << n.rho1 << " (offline " << off.rho1 << "), ρ₂ " << n.rho2 << " (" << off.rho2
                                 << "), Margem p5 " << n.margemP5Db << " dB (" << off.margemP5Db << "), fração "
                                 << n.fracaoPerturbada << " (" << off.fracaoPerturbada << "); custo do cálculo "
                                 << b.m->ultimoCustoMs() << " ms");
    // Posição: o Medidor reconstrói p0 + k·dp por amostra; offline usa n·c/fs direto (as colunas batem pelo ε da
    // Legibilidade). Mesmo código, mesma janela: só arredondamento.
    CHECK(std::fabs(n.rho1 - off.rho1) <= 1e-9);
    CHECK(std::fabs(n.rho2 - off.rho2) <= 1e-9);
    CHECK(std::fabs(n.margemP5Db - off.margemP5Db) <= 1e-9);
    CHECK(std::fabs(n.fracaoPerturbada - off.fracaoPerturbada) <= 1e-12);
    CHECK(b.m->descartados() == 0);
}

TEST_CASE("Medidor: desligar para de calcular; religar começa janela nova", "[medidor]")
{
    Bancada b;
    b.m->ligar(true);
    b.tocar(0, 9 * 48000);
    REQUIRE(b.esperarCalculos(1));
    b.m->ligar(false);
    std::this_thread::sleep_for(30ms);
    const auto k = b.m->calculos();
    b.tocar(9 * 48000, 16 * 48000);
    std::this_thread::sleep_for(50ms);
    CHECK(b.m->calculos() == k); // nada calculado desligado
    b.m->ligar(true);
    std::this_thread::sleep_for(30ms);
    CHECK_FALSE(b.m->numeros().valido); // janela nova: inválida até encher 8 s
}

TEST_CASE("Medidor: FIFO cheia descarta e conta; a lacuna reinicia a janela (base 20 C5)", "[medidor]")
{
    Bancada b(false); // thread parada de propósito: ninguém drena
    b.m->ligar(true);
    const std::size_t cap = medidor::Medidor::FIFO_N * medidor::PEDACO;
    b.tocar(0, std::min<std::size_t>(cap + 20 * 512, b.saida.size()), false);
    CHECK(b.m->descartados() > 0);
    CHECK(b.m->pendentes() == medidor::Medidor::FIFO_N);
    // A thread inicia, drena a parte guardada e reinicia na lacuna: segue sem calcular janela rasgada.
    b.m->iniciar(b.imagens.get(), 2ms);
    std::this_thread::sleep_for(100ms);
    CHECK(b.m->pendentes() == 0);
}

TEST_CASE("Medidor: empurrar não aloca nem espera, mesmo com a thread calculando (AC-4)", "[medidor][rt]")
{
    Bancada b;
    b.m->ligar(true);
    b.tocar(0, 9 * 48000); // enche a janela: a thread passa a calcular
    double piorUs = 0.0;
    std::uint64_t alocs = 0;
    {
        teste::ScopedThreadRt rt;
        const auto antes = teste::alocacoesRt();
        for (std::size_t i = 9 * 48000; i < 16 * 48000; i += 512)
        {
            const auto t0 = Relogio::now();
            b.m->empurrar(b.portador.data() + i, b.saida.data() + i, 512, static_cast<double>(i) * 2.0 / kFs, 2.0 / kFs,
                          false, 16384);
            piorUs = std::max(piorUs, std::chrono::duration<double, std::micro>(Relogio::now() - t0).count());
            if ((i / 512) % 8 == 0)
                std::this_thread::sleep_for(1ms); // deixa a thread trabalhar junto
        }
        alocs = teste::alocacoesRt() - antes;
    }
    WARN("[medido] empurrar(512): pior " << piorUs << " µs com a thread do Medidor ativa");
    CHECK(alocs == 0);
}

TEST_CASE("FUNDIÇÃO publica a mesma ImageTable no buffer do Medidor (05-05)", "[medidor][fundicao]")
{
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    auto imagens = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    auto imagensM = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    auto amostras = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    moldes->prepare(queda::Molde{});
    {
        auto ti = std::make_unique<tinta::ImageTable>();
        imagens->prepare(*ti);
        imagensM->prepare(*ti);
        auto am = std::make_unique<golpe::Amostra>();
        amostras->prepare(*am);
    }
    fundicao::Fundicao f;
    f.iniciar(moldes.get(), imagens.get(), amostras.get(), imagensM.get());
    const auto img = teste::rosto64();
    REQUIRE(f.carregarImagem(img.data(), 64, 64));
    fundicao::PedidoImagem p;
    p.chave = teste::chavePadrao();
    REQUIRE(f.pedirImagem(p));
    const auto fim = Relogio::now() + 3000ms;
    while (Relogio::now() < fim && !(imagens->temNovo() && imagensM->temNovo()))
        std::this_thread::sleep_for(2ms);
    REQUIRE(imagens->atualizar());
    REQUIRE(imagensM->atualizar());
    f.parar();
    const auto& a = imagens->leitura();
    const auto& b = imagensM->leitura();
    REQUIRE(a.linhas == 64);
    CHECK(b.linhas == a.linhas);
    CHECK(b.colunas == a.colunas);
    CHECK(std::equal(a.a.begin(), a.a.end(), b.a.begin()));
    CHECK(std::equal(a.freq.begin(), a.freq.end(), b.freq.begin()));
}
