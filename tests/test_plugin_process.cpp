// AC-2 e AC-3 do plano 05-01: a cadeia do plugin reproduz o núcleo (ciphra_render), é independente do tamanho
// de bloco, respeita o orçamento de MIDI out (R3a) e os contratos de bloco, sem alocar em processBlock.
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "Parametros.h"
#include "Render.h"
#include "golpe/Niveis.h"
#include "CIPHRAProcessor.h"
#include "comum/Exato.h"
#include "plugin_teste.h"

#include <catch2/catch_approx.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <tuple>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;

std::vector<float> lerF32(const char* nome)
{
    std::ifstream f(std::string(CIPHRA_GOLDEN_DIR) + "/" + nome, std::ios::binary | std::ios::ate);
    REQUIRE(f.good());
    std::vector<float> v(static_cast<std::size_t>(f.tellg()) / sizeof(float));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(float)));
    return v;
}

using EventoMidi = std::tuple<std::int64_t, int, int, int>; // (amostra absoluta, status, nota, velocity)

struct Resultado
{
    std::vector<float> l, r;
    std::vector<EventoMidi> midi;
};

// Configura o processor como o ciphra_render: Plana e = 0,8, L = 1 s sem sync, Substituição padrão.
void configurarComoRender(CIPHRAProcessor& p)
{
    teste::definir(p, plugin::id::quedaSync, 0.0f);
    teste::definir(p, plugin::id::quedaDuracao, static_cast<float>(std::log(50.0) / std::log(200.0))); // 1000 ms
}

// Toca `segundos` com uma nota (60, 100) por segundo a partir de 0, em blocos `bloco` (ou tamanhos variáveis).
Resultado tocar(CIPHRAProcessor& p, double segundos, int bloco, bool variavel = false, juce::AudioPlayHead* ph = nullptr)
{
    const auto total = static_cast<std::int64_t>(std::lround(segundos * FS));
    Resultado res;
    res.l.reserve(static_cast<std::size_t>(total));
    res.r.reserve(static_cast<std::size_t>(total));
    juce::AudioBuffer<float> buf(2, 4096);
    juce::MidiBuffer midi;
    juce::Random rng(1234);
    p.setPlayHead(ph);
    for (std::int64_t s0 = 0; s0 < total;)
    {
        int n = variavel ? 1 + rng.nextInt(512) : bloco;
        n = static_cast<int>(std::min<std::int64_t>(n, total - s0));
        buf.setSize(2, n, false, false, true);
        midi.clear();
        midi.ensureSize(2048); // como os wrappers VST3/AU (FONTES S2)
        const std::int64_t prox = ((s0 + static_cast<std::int64_t>(FS) - 1) / static_cast<std::int64_t>(FS)) *
                                  static_cast<std::int64_t>(FS);
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        p.processBlock(buf, midi);
        for (const auto meta : midi)
        {
            const int st = meta.data[0] & 0xF0;
            if (st == 0x90 && meta.data[2] == 100 && meta.data[1] == 60 && meta.samplePosition == static_cast<int>(prox - s0))
                continue; // a nota de entrada repassada
            res.midi.emplace_back(s0 + meta.samplePosition, st, meta.data[1], meta.data[2]);
        }
        res.l.insert(res.l.end(), buf.getReadPointer(0), buf.getReadPointer(0) + n);
        res.r.insert(res.r.end(), buf.getReadPointer(1), buf.getReadPointer(1) + n);
        s0 += n;
    }
    p.setPlayHead(nullptr);
    return res;
}

std::unique_ptr<CIPHRAProcessor> novoPronto(int maxBlock = 4096, bool comoRender = true)
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    if (comoRender)
        configurarComoRender(*p);
    p->setPlayConfigDetails(0, 2, FS, maxBlock);
    p->prepareToPlay(FS, maxBlock);
    REQUIRE(teste::esperarFundicao(*p, 3)); // Molde, ImageTable, Amostra publicados
    return p;
}

double erroRelMax(const std::vector<float>& a, const std::vector<float>& b)
{
    REQUIRE(a.size() == b.size());
    double pico = 0.0, err = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        pico = std::max(pico, std::abs(static_cast<double>(b[i])));
        err = std::max(err, std::abs(static_cast<double>(a[i]) - b[i]));
    }
    return pico > 0.0 ? err / pico : err;
}

// Playhead de teste: tempo fixo, opcionalmente parcial ou em loop.
struct PlayheadTeste final : juce::AudioPlayHead
{
    enum class Tipo
    {
        Vazio,
        Parcial,
        Completo
    } tipo = Tipo::Completo;
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        if (tipo == Tipo::Vazio)
            return {};
        PositionInfo pi;
        if (tipo == Tipo::Completo)
        {
            pi.setBpm(120.0);
            pi.setPpqPosition(ppq);
            pi.setTimeSignature(juce::AudioPlayHead::TimeSignature{});
            pi.setLoopPoints(juce::AudioPlayHead::LoopPoints{0.0, 4.0});
            pi.setIsLooping(true);
        }
        pi.setIsPlaying(true);
        return pi;
    }
};
} // namespace

