// AC-1 e AC-2 do plano 05-02: tinta.portador = GOLPE, Sidechain ou Ambos (ADR-024).
// Sidechain é ouvido: saída = Escrita(sidechain) ou Escrita(voz + sidechain), comparada com a Escrita fora do plugin.
#include "rt_alloc_guard.h"

#include "Parametros.h"
#include "Render.h"
#include "comum/TriploBuffer.h"
#include "golpe/Niveis.h"
#include "CIPHRAProcessor.h"
#include "comum/Exato.h"
#include "plugin_teste.h"
#include "tinta/Escrita.h"

#include <cmath>
#include <numbers>
#include <fstream>
#include <tuple>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;
using Estereo = std::array<std::vector<float>, 2>;
using EventoMidi = std::tuple<std::int64_t, int, int, int>;

std::vector<float> lerF32(const char* nome)
{
    std::ifstream f(std::string(CIPHRA_GOLDEN_DIR) + "/" + nome, std::ios::binary | std::ios::ate);
    REQUIRE(f.good());
    std::vector<float> v(static_cast<std::size_t>(f.tellg()) / sizeof(float));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(float)));
    return v;
}

// Sidechain de teste estéreo, L ≠ R: tons dentro e fora da banda da tinta + ruído determinístico.
Estereo sidechainTeste(std::int64_t total)
{
    Estereo sc;
    juce::Random rng(55);
    for (auto& c : sc)
        c.resize(static_cast<std::size_t>(total));
    for (std::int64_t i = 0; i < total; ++i)
    {
        const double t = static_cast<double>(i) / FS;
        sc[0][static_cast<std::size_t>(i)] = static_cast<float>(0.25 * std::sin(2 * std::numbers::pi * 440.0 * t)) + 0.05f * (rng.nextFloat() - 0.5f);
        sc[1][static_cast<std::size_t>(i)] = static_cast<float>(0.15 * std::sin(2 * std::numbers::pi * 3300.0 * t)) + 0.05f * (rng.nextFloat() - 0.5f);
    }
    return sc;
}

struct Saida
{
    Estereo y;
    std::vector<EventoMidi> midi;
};

std::unique_ptr<CIPHRAProcessor> novo(float portador, float modoTinta, bool sidechainLigado, int maxBlock = 512)
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    teste::definir(*p, plugin::id::tintaPortador, portador);
    teste::definir(*p, plugin::id::tintaModo, modoTinta);
    auto layout = p->getBusesLayout();
    layout.inputBuses.getReference(0) = sidechainLigado ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::disabled();
    REQUIRE(p->setBusesLayout(layout));
    p->setRateAndBufferSizeDetails(FS, maxBlock);
    p->prepareToPlay(FS, maxBlock);
    REQUIRE(teste::esperarFundicao(*p, 3));
    return p;
}

// Toca com o sidechain no buffer (entrada e saída compartilham os canais 0 e 1) e uma nota por segundo.
Saida tocar(CIPHRAProcessor& p, const Estereo& sc, int bloco, bool variavel = false)
{
    const auto total = static_cast<std::int64_t>(sc[0].size());
    Saida s;
    juce::AudioBuffer<float> buf(2, 4096);
    juce::MidiBuffer midi;
    juce::Random rng(9);
    for (std::int64_t s0 = 0; s0 < total;)
    {
        int n = variavel ? 1 + rng.nextInt(512) : bloco;
        n = static_cast<int>(std::min<std::int64_t>(n, total - s0));
        buf.setSize(2, n, false, false, true);
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(sc[static_cast<std::size_t>(ch)].data() + s0, n, buf.getWritePointer(ch));
        midi.clear();
        midi.ensureSize(2048);
        const std::int64_t prox = ((s0 + 47999) / 48000) * 48000;
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        p.processBlock(buf, midi);
        for (const auto meta : midi)
            s.midi.emplace_back(s0 + meta.samplePosition, meta.data[0], meta.data[1], meta.data[2]);
        for (int ch = 0; ch < 2; ++ch)
            s.y[static_cast<std::size_t>(ch)].insert(s.y[static_cast<std::size_t>(ch)].end(), buf.getReadPointer(ch), buf.getReadPointer(ch) + n);
        s0 += n;
    }
    return s;
}

// Escrita (Substituição padrão) fora do plugin, com a mesma ImageTable que a FUNDIÇÃO publica do padrão.
Estereo escritaFora(const Estereo& x)
{
    auto tabela = render::tabelaRosto(lerF32("rosto64.f32"));
    auto tb = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    tb->prepare(*tabela);
    tb->escrita() = *tabela;
    tb->publicar();
    auto e = std::make_unique<tinta::Escrita>();
    e->setModo(tinta::ModoEscrita::Substituicao);
    e->prepare(FS, 512, 2);
    e->ligarImagem(tb.get());
    REQUIRE(e->setColunasPorS(2.0));
    REQUIRE(e->setBanda(4.0));
    REQUIRE(e->setVeu(-12.0));
    REQUIRE(e->setPincel(0.0));
    Estereo y = x;
    const auto total = static_cast<std::int64_t>(y[0].size());
    for (std::int64_t s0 = 0; s0 < total; s0 += 512)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(512, total - s0));
        float* io[2] = {y[0].data() + s0, y[1].data() + s0};
        e->process(io, 2, n);
    }
    return y;
}

