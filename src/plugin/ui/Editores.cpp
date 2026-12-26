#include "EditorCIPHRA.h"
#include "EditorQ.h"

#include "Parametros.h"

namespace ciphra::plugin::ui
{

namespace
{
const juce::String u8(const char* s) { return juce::String::fromUTF8(s); }

// Texto do "Sobre": créditos e licenças das fontes embutidas (SIL OFL 1.1, condição 2: o aviso de copyright e a
// licença acompanham cada cópia; resources/fontes/*/OFL.txt). FONTES, ADR-029.
juce::String textoSobre()
{
#ifdef JucePlugin_VersionString
    const juce::String versao = u8("Versão " JucePlugin_VersionString " (beta). ");
#else
    const juce::String versao;
#endif
    // Plano 06-03: versão no "Sobre" (relato de problemas, docs/INSTALAR.md); licenças de terceiros na pasta licencas/
    // do pacote (scripts/empacotar.sh, THIRD-PARTY-LICENSES.md).
    return u8("CIPHRA — rolos de bateria que carregam uma imagem legível só com a CHAVE.\n") + versao +
           u8("Software livre sob a GPLv3 (LAViD/UFPB). Licenças de terceiros: THIRD-PARTY-LICENSES.md e licencas/.\n\n"
              "Fontes embutidas, sob a SIL Open Font License 1.1 (o texto vai junto, em licencas/):\n"
              "• Archivo Narrow — Copyright 2019 The Archivo Project Authors\n"
              "• JetBrains Mono — Copyright 2020 The JetBrains Mono Project Authors\n"
              "• Caveat — Copyright 2014 The Caveat Project Authors\n"
              "• IBM Plex Sans Condensed e IBM Plex Mono — Copyright © 2017 IBM Corp., "
              "com Reserved Font Name \"Plex\"\n\n"
              "As fontes podem ser usadas, estudadas, modificadas e redistribuídas sob a OFL; não podem ser vendidas "
              "sozinhas.");
}
} // namespace

// ---- EditorBase ----

EditorBase::EditorBase(juce::AudioProcessor& p, FonteEditor& f, bool q)
    : juce::AudioProcessorEditor(p), f_(f), q_(q), tema_(std::make_unique<Tema>(f.tema()))
{
    setLookAndFeel(tema_.get());
    setTitle(q ? "CIPHRA-Q" : "CIPHRA");
    setWantsKeyboardFocus(false);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    cab_ = std::make_unique<Cabecalho>(f, q);
    cab_->aoMenu = [this] { mostrarMenu(); };
    cab_->aoPreset = [this] { atualizarTudoLento(); };
    cab_->setExplicitFocusOrder(1);
    addAndMakeVisible(*cab_);
    queda_ = std::make_unique<PainelQueda>(f.apvts(), q);
    queda_->aoAvancado = [this] { abrirAvancado("queda."); };
    queda_->setExplicitFocusOrder(2);
    addAndMakeVisible(*queda_);
    rolo_ = std::make_unique<PainelRolo>(f, q);
    rolo_->setExplicitFocusOrder(4);
    addAndMakeVisible(*rolo_);
    // A UI liga a FIFO de golpes só com o editor aberto (AlimentoUi::ligar). Antes, descarta o que um editor
    // anterior deixou na FIFO (RT-31): esta é a única leitora (message thread).
    {
        GolpeUi velho;
        while (f_.alimento().receber(velho))
        {
        }
    }
    f_.alimento().ligar(true);
}

EditorBase::~EditorBase()
{
    stopTimer();
    f_.alimento().ligar(false);
    setLookAndFeel(nullptr);
}

void EditorBase::paint(juce::Graphics& g)
{
    tema_->fundo(g, getLocalBounds());
}

void EditorBase::iniciar()
{
    startTimerHz(30);
}

void EditorBase::timerCallback()
{
    // 30 Hz: ROLO; a cada 3 tiques (10 Hz): cabeçalho, medidores e o resto.
    rolo_->atualizar();
    if (contador_++ % 3 == 0)
        atualizarTudoLento();
}

void EditorBase::tique()
{
    rolo_->atualizar();
    atualizarTudoLento();
}

void EditorBase::atualizarTudoLento()
{
    cab_->atualizar();
    atualizarLento();
    if (f_.tema() != tema_->qual()) // o host trocou o estado (setStateInformation)
        definirTema(f_.tema());
}

void EditorBase::definirTema(estadoui::Tema t)
{
    f_.definirTema(t);
    if (tema_->qual() == t)
        return;
    auto novo = std::make_unique<Tema>(t);
    setLookAndFeel(novo.get());
    tema_ = std::move(novo);
    resized();
    repaint();
}

void EditorBase::mostrarMenu()
{
    // Menu do cabeçalho (canvas E1: tema A/B, Exportar revelação, Sobre) + Abrir arquivo na LUPA (05-07, AC-L2).
    juce::PopupMenu m;
    m.addSectionHeader("Tema");
    m.addItem(1, u8("B · Fósforo"), true, tema_->qual() == estadoui::Tema::Fosforo);
    m.addItem(2, u8("A · Caderno"), true, tema_->qual() == estadoui::Tema::Caderno);
    m.addSeparator();
    if (!q_)
    {
        m.addItem(3, u8("Exportar revelação…"), true);
        m.addItem(5, u8("Abrir arquivo na LUPA…"), true);
    }
    m.addItem(4, "Sobre");
    juce::Component::SafePointer<EditorBase> eu(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(cab_.get()).withMinimumWidth(180), [eu](int r) {
        if (eu == nullptr)
            return;
        if (r == 1)
            eu->definirTema(estadoui::Tema::Fosforo);
        else if (r == 2)
            eu->definirTema(estadoui::Tema::Caderno);
        else if (r == 3 || r == 5)
            eu->menuLupa(r == 3);
        else if (r == 4)
            juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                             .withIconType(juce::MessageBoxIconType::NoIcon)
                                             .withTitle(eu->q_ ? "Sobre o CIPHRA-Q" : "Sobre o CIPHRA")
                                             .withMessage(textoSobre())
                                             .withButton("OK", 1)
                                             .withAssociatedComponent(eu.getComponent()),
                                         nullptr);
    });
}

