// Plano 05-06: editores próprios E1 (CIPHRA). AC-1 (um controle por ID), AC-2 (medidores e "—" com motivo),
// AC-3 (ROLO ao vivo; 0 alocação e saída bit a bit com o editor aberto), AC-4 (tema no bloco ui do CPHS),
// AC-5 (ordem de Tab e teclado). O CIPHRA-Q (AC-6) fica em test_plugin_q.cpp.
#include "rt_alloc_guard.h"

#include "CIPHRAProcessor.h"
#include "EstadoUi.h"
#include "Parametros.h"
#include "params_md.h"
#include "plugin_teste.h"
#include "comum/Exato.h"
#include "tinta/Chave.h"
#include "ui/EditorCIPHRA.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <vector>

using namespace ciphra;
using namespace ciphra::plugin::ui;

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

std::unique_ptr<CIPHRAProcessor> novo(double fs = FS)
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    p->setRateAndBufferSizeDetails(fs, BLOCO);
    p->prepareToPlay(fs, BLOCO);
    REQUIRE(teste::esperarFundicao(*p, 3));
    return p;
}

void varrer(juce::Component& c, std::map<juce::String, int>& ids)
{
    if (c.getComponentID().isNotEmpty())
        ++ids[c.getComponentID()];
    for (auto* f : c.getChildren())
        varrer(*f, ids);
}

template <class T>
T* achar(juce::Component& c)
{
    if (auto* t = dynamic_cast<T*>(&c))
        return t;
    for (auto* f : c.getChildren())
        if (auto* t = achar<T>(*f))
            return t;
    return nullptr;
}

juce::Component* secaoDe(juce::Component* c, EditorCIPHRA& e)
{
    while (c != nullptr && c->getParentComponent() != &e)
        c = c->getParentComponent();
    return c;
}

// Toca n blocos com a mesma nota no início; devolve a saída (canal 0 e 1 em sequência).
std::vector<float> tocar(CIPHRAProcessor& p, int blocos, std::uint64_t& alocacoes, EditorCIPHRA* e = nullptr)
{
    std::vector<float> saida;
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    alocacoes = 0;
    for (int b = 0; b < blocos; ++b)
    {
        buf.clear();
        midi.clear();
        if (b % 200 == 0)
        {
            const juce::uint8 on[3] = {0x90, 36, 110};
            midi.addEvent(on, 3, 0);
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            alocacoes += teste::alocacoesRt() - a0;
        }
        for (int c = 0; c < 2; ++c)
            saida.insert(saida.end(), buf.getReadPointer(c), buf.getReadPointer(c) + BLOCO);
        if (e != nullptr && b % 3 == 0)
            e->tique(); // a UI drena a FIFO e lê o triplo buffer entre blocos
    }
    return saida;
}

// FonteEditor que delega ao processor e devolve números do Medidor escolhidos pelo teste.
struct FonteFalsa final : plugin::FonteEditor
{
    explicit FonteFalsa(CIPHRAProcessor& p) : p_(p) {}
    juce::AudioProcessorValueTreeState& apvts() noexcept override { return p_.apvts(); }
    plugin::AlimentoUi& alimento() noexcept override { return p_.alimento(); }
    plugin::estadoui::Tema tema() const noexcept override { return p_.tema(); }
    void definirTema(plugin::estadoui::Tema t) noexcept override { p_.definirTema(t); }
    juce::Point<int> tamanhoImagem() const override { return p_.tamanhoImagem(); }
    std::vector<float> perfilImagem(int c) const override { return p_.perfilImagem(c); }
    juce::Image miniaturaImagem(int l) const override { return p_.miniaturaImagem(l); }
    bool imagemDoUsuario() const override { return p_.imagemDoUsuario(); }
    double taxaAmostragem() const noexcept override { return fs; }
    bool temMedidor() const noexcept override { return true; }
    medidor::Numeros numerosMedidor() const noexcept override { return n; }
    std::int64_t amostrasMedidor() const noexcept override { return amostras; }

    CIPHRAProcessor& p_;
    medidor::Numeros n{};
    std::int64_t amostras = 0;
    double fs = FS;
};
} // namespace

TEST_CASE("05-06 AC-1: E1 tem 960 × 600 e um controle por ID de PARAMS (42, com o Avançado)", "[plugin][ui]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto* e = dynamic_cast<EditorCIPHRA*>(ed.get());
    REQUIRE(e != nullptr);
    CHECK(e->getWidth() == 960);
    CHECK(e->getHeight() == 600);
    e->abrirAvancado("queda.");
    REQUIRE(e->avancadoAberto());
    std::map<juce::String, int> ids;
    varrer(*e, ids);
    const auto doc = teste::params::lerParams();
    REQUIRE(doc.size() == 42);
    for (const auto& linha : doc)
    {
        INFO(linha.id);
        CHECK(ids[juce::String(linha.id)] == 1);
    }
    CHECK(ids.size() == 42); // nenhum ID fora de PARAMS
    e->fecharAvancado();
    CHECK_FALSE(e->avancadoAberto());
}

