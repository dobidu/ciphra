// Contratos de process (plano 06-01, AC-3; ACCEPTANCE AC-RT2; base 20 B3–B6; base 17 §3).
//
// Um só arquivo para os dois processors: entra no ciphra_tests_plugin (CIPHRA) e no ciphra_tests_q (CIPHRA-Q, com
// CIPHRA_CONTRATOS_Q), porque dois alvos JUCE não cabem no mesmo binário (plano 05-04). A guarda de alocação é
// definida pelo test_plugin_process.cpp / test_plugin_q.cpp de cada executável.
//
// O que o 05-01 já cobria no CIPHRA a 48 kHz (test_plugin_process.cpp, AC-3) não é repetido; aqui entra o que faltava:
// o CIPHRA-Q, 44,1 e 96 kHz, sidechain fora do contrato e in-place.
#include "rt_alloc_guard.h"

#include "Parametros.h"
#include "plugin_teste.h"

#include <catch2/catch_approx.hpp>

#ifdef CIPHRA_CONTRATOS_Q
#include "CIPHRAQProcessor.h"
#include "golpe/Amostra.h"
using Proc = CIPHRAQProcessor;
#define CONTRATOS_TAG "[q][contratos]"
#else
#include "CIPHRAProcessor.h"
using Proc = CIPHRAProcessor;
#define CONTRATOS_TAG "[plugin][contratos]"
#endif

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

using namespace ciphra;

namespace
{
#ifdef CIPHRA_CONTRATOS_Q
constexpr bool TEM_AUDIO = false;
constexpr std::uint64_t PUBLICACOES = 2; // Molde e ImageTable (MESA); sem Amostra (RT-26)
#else
constexpr bool TEM_AUDIO = true;
constexpr std::uint64_t PUBLICACOES = 3; // Molde, ImageTable, Amostra
#endif

struct Evento
{
    std::int64_t pos;
    std::vector<juce::uint8> bytes;
    bool operator==(const Evento&) const = default;
};

struct Saida
{
    std::vector<float> l, r;
    std::vector<Evento> midi;
    std::uint64_t alocacoes = 0;
};

// Prepara como um host: layout (sidechain opcional, só no CIPHRA), fs e maxBlock; espera a FUNDIÇÃO publicar.
std::unique_ptr<Proc> novo(double fs, int maxBlock, juce::AudioChannelSet sidechain = juce::AudioChannelSet::disabled(),
                           const std::function<void(Proc&)>& config = {})
{
    teste::iniciarJuce();
    auto p = std::make_unique<Proc>();
    if constexpr (TEM_AUDIO)
    {
        auto layout = p->getBusesLayout();
        layout.inputBuses.getReference(0) = sidechain;
        REQUIRE(p->setBusesLayout(layout));
    }
    else
        (void)sidechain;
    if (config)
        config(*p);
    p->setRateAndBufferSizeDetails(fs, maxBlock);
    p->prepareToPlay(fs, maxBlock);
    REQUIRE(teste::esperarFundicao(*p, PUBLICACOES));
    return p;
}

// Toca `segundos` com uma nota (60, 100) por segundo; `tamanho(i)` dá o tamanho do i-ésimo bloco. Conta as
// alocações feitas dentro de processBlock (thread marcada RT).
Saida tocar(Proc& p, double fs, double segundos, const std::function<int(int)>& tamanho)
{
    const auto total = static_cast<std::int64_t>(std::lround(segundos * fs));
    const auto periodo = static_cast<std::int64_t>(std::lround(fs));
    const int canais = TEM_AUDIO ? 2 : 0;
    Saida s;
    s.l.reserve(static_cast<std::size_t>(total));
    s.r.reserve(static_cast<std::size_t>(total));
    juce::AudioBuffer<float> buf(std::max(canais, 1), 4096);
    juce::MidiBuffer midi;
    int i = 0;
    for (std::int64_t s0 = 0; s0 < total; ++i)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(tamanho(i), total - s0));
        buf.setSize(canais, n, false, false, true);
        buf.clear();
        midi.clear();
        midi.ensureSize(2048); // como os wrappers VST3/AU (FONTES S2)
        const std::int64_t prox = (s0 + periodo - 1) / periodo * periodo;
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            s.alocacoes += teste::alocacoesRt() - a0;
        }
        for (const auto meta : midi)
            s.midi.push_back({s0 + meta.samplePosition, {meta.data, meta.data + meta.numBytes}});
        if constexpr (TEM_AUDIO)
        {
            s.l.insert(s.l.end(), buf.getReadPointer(0), buf.getReadPointer(0) + n);
            s.r.insert(s.r.end(), buf.getReadPointer(1), buf.getReadPointer(1) + n);
        }
        s0 += n;
    }
    return s;
}