void EditorBase::abrirAvancado(const juce::String& prefixo)
{
    if (avancado_ == nullptr)
    {
        avancado_ = std::make_unique<Avancado>(f_.apvts(), q_ ? idsAvancadoQ() : idsAvancadoCIPHRA());
        avancado_->aoFechar = [this] { fecharAvancado(); };
        addChildComponent(*avancado_);
    }
    const int w = q_ ? 380 : 440;
    avancado_->setBounds(getWidth() - w - 12, (q_ ? 40 : 44) + 12, w, getHeight() - (q_ ? 40 : 44) - 24);
    avancado_->setVisible(true);
    avancado_->toFront(true);
    avancado_->mostrarSecao(prefixo);
    avancado_->grabKeyboardFocus();
}

void EditorBase::fecharAvancado()
{
    if (avancado_ != nullptr)
        avancado_->setVisible(false);
}

// ---- EditorCIPHRA ----

EditorCIPHRA::EditorCIPHRA(juce::AudioProcessor& p, FonteEditor& f) : EditorBase(p, f, false)
{
    golpe_ = std::make_unique<PainelGolpe>(f);
    golpe_->setExplicitFocusOrder(3);
    addAndMakeVisible(*golpe_);
    lupa_ = std::make_unique<PainelLupa>(f);
    lupa_->setExplicitFocusOrder(5);
    addAndMakeVisible(*lupa_);
    cab_->aoChave = [this] { lupa_->irParaChave(); };
    cab_->chaveAtiva = [this] { return lupa_->naChave(); };
    tinta_ = std::make_unique<PainelTinta>(f);
    tinta_->aoAvancado = [this] { abrirAvancado("tinta."); };
    tinta_->setExplicitFocusOrder(6);
    addAndMakeVisible(*tinta_);
    f_.ligarMedidor(true); // a thread Medidor só roda com o editor aberto (ADR-028)
    setSize(960, 600);
    iniciar();
}

EditorCIPHRA::~EditorCIPHRA()
{
    f_.ligarMedidor(false);
}

void EditorCIPHRA::resized()
{
    // Main.dc.html: cabeçalho 44; corpo com padding 12 e gap 12; colunas 248 | 456 | resto; QUEDA 388, ROLO 196.
    cab_->setBounds(0, 0, getWidth(), 44);
    const int y0 = 44 + 12, hCorpo = getHeight() - 44 - 24;
    queda_->setBounds(12, y0, 248, 388);
    golpe_->setBounds(12, y0 + 388 + 12, 248, hCorpo - 388 - 12);
    rolo_->setBounds(12 + 248 + 12, y0, 456, 196);
    lupa_->setBounds(12 + 248 + 12, y0 + 196 + 12, 456, hCorpo - 196 - 12);
    const int xT = 12 + 248 + 12 + 456 + 12;
    tinta_->setBounds(xT, y0, getWidth() - xT - 12, hCorpo);
    if (avancadoAberto())
        avancado_->setBounds(getWidth() - 440 - 12, y0, 440, hCorpo);
}

void EditorCIPHRA::atualizarLento()
{
    lupa_->atualizar();
    tinta_->atualizar();
    golpe_->atualizar();
}

// ---- EditorQ ----

EditorQ::EditorQ(juce::AudioProcessor& p, FonteEditor& f) : EditorBase(p, f, true)
{
    setSize(600, 360);
    iniciar();
}

void EditorQ::resized()
{
    // Q.dc.html: cabeçalho 40; corpo padding 10, gap 10; QUEDA 222 px; ROLO flex.
    cab_->setBounds(0, 0, getWidth(), 40);
    const int y0 = 40 + 10, h = getHeight() - 40 - 20;
    queda_->setBounds(10, y0, 222, h);
    rolo_->setBounds(10 + 222 + 10, y0, getWidth() - 222 - 30, h);
    if (avancadoAberto())
        avancado_->setBounds(getWidth() - 380 - 12, y0, 380, h);
}

} // namespace ciphra::plugin::ui