TEST_CASE("AC-2: o plugin reproduz o ciphra_render e é independente do tamanho de bloco", "[plugin][process]")
{
    // Referência: o mesmo núcleo pelo ciphra_render (Plana e = 0,8, L = 1 s, Substituição padrão).
    const auto x = lerF32("golpe_amostra_48k.f32");
    auto amostra = std::make_unique<golpe::Amostra>();
    REQUIRE(golpe::construirNiveis(x.data(), static_cast<int>(x.size()), FS, *amostra));
    render::ParamsPortador pp;
    pp.segundos = 10.0;
    const auto puro = render::renderPortador(pp, *amostra);
    const auto tabela = render::tabelaRosto(lerF32("rosto64.f32"));
    const auto ref = render::aplicarTinta(puro, *tabela, render::ParamsTinta{});

    std::vector<Resultado> rs;
    for (int bloco : {1, 7, 64, 512, 4096})
    {
        auto p = novoPronto();
        rs.push_back(tocar(*p, 10.0, bloco));
        INFO("bloco " << bloco);
        const double e = erroRelMax(rs.back().l, ref);
        CHECK(e <= 1e-6);
        CHECK(rs.back().l == rs.back().r); // L = R: portador mono copiado, tinta igual nos dois canais
        p->releaseResources();
    }
    // MIDI out idêntico em todos os tamanhos de bloco (AC-Q2 pelo adaptador), com golpes de fato.
    REQUIRE(rs.front().midi.size() > 20);
    for (std::size_t i = 1; i < rs.size(); ++i)
        CHECK(rs[i].midi == rs.front().midi);
    // Cada golpe tem note-on seguido de note-off uma amostra depois (ou no fim do bloco).
    int ons = 0;
    for (const auto& ev : rs.front().midi)
        ons += std::get<1>(ev) == 0x90;
    CHECK(ons * 2 == static_cast<int>(rs.front().midi.size()));
}

TEST_CASE("AC-2: MIDI out respeita os 2048 B reservados, descontando o MIDI in, e conta o excesso", "[plugin][process]")
{
    auto p = novoPronto(512);
    juce::AudioBuffer<float> buf(2, 512);
    juce::MidiBuffer midi;
    midi.ensureSize(2048);
    // MIDI in que ocupa quase tudo: 220 eventos de 3 bytes (9 B cada no MidiBuffer) = 1980 B → cabem 3 golpes.
    for (int i = 0; i < 220; ++i)
    {
        const juce::uint8 cc[3] = {0xB0, 1, static_cast<juce::uint8>(i % 128)};
        midi.addEvent(cc, 3, 0);
    }
    // Disparar vários rolos ao mesmo tempo (até 4 simultâneos) para ter muitos golpes no bloco.
    for (int k = 0; k < 4; ++k)
    {
        const juce::uint8 on[3] = {0x90, static_cast<juce::uint8>(60 + k), 127};
        midi.addEvent(on, 3, 0);
    }
    const int antes = midi.data.size();
    {
        teste::ScopedThreadRt rt;
        const auto a0 = teste::alocacoesRt();
        p->processBlock(buf, midi);
        CHECK(teste::alocacoesRt() == a0); // nunca passa da capacidade: sem realocação
    }
    CHECK(midi.data.size() <= 2048);
    const int golpesEscritos = (midi.data.size() - antes) / CIPHRAProcessor::BYTES_POR_GOLPE;
    CHECK(golpesEscritos <= (2048 - antes) / CIPHRAProcessor::BYTES_POR_GOLPE);
    CHECK(p->midiDescartados() > 0);
}

TEST_CASE("AC-3: 0 amostras, buffers sem canais, playhead ausente/parcial/em loop e bloco variável", "[plugin][process]")
{
    auto p = novoPronto(512);
    {
        juce::AudioBuffer<float> vazio(2, 0);
        juce::MidiBuffer midi;
        p->processBlock(vazio, midi); // base 20 B3
        juce::AudioBuffer<float> semCanais(0, 64);
        p->processBlock(semCanais, midi); // base 20 B4
    }
    // Bloco variável = bloco fixo (dentro da tolerância de renormalização dos fasores por bloco, 02-01).
    const auto fixo = tocar(*p, 3.0, 512);
    p->releaseResources();
    auto q = novoPronto(512);
    const auto var = tocar(*q, 3.0, 0, true);
    CHECK(erroRelMax(var.l, fixo.l) <= 1e-6);
    CHECK(var.midi == fixo.midi);
    q->releaseResources();

    for (auto tipo : {PlayheadTeste::Tipo::Vazio, PlayheadTeste::Tipo::Parcial, PlayheadTeste::Tipo::Completo})
    {
        auto r = novoPronto(512);
        PlayheadTeste ph;
        ph.tipo = tipo;
        teste::definir(*r, plugin::id::quedaGatilho, 1.0f); // Transporte: usa o PositionInfo
        const auto res = tocar(*r, 2.0, 256, false, &ph);
        for (float v : res.l)
            REQUIRE(std::isfinite(v));
        r->releaseResources();
    }
}

