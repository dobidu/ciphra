// Plano 06-05 (AC-1/AC-3): o projeto de teste do AC-Q7 que o Carlos monta nos hosts reais
// (docs/beta/ROTEIRO-06-05.md), rodado aqui contra um host simulado com loop de 1 compasso.
//
// Serve a duas coisas:
//   1. prova que o patch do roteiro dá, no plugin inteiro, o resultado que o AC-Q7 pede: toda volta igual ao
//      modelo (forma fechada + reconstrução no salto, SPEC §3.5), sem golpe duplicado, preso ou em rajada;
//   2. com CIPHRA_WAV_AC_Q7=<pasta> no ambiente, grava o áudio de 8 voltas a 48 e a 44,1 kHz
//      (referencia_loop_<fs>.wav): é a referência que tools/hosts/analisar_loop.py compara com a gravação do host,
//      na mesma taxa (o GarageBand pode não oferecer 48 kHz [pendente: confirmar no Mac]).
#include "Parametros.h"
#include "CIPHRAProcessor.h"
#include "Wav.h"
#include "plugin_teste.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double BPM = 120.0;
constexpr double LOOP_PPQ = 4.0;                      // 1 compasso 4/4
constexpr double VOLTA_S = 2.0;                       // 4 PPQ a 120 BPM
constexpr double L_S = 4.0;                           // queda.duracao = 2 compassos (sync)
constexpr double E = 0.95;                            // queda.restituicao do roteiro
constexpr int VOLTAS = 8;

// Patch do roteiro (ROTEIRO-06-05, "Projeto de teste do AC-Q7"). Valores reais, como o host os mostra.
void aplicarPatchRoteiro(CIPHRAProcessor& p)
{
    teste::definir(p, plugin::id::quedaGatilho, 1.0f);     // Transporte
    teste::definir(p, plugin::id::quedaPadrao, 1.0f);      // só o passo 1: um rolo por compasso
    teste::definir(p, plugin::id::quedaSync, 1.0f);
    teste::definir(p, plugin::id::quedaDuracao, 5.0f / 6.0f); // passo 5 = 2 compassos (Parametros.h)
    teste::definir(p, plugin::id::quedaRestituicao, static_cast<float>(E));
    teste::definir(p, plugin::id::golpeVarCents, 0.0f);    // golpes iguais a menos do ganho
    teste::definir(p, plugin::id::golpeVarInicioMs, 0.0f); // sem atraso aleatório (ADR-016)
    teste::definir(p, plugin::id::golpeLpVel, 0.0f);
    teste::definir(p, plugin::id::tintaModo, 0.0f);        // Desligada: só os golpes
}

// Golpes esperados numa volta. Molde Plana pela forma fechada t_k = L (1 − e^k), truncado no primeiro intervalo
// abaixo do piso (SPEC §3.1; reference/queda_ref.py molde_plano). No salto de loop o Agendador descarta os golpes
// futuros e reconstrói os rolos a partir do PPQ atual (SPEC §3.5 item 3): os rolos ativos em PPQ x ∈ [0, 4) são o
// do compasso 0 (golpes com t < 1 compasso) e, porque L = 2 compassos, o do compasso anterior na linha do tempo
// (golpes com 1 ≤ t < 2 compassos, deslocados de −1 compasso). Cada volta é a união dos dois, igual em todas.
std::vector<std::int64_t> esperadosNaVolta(double FS)
{
    const auto VOLTA = static_cast<std::int64_t>(std::llround(VOLTA_S * FS));
    constexpr double DT_MIN_S = 0.003; // queda.dt_min padrão (PARAMS)
    std::vector<std::int64_t> v;
    for (int k = 0; k < 256; ++k)
    {
        const auto s = static_cast<std::int64_t>(std::llround(L_S * (1.0 - std::pow(E, k)) * FS));
        if (s < VOLTA)
            v.push_back(s);
        else if (s < 2 * VOLTA)
            v.push_back(s - VOLTA);
        if (L_S * (1.0 - E) * std::pow(E, k) < DT_MIN_S)
            break;
    }
    std::sort(v.begin(), v.end());
    return v;
}

