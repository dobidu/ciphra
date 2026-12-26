// CIPHRA-Q (ADR-003, ADR-027; plano 05-04): AC-2 (21 parâmetros, MIDI FX) e AC-3 (MIDI out = QUEDA do núcleo).
#define CIPHRA_RT_ALLOC_GUARD_IMPLEMENTACAO
#include "rt_alloc_guard.h"

#include "CIPHRAQProcessor.h"
#include "Parametros.h"
#include "SaidaMidi.h"
#include "params_md.h"
#include "comum/Exato.h"
#include "plugin_teste.h"
#include "queda/Plano.h"
#include "ui/EditorQ.h"

#include <catch2/catch_approx.hpp>

#include <functional>
#include <map>
#include <set>
#include <tuple>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;
using EventoMidi = std::tuple<std::int64_t, int, int, int>;

std::unique_ptr<CIPHRAQProcessor> novoQ(int maxBlock = 4096, const std::function<void(CIPHRAQProcessor&)>& config = {})
{
    teste::iniciarJuce();
    auto q = std::make_unique<CIPHRAQProcessor>();
    if (config)
        config(*q);
    q->setRateAndBufferSizeDetails(FS, maxBlock);
    q->prepareToPlay(FS, maxBlock);
    REQUIRE(teste::esperarFundicao(*q, 2)); // Molde e ImageTable (MESA)
    return q;
}

struct PlayheadFixo final : juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo pi;
        pi.setIsPlaying(true);
        pi.setBpm(120.0);
        pi.setPpqPosition(ppq);
        pi.setTimeSignature(juce::AudioPlayHead::TimeSignature{4, 4});
        return pi;
    }
};

// Uma nota (60, 100) por segundo; blocos de tamanho bloco(i); playhead opcional (PPQ contínuo a 120 BPM).
template <class Proc>
std::vector<EventoMidi> tocar(Proc& p, double segundos, const std::function<int(int)>& bloco, PlayheadFixo* ph = nullptr,
                              std::uint64_t* alocacoes = nullptr)
{
    const auto total = static_cast<std::int64_t>(segundos * FS);
    std::vector<EventoMidi> out;
    juce::AudioBuffer<float> buf(0, 4096);
    juce::MidiBuffer midi;
    p.setPlayHead(ph);
    std::int64_t s0 = 0;
    for (int i = 0; s0 < total; ++i)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(bloco(i), total - s0));
        buf.setSize(0, n, false, false, true);
        if (ph != nullptr)
            ph->ppq = static_cast<double>(s0) / FS * 2.0;
        midi.clear();
        midi.ensureSize(2048);
        const std::int64_t prox = ((s0 + 47999) / 48000) * 48000;
        const bool comNota = ph == nullptr && prox < s0 + n;
        if (comNota)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            if (alocacoes != nullptr)
                *alocacoes += teste::alocacoesRt() - a0;
        }
        for (const auto meta : midi)
        {
            if (comNota && (meta.data[0] & 0xF0) == 0x90 && meta.data[1] == 60 && meta.data[2] == 100 &&
                meta.samplePosition == static_cast<int>(prox - s0))
                continue; // a nota de entrada repassada
            out.emplace_back(s0 + meta.samplePosition, meta.data[0] & 0xF0, meta.data[1], meta.data[2]);
        }
        s0 += n;
    }
    p.setPlayHead(nullptr);
    return out;
}

// Referência: queda::Agendador + SaidaMidi montados no teste com o mesmo molde e os mesmos parâmetros da ponte.
std::vector<EventoMidi> referencia(double segundos)
{
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    queda::Molde m;
    // Padrões de PARAMS como a ponte os lê (float → double): e = 0,80f; L = 1 compasso = 4 PPQ a 120 BPM = 2 s.
    queda::moldePlano(static_cast<double>(0.80f), 2.0, static_cast<double>(3.0f) / 1000.0, m);
    REQUIRE(m.n > 0);
    moldes->prepare(m);
    moldes->escrita() = m;
    moldes->publicar();
    auto ag = std::make_unique<queda::Agendador>();
    ag->prepare(FS, 512, plugin::SaidaMidi::CAPACIDADE);
    ag->ligarMoldes(moldes.get());
    ag->setParametros(queda::Parametros{});
    plugin::SaidaMidi saida;
    std::array<queda::EventoGolpe, plugin::SaidaMidi::CAPACIDADE> ev{};
    std::vector<EventoMidi> out;
    juce::MidiBuffer midi;
    const auto total = static_cast<std::int64_t>(segundos * FS);
    for (std::int64_t s0 = 0; s0 < total; s0 += 512)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(512, total - s0));
        queda::EventoNota nota{};
        int nNotas = 0;
        const std::int64_t prox = ((s0 + 47999) / 48000) * 48000;
        if (prox < s0 + n)
        {
            nota = {static_cast<int>(prox - s0), 60, 100};
            nNotas = 1;
        }
        queda::SaidaEventos se{ev.data(), plugin::SaidaMidi::CAPACIDADE, 0};
        ag->process(queda::Transporte{}, nNotas ? &nota : nullptr, nNotas, n, &se);
        midi.clear();
        midi.ensureSize(2048);
        saida.escrever(midi, ev.data(), se.n, n, true);
        for (const auto meta : midi)
            out.emplace_back(s0 + meta.samplePosition, meta.data[0] & 0xF0, meta.data[1], meta.data[2]);
    }
    return out;
}
} // namespace

