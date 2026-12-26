// Plano 05-08 (AC-4 = AC-F3): presets de fábrica como programas do AudioProcessor (ADR-031 (3)). Por preset: CHAVE
// válida (AC-T1), 10 s de render sem NaN/Inf e com pico ≤ 0 dBFS, salvar → recarregar → saída idêntica (AC-F2), nome e
// índice. Grava a tabela de ρ₁/ρ₂ (Medidor ao vivo, janela de 8 s, imagem rosto64) em out/docs/presets.md para o USAGE.
#include "CIPHRAProcessor.h"
#include "Parametros.h"
#include "Presets.h"
#include "plugin_teste.h"
#include "rt_alloc_guard.h"

#include "tinta/Chave.h"

#include <catch2/catch_approx.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

using namespace ciphra;
namespace presets = ciphra::plugin::presets;
using namespace std::chrono_literals;

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

std::unique_ptr<CIPHRAProcessor> novo()
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    p->setRateAndBufferSizeDetails(FS, BLOCO);
    p->prepareToPlay(FS, BLOCO);
    REQUIRE(teste::esperarFundicao(*p, 3));
    return p;
}

int inteiro(CIPHRAProcessor& p, const char* id)
{
    return static_cast<int>(std::lround(p.parametros().getRawParameterValue(id)->load()));
}

// A mesma conversão da Ponte/UI (Ponte.cpp, chaveDe em Paineis.cpp).
tinta::Chave chave(CIPHRAProcessor& p)
{
    static constexpr int N1S[] = {8192, 16384, 32768};
    tinta::Chave c;
    c.n1 = N1S[std::clamp(inteiro(p, plugin::id::tintaChaveN1), 0, 2)];
    c.m = inteiro(p, plugin::id::tintaM);
    c.fLo = p.parametros().getRawParameterValue(plugin::id::tintaFLo)->load();
    c.linhas = inteiro(p, plugin::id::tintaLinhas);
    return c;
}

struct Render
{
    std::vector<float> l, r, mono;
    std::uint64_t alocacoes = 0;
};

// Toca `segundos` com uma nota (vel 127, o pior caso de nível) a cada 0,5 s. ritmo: espera o Medidor drenar.
Render tocar(CIPHRAProcessor& p, double segundos, bool ritmo = false)
{
    const auto total = static_cast<std::int64_t>(std::lround(segundos * FS));
    Render s;
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    midi.ensureSize(2048);
    for (std::int64_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(BLOCO, total - s0));
        buf.setSize(2, n, false, false, true);
        buf.clear();
        midi.clear();
        const std::int64_t prox = ((s0 + 23999) / 24000) * 24000;
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 62, 127};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            s.alocacoes += teste::alocacoesRt() - a0;
        }
        for (int i = 0; i < n; ++i)
        {
            s.l.push_back(buf.getSample(0, i));
            s.r.push_back(buf.getSample(1, i));
            s.mono.push_back(0.5f * (buf.getSample(0, i) + buf.getSample(1, i)));
        }
        while (ritmo && p.medidor().pendentes() > medidor::Medidor::FIFO_N / 2)
            std::this_thread::sleep_for(1ms);
    }
    return s;
}

// Espera o Medidor ficar quieto (como test_plugin_medidor).
medidor::Numeros esperarMedidor(CIPHRAProcessor& p)
{
    using Relogio = std::chrono::steady_clock;
    const auto prazo = Relogio::now() + 60000ms;
    auto ultimo = p.medidor().calculos();
    auto desde = Relogio::now();
    while (Relogio::now() < prazo)
    {
        std::this_thread::sleep_for(10ms);
        const auto c = p.medidor().calculos();
        if (c != ultimo || p.medidor().pendentes() > 0)
        {
            ultimo = c;
            desde = Relogio::now();
        }
        else if (c > 0 && Relogio::now() - desde >= 1500ms)
            break;
    }
    return p.numerosMedidor();
}

juce::String dec(double v, int casas)
{
    return juce::String(v, casas).replaceCharacter('.', ',');
}
} // namespace