double erroRelMax(const std::vector<float>& a, const std::vector<float>& b)
{
    REQUIRE(a.size() == b.size());
    double pico = 0.0, err = 0.0;
    for (std::size_t k = 0; k < a.size(); ++k)
    {
        pico = std::max(pico, std::abs(static_cast<double>(b[k])));
        err = std::max(err, std::abs(static_cast<double>(a[k]) - b[k]));
    }
    return pico > 0.0 ? err / pico : err;
}

constexpr double TAXAS[] = {44100.0, 48000.0, 96000.0};
} // namespace

TEST_CASE("AC-RT2 (06-01): 0 amostras e buffer sem canais em 44,1/48/96 kHz, sem alocar e sem tocar o MIDI",
          CONTRATOS_TAG)
{
    for (double fs : TAXAS)
    {
        INFO("fs " << fs);
        auto p = novo(fs, 512);
        juce::MidiBuffer midi;
        midi.ensureSize(2048);
        const juce::uint8 cc[3] = {0xB0, 7, 99};
        midi.addEvent(cc, 3, 0);
        const auto antes = midi.data;
        std::uint64_t aloc = 0;
        auto chamar = [&](juce::AudioBuffer<float>& b) {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p->processBlock(b, midi);
            aloc += teste::alocacoesRt() - a0;
        };
        juce::AudioBuffer<float> vazio(2, 0); // base 20 B3
        chamar(vazio);
        CHECK(midi.data == antes); // n = 0: nada a emitir, o MIDI de entrada segue intacto
        if constexpr (TEM_AUDIO)
        {
            juce::AudioBuffer<float> semCanais(0, 64); // base 20 B4
            chamar(semCanais);
            CHECK(midi.data == antes);
        }
        if (teste::guardaAtiva)
            CHECK(aloc == 0);
        p->releaseResources();
    }
}

TEST_CASE("AC-RT2 (06-01): blocos aleatórios de 1 a 512 = bloco fixo de 512 em 44,1/48/96 kHz, sem alocar",
          CONTRATOS_TAG)
{
    for (double fs : TAXAS)
    {
        INFO("fs " << fs);
        auto a = novo(fs, 512);
        const auto fixo = tocar(*a, fs, 3.0, [](int) { return 512; });
        a->releaseResources();
        auto b = novo(fs, 512);
        juce::Random rng(0x06015EED); // semente fixa (CLAUDE.md, determinismo)
        const auto var = tocar(*b, fs, 3.0, [&rng](int) { return 1 + rng.nextInt(512); });
        b->releaseResources();

        CHECK(var.midi == fixo.midi);
        int ons = 0;
        for (const auto& e : fixo.midi)
            ons += (e.bytes[0] & 0xF0) == 0x90 && e.bytes[2] != 100; // golpes (a nota de entrada tem velocity 100)
        CHECK(ons > 0);
        if constexpr (TEM_AUDIO)
        {
            CHECK(erroRelMax(var.l, fixo.l) <= 1e-6); // renormalização dos fasores por bloco (02-01)
            CHECK(erroRelMax(var.r, fixo.r) <= 1e-6);
            CHECK(*std::max_element(fixo.l.begin(), fixo.l.end()) > 0.0f);
        }
        if (teste::guardaAtiva)
        {
            CHECK(fixo.alocacoes == 0);
            CHECK(var.alocacoes == 0);
        }
    }
}

#ifndef CIPHRA_CONTRATOS_Q