// Host com loop de 1 compasso que parte o bloco no ponto de loop (como os hosts fazem com o loop ligado).
struct PlayheadLoop final : juce::AudioPlayHead
{
    double FS = 48000.0;
    std::int64_t VOLTA = 96000;
    std::int64_t amostra = 0; // posição linear (sem loop) do início do bloco
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo pi;
        const std::int64_t naVolta = amostra % VOLTA;
        pi.setBpm(BPM);
        pi.setTimeSignature(juce::AudioPlayHead::TimeSignature{4, 4});
        pi.setPpqPosition(static_cast<double>(naVolta) * BPM / (60.0 * FS));
        pi.setTimeInSamples(naVolta);
        pi.setLoopPoints(juce::AudioPlayHead::LoopPoints{0.0, LOOP_PPQ});
        pi.setIsLooping(true);
        pi.setIsPlaying(true);
        return pi;
    }
};
} // namespace

TEST_CASE("06-05 AC-3: projeto de teste do AC-Q7 em host simulado com loop (patch do roteiro)", "[plugin][hosts]")
{
    teste::iniciarJuce();
    const double FS = GENERATE(48000.0, 44100.0);
    const int bloco = GENERATE(512, 441, 0); // 0 = tamanhos variáveis
    const auto VOLTA = static_cast<std::int64_t>(std::llround(VOLTA_S * FS));
    auto p = std::make_unique<CIPHRAProcessor>();
    aplicarPatchRoteiro(*p);
    p->setPlayConfigDetails(0, 2, FS, 4096);
    p->prepareToPlay(FS, 4096);
    REQUIRE(teste::esperarFundicao(*p, 3));

    PlayheadLoop ph;
    ph.FS = FS;
    ph.VOLTA = VOLTA;
    p->setPlayHead(&ph);
    juce::AudioBuffer<float> buf(2, 4096);
    juce::MidiBuffer midi;
    juce::Random rng(606);
    std::vector<float> mono;
    mono.reserve(static_cast<std::size_t>(VOLTAS * VOLTA));
    std::vector<std::vector<std::int64_t>> voltas(VOLTAS);
    for (std::int64_t s0 = 0; s0 < VOLTAS * VOLTA;)
    {
        int n = bloco > 0 ? bloco : 1 + rng.nextInt(1024);
        const std::int64_t fimVolta = (s0 / VOLTA + 1) * VOLTA;
        n = static_cast<int>(std::min<std::int64_t>(n, fimVolta - s0)); // parte no ponto de loop
        ph.amostra = s0;
        buf.setSize(2, n, false, false, true);
        midi.clear();
        midi.ensureSize(2048);
        p->processBlock(buf, midi);
        for (const auto meta : midi)
            if ((meta.data[0] & 0xF0) == 0x90 && meta.data[2] > 0)
            {
                const std::int64_t s = s0 + meta.samplePosition;
                voltas[static_cast<std::size_t>(s / VOLTA)].push_back(s % VOLTA);
            }
        for (int i = 0; i < n; ++i)
            mono.push_back(0.5f * (buf.getSample(0, i) + buf.getSample(1, i)));
        s0 += n;
    }
    p->setPlayHead(nullptr);

    const auto esperados = esperadosNaVolta(FS);
    REQUIRE(esperados.size() == 83); // e = 0,95, L = 4 s: 83 golpes no molde, 14 do rolo do compasso e 69 do anterior
    for (int k = 0; k < VOLTAS; ++k)
    {
        INFO("fs " << FS << ", bloco " << bloco << ", volta " << k);
        auto v = voltas[static_cast<std::size_t>(k)];
        std::sort(v.begin(), v.end());
        REQUIRE(v.size() == esperados.size());
        for (std::size_t i = 0; i < v.size(); ++i)
            REQUIRE(std::llabs(v[i] - esperados[i]) <= 1);
    }

    if (const char* pasta = std::getenv("CIPHRA_WAV_AC_Q7"); pasta != nullptr && bloco == 512)
        REQUIRE(render::gravarWavFloat(std::string(pasta) + "/referencia_loop_" + std::to_string(static_cast<int>(FS)) +
                                           ".wav",
                                       mono, static_cast<int>(FS)));
}