TEST_CASE("05-06 AC-5: Tab segue cabeçalho → QUEDA → GOLPE → ROLO → LUPA → TINTA", "[plugin][ui]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    juce::KeyboardFocusTraverser tr;
    std::vector<juce::Component*> ordem;
    auto* c = tr.getDefaultComponent(&e);
    int passos = 0;
    while (c != nullptr && passos++ < 200)
    {
        auto* s = secaoDe(c, e);
        if (ordem.empty() || ordem.back() != s)
            ordem.push_back(s);
        c = tr.getNextComponent(c);
    }
    // ROLO não tem controle com foco; a LUPA entra no 05-07 (AC-5 do 05-07: cabeçalho → QUEDA → GOLPE → LUPA → TINTA).
    const std::vector<juce::Component*> esperado{&e.cabecalho(), &e.queda(), &e.golpe(), &e.lupa(), &e.tinta()};
    CHECK(ordem == esperado);
}

TEST_CASE("05-06 AC-5: teclado do knob — setas ±1 passo, Page ±10, Home/End nos limites", "[plugin][ui]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    SliderCiphra* s = nullptr;
    std::function<void(juce::Component&)> busca = [&](juce::Component& c) {
        if (auto* x = dynamic_cast<SliderCiphra*>(&c); x != nullptr && c.getComponentID() == plugin::id::quedaZonas)
            s = x;
        for (auto* f : c.getChildren())
            busca(*f);
    };
    e.abrirAvancado("queda.");
    busca(e);
    REQUIRE(s != nullptr); // queda.zonas: inteiro 1..8, passo 1
    s->keyPressed(juce::KeyPress(juce::KeyPress::homeKey));
    CHECK(comum::igualExato(s->getValue(), 1.0));
    s->keyPressed(juce::KeyPress(juce::KeyPress::upKey));
    CHECK(comum::igualExato(s->getValue(), 2.0));
    s->keyPressed(juce::KeyPress(juce::KeyPress::pageUpKey));
    CHECK(comum::igualExato(s->getValue(), 8.0)); // +10 satura no máximo
    s->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
    CHECK(comum::igualExato(s->getValue(), 7.0));
    s->keyPressed(juce::KeyPress(juce::KeyPress::endKey));
    CHECK(comum::igualExato(s->getValue(), 8.0));
    CHECK(comum::igualExato(p->apvts().getRawParameterValue(plugin::id::quedaZonas)->load(), 8.0f));
    // Duplo clique = padrão do parâmetro.
    CHECK(s->isDoubleClickReturnEnabled());
    // Leitor de tela: o SliderAccessibilityHandler do JUCE lê getTextFromValue (juce_Slider.cpp, 9.0.5); o handler
    // só nasce com o componente na tela, então o teste confere a função que ele chama, o nome e a faixa (E7).
    CHECK(s->getTextFromValue(8.0) == "8");
    CHECK(s->getTitle().isNotEmpty());
    CHECK(s->getHelpText().startsWith("faixa"));
}

TEST_CASE("05-06 AC-4: tema no bloco ui do CPHS (ida e volta; blob sem ui → Fósforo)", "[plugin][ui]")
{
    using plugin::estadoui::Tema;
    CHECK(plugin::estadoui::ler(plugin::estadoui::escrever(Tema::Caderno)) == Tema::Caderno);
    CHECK(plugin::estadoui::ler(plugin::estadoui::escrever(Tema::Fosforo)) == Tema::Fosforo);
    CHECK(plugin::estadoui::ler({}) == Tema::Fosforo);
    juce::MemoryBlock lixo("XXXX\x01\0\0\0\x01\0\0\0", 12);
    CHECK(plugin::estadoui::ler(lixo) == Tema::Fosforo);

    auto a = novo();
    CHECK(a->tema() == Tema::Fosforo); // padrão (ADR-022)
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed(a->createEditor());
        auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
        e.definirTema(Tema::Caderno);
        CHECK(e.temaAtual() == Tema::Caderno);
        CHECK(dynamic_cast<const plugin::ui::Tema*>(&e.getLookAndFeel())->qual() == Tema::Caderno);
    }
    CHECK(a->tema() == Tema::Caderno);
    juce::MemoryBlock blob;
    a->getStateInformation(blob);
    auto b = novo();
    b->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    CHECK(b->tema() == Tema::Caderno);
    // Os parâmetros não mudam com o tema (AC-F2: o resto do blob é o mesmo).
    juce::MemoryBlock blobB;
    b->getStateInformation(blobB);
    CHECK(blobB == blob);
}