TEST_CASE("05-08 AC-4: programas do processor (nome, índice, aplicar)", "[plugin][presets]")
{
    auto p = novo();
    REQUIRE(p->getNumPrograms() == 7);
    CHECK(p->getCurrentProgram() == 0);
    const char* nomes[] = {"Padrão", "Positivo legível", "Entalhe", "Véu baixo", "Pincel", "Caos na mesa", "Rolo invertido"};
    for (int i = 0; i < 7; ++i)
        CHECK(p->getProgramName(i) == juce::String::fromUTF8(nomes[i]));
    p->setCurrentProgram(2);
    CHECK(p->getCurrentProgram() == 2);
    CHECK(inteiro(*p, plugin::id::tintaModo) == 2);
    // Mudar um parâmetro depois não troca o programa.
    teste::definir(*p, plugin::id::tintaVeu, -30.0f);
    CHECK(p->getCurrentProgram() == 2);
    // Outro preset leva os parâmetros fora da lista de volta ao padrão, mas não o bypass.
    teste::definir(*p, plugin::id::saidaBypass, 1.0f);
    p->setCurrentProgram(4);
    CHECK(p->parametros().getRawParameterValue(plugin::id::tintaVeu)->load() ==
          Catch::Approx(p->parametros().getParameter(plugin::id::tintaVeu)->convertFrom0to1(
              p->parametros().getParameter(plugin::id::tintaVeu)->getDefaultValue())));
    CHECK(inteiro(*p, plugin::id::saidaBypass) == 1);
    teste::definir(*p, plugin::id::saidaBypass, 0.0f);
    // Fora da faixa: ignora.
    p->setCurrentProgram(99);
    CHECK(p->getCurrentProgram() == 4);
    // O índice volta com o estado.
    juce::MemoryBlock blob;
    p->getStateInformation(blob);
    auto q = novo();
    q->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    CHECK(q->getCurrentProgram() == 4);
}

TEST_CASE("05-08 AC-4 (AC-F3): cada preset tem CHAVE válida, 10 s sem NaN/Inf, pico ≤ 0 dBFS, estado bit a bit e ρ",
          "[plugin][presets]")
{
    juce::String tabela = juce::String::fromUTF8(
        "| Preset | Pico (dBFS) | ρ₁ | ρ₂ |\n|---|---|---|---|\n");
    for (int i = 0; i < presets::quantos(); ++i)
    {
        INFO("preset " << i << " " << presets::nome(i));
        auto p = novo();
        p->setCurrentProgram(i);
        // A Ponte leva tinta.linhas etc. à FUNDIÇÃO no audio thread: 0,2 s de silêncio e espera (o mesmo em a e b).
        const auto assentar = [](CIPHRAProcessor& q) {
            juce::AudioBuffer<float> z(2, BLOCO);
            juce::MidiBuffer m;
            for (int k = 0; k < 19; ++k)
            {
                z.clear();
                q.processBlock(z, m);
            }
            REQUIRE(teste::esperarFundicao(q, 3));
        };
        assentar(*p);
        CHECK(tinta::validar(chave(*p), FS) == tinta::ErroChave::Ok);
        p->ligarMedidor(true);
        const auto s = tocar(*p, 10.0, true);
        CHECK(s.alocacoes == 0);
        float pico = 0.0f;
        bool finito = true;
        for (std::size_t k = 0; k < s.l.size(); ++k)
        {
            finito = finito && std::isfinite(s.l[k]) && std::isfinite(s.r[k]);
            pico = std::max({pico, std::abs(s.l[k]), std::abs(s.r[k])});
        }
        CHECK(finito);
        const double picoDb = 20.0 * std::log10(std::max(pico, 1e-9f));
        CHECK(picoDb <= 0.0);
        const auto n = esperarMedidor(*p);
        p->ligarMedidor(false);
        // AC-F2: dois processors do mesmo blob tocam igual.
        juce::MemoryBlock blob;
        p->getStateInformation(blob);
        auto a = novo();
        auto b = novo();
        a->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
        b->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
        assentar(*a);
        assentar(*b);
        CHECK(a->getCurrentProgram() == i);
        const auto ra = tocar(*a, 10.0), rb = tocar(*b, 10.0);
        CHECK(ra.l == rb.l);
        CHECK(ra.r == rb.r);
        CHECK(ra.l == s.l); // e igual ao render do preset aplicado direto
        const bool tinta = inteiro(*p, plugin::id::tintaModo) != 0;
        tabela += "| " + presets::nome(i) + " | " + dec(picoDb, 1) + " | " +
                  (n.rhoValido && tinta ? dec(n.rho1, 2) : juce::String::fromUTF8("—")) + " | " +
                  (n.rhoValido && tinta ? dec(n.rho2, 2) : juce::String::fromUTF8("—")) + " |\n";
        WARN("[medido] " << presets::nome(i) << ": pico " << picoDb << " dBFS, ρ₁ " << n.rho1 << ", ρ₂ " << n.rho2
                         << (n.rhoValido ? "" : " (ρ inválido)"));
    }
    const auto saida = juce::File(juce::String(CIPHRA_DOCS_DIR)).getParentDirectory().getChildFile("out/docs/presets.md");
    REQUIRE(saida.getParentDirectory().createDirectory());
    REQUIRE(saida.replaceWithText(tabela));
}