namespace
{
bool finitos(const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int k = 0; k < b.getNumSamples(); ++k)
            if (!std::isfinite(b.getSample(ch, k)))
                return false;
    return true;
}

} // namespace

TEST_CASE("AC-RT2 (06-01): in-place sobre memória do host = buffer próprio, bit a bit, com sidechain", CONTRATOS_TAG)
{
    // No JUCE o AudioBuffer do processBlock é entrada e saída ao mesmo tempo (o sidechain chega nos mesmos canais
    // da saída). "Out-of-place" no nível do wrapper vira a cópia da entrada para um buffer próprio do JUCE
    // (juce_VST3Common.h, ClientRemappedBuffer); "in-place" é o host entregar a própria memória. Os dois têm de dar
    // o mesmo resultado, bit a bit: o adaptador copia o sidechain antes de escrever (CIPHRAProcessor.cpp, ADR-024).
    const double fs = 48000.0;
    const int N = 256, BLOCOS = 400;
    auto config = [](Proc& p) {
        teste::definir(p, plugin::id::tintaPortador, static_cast<float>(CIPHRAProcessor::PORTADOR_AMBOS));
    };
    auto proprio = novo(fs, N, juce::AudioChannelSet::stereo(), config);
    auto host = novo(fs, N, juce::AudioChannelSet::stereo(), config);
    std::vector<float> memL(N), memR(N);
    float* canais[2] = {memL.data(), memR.data()};
    juce::AudioBuffer<float> bufProprio(2, N);
    juce::MidiBuffer m1, m2;
    bool igual = true;
    std::uint64_t aloc = 0;
    double fase = 0.0;
    for (int b = 0; b < BLOCOS; ++b)
    {
        for (int k = 0; k < N; ++k, fase += 2.0 * juce::MathConstants<double>::pi * 220.0 / fs)
        {
            memL[static_cast<std::size_t>(k)] = 0.3f * static_cast<float>(std::sin(fase));
            memR[static_cast<std::size_t>(k)] = 0.2f * static_cast<float>(std::cos(fase * 1.5));
        }
        bufProprio.copyFrom(0, 0, memL.data(), N);
        bufProprio.copyFrom(1, 0, memR.data(), N);
        juce::AudioBuffer<float> bufHost(canais, 2, N); // refere à memória do host: sem cópia
        for (auto* m : {&m1, &m2})
        {
            m->clear();
            m->ensureSize(2048);
            if (b % 50 == 0)
            {
                const juce::uint8 on[3] = {0x90, 60, 100};
                m->addEvent(on, 3, 5);
            }
        }
        proprio->processBlock(bufProprio, m1);
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            host->processBlock(bufHost, m2);
            aloc += teste::alocacoesRt() - a0;
        }
        for (int ch = 0; ch < 2; ++ch)
            igual = igual && std::equal(bufProprio.getReadPointer(ch), bufProprio.getReadPointer(ch) + N, canais[ch]);
        igual = igual && m1.data == m2.data;
    }
    CHECK(igual);
    if (teste::guardaAtiva)
        CHECK(aloc == 0);
    proprio->releaseResources();
    host->releaseResources();
}