double erroRel(const std::vector<float>& a, const std::vector<float>& b)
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

constexpr float SUBST = 3.0f, DESLIGADA = 0.0f;
} // namespace

TEST_CASE("AC-1: portador Sidechain = Escrita(sidechain); voz muda; MIDI out segue", "[plugin][portador]")
{
    const auto sc = sidechainTeste(static_cast<std::int64_t>(6 * FS));
    auto golpe = novo(CIPHRAProcessor::PORTADOR_GOLPE, SUBST, true);
    const auto sGolpe = tocar(*golpe, sc, 512);
    auto side = novo(CIPHRAProcessor::PORTADOR_SIDECHAIN, SUBST, true);
    const auto sSide = tocar(*side, sc, 512);
    const auto ref = escritaFora(sc);
    CHECK(erroRel(sSide.y[0], ref[0]) <= 1e-6);
    CHECK(erroRel(sSide.y[1], ref[1]) <= 1e-6);
    CHECK(sSide.y[0] != sSide.y[1]); // L ≠ R chega à saída
    CHECK(sSide.midi == sGolpe.midi); // golpes no MIDI out iguais ao modo GOLPE
    CHECK(sSide.midi.size() > 10);
    CHECK(side->portadorAusente() == 0);
}

TEST_CASE("AC-1: portador GOLPE ignora o sidechain; Ambos = Escrita(voz + sidechain)", "[plugin][portador]")
{
    const auto total = static_cast<std::int64_t>(6 * FS);
    const auto sc = sidechainTeste(total);
    Estereo zero{std::vector<float>(static_cast<std::size_t>(total), 0.0f), std::vector<float>(static_cast<std::size_t>(total), 0.0f)};

    // GOLPE com e sem sidechain no buffer: mesma saída.
    auto g1 = novo(CIPHRAProcessor::PORTADOR_GOLPE, SUBST, true);
    auto g2 = novo(CIPHRAProcessor::PORTADOR_GOLPE, SUBST, true);
    const auto a = tocar(*g1, sc, 512);
    const auto b = tocar(*g2, zero, 512);
    CHECK(a.y[0] == b.y[0]);
    CHECK(a.y[1] == b.y[1]);

    // Voz sozinha (tinta Desligada) → Escrita(voz + sidechain) fora = Ambos no plugin.
    auto voz = novo(CIPHRAProcessor::PORTADOR_GOLPE, DESLIGADA, true);
    const auto v = tocar(*voz, zero, 512);
    Estereo soma = v.y;
    for (int ch = 0; ch < 2; ++ch)
        for (std::size_t i = 0; i < soma[0].size(); ++i)
            soma[static_cast<std::size_t>(ch)][i] += sc[static_cast<std::size_t>(ch)][i];
    const auto ref = escritaFora(soma);
    auto ambos = novo(CIPHRAProcessor::PORTADOR_AMBOS, SUBST, true);
    const auto s = tocar(*ambos, sc, 512);
    CHECK(erroRel(s.y[0], ref[0]) <= 1e-6);
    CHECK(erroRel(s.y[1], ref[1]) <= 1e-6);
}

TEST_CASE("AC-1: Sidechain desligado com portador Sidechain → portador silencioso, contado", "[plugin][portador]")
{
    const auto sc = sidechainTeste(static_cast<std::int64_t>(2 * FS));
    auto p = novo(CIPHRAProcessor::PORTADOR_SIDECHAIN, DESLIGADA, false);
    const auto s = tocar(*p, sc, 512);
    for (const auto& c : s.y)
        for (float v : c)
            REQUIRE(ciphra::comum::igualExato(v, 0.0f));
    CHECK(p->portadorAusente() > 0);
    // Layouts aceitos.
    auto l = p->getBusesLayout();
    for (auto sideSet : {juce::AudioChannelSet::disabled(), juce::AudioChannelSet::mono(), juce::AudioChannelSet::stereo()})
        for (auto outSet : {juce::AudioChannelSet::mono(), juce::AudioChannelSet::stereo()})
        {
            l.inputBuses.getReference(0) = sideSet;
            l.outputBuses.getReference(0) = outSet;
            CHECK(p->checkBusesLayoutSupported(l));
        }
    l.inputBuses.getReference(0) = juce::AudioChannelSet::create5point1();
    CHECK_FALSE(p->checkBusesLayoutSupported(l));
}