TEST_CASE("AC-2 (05-04): CIPHRA-Q expõe só os 21 parâmetros da ADR-027 e é MIDI FX sem áudio", "[q][params]")
{
    teste::iniciarJuce();
    CIPHRAQProcessor q;
    std::set<std::string> esperados;
    for (const auto& ln : teste::params::lerParams())
        if (plugin::pertenceAoQ(ln.id))
            esperados.insert(ln.id);
    REQUIRE(esperados.size() == 21);
    const auto todos = plugin::criarParametros(); // validados contra PARAMS no teste AC-1 do 05-01
    std::set<std::string> vistos;
    for (auto* par : q.getParameters())
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*>(par);
        REQUIRE(r != nullptr);
        const auto id = r->getParameterID().toStdString();
        INFO(id);
        vistos.insert(id);
        CHECK(esperados.count(id) == 1);
        for (const auto& ref : todos)
            if (ref->getParameterID() == r->getParameterID())
            {
                CHECK(r->getName(200) == ref->getName(200));
                CHECK(ciphra::comum::igualExato(r->getNormalisableRange().start, ref->getNormalisableRange().start));
                CHECK(ciphra::comum::igualExato(r->getNormalisableRange().end, ref->getNormalisableRange().end));
                CHECK(r->getDefaultValue() == Catch::Approx(ref->getDefaultValue()));
                CHECK(r->getNumSteps() == ref->getNumSteps());
            }
    }
    CHECK(vistos == esperados);
    CHECK(q.isMidiEffect());
    CHECK(q.acceptsMidi());
    CHECK(q.producesMidi());
    CHECK(q.getTotalNumInputChannels() == 0);
    CHECK(q.getTotalNumOutputChannels() == 0);
    CHECK(q.getBypassParameter() == q.parametros().getParameter(plugin::id::saidaBypass));
}

TEST_CASE("AC-3 (05-04): MIDI out do CIPHRA-Q = QUEDA do núcleo, em qualquer tamanho de bloco, sem alocar", "[q][midi]")
{
    const auto ref = referencia(10.0);
    REQUIRE(ref.size() > 40);
    for (int b : {1, 64, 512, -1})
    {
        INFO("bloco " << b);
        auto q = novoQ(4096);
        std::uint64_t aloc = 0;
        const auto saida = tocar(*q, 10.0, [b](int i) { return b > 0 ? b : 1 + (i * 131 + 17) % 600; }, nullptr, &aloc);
        CHECK(saida == ref);
        if (teste::guardaAtiva)
            CHECK(aloc == 0);
        q->releaseResources();
    }
}

TEST_CASE("AC-3 (05-04): gatilho Transporte emite a nota 36 (ADR-024); estado volta igual", "[q][midi][estado]")
{
    auto q = novoQ(512, [](CIPHRAQProcessor& p) {
        teste::definir(p, plugin::id::quedaGatilho, 1.0f); // Transporte
        teste::definir(p, plugin::id::quedaPadrao, static_cast<float>(0x1111));
    });
    PlayheadFixo ph;
    const auto saida = tocar(*q, 8.0, [](int) { return 512; }, &ph);
    int ons = 0;
    for (const auto& e : saida)
        if (std::get<1>(e) == 0x90)
        {
            ++ons;
            CHECK(std::get<2>(e) == 36);
        }
    CHECK(ons > 10);

    // Estado: parâmetros alterados voltam iguais e dão o mesmo MIDI out.
    juce::MemoryBlock blob;
    q->getStateInformation(blob);
    q->releaseResources();
    auto r = novoQ(512, [&](CIPHRAQProcessor& p) { p.setStateInformation(blob.getData(), static_cast<int>(blob.getSize())); });
    CHECK(r->ultimoErroEstado().isEmpty());
    PlayheadFixo ph2;
    CHECK(tocar(*r, 8.0, [](int) { return 512; }, &ph2) == saida);
}