TEST_CASE("AC-3: nenhuma alocação em processBlock em todos os modos, com troca de parâmetros F/G/SB", "[plugin][process][rt]")
{
    if (!teste::guardaAtiva)
        SKIP("sanitizer substitui operator new: contagem só no build normal");
    auto p = novoPronto(512, false);
    juce::AudioBuffer<float> buf(2, 512);
    juce::MidiBuffer midi;
    std::uint64_t alocadas = 0;
    auto bloco = [&](int k) {
        midi.clear();
        midi.ensureSize(2048);
        if (k % 40 == 0)
        {
            const juce::uint8 on[3] = {0x90, 60, 110};
            midi.addEvent(on, 3, 3);
        }
        teste::ScopedThreadRt rt;
        const auto a0 = teste::alocacoesRt();
        p->processBlock(buf, midi);
        alocadas += teste::alocacoesRt() - a0;
    };
    int k = 0;
    for (float modo : {0.0f, 1.0f, 2.0f, 3.0f})
        for (float voz : {1.0f, 0.0f})
        {
            teste::definir(*p, plugin::id::tintaModo, modo);
            teste::definir(*p, plugin::id::golpeLigado, voz);
            teste::definir(*p, plugin::id::quedaRestituicao, 0.5f + 0.1f * modo); // F → pedido de Molde
            teste::definir(*p, plugin::id::tintaLinhas, 32.0f + 16.0f * modo);    // F → pedido de ImageTable
            teste::definir(*p, plugin::id::tintaColunasPorS, 1.0f + modo);        // setter da Escrita
            teste::definir(*p, plugin::id::quedaQuant, 0.25f * modo);             // G
            teste::definir(*p, plugin::id::saidaGanho, -6.0f * modo);             // SB
            for (int i = 0; i < 60; ++i)
                bloco(k++);
        }
    teste::definir(*p, plugin::id::quedaModo, 1.0f); // Caos (MESA da imagem)
    for (int i = 0; i < 120; ++i)
        bloco(k++);
    CHECK(alocadas == 0);
    p->releaseResources();
}

TEST_CASE("AC-3 (RT-19): sem prepare ou com bloco > maxBlock a saída é silêncio, não lixo", "[plugin][process]")
{
    teste::iniciarJuce();
    auto silencio = [](const juce::AudioBuffer<float>& b) {
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (!ciphra::comum::igualExato(b.getSample(ch, i), 0.0f))
                    return false;
        return true;
    };
    juce::MidiBuffer midi;
    {
        CIPHRAProcessor semPrepare;
        juce::AudioBuffer<float> buf(2, 256);
        for (int ch = 0; ch < 2; ++ch)
            juce::FloatVectorOperations::fill(buf.getWritePointer(ch), 0.5f, 256);
        semPrepare.processBlock(buf, midi);
        CHECK(silencio(buf));
    }
    auto p = novoPronto(256);
    juce::AudioBuffer<float> grande(2, 1024);
    for (int ch = 0; ch < 2; ++ch)
        juce::FloatVectorOperations::fill(grande.getWritePointer(ch), 0.5f, 1024);
    p->processBlock(grande, midi);
    CHECK(silencio(grande));
    p->releaseResources();
}

TEST_CASE("AC-1 (05-04, RT-20): note-off pendente sai mesmo com o bypass ligado", "[plugin][process][midi]")
{
    // Com blocos de 1 amostra, todo golpe cai na última amostra do bloco: o note-off fica pendente.
    auto p = novoPronto(512);
    juce::AudioBuffer<float> buf(2, 1);
    juce::MidiBuffer midi;
    bool pendente = false;
    for (int i = 0; i < 48000 && !pendente; ++i)
    {
        midi.clear();
        midi.ensureSize(2048);
        if (i == 0)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, 0);
        }
        p->processBlock(buf, midi);
        pendente = p->noteOffsPendentes() > 0;
    }
    REQUIRE(pendente);
    teste::definir(*p, plugin::id::saidaBypass, 1.0f);
    midi.clear();
    midi.ensureSize(2048);
    {
        teste::ScopedThreadRt rt;
        const auto a0 = teste::alocacoesRt();
        p->processBlock(buf, midi);
        CHECK(teste::alocacoesRt() == a0);
    }
    int offs = 0;
    for (const auto meta : midi)
        offs += (meta.data[0] & 0xF0) == 0x80 && meta.samplePosition == 0;
    CHECK(offs > 0);
    CHECK(p->noteOffsPendentes() == 0); // nenhuma nota presa
    // O caminho do host (processBlockBypassed) também libera.
    teste::definir(*p, plugin::id::saidaBypass, 0.0f);
    pendente = false;
    for (int i = 0; i < 48000 && !pendente; ++i)
    {
        midi.clear();
        midi.ensureSize(2048);
        p->processBlock(buf, midi);
        pendente = p->noteOffsPendentes() > 0;
    }
    REQUIRE(pendente);
    midi.clear();
    midi.ensureSize(2048);
    p->processBlockBypassed(buf, midi);
    CHECK(p->noteOffsPendentes() == 0);
    p->releaseResources();
}