TEST_CASE("AC-2: Ambos com sidechain independe do bloco e não aloca, trocando o portador no meio", "[plugin][portador][rt]")
{
    const auto sc = sidechainTeste(static_cast<std::int64_t>(3 * FS));
    auto a = novo(CIPHRAProcessor::PORTADOR_AMBOS, SUBST, true, 4096);
    const auto ref = tocar(*a, sc, 512);
    for (int bloco : {1, 64})
    {
        auto p = novo(CIPHRAProcessor::PORTADOR_AMBOS, SUBST, true, 4096);
        const auto s = tocar(*p, sc, bloco);
        INFO("bloco " << bloco);
        CHECK(erroRel(s.y[0], ref.y[0]) <= 1e-6);
        CHECK(erroRel(s.y[1], ref.y[1]) <= 1e-6);
        CHECK(s.midi == ref.midi);
    }
    {
        auto p = novo(CIPHRAProcessor::PORTADOR_AMBOS, SUBST, true, 4096);
        const auto s = tocar(*p, sc, 0, true);
        CHECK(erroRel(s.y[0], ref.y[0]) <= 1e-6);
        CHECK(s.midi == ref.midi);
    }
    if (!teste::guardaAtiva)
        SKIP("sanitizer substitui operator new");
    auto p = novo(CIPHRAProcessor::PORTADOR_GOLPE, SUBST, true);
    juce::AudioBuffer<float> buf(2, 512);
    juce::MidiBuffer midi;
    std::uint64_t alocadas = 0;
    for (int k = 0; k < 300; ++k)
    {
        if (k % 50 == 0)
            teste::definir(*p, plugin::id::tintaPortador, static_cast<float>((k / 50) % 3));
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(sc[static_cast<std::size_t>(ch)].data() + (k * 512) % 100000, 512, buf.getWritePointer(ch));
        midi.clear();
        midi.ensureSize(2048);
        teste::ScopedThreadRt rt;
        const auto a0 = teste::alocacoesRt();
        p->processBlock(buf, midi);
        alocadas += teste::alocacoesRt() - a0;
    }
    CHECK(alocadas == 0);
}

TEST_CASE("ADR-025: guarda de segurança contém a realimentação a 0 dB e não dispara a −3 dB", "[plugin][portador][guarda]")
{
    // Recirculação (05-02, realimentacao_ref): sidechain = fonte (rolos, só nos 2 s iniciais) + g·saída atrasada de 512.
    const auto x = lerF32("golpe_amostra_48k.f32");
    auto amostra = std::make_unique<golpe::Amostra>();
    REQUIRE(golpe::construirNiveis(x.data(), static_cast<int>(x.size()), FS, *amostra));
    render::ParamsPortador pp;
    pp.segundos = 20.0;
    auto fonte = render::renderPortador(pp, *amostra);
    std::fill(fonte.begin() + static_cast<std::ptrdiff_t>(2 * FS), fonte.end(), 0.0f);

    for (double gDb : {0.0, -3.0})
    {
        INFO("g = " << gDb << " dB");
        auto p = novo(CIPHRAProcessor::PORTADOR_SIDECHAIN, SUBST, true);
        const float g = static_cast<float>(std::pow(10.0, gDb / 20.0));
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        Estereo ant{std::vector<float>(512, 0.0f), std::vector<float>(512, 0.0f)};
        float pico = 0.0f;
        bool finito = true;
        for (std::size_t s0 = 0; s0 + 512 <= fonte.size(); s0 += 512)
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 512; ++i)
                    buf.setSample(ch, i, fonte[s0 + static_cast<std::size_t>(i)] + g * ant[static_cast<std::size_t>(ch)][static_cast<std::size_t>(i)]);
            midi.clear();
            p->processBlock(buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 512; ++i)
                {
                    const float v = buf.getSample(ch, i);
                    finito = finito && std::isfinite(v);
                    pico = std::max(pico, std::abs(v));
                    ant[static_cast<std::size_t>(ch)][static_cast<std::size_t>(i)] = v;
                }
        }
        CHECK(finito);
        CHECK(pico <= CIPHRAProcessor::LIMIAR_GUARDA);
        if (ciphra::comum::igualExato(gDb, 0.0))
            CHECK(p->guardaAtivada() > 0); // a 0 dB a Substituição diverge (05-02): a guarda segura
        else
            CHECK(p->guardaAtivada() == 0); // a −3 dB é estável: a guarda não interfere
    }
}

TEST_CASE("ADR-025: a guarda nunca dispara em uso normal (Ambos com sidechain)", "[plugin][portador][guarda]")
{
    const auto sc = sidechainTeste(static_cast<std::int64_t>(4 * FS));
    auto p = novo(CIPHRAProcessor::PORTADOR_AMBOS, SUBST, true);
    tocar(*p, sc, 512);
    CHECK(p->guardaAtivada() == 0);
}