TEST_CASE("AC-1 (05-04, RT-20) no CIPHRA-Q: bypass libera os note-offs pendentes", "[q][midi]")
{
    auto q = novoQ(512);
    juce::AudioBuffer<float> buf(0, 1);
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
        q->processBlock(buf, midi);
        pendente = q->noteOffsPendentes() > 0;
    }
    REQUIRE(pendente);
    midi.clear();
    q->processBlockBypassed(buf, midi);
    CHECK(q->noteOffsPendentes() == 0);
}

// ---- Plano 05-06: editor E6 (Q.dc.html) ----

namespace
{
void varrerIds(juce::Component& c, std::map<juce::String, int>& ids)
{
    if (c.getComponentID().isNotEmpty())
        ++ids[c.getComponentID()];
    for (auto* f : c.getChildren())
        varrerIds(*f, ids);
}
} // namespace

TEST_CASE("05-06 AC-6: E6 tem 600 × 360, um controle por parâmetro do Q (21) e nenhum de TINTA/GOLPE", "[q][ui]")
{
    auto q = novoQ(512);
    std::unique_ptr<juce::AudioProcessorEditor> ed(q->createEditor());
    auto* e = dynamic_cast<plugin::ui::EditorQ*>(ed.get());
    REQUIRE(e != nullptr);
    CHECK(e->getWidth() == 600);
    CHECK(e->getHeight() == 360);
    CHECK(q->alimento().ligado());
    std::map<juce::String, int> semAvancado;
    varrerIds(*e, semAvancado);
    for (const auto& [id, n] : semAvancado)
    {
        INFO(id);
        CHECK_FALSE(id.startsWith("golpe."));
        CHECK_FALSE(id.startsWith("tinta."));
    }
    e->abrirAvancado("queda.");
    std::map<juce::String, int> ids;
    varrerIds(*e, ids);
    const auto& params = q->getParameters();
    REQUIRE(params.size() == 21);
    for (auto* p : params)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*>(p);
        REQUIRE(r != nullptr);
        INFO(r->getParameterID());
        CHECK(ids[r->getParameterID()] == 1);
    }
    CHECK(ids.size() == 21);
    // Só tinta.linhas (MESA, ADR-027) aparece, e só no Avançado.
    CHECK(ids.count("tinta.linhas") == 1);
    CHECK(semAvancado.count("tinta.linhas") == 0);
    // Os dois temas valem no Q (estado ui no CPHS).
    e->definirTema(plugin::estadoui::Tema::Caderno);
    juce::MemoryBlock blob;
    q->getStateInformation(blob);
    auto q2 = novoQ(512);
    q2->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    CHECK(q2->tema() == plugin::estadoui::Tema::Caderno);
    ed.reset();
    CHECK_FALSE(q->alimento().ligado());
}

TEST_CASE("05-06 AC-3 no Q: com o editor aberto, MIDI out bit a bit e 0 alocação; ROLO recebe golpes", "[q][ui]")
{
    const auto rodar = [](CIPHRAQProcessor& q, plugin::ui::EditorQ* e, std::uint64_t& aloc) {
        std::vector<EventoMidi> saida;
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        aloc = 0;
        std::int64_t base = 0;
        for (int b = 0; b < 400; ++b)
        {
            midi.clear();
            if (b % 150 == 0)
            {
                const juce::uint8 on[3] = {0x90, 40, 100};
                midi.addEvent(on, 3, 0);
            }
            {
                teste::ScopedThreadRt rt;
                const auto a0 = teste::alocacoesRt();
                q.processBlock(buf, midi);
                aloc += teste::alocacoesRt() - a0;
            }
            for (const auto m : midi)
            {
                const auto msg = m.getMessage();
                if (msg.isNoteOnOrOff())
                    saida.emplace_back(base + m.samplePosition, msg.isNoteOn() ? 1 : 0, msg.getNoteNumber(), msg.getVelocity());
            }
            base += 512;
            if (e != nullptr && b % 3 == 0)
                e->tique();
        }
        return saida;
    };
    auto ref = novoQ(512);
    std::uint64_t alocRef = 0;
    const auto sRef = rodar(*ref, nullptr, alocRef);
    auto q = novoQ(512);
    std::unique_ptr<juce::AudioProcessorEditor> ed(q->createEditor());
    auto* e = dynamic_cast<plugin::ui::EditorQ*>(ed.get());
    std::uint64_t aloc = 0;
    const auto s = rodar(*q, e, aloc);
    CHECK(aloc == 0);
    CHECK(alocRef == 0);
    CHECK_FALSE(sRef.empty());
    CHECK(s == sRef);
    e->tique();
    CHECK(e->rolo().golpesRecebidos() > 0);
}