TEST_CASE("05-06 AC-2: medidores — medindo, ρ com vírgula, Margem com ⚠ e — com motivo", "[plugin][ui]")
{
    auto p = novo();
    FonteFalsa f(*p);
    PainelLupa lupa(f);
    lupa.setBounds(0, 0, 456, 324);

    // Janela incompleta.
    f.n.valido = false;
    lupa.atualizar();
    CHECK(lupa.legibilidade().textoValor() == juce::String::fromUTF8("—"));
    CHECK(lupa.legibilidade().sub().startsWith("medindo"));
    CHECK_FALSE(lupa.margem().valido());

    // Janela completa.
    f.n.valido = f.n.rhoValido = f.n.margemValida = true;
    f.n.rho1 = 0.6449;
    f.n.rho2 = 0.031;
    f.n.margemP5Db = 3.24;
    f.n.fracaoPerturbada = 0.0;
    f.n.fimJanela = 8 * 48000;
    lupa.atualizar();
    CHECK(lupa.legibilidade().textoValor() == juce::String::fromUTF8("ρ 0,64"));
    CHECK(lupa.ocultacao().textoValor() == juce::String::fromUTF8("ρ 0,03"));
    CHECK(lupa.margem().textoValor() == "+3,2 dB");
    CHECK_FALSE(lupa.margem().alerta());
    CHECK(lupa.legibilidade().getDescription().contains("0,64"));

    // Quadros perturbados → ⚠ (nunca só por cor).
    f.n.margemP5Db = -0.8;
    f.n.fracaoPerturbada = 0.12;
    lupa.atualizar();
    CHECK(lupa.margem().alerta());
    CHECK(lupa.margem().textoValor() == juce::String::fromUTF8("⚠ −0,8 dB"));
    CHECK(lupa.margem().sub().startsWith("12 %"));

    // Coluna fora da janela: ρ inválido com motivo.
    f.n.rhoValido = false;
    lupa.atualizar();
    CHECK(lupa.legibilidade().textoValor() == juce::String::fromUTF8("—"));
    CHECK(lupa.legibilidade().sub() == "sem coluna da imagem");

    // Margem só a 48 kHz.
    f.n.rhoValido = true;
    f.n.margemValida = false;
    f.fs = 44100.0;
    lupa.atualizar();
    CHECK(lupa.margem().sub() == juce::String::fromUTF8("só a 48 kHz"));
    f.fs = FS;

    // Troca de CHAVE: medindo até a janela publicada terminar 8 s depois da troca.
    f.n.margemValida = true;
    f.amostras = 20 * 48000;
    teste::definir(*p, plugin::id::tintaM, 5.0f);
    lupa.atualizar();
    CHECK(lupa.legibilidade().sub() == juce::String::fromUTF8("medindo · CHAVE nova"));
    f.n.fimJanela = 27 * 48000;
    lupa.atualizar();
    CHECK(lupa.legibilidade().sub() == juce::String::fromUTF8("medindo · CHAVE nova"));
    f.n.fimJanela = 28 * 48000;
    lupa.atualizar();
    CHECK(lupa.legibilidade().textoValor() == juce::String::fromUTF8("ρ 0,64"));
}

TEST_CASE("05-06 AC-1: CHAVE inviável — indicador tracejado, TINTA suspensa e correção em um clique", "[plugin][ui]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    e.tique();
    CHECK(e.cabecalho().indicador().estado() == IndicadorChave::Estado::Viavel);
    CHECK_FALSE(e.tinta().inviavel());
    // N1 = 8192 com m = 8: δ = 46,9 Hz > δ máx (23,4 Hz) → inviável (Chave.h, deltaViavel).
    teste::definir(*p, plugin::id::tintaChaveN1, 0.0f);
    teste::definir(*p, plugin::id::tintaM, 8.0f);
    REQUIRE_FALSE(tinta::deltaViavel(8, 8192));
    REQUIRE(tinta::deltaViavel(8, 16384) == (8 * 48000.0 / 16384 <= 4.0 * 48000 / 1024 / 8));
    e.tique();
    CHECK(e.cabecalho().indicador().estado() == IndicadorChave::Estado::Inviavel);
    CHECK(e.cabecalho().indicador().getDescription().contains(juce::String::fromUTF8("inviável")));
    CHECK(e.tinta().inviavel());
    REQUIRE(e.tinta().botaoCorrigir().isVisible());
    REQUIRE(e.tinta().botaoCorrigir().isEnabled());
    e.tinta().botaoCorrigir().onClick(); // triggerClick é assíncrono (postCommandMessage)
    CHECK(comum::igualExato(p->apvts().getRawParameterValue(plugin::id::tintaChaveN1)->load(), 1.0f));
    e.tique();
    CHECK(e.cabecalho().indicador().estado() == IndicadorChave::Estado::Viavel);
    CHECK_FALSE(e.tinta().inviavel());
}