TEST_CASE("AC-RT2 (06-01): sidechain fora do contrato (menos canais que o layout, desligado com canais a mais)",
          CONTRATOS_TAG)
{
    // Ponteiro nulo de canal não chega ao processBlock: o wrapper VST3 do JUCE 9.0.5 zera barramento inativo e
    // devolve buffer vazio se um ativo vier nulo (juce_VST3Common.h, validateLayouts/setUpInputChannels), e o
    // AudioBuffer recusa ponteiro nulo (juce_AudioSampleBuffer.h, allocateChannels). O equivalente alcançável no
    // adaptador é o host entregar menos canais do que o layout promete (base 20 B5): tem de seguir finito e sem
    // alocar, lendo só os canais que existem.
    const double fs = 48000.0;
    auto config = [](Proc& p) {
        teste::definir(p, plugin::id::tintaPortador, static_cast<float>(CIPHRAProcessor::PORTADOR_AMBOS));
    };
    for (auto sc : {juce::AudioChannelSet::stereo(), juce::AudioChannelSet::mono(), juce::AudioChannelSet::disabled()})
    {
        INFO("sidechain " << sc.getDescription());
        auto p = novo(fs, 512, sc, config);
        std::uint64_t aloc = 0;
        juce::MidiBuffer midi;
        for (int canais : {1, 2, 4})
            for (int b = 0; b < 40; ++b)
            {
                juce::AudioBuffer<float> buf(canais, 512);
                for (int ch = 0; ch < canais; ++ch)
                    juce::FloatVectorOperations::fill(buf.getWritePointer(ch), 0.25f, 512);
                midi.clear();
                midi.ensureSize(2048);
                if (b % 10 == 0)
                {
                    const juce::uint8 on[3] = {0x90, 60, 100};
                    midi.addEvent(on, 3, 0);
                }
                {
                    teste::ScopedThreadRt rt;
                    const auto a0 = teste::alocacoesRt();
                    p->processBlock(buf, midi);
                    aloc += teste::alocacoesRt() - a0;
                }
                REQUIRE(finitos(buf));
            }
        if (teste::guardaAtiva)
            CHECK(aloc == 0);
        p->releaseResources();
    }
}

#else // CIPHRA_CONTRATOS_Q

TEST_CASE("RT-26 (06-01): CIPHRA-Q não aloca o triplo buffer de Amostra", CONTRATOS_TAG)
{
    if (!teste::guardaAtiva)
        SKIP("sanitizer substitui operator new: contagem só no build normal");
    teste::iniciarJuce();
    // Bytes pedidos por esta thread (construtor + prepareToPlay; a thread da FUNDIÇÃO não entra). Antes do 06-01 o
    // Q alocava 3 slots de golpe::Amostra (+ o modelo), sem nunca carregar amostra.
    const auto b0 = teste::bytesNestaThread();
    auto q = std::make_unique<CIPHRAQProcessor>();
    q->setRateAndBufferSizeDetails(48000.0, 512);
    q->prepareToPlay(48000.0, 512);
    const auto bytes = teste::bytesNestaThread() - b0;
    REQUIRE(teste::esperarFundicao(*q, PUBLICACOES));
    INFO("bytes no construtor + prepare: " << bytes << "; sizeof(golpe::Amostra) = " << sizeof(golpe::Amostra));
    // Sobram ~3,3 MB legítimos [medido]: 3 slots + modelo de ImageTable e a área de trabalho que Fundicao::iniciar
    // reserva. Com o triplo buffer de Amostra seriam mais 3 slots + modelo (~11,5 MB).
    CHECK(bytes < 3 * sizeof(golpe::Amostra));
    q->releaseResources();
}

#endif

TEST_CASE("06-01 (pluginval): setStateInformation devolve o normalizado bruto de bool/choice ao valor do estado",
          CONTRATOS_TAG)
{
    // pluginval "Plugin state restoration" (nível 10): guarda o estado, põe um valor aleatório no parâmetro e restaura.
    // AudioParameterBool guarda o normalizado bruto (0,62 = true); sem plugin::alinharAoEstado, restaurar um estado
    // com true deixava getValue() = 0,62, e o controller VST3 lia 0,62.
    teste::iniciarJuce();
    Proc p;
    juce::MemoryBlock estado;
    p.getStateInformation(estado);
    auto* bypass = p.parametros().getParameter(plugin::id::saidaBypass);
    auto* sync = p.parametros().getParameter(plugin::id::quedaSync);
    REQUIRE(bypass != nullptr);
    REQUIRE(sync != nullptr);
    const float b0 = bypass->getValue(), s0 = sync->getValue();
    juce::Random rng(0x0601);
    for (int k = 0; k < 20; ++k)
    {
        sync->setValue(rng.nextFloat());
        bypass->setValue(rng.nextFloat());
        p.setStateInformation(estado.getData(), static_cast<int>(estado.getSize()));
        CHECK(sync->getValue() == Catch::Approx(s0).margin(1e-6));
        CHECK(bypass->getValue() == Catch::Approx(b0).margin(1e-6));
    }
}