TEST_CASE("05-06 AC-3: FIFO de golpes da UI cheia descarta e conta, sem alocar (base 20 C5)", "[plugin][ui]")
{
    plugin::AlimentoUi al;
    al.prepare(FS);
    queda::EventoGolpe ev[8]{};
    // Sem editor: nada entra.
    al.golpes(ev, 8, 0);
    plugin::GolpeUi g;
    CHECK_FALSE(al.receber(g));
    al.ligar(true);
    {
        teste::ScopedThreadRt rt;
        const auto a0 = teste::alocacoesRt();
        for (int i = 0; i < 140; ++i)
            al.golpes(ev, 8, i * 512);
        CHECK(teste::alocacoesRt() == a0);
    }
    CHECK(al.descartados() == 140 * 8 - plugin::AlimentoUi::FIFO_N);
    int n = 0;
    while (al.receber(g))
        ++n;
    CHECK(n == plugin::AlimentoUi::FIFO_N);
    al.ligar(false);
    CHECK_FALSE(al.ligado());
}

TEST_CASE("05-06 AC-3: com o editor aberto, ROLO ao vivo, 0 alocação e saída bit a bit", "[plugin][ui]")
{
    constexpr int BLOCOS = 600; // 6,4 s
    auto ref = novo();
    std::uint64_t alocRef = 0;
    const auto sRef = tocar(*ref, BLOCOS, alocRef);
    CHECK(alocRef == 0);

    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    REQUIRE(p->alimento().ligado());
    std::uint64_t aloc = 0;
    const auto s = tocar(*p, BLOCOS, aloc, &e);
    CHECK(aloc == 0);
    CHECK(s.size() == sRef.size());
    CHECK(std::memcmp(s.data(), sRef.data(), s.size() * sizeof(float)) == 0); // bit a bit
    e.tique();
    CHECK(e.rolo().golpesRecebidos() > 0);
    CHECK(e.rolo().nMolde() > 0);
    {
        // Marcas do rolo atual na linha do tempo: crescentes em [0, 1] (fração de L), a primeira em 0.
        const auto xs = e.rolo().xsRoloAtual();
        REQUIRE(xs.size() >= 2);
        CHECK(xs.front() >= 0.0);
        CHECK(xs.back() <= 1.0);
        CHECK(std::is_sorted(xs.begin(), xs.end()));
    }
    CHECK(p->alimento().descartados() == 0);
    CHECK(e.rolo().info().contains("golpes"));
    WARN("[medido] carga do bloco (EMA) com editor: " << p->alimento().carga() * 100.0f << " %");
    ed.reset();
    CHECK_FALSE(p->alimento().ligado());
}

TEST_CASE("05-06 AC-4: os dois temas pintam o E1 sem erro (fontes embutidas carregam)", "[plugin][ui]")
{
    using plugin::estadoui::Tema;
    for (auto t : {plugin::ui::Papel::Rotulo, plugin::ui::Papel::Titulo, plugin::ui::Papel::Numero, plugin::ui::Papel::Nota})
        for (auto tema : {Tema::Fosforo, Tema::Caderno})
        {
            const auto f = plugin::ui::fonte(tema, t, 12.0f, 600);
            REQUIRE(f.getTypefacePtr() != nullptr);
            CHECK(f.getTypefacePtr()->getName().isNotEmpty());
            CHECK(f.getTypefacePtr()->getName() != juce::Font::getDefaultSansSerifFontName());
        }
    CHECK(plugin::ui::fonte(Tema::Fosforo, plugin::ui::Papel::Rotulo, 12.0f).getTypefacePtr()->getName() == "Archivo Narrow");
    CHECK(plugin::ui::fonte(Tema::Caderno, plugin::ui::Papel::Numero, 12.0f).getTypefacePtr()->getName() == "IBM Plex Mono");
    auto p = novo();
    for (auto tema : {Tema::Fosforo, Tema::Caderno})
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
        auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
        e.definirTema(tema);
        e.tique();
        const auto img = e.createComponentSnapshot(e.getLocalBounds(), true, 1.0f);
        CHECK(img.getWidth() == 960);
        // O fundo é o --bg do tema no canto (sem painel por cima).
        const auto esperado = tema == Tema::Fosforo ? paletaFosforo().bg : paletaCaderno().bg;
        const auto px = img.getPixelAt(2, 590);
        CHECK(std::abs(px.getRed() - esperado.getRed()) <= 40);
    }
}
