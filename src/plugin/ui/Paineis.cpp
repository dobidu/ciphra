#include "Paineis.h"

#include "Parametros.h"
#include "tinta/Chave.h"
#include "tinta/ImageTable.h"

#include <cmath>

namespace ciphra::plugin::ui
{

namespace
{
const juce::String u8(const char* s) { return juce::String::fromUTF8(s); }

float valor(juce::AudioProcessorValueTreeState& a, const char* id)
{
    auto* v = a.getRawParameterValue(id);
    return v != nullptr ? v->load(std::memory_order_relaxed) : 0.0f;
}

int inteiro(juce::AudioProcessorValueTreeState& a, const char* id)
{
    return static_cast<int>(std::lround(valor(a, id)));
}

double agora() { return juce::Time::getMillisecondCounterHiRes() * 1e-3; }

// CHAVE atual a partir dos valores do APVTS (a mesma conversão da Ponte: Ponte.cpp, N1S e clamps).
tinta::Chave chaveDe(juce::AudioProcessorValueTreeState& a)
{
    static constexpr int N1S[] = {8192, 16384, 32768};
    tinta::Chave c;
    c.n1 = N1S[std::clamp(inteiro(a, id::tintaChaveN1), 0, 2)];
    c.m = std::clamp(inteiro(a, id::tintaM), tinta::M_MIN, tinta::M_MAX);
    c.fLo = valor(a, id::tintaFLo);
    c.linhas = std::clamp(inteiro(a, id::tintaLinhas), tinta::R_MIN, tinta::R_MAX);
    return c;
}

void textoEsq(juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, juce::Font f, juce::Colour c)
{
    g.setFont(f);
    g.setColour(c);
    g.drawText(s, r, juce::Justification::centredLeft, false);
}
} // namespace

juce::String nomeSecao(const juce::String& id)
{
    if (id.startsWith("queda."))
        return "QUEDA";
    if (id.startsWith("golpe."))
        return "GOLPE";
    if (id.startsWith("tinta."))
        return "TINTA";
    return u8("Saída");
}

juce::StringArray idsAvancadoCIPHRA()
{
    // Os 19 de PARAMS que o canvas não põe na tela principal (os outros 23 estão nos painéis), na ordem de PARAMS.
    return {id::quedaSync,  id::quedaCurva,   id::quedaFaixaDb,      id::quedaPadrao,   id::quedaDtMin,
            id::quedaSemente, id::quedaZonas, id::golpeLigado,       id::golpeLpBase,   id::golpeLpVel,
            id::tintaChaveN1, id::tintaM,     id::tintaLinhas,       id::tintaBrilho,   id::tintaBandaBp,
            id::tintaInicio, id::tintaLoop,   id::tintaSementeFase,  id::tintaPortador};
}

juce::StringArray idsAvancadoQ()
{
    // CIPHRA-Q (ADR-027): QUEDA fora da tela E6 (inclusive os controles do Caos) e tinta.linhas (MESA).
    return {id::quedaSync,    id::quedaDeriva, id::quedaMesaAmp, id::quedaMesaBeta, id::quedaCurva,
            id::quedaFaixaDb, id::quedaPadrao, id::quedaDtMin,   id::quedaSemente,  id::quedaZonas,
            id::tintaLinhas};
}

// ---- Secao / BotaoLink ----

void Secao::paint(juce::Graphics& g)
{
    const auto& t = temaDe(*this);
    t.painel(g, getLocalBounds().toFloat());
    t.tituloSecao(g, titulo_, {pad_, pad_ - 2, 140, 17}, pxTitulo_);
}

void BotaoLink::paintButton(juce::Graphics& g, bool realce, bool)
{
    const auto& t = temaDe(*this);
    g.setColour(realce ? t.p().ink : t.p().ink2);
    g.setFont(t.f(Papel::Rotulo, 11.0f));
    g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centredRight, false);
    if (hasKeyboardFocus(false))
        t.drawFocusOutline(g, getLocalBounds().toFloat());
}

// ---- Cabeçalho ----

Cabecalho::Cabecalho(FonteEditor& f, bool q)
    : f_(f), q_(q), midi_(f.apvts(), id::saidaMidi, u8("MIDI out ✓"), "MIDI out"),
      bypass_(f.apvts(), id::saidaBypass, "Bypass", "Bypass")
{
    setTitle(u8("Cabeçalho"));
    setFocusContainerType(juce::Component::FocusContainerType::focusContainer);
    // Preset: presets de fábrica no 05-08 (ADR-020); aqui fica desabilitado.
    preset_.setButtonText(u8("Preset  —"));
    preset_.setEnabled(false);
    preset_.setTitle("Preset");
    preset_.setTooltip(u8("Presets de fábrica no plano 05-08"));
    addAndMakeVisible(preset_);
    if (!q_)
    {
        addAndMakeVisible(chave_);
        saida_ = std::make_unique<Campo>(f.apvts(), id::saidaGanho);
        addAndMakeVisible(*saida_);
    }
    addAndMakeVisible(midi_);
    addAndMakeVisible(bypass_);
    menu_.setButtonText({});
    menu_.setTitle(u8("Menu: tema, exportar revelação, sobre"));
    menu_.onClick = [this] {
        if (aoMenu)
            aoMenu();
    };
    addAndMakeVisible(menu_);
    atualizar();
}

void Cabecalho::resized()
{
    // Main: altura 44, padding 0 12, gap 10; botões de 28 px. Q: altura 40, padding 0 10, gap 8, 26 px.
    const int h = getHeight();
    const int bh = q_ ? 26 : 28;
    const int y = (h - bh) / 2;
    const int gap = q_ ? 8 : 10;
    int x = q_ ? 10 : 12;
    const auto& t = temaDe(*this);
    const float wTitulo = juce::GlyphArrangement::getStringWidth(
        t.f(Papel::Titulo, q_ ? 16.0f : 18.0f, 700).withExtraKerningFactor(q_ ? 0.24f : 0.28f), q_ ? "CIPHRA-Q" : "CIPHRA");
    x += static_cast<int>(wTitulo) + gap;
    preset_.setBounds(x, y, q_ ? 110 : 96, bh);
    x = preset_.getRight() + gap;
    int xd = getWidth() - (q_ ? 10 : 12);
    menu_.setBounds(xd - bh, y, bh, bh);
    xd = menu_.getX() - gap;
    bypass_.setBounds(xd - 60, y, 60, bh);
    xd = bypass_.getX() - gap;
    if (!q_)
    {
        rCpu_ = {xd - 80, y + 4, 80, bh - 8};
        xd = rCpu_.getX() - gap;
    }
    midi_.setBounds(xd - 80, y, 80, bh);
    xd = midi_.getX() - gap;
    int fimEsq = xd;
    if (!q_)
    {
        saida_->setBounds(xd - 62, y + 2, 62, bh - 4);
        rSaida_ = {xd - 62 - 36, y, 34, bh};
        xd = rSaida_.getX() - gap;
        chave_.setBounds(xd - 286, y, 286, bh);
        fimEsq = chave_.getX() - gap;
    }
    else
    {
        // Q.dc.html: sem CPU no cabeçalho do E6 (só "só MIDI", MIDI out, Bypass e menu).
        rSoMidi_ = {xd - 52, y, 52, bh};
        rCpu_ = {};
        fimEsq = rSoMidi_.getX() - gap;
    }
    // Chip "Transporte parado" no espaço entre o Preset e o grupo da direita (encolhe para "❙❙ Parado").
    rParado_ = {x, y + 2, juce::jmax(0, juce::jmin(132, fimEsq - x)), bh - 4};
}

juce::String Cabecalho::textoCpu() const
{
    return juce::String(juce::roundToInt(cpu_ * 100.0f)) + " %";
}

void Cabecalho::atualizar()
{
    const int tr = f_.alimento().transporte();
    const bool parado = tr == 2;
    cpu_ = f_.alimento().carga();
    // CPU alta: o canvas usa 87 % (EstadoCPU); limiar de 70 % do orçamento do bloco [recomendação].
    const bool alta = cpu_ > 0.70f;
    bool mudou = parado != parado_ || alta != cpuAlta_;
    parado_ = parado;
    cpuAlta_ = alta;
    if (!q_)
    {
        const auto c = chaveDe(f_.apvts());
        const double fs = f_.taxaAmostragem() > 0.0 ? f_.taxaAmostragem() : tinta::FS_REF;
        const bool ok = tinta::validar(c, fs) == tinta::ErroChave::Ok;
        chave_.definir(ok ? IndicadorChave::Estado::Viavel : IndicadorChave::Estado::Inviavel, c.n1, c.delta(),
                       tinta::N2_REF);
        chave_.setEnabled(true);
    }
    repaint(rCpu_);
    if (mudou)
        repaint();
}

void Cabecalho::paint(juce::Graphics& g)
{
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    g.setColour(p.panel);
    g.fillRect(getLocalBounds());
    g.setColour(p.line);
    g.fillRect(0, getHeight() - 1, getWidth(), 1);
    // Título: 700 18px --fTitle, letter-spacing .28em, --title, brilho (Q: 16px .24em, "-Q" em --accText).
    const auto ft = t.f(Papel::Titulo, q_ ? 16.0f : 18.0f, 700).withExtraKerningFactor(q_ ? 0.24f : 0.28f);
    const int x0 = q_ ? 10 : 12;
    if (p.brilho)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText(ft, "CIPHRA", static_cast<float>(x0), getHeight() * 0.5f + ft.getAscent() * 0.5f - 2.0f);
        juce::Path pt;
        ga.createPath(pt);
        juce::DropShadow(p.acc.withAlpha(0.5f), 8, {}).drawForPath(g, pt);
    }
    textoEsq(g, "CIPHRA", {x0, 0, 160, getHeight()}, ft, p.title);
    if (q_)
    {
        const float w = juce::GlyphArrangement::getStringWidth(ft, "CIPHRA");
        textoEsq(g, "-Q", {x0 + static_cast<int>(w), 0, 60, getHeight()}, t.f(Papel::Titulo, 16.0f, 700).withExtraKerningFactor(0.06f),
                 p.acc);
        textoEsq(g, u8("só MIDI"), rSoMidi_, t.f(Papel::Rotulo, 11.0f), p.ink2);
    }
    if (parado_)
    {
        // EstadoParado: "❙❙ Transporte parado" (500 11px --fLabel --ink2, borda --line).
        g.setColour(p.line);
        g.drawRoundedRectangle(rParado_.toFloat().reduced(0.5f), p.rad, 1.0f);
        g.setColour(p.ink2);
        g.setFont(t.f(Papel::Rotulo, 11.0f));
        g.drawText(rParado_.getWidth() >= 120 ? u8("❙❙ Transporte parado") : u8("❙❙ Parado"), rParado_,
                   juce::Justification::centred, false);
    }
    if (!q_)
        textoEsq(g, u8("Saída"), rSaida_, t.f(Papel::Rotulo, 11.0f), p.ink2);
    // CPU (Main: rótulo, barra 28 × 6, valor; alta = ⚠ + borda tracejada --warn, EstadoCPU).
    if (!rCpu_.isEmpty())
    {
        const auto r = rCpu_;
        const juce::Colour c = cpuAlta_ ? p.warn : p.ink;
        if (cpuAlta_)
        {
            juce::Path caixa, tr;
            caixa.addRoundedRectangle(r.toFloat().reduced(0.75f), p.rad);
            const float tracos[] = {4.0f, 3.0f};
            juce::PathStrokeType(1.5f).createDashedStroke(tr, caixa, tracos, 2);
            g.setColour(p.warn);
            g.fillPath(tr);
        }
        int x = r.getX() + 6;
        const auto fr = t.f(Papel::Rotulo, 11.0f);
        const juce::String rot = cpuAlta_ ? u8("⚠ CPU") : juce::String("CPU");
        textoEsq(g, rot, {x, r.getY(), 40, r.getHeight()}, fr, c);
        x += static_cast<int>(juce::GlyphArrangement::getStringWidth(fr, rot)) + 6;
        const juce::Rectangle<float> barra(static_cast<float>(x), r.getCentreY() - 3.0f, 28.0f, 6.0f);
        g.setColour(p.ink2);
        g.drawRect(barra, 1.0f);
        g.setColour(c);
        g.fillRect(barra.withWidth(std::max(2.0f, 28.0f * juce::jlimit(0.0f, 1.0f, cpu_))));
        textoEsq(g, textoCpu(), {x + 34, r.getY(), 40, r.getHeight()}, t.f(Papel::Numero, 12.0f), p.ink);
    }
    // Menu: três traços (svg do canvas).
    {
        const auto r = menu_.getBounds().toFloat();
        g.setColour(p.ink);
        for (int i = 0; i < 3; ++i)
        {
            const float yy = r.getCentreY() + (i - 1) * 3.0f;
            g.drawLine(r.getCentreX() - 5.0f, yy, r.getCentreX() + 5.0f, yy, 1.4f);
        }
    }
}

// ---- QUEDA ----

PainelQueda::PainelQueda(juce::AudioProcessorValueTreeState& apvts, bool q)
    : Secao("QUEDA", q ? 12.0f : 13.0f), apvts_(apvts), q_(q), avancado_(u8("Avançado ▸")),
      superficie_(apvts, id::quedaModo, u8("Superfície")), duracao_(apvts, id::quedaDuracao, u8("Duração"), q ? 40 : 48),
      restituicao_(apvts, id::quedaRestituicao, u8("Restituição"), q ? 40 : 48),
      quant_(apvts, id::quedaQuant, u8("Quantização"), q ? 40 : 48), inverter_(apvts, id::quedaInverter),
      peso_(apvts, id::quedaPeso), grade_(apvts, id::quedaGrade, true), gatilho_(apvts, id::quedaGatilho, false),
      deriva_(apvts, id::quedaDeriva, "Deriva"), relevo_(apvts, id::quedaMesaAmp, "Relevo da mesa"),
      mesaBeta_(apvts, id::quedaMesaBeta, u8("Mesa → restituição"))
{
    pad_ = q ? 10 : 12;
    avancado_.onClick = [this] {
        if (aoAvancado)
            aoAvancado();
    };
    // Ordem dos filhos = ordem de Tab dentro da seção (E7).
    addAndMakeVisible(avancado_);
    addAndMakeVisible(superficie_);
    addAndMakeVisible(duracao_);
    addAndMakeVisible(restituicao_);
    addAndMakeVisible(quant_);
    addAndMakeVisible(inverter_);
    addAndMakeVisible(peso_);
    addAndMakeVisible(grade_);
    addAndMakeVisible(gatilho_);
    if (!q_)
    {
        addChildComponent(deriva_);
        addChildComponent(relevo_);
        addChildComponent(mesaBeta_);
    }
    superficie_.aoMudar = [this](int) {
        resized();
        repaint();
    };
    inverter_.onStateChange = [this] { repaint(); };
}

void PainelQueda::resized()
{
    const int w = getWidth();
    const int p = pad_;
    avancado_.setBounds(w - p - 80, p - 4, 80, 18);
    if (q_)
    {
        // Q.dc.html: 222 px, padding 10, gap 8; segmentado 24; knobs 66 × 40; inverter 30 × 16; grade de 3.
        superficie_.setBounds(p, 30, w - 2 * p, 24);
        const int kw = 66;
        const int folga = (w - 2 * p - 3 * kw) / 2;
        duracao_.setBounds(p, 62, kw, 72);
        restituicao_.setBounds(p + kw + folga, 62, kw, 72);
        quant_.setBounds(p + 2 * (kw + folga), 62, kw, 72);
        inverter_.setBounds(p, 142, 30, 16);
        const int cw = (w - 2 * p - 12) / 3;
        peso_.setBounds(p, 196, cw, 22);
        grade_.setBounds(p + cw + 6, 196, cw, 22);
        gatilho_.setBounds(p + 2 * (cw + 6), 196, cw, 22);
        return;
    }
    // Main.dc.html: 248 × 388, padding 12, gap 8.
    superficie_.setBounds(p, 49, w - 2 * p, 28);
    const int kw = 72;
    const int folga = (w - 2 * p - 3 * kw) / 2;
    duracao_.setBounds(p, 85, kw, 82);
    restituicao_.setBounds(p + kw + folga, 85, kw, 82);
    quant_.setBounds(p + 2 * (kw + folga), 85, kw, 82);
    inverter_.setBounds(p, 175, 32, 18);
    peso_.setBounds(w - p - 76, 210, 76, 24);
    grade_.setBounds(w - p - 76, 240, 76, 24);
    gatilho_.setBounds(w - p - 76, 270, 76, 24);
    const bool c = caos();
    deriva_.setVisible(c);
    relevo_.setVisible(c);
    mesaBeta_.setVisible(c);
    const int y0 = getHeight() - p - 70 + 8;
    deriva_.setBounds(p + 8, y0, w - 2 * p - 16, 14);
    relevo_.setBounds(p + 8, y0 + 20, w - 2 * p - 16, 14);
    mesaBeta_.setBounds(p + 8, y0 + 40, w - 2 * p - 16, 14);
}

void PainelQueda::paint(juce::Graphics& g)
{
    Secao::paint(g);
    const auto& t = temaDe(*this);
    const auto& pa = t.p();
    const int p = pad_;
    const int w = getWidth();
    const bool inv = inverter_.getToggleState();
    if (q_)
    {
        textoEsq(g, "Inverter", {p + 38, 142, 60, 16}, t.f(Papel::Rotulo, 11.0f), pa.ink);
        textoEsq(g, inv ? "ligado" : "desligado", {p + 92, 142, 80, 16}, t.f(Papel::Rotulo, 10.0f, 400), pa.ink2);
        g.setColour(pa.line);
        g.fillRect(p, 168, w - 2 * p, 1);
        const int cw = (w - 2 * p - 12) / 3;
        const auto fr = t.f(Papel::Rotulo, 10.0f);
        textoEsq(g, "Peso", {p, 180, cw, 12}, fr, pa.ink2);
        textoEsq(g, "Grade", {p + cw + 6, 180, cw, 12}, fr, pa.ink2);
        textoEsq(g, "Gatilho", {p + 2 * (cw + 6), 180, cw, 12}, fr, pa.ink2);
        return;
    }
    textoEsq(g, u8("Superfície"), {p, 33, 120, 12}, t.f(Papel::Rotulo, 11.0f), pa.ink2);
    textoEsq(g, "Inverter", {p + 40, 175, 60, 18}, t.f(Papel::Rotulo, 12.0f), pa.ink);
    textoEsq(g, inv ? u8("ligado · rolo acelera") : u8("desligado · rolo desacelera"), {p + 96, 175, 130, 18},
             t.f(Papel::Rotulo, 11.0f, 400), pa.ink2);
    g.setColour(pa.line);
    g.fillRect(p, 201, w - 2 * p, 1);
    const auto fr = t.f(Papel::Rotulo, 12.0f);
    textoEsq(g, "Peso", {p, 210, 100, 24}, fr, pa.ink);
    textoEsq(g, "Grade", {p, 240, 100, 24}, fr, pa.ink);
    textoEsq(g, "Gatilho", {p, 270, 100, 24}, fr, pa.ink);
    if (!caos())
    {
        // Plana: caixa tracejada explicando os controles do Caos (Main.dc.html).
        const juce::Rectangle<float> r(static_cast<float>(p), static_cast<float>(getHeight() - p - 46),
                                       static_cast<float>(w - 2 * p), 46.0f);
        juce::Path caixa, tr;
        caixa.addRoundedRectangle(r.reduced(0.5f), pa.rad);
        const float tracos[] = {4.0f, 3.0f};
        juce::PathStrokeType(1.0f).createDashedStroke(tr, caixa, tracos, 2);
        g.setColour(pa.ink2);
        g.fillPath(tr);
        const auto ri = r.reduced(8.0f).toNearestInt();
        textoEsq(g, u8("Deriva · Relevo da mesa · Mesa → restituição"), ri.withHeight(13), t.f(Papel::Rotulo, 11.0f), pa.dis);
        textoEsq(g, u8("Só em Caos: o chão passa a ser a imagem."), ri.withTrimmedTop(17).withHeight(13),
                 t.f(Papel::Rotulo, 11.0f, 400), pa.ink2);
    }
    else
    {
        const juce::Rectangle<float> r(static_cast<float>(p), static_cast<float>(getHeight() - p - 70),
                                       static_cast<float>(w - 2 * p), 70.0f);
        g.setColour(pa.accSoft);
        g.fillRoundedRectangle(r, pa.rad);
        g.setColour(pa.acc);
        g.drawRoundedRectangle(r.reduced(0.5f), pa.rad, 1.0f);
    }
}

// ---- GOLPE ----

PainelGolpe::PainelGolpe(FonteEditor& f)
    : Secao("GOLPE"), f_(f), ganho_(f.apvts(), id::golpeGanho), afinacao_(f.apvts(), id::golpeAfinacao),
      varAltura_(f.apvts(), id::golpeVarCents), varInicio_(f.apvts(), id::golpeVarInicioMs)
{
    addAndMakeVisible(ganho_);
    addAndMakeVisible(amostra_);
    addAndMakeVisible(afinacao_);
    addAndMakeVisible(varAltura_);
    addAndMakeVisible(varInicio_);
    atualizar();
}

void PainelGolpe::atualizar()
{
    const double d = f_.duracaoAmostra();
    const double fs = f_.fsAmostra();
    amostra_.definir(u8("amostra padrão"), comVirgula(d, 2) + u8(" s · ") + comVirgula(fs / 1000.0, std::fmod(fs, 1000.0) > 0.5 ? 1 : 0) + " kHz",
                     u8("carga de amostra no 05-07"));
}

void PainelGolpe::resized()
{
    // Main.dc.html: padding 10 12, gap 8; Ganho 62 × 22; amostra 36 px; grade de 3.
    const int w = getWidth();
    ganho_.setBounds(w - 12 - 62, 6, 62, 22);
    amostra_.setBounds(12, 36, w - 24, 36);
    const int cw = (w - 24 - 12) / 3;
    afinacao_.setBounds(12, 96, cw, 22);
    varAltura_.setBounds(12 + cw + 6, 96, cw, 22);
    varInicio_.setBounds(12 + 2 * (cw + 6), 96, cw, 22);
}

void PainelGolpe::paint(juce::Graphics& g)
{
    pad_ = 12;
    const auto& t = temaDe(*this);
    t.painel(g, getLocalBounds().toFloat());
    t.tituloSecao(g, titulo_, {12, 8, 100, 17});
    const auto& p = t.p();
    const int w = getWidth();
    g.setFont(t.f(Papel::Rotulo, 11.0f));
    g.setColour(p.ink2);
    g.drawText("Ganho", w - 12 - 62 - 46, 6, 40, 22, juce::Justification::centredRight, false);
    const int cw = (w - 24 - 12) / 3;
    const auto fr = t.f(Papel::Rotulo, 11.0f);
    textoEsq(g, u8("Afinação"), {12, 80, cw, 13}, fr, p.ink2);
    textoEsq(g, u8("Var. altura"), {12 + cw + 6, 80, cw, 13}, fr, p.ink2);
    textoEsq(g, u8("Var. início"), {12 + 2 * (cw + 6), 80, cw, 13}, fr, p.ink2);
}

// ---- ROLO ----

PainelRolo::PainelRolo(FonteEditor& f, bool q) : Secao("ROLO", q ? 12.0f : 13.0f), f_(f), q_(q)
{
    pad_ = 10;
    setWantsKeyboardFocus(false);
    perfil_ = f_.perfilImagem(64);
}

void PainelRolo::resized()
{
    if (q_)
    {
        rTraj_ = {10, 28, getWidth() - 20, 150};
        rTempo_ = {10, 184, getWidth() - 20, 40};
        return;
    }
    // Main.dc.html: rótulo de 36 px + área 404 × 108; linha do tempo 404 × 22.
    rTraj_ = {46, 29, 404, 108};
    rTempo_ = {46, 143, 404, 22};
}

double PainelRolo::xDoIndice(int indice) const
{
    if (molde_.n == 0 || indice < 0)
        return 0.0;
    const auto k = static_cast<std::size_t>(std::min<int>(indice, molde_.n - 1));
    const double t = molde_.g[k].t;
    return valor(f_.apvts(), id::quedaInverter) > 0.5f ? 1.0 - t : t;
}

void PainelRolo::atualizar()
{
    auto& al = f_.alimento();
    if (al.moldes().atualizar())
    {
        molde_ = al.moldes().leitura();
        perfil_ = f_.perfilImagem(64);
    }
    const double Ls = al.duracaoRoloAmostras();
    GolpeUi g;
    int n = 0;
    while (n < 512 && al.receber(g)) // limite por tique: a UI nunca trava (EstadoCPU)
    {
        ++n;
        ++recebidos_;
        auto& r = rolos_[static_cast<std::size_t>(std::min<int>(g.rolo, queda::ROLOS_MAX - 1))];
        if (!r.ativo || static_cast<int>(g.indice) <= r.ultimoIndice)
        {
            // Primeiro golpe visto deste rolo (o slot recomeça no índice 0, ou foi reaproveitado).
            r.ativo = true;
            r.a0 = g.amostra;
            r.x0 = xDoIndice(g.indice);
            r.marcas.clear();
        }
        r.ultimoIndice = g.indice;
        r.ultimoTempo = agora();
        const double x = Ls > 0.0 ? r.x0 + static_cast<double>(g.amostra - r.a0) / Ls : xDoIndice(g.indice);
        if (r.marcas.size() < queda::K_MAX)
            r.marcas.push_back({x, g.v, g.velocity});
        roloAtual_ = g.rolo;
    }
    // Rolos sem golpe há mais de L + 2 s somem (os anteriores ficam "vazados" e somem em 2 s, Notas).
    const double tNow = agora();
    const double durS = Ls > 0.0 && al.fs() > 0.0 ? Ls / al.fs() : 2.0;
    for (auto& r : rolos_)
        if (r.ativo && tNow - r.ultimoTempo > durS + 2.0)
            r.ativo = false;
    repaint();
}

int PainelRolo::golpesNoRoloAtual() const
{
    if (roloAtual_ < 0)
        return 0;
    return static_cast<int>(rolos_[static_cast<std::size_t>(roloAtual_)].marcas.size());
}

std::vector<double> PainelRolo::xsRoloAtual() const
{
    std::vector<double> xs;
    if (roloAtual_ >= 0)
        for (const auto& m : rolos_[static_cast<std::size_t>(roloAtual_)].marcas)
            xs.push_back(m.x);
    return xs;
}

juce::String PainelRolo::info() const
{
    // "21 golpes · 1,90 s · Plana · 120 BPM" (Main.dc.html, rolInfo).
    auto& al = f_.alimento();
    auto& a = f_.apvts();
    const double fs = al.fs();
    const double Ls = al.duracaoRoloAmostras();
    juce::String s = juce::String(molde_.n) + " golpes";
    if (Ls > 0.0 && fs > 0.0)
        s << u8(" · ") << comVirgula(Ls / fs, 2) << " s";
    if (!q_)
        s << u8(" · ") << (valor(a, id::quedaModo) > 0.5f ? "Caos" : "Plana");
    if (valor(a, id::quedaSync) > 0.5f && Ls > 0.0 && fs > 0.0)
    {
        // BPM = 60 · (L em semínimas) / (L em s), compasso de 4 semínimas [recomendação: 4/4].
        const double L = duracaoCompassos(valor(a, id::quedaDuracao)) * 4.0;
        s << u8(" · ") << juce::roundToInt(60.0 * L / (Ls / fs)) << " BPM";
    }
    return s;
}

void PainelRolo::desenharTrajetoria(juce::Graphics& g, juce::Rectangle<float> r) const
{
    // Trajetória balística a partir do Molde: queda livre de H até t₀ e arcos entre golpes com pico
    // H·(Δt/(2·t₀))² (mesmo g em todo o rolo; SPEC §3.1, forma fechada). Caos: chão = perfil da imagem na
    // posição x do golpe (MESA, SPEC §3.2), com relevo de 22 px como no canvas (REL).
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    const bool caos = valor(f_.apvts(), id::quedaModo) > 0.5f && !perfil_.empty();
    const bool inv = valor(f_.apvts(), id::quedaInverter) > 0.5f;
    const float W = r.getWidth();
    const float base = r.getBottom() - (q_ ? 10.0f : 8.0f); // linha do chão (canvas G = 100 de 108)
    const float H = base - r.getY() - 2.0f;
    const float rel = q_ ? 0.0f : 22.0f;
    const auto chao = [&](float x) {
        if (!caos)
            return 0.0f;
        const float u = juce::jlimit(0.0f, 0.9999f, x) * static_cast<float>(perfil_.size() - 1);
        const auto i = static_cast<std::size_t>(u);
        const float fr = u - static_cast<float>(i);
        return (perfil_[i] * (1.0f - fr) + perfil_[std::min(i + 1, perfil_.size() - 1)] * fr) * rel;
    };
    // Chão.
    if (!caos)
        t.hachurar(g, {r.getX(), base, W, 8.0f}, p.hachura, p.grade ? 5.0f : 3.0f);
    else
    {
        juce::Path solo;
        solo.startNewSubPath(r.getX(), base - chao(0.0f));
        for (int i = 1; i <= 100; ++i)
            solo.lineTo(r.getX() + W * i / 100.0f, base - chao(i / 100.0f));
        juce::Path cheio(solo);
        cheio.lineTo(r.getRight(), r.getBottom());
        cheio.lineTo(r.getX(), r.getBottom());
        cheio.closeSubPath();
        g.setColour(p.chao);
        g.fillPath(cheio);
        g.setColour(p.ink2);
        g.strokePath(solo, juce::PathStrokeType(1.0f));
    }
    if (molde_.n == 0)
        return;
    const int n = molde_.n;
    const auto tx = [&](int k) {
        const double tt = molde_.g[static_cast<std::size_t>(k)].t;
        return static_cast<float>(inv ? 1.0 - tt : tt);
    };
    const auto xPix = [&](float u) { return r.getX() + u * W; };
    const double t0 = std::max(1e-6, inv ? 1.0 - static_cast<double>(tx(n - 1)) : static_cast<double>(tx(0)));
    juce::Path traj;
    // Primeiro golpe no tempo (sem inversão: k = 0; invertido: k = n − 1 vira o último no tempo).
    std::vector<int> ordem(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        ordem[static_cast<std::size_t>(i)] = inv ? n - 1 - i : i;
    const float x0 = tx(ordem[0]);
    const float yChao0 = base - chao(static_cast<float>(molde_.g[static_cast<std::size_t>(ordem[0])].x));
    if (!inv)
    {
        traj.startNewSubPath(xPix(0.0f), base - H);
        for (int s = 1; s <= 24; ++s)
        {
            const float u = x0 * s / 24.0f;
            const float frac = u / x0;
            traj.lineTo(xPix(u), (base - H) + (yChao0 - (base - H)) * frac * frac);
        }
    }
    else
        traj.startNewSubPath(xPix(x0), yChao0);
    for (int i = 0; i + 1 < n; ++i)
    {
        const int a = ordem[static_cast<std::size_t>(i)], b = ordem[static_cast<std::size_t>(i + 1)];
        const float xa = tx(a), xb = tx(b);
        const float ya = base - chao(static_cast<float>(molde_.g[static_cast<std::size_t>(a)].x));
        const float yb = base - chao(static_cast<float>(molde_.g[static_cast<std::size_t>(b)].x));
        const double dt = std::abs(static_cast<double>(xb - xa));
        const float pico = static_cast<float>(std::min<double>(H, H * (dt / (2.0 * t0)) * (dt / (2.0 * t0))));
        const int passos = std::max(2, static_cast<int>((xb - xa) * W / 3.0f));
        for (int s = 1; s <= passos; ++s)
        {
            const float u = static_cast<float>(s) / static_cast<float>(passos);
            const float y = ya + (yb - ya) * u - pico * 4.0f * u * (1.0f - u);
            traj.lineTo(xPix(xa + (xb - xa) * u), y);
        }
    }
    juce::Path traco;
    juce::PathStrokeType(1.5f).createStrokedPath(traco, traj);
    t.brilho(g, traco, 3.0f, 0.75f);
    g.setColour(p.traj);
    g.fillPath(traco);
    // Golpes: círculo de 3 + 6·v px no chão (canvas: size = 3 + 6·vel/v0), com brilho.
    for (int k = 0; k < n; ++k)
    {
        const auto& gk = molde_.g[static_cast<std::size_t>(k)];
        const float sz = 3.0f + 6.0f * juce::jlimit(0.0f, 1.0f, gk.v);
        const float cx = xPix(tx(k)), cy = base - chao(static_cast<float>(gk.x));
        juce::Path c;
        c.addEllipse(cx - sz * 0.5f, cy - sz * 0.5f, sz, sz);
        t.brilho(g, c, 6.0f);
        g.setColour(p.acc);
        g.fillPath(c);
    }
    // Corpo (12 px, borda 2 px --ink): posição pelo relógio da UI desde o último golpe do rolo atual.
    float ux = 0.0f;
    if (roloAtual_ >= 0 && rolos_[static_cast<std::size_t>(roloAtual_)].ativo && !rolos_[static_cast<std::size_t>(roloAtual_)].marcas.empty())
    {
        const auto& ro = rolos_[static_cast<std::size_t>(roloAtual_)];
        const double Ls = f_.alimento().duracaoRoloAmostras();
        const double fs = f_.alimento().fs();
        const double dt = agora() - ro.ultimoTempo;
        ux = static_cast<float>(juce::jlimit(0.0, 1.0, ro.marcas.back().x + (Ls > 0.0 ? dt * fs / Ls : 0.0)));
    }
    // Altura do corpo na trajetória: o y do caminho na abscissa ux (procura linear no Path achatado).
    float cy = base - H;
    {
        juce::PathFlatteningIterator it(traj);
        float melhor = 1e9f;
        while (it.next())
        {
            const float d = std::abs(it.x2 - xPix(ux));
            if (d < melhor)
            {
                melhor = d;
                cy = it.y2;
            }
        }
    }
    const juce::Rectangle<float> corpo(xPix(ux) - 6.0f, cy - 6.0f, 12.0f, 12.0f);
    juce::Path pc;
    pc.addEllipse(corpo);
    t.brilho(g, pc);
    g.setColour(p.panel);
    g.fillEllipse(corpo);
    g.setColour(p.ink);
    g.drawEllipse(corpo.reduced(1.0f), 2.0f);
}

void PainelRolo::desenharLinhaTempo(juce::Graphics& g, juce::Rectangle<float> r) const
{
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    auto& a = f_.apvts();
    if (q_)
    {
        // Q.dc.html: barras de velocity (altura ∝ velocity MIDI), base com borda --line.
        g.setColour(p.line);
        g.fillRect(r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);
        g.setColour(p.ink2);
        g.setFont(t.f(Papel::Numero, 10.0f, 400));
        g.drawText("velocity", r.withHeight(11.0f), juce::Justification::topLeft, false);
    }
    else
    {
        g.setColour(p.line);
        g.drawHorizontalLine(static_cast<int>(r.getY()), r.getX(), r.getRight());
        g.drawHorizontalLine(static_cast<int>(r.getBottom()) - 1, r.getX(), r.getRight());
        // Grade: L em semínimas / passo da grade (só com sync; sem sync a grade não tem relação com L).
        if (valor(a, id::quedaSync) > 0.5f)
        {
            const double L = duracaoCompassos(valor(a, id::quedaDuracao)) * 4.0;
            const double passo = gradePpq(inteiro(a, id::quedaGrade));
            const int div = passo > 0.0 ? static_cast<int>(std::lround(L / passo)) : 0;
            if (div > 0 && div <= 256)
                for (int i = 0; i <= div; ++i)
                    g.fillRect(r.getX() + r.getWidth() * static_cast<float>(i) / static_cast<float>(div), r.getY(), 1.0f,
                               r.getHeight());
        }
    }
    for (std::size_t ri = 0; ri < rolos_.size(); ++ri)
    {
        const auto& ro = rolos_[ri];
        if (!ro.ativo)
            continue;
        const bool atual = static_cast<int>(ri) == roloAtual_;
        for (const auto& m : ro.marcas)
        {
            if (m.x < 0.0 || m.x > 1.0)
                continue;
            const float x = r.getX() + static_cast<float>(m.x) * r.getWidth();
            if (q_)
            {
                const float h = (r.getHeight() - 12.0f) * static_cast<float>(m.vel) / 127.0f;
                g.setColour(p.acc.withAlpha(atual ? 0.85f : 0.35f));
                g.fillRect(x - 1.5f, r.getBottom() - 1.0f - h, 3.0f, h);
            }
            else
            {
                // Marca 2 × 8 px, opacidade 0,35 + 0,65·v (canvas); rolos anteriores vazados.
                const float op = 0.35f + 0.65f * juce::jlimit(0.0f, 1.0f, m.v);
                g.setColour(p.acc.withAlpha(op));
                if (atual)
                    g.fillRect(x - 1.0f, r.getY() + 6.0f, 2.0f, 8.0f);
                else
                    g.drawRect(x - 1.5f, r.getY() + 6.0f, 3.0f, 8.0f, 1.0f);
            }
        }
    }
}

void PainelRolo::paint(juce::Graphics& g)
{
    Secao::paint(g);
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    auto& al = f_.alimento();
    // Rolos simultâneos: 4 quadrados de 8 px; ativo cheio (com brilho), os outros vazados.
    const int ativos = juce::jlimit(0, queda::ROLOS_MAX, al.rolosAtivos());
    const int qx = q_ ? 70 : 76;
    for (int i = 0; i < queda::ROLOS_MAX; ++i)
    {
        const juce::Rectangle<float> rq(static_cast<float>(qx + i * 11), 12.0f, 8.0f, 8.0f);
        if (i < ativos)
        {
            juce::Path pq;
            pq.addRectangle(rq);
            t.brilho(g, pq);
            g.setColour(p.acc);
            g.fillRect(rq);
        }
        else
        {
            g.setColour(p.ink2);
            g.drawRect(rq, 1.0f);
        }
    }
    g.setColour(p.ink2);
    g.setFont(t.f(Papel::Numero, q_ ? 10.0f : 11.0f));
    g.drawText(info(), getWidth() - 270, 8, 260, 14, juce::Justification::centredRight, false);
    const bool parado = al.transporte() == 2;
    const float dim = parado ? 0.45f : 1.0f; // EstadoParado: esmaecido
    {
        // Esmaecido com camada de transparência (setOpacity seria sobrescrito por cada setColour).
        juce::Graphics::ScopedSaveState s(g);
        if (parado)
            g.beginTransparencyLayer(dim);
        if (!q_)
        {
            textoEsq(g, "altura", {10, rTraj_.getY(), 36, 14}, t.f(Papel::Rotulo, 10.0f, 400), p.ink2);
            auto* grade = dynamic_cast<juce::AudioParameterChoice*>(f_.apvts().getParameter(id::quedaGrade));
            textoEsq(g, grade != nullptr ? grade->getCurrentChoiceName() : juce::String(), {10, rTempo_.getY(), 36, rTempo_.getHeight()},
                     t.f(Papel::Numero, 10.0f, 400), p.ink2);
        }
        {
            juce::Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(rTraj_.expanded(0, 2)); // a trajetória não invade o título
            desenharTrajetoria(g, rTraj_.toFloat());
        }
        desenharLinhaTempo(g, rTempo_.toFloat());
        if (parado)
            g.endTransparencyLayer();
    }
    if (q_)
    {
        // Rodapé do Q: Nota (gatilho Transporte = 36, ADR-024) e velocities do rolo atual.
        int vmax = 0, vmin = 127;
        if (roloAtual_ >= 0)
            for (const auto& m : rolos_[static_cast<std::size_t>(roloAtual_)].marcas)
            {
                vmax = std::max<int>(vmax, m.vel);
                vmin = std::min<int>(vmin, m.vel);
            }
        juce::String s = vmax > 0 ? u8("Vel. ") + juce::String(vmax) + u8(" → ") + juce::String(vmin) : u8("Vel. —");
        textoEsq(g, s, {10, getHeight() - 22, getWidth() - 20, 14}, t.f(Papel::Numero, 11.0f), p.ink);
    }
    if (parado)
    {
        // EstadoParado (Main.dc.html): aviso sobre o último rolo, que fica esmaecido embaixo.
        const juce::Rectangle<int> caixa((getWidth() - 260) / 2, q_ ? 70 : 62, 260, 52);
        g.setColour(p.panel);
        g.fillRoundedRectangle(caixa.toFloat(), p.rad);
        g.setColour(p.ink2);
        g.drawRoundedRectangle(caixa.toFloat().reduced(0.5f), p.rad, 1.0f);
        textoEsq(g, "Transporte parado", caixa.reduced(12, 10).withHeight(14), t.f(Papel::Rotulo, 12.0f, 600), p.ink);
        const bool nota = valor(f_.apvts(), id::quedaGatilho) < 0.5f;
        g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
        g.setColour(p.ink2);
        g.drawFittedText(nota ? u8("Gatilho em Nota: toque uma nota para soltar o corpo. Abaixo, o último rolo.")
                              : u8("Gatilho em Transporte: espera o play."),
                         caixa.reduced(12, 10).withTrimmedTop(17), juce::Justification::topLeft, 2);
    }
}

// ---- LUPA ----

PainelLupa::PainelLupa(FonteEditor& f) : Secao("LUPA"), f_(f)
{
    pad_ = 10;
    addAndMakeVisible(leg_);
    addAndMakeVisible(ocu_);
    addAndMakeVisible(mar_);
    atualizar();
}

void PainelLupa::resized()
{
    // Main.dc.html: medidores de 112 px a partir de x = 36 + padding, gap 12, no rodapé da seção.
    const int y = getHeight() - 10 - 40;
    // Três medidores de 124 px (o canvas tem dois de 112; a Margem entra como terceiro, ADR-029).
    leg_.setBounds(46, y, 124, 40);
    ocu_.setBounds(46 + 136, y, 124, 40);
    mar_.setBounds(46 + 272, y, 124, 40);
}

void PainelLupa::paint(juce::Graphics& g)
{
    Secao::paint(g);
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    // Área reservada da LUPA (404 × 184, --slide + --noise; Main.dc.html). Conteúdo no 05-07.
    const juce::Rectangle<float> r(46.0f, 60.0f, 404.0f, static_cast<float>(getHeight()) - 60.0f - 64.0f);
    g.setColour(p.slide);
    g.fillRect(r);
    g.setColour(p.fundoLinha.withMultipliedAlpha(1.8f));
    for (float y = r.getY(); y < r.getBottom(); y += 3.0f)
        g.fillRect(r.getX(), y, r.getWidth(), 1.0f);
    g.setColour(p.line);
    g.drawRect(r, 1.0f);
    g.setColour(p.ink2);
    g.setFont(t.f(Papel::Rotulo, 12.0f, 600));
    g.drawText(u8("LUPA no plano 05-07"), r.withTrimmedBottom(r.getHeight() * 0.5f).toNearestInt(),
               juce::Justification::centredBottom, false);
    g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
    g.drawText(u8("N, Enquadrar, Contraste e Normalizar por fileira"), r.withTrimmedTop(r.getHeight() * 0.5f + 4.0f).toNearestInt(),
               juce::Justification::centredTop, false);
}

void PainelLupa::atualizar()
{
    // Medidores ao vivo (ADR-028/029). Números do seqlock do Medidor, nunca no audio thread (RT-28).
    const auto n = f_.numerosMedidor();
    const double fs = f_.taxaAmostragem();
    // Troca de CHAVE: o Medidor recebe o N1 pedido na hora, mas a ImageTable nova chega depois (pendência do
    // 05-05). Mostra "medindo" até a janela publicada terminar 8 s depois da troca.
    auto& a = f_.apvts();
    const std::array<float, 4> ch{valor(a, id::tintaChaveN1), valor(a, id::tintaM), valor(a, id::tintaFLo),
                                  valor(a, id::tintaLinhas)};
    if (ch != chaveVista_)
    {
        if (chaveVista_ != std::array<float, 4>{})
            marcaTroca_ = f_.amostrasMedidor();
        chaveVista_ = ch;
    }
    const auto janela8s = static_cast<std::int64_t>(8.0 * (fs > 0.0 ? fs : 48000.0));
    const bool trocando = marcaTroca_ >= 0 && n.fimJanela < marcaTroca_ + janela8s;
    if (!trocando)
        marcaTroca_ = -1;
    const bool medindo = !n.valido || trocando;
    const juce::String traco = u8("—");
    if (medindo)
    {
        const juce::String sub = trocando ? u8("medindo · CHAVE nova") : u8("medindo · janela de 8 s");
        leg_.definir(false, 0.0f, -1.0f, false, traco, sub, "Legibilidade: medindo");
        ocu_.definir(false, 0.0f, -1.0f, false, traco, sub, u8("Ocultação: medindo"));
        mar_.definir(false, 0.0f, -1.0f, false, traco, sub, "Margem: medindo");
        return;
    }
    if (n.rhoValido)
    {
        const auto rho1 = static_cast<float>(n.rho1), rho2 = static_cast<float>(n.rho2);
        leg_.definir(true, std::max(0.0f, rho1), -1.0f, false, u8("ρ ") + comVirgula(rho1, 2), u8("com a CHAVE · 8 s"),
                     "Legibilidade: rho " + comVirgula(rho1, 2) + " com a CHAVE");
        // Sem limiar com fonte para "visível no comum": a Ocultação não entra em alerta [pendente].
        ocu_.definir(true, std::max(0.0f, rho2), -1.0f, false, u8("ρ ") + comVirgula(rho2, 2), u8("no comum · menor = oculta"),
                     u8("Ocultação: rho ") + comVirgula(rho2, 2) + u8(" no comum, N ") + juce::String(tinta::N2_REF));
    }
    else
    {
        leg_.definir(false, 0.0f, -1.0f, false, traco, u8("sem coluna da imagem"), u8("Legibilidade: sem coluna da imagem na janela"));
        ocu_.definir(false, 0.0f, -1.0f, false, traco, u8("sem coluna da imagem"), u8("Ocultação: sem coluna da imagem na janela"));
    }
    if (n.margemValida)
    {
        // Margem (ADR-028): p5 em dB (positivo = abaixo do limiar) e fração de quadros com NMR > 1,5 dB (Kabal
        // eq. 118). Alerta (⚠, tracejado) com qualquer quadro perturbado: o critério do AC-E1a (ADR-020) é 0.
        const auto fr = static_cast<float>(n.fracaoPerturbada);
        const bool alerta = fr > 0.0f;
        const juce::String sinal = n.margemP5Db >= 0.0 ? "+" : u8("−");
        const juce::String v = (alerta ? u8("⚠ ") : juce::String()) + sinal + comVirgula(std::abs(n.margemP5Db), 1) + " dB";
        const juce::String pct = juce::String(juce::roundToInt(fr * 100.0f)) + " %";
        const juce::String sub = alerta ? pct + u8(" perturbado") : pct + u8(" perturbado · abaixo do limiar");
        mar_.definir(true, fr, -1.0f, alerta, v, sub,
                     "Margem de mascaramento: p5 " + sinal + comVirgula(std::abs(n.margemP5Db), 1) + " dB, " + pct +
                         u8(" dos quadros perturbados"));
    }
    else
        mar_.definir(false, 0.0f, -1.0f, false, traco, fs > 0.0 && std::abs(fs - 48000.0) > 0.5 ? u8("só a 48 kHz") : u8("sem portador"),
                     fs > 0.0 && std::abs(fs - 48000.0) > 0.5 ? u8("Margem: calculada só a 48 kHz")
                                                             : u8("Margem: sem cálculo nesta janela"));
}

// ---- TINTA ----

PainelTinta::PainelTinta(FonteEditor& f)
    : Secao("TINTA"), f_(f), avancado_(u8("Avançado ▸")), escrita_(f.apvts(), id::tintaModo, "Escrita", 2, 4),
      fLo_(f.apvts(), id::tintaFLo, "Linha mais grave", 44), colunas_(f.apvts(), id::tintaColunasPorS, "Colunas/s", 44),
      pincel_(f.apvts(), id::tintaPincel, "PINCEL", 44), veu_(f.apvts(), id::tintaVeu, u8("VÉU"), 44)
{
    avancado_.onClick = [this] {
        if (aoAvancado)
            aoAvancado();
    };
    addAndMakeVisible(avancado_);
    addAndMakeVisible(imagem_);
    addAndMakeVisible(escrita_);
    addAndMakeVisible(fLo_);
    addAndMakeVisible(colunas_);
    addAndMakeVisible(pincel_);
    addAndMakeVisible(veu_);
    corrigir_.setClickingTogglesState(false);
    corrigir_.onClick = [this] {
        // Correção em um clique (EstadoInviavel): N1 = 16384, a CHAVE (ADR-008).
        if (auto* p = f_.apvts().getParameter(id::tintaChaveN1))
            p->setValueNotifyingHost(p->convertTo0to1(1.0f));
        atualizar();
    };
    abrirAvancado_.setButtonText(u8("Abrir Avançado"));
    abrirAvancado_.onClick = [this] {
        if (aoAvancado)
            aoAvancado();
    };
    addChildComponent(corrigir_);
    addChildComponent(abrirAvancado_);
    imagem_.larguraMiniatura = 48;
    imagem_.miniatura = [this](juce::Graphics& g, juce::Rectangle<int> r) {
        const auto& t = temaDe(*this);
        const auto q = r.withHeight(48);
        if (mini_.isValid())
            g.drawImage(mini_, q.toFloat());
        g.setColour(t.p().line);
        g.drawRect(q, 1);
        if (valor(f_.apvts(), id::quedaModo) > 0.5f && !perfil_.empty())
        {
            // Caos: perfil da mesa sob a miniatura ("perfil = mesa ↓").
            const juce::Rectangle<float> rp(static_cast<float>(q.getX()), static_cast<float>(q.getBottom() + 3), 48.0f, 14.0f);
            juce::Path pp;
            pp.startNewSubPath(rp.getX(), rp.getBottom());
            for (std::size_t i = 0; i < perfil_.size(); ++i)
                pp.lineTo(rp.getX() + rp.getWidth() * static_cast<float>(i) / static_cast<float>(perfil_.size() - 1),
                          rp.getBottom() - perfil_[i] * rp.getHeight());
            pp.lineTo(rp.getRight(), rp.getBottom());
            pp.closeSubPath();
            g.setColour(t.p().acc.withAlpha(0.35f));
            g.fillPath(pp);
        }
    };
    escrita_.aoMudar = [this](int) { atualizar(); };
    atualizar();
}

void PainelTinta::atualizar()
{
    auto& a = f_.apvts();
    const auto c = chaveDe(a);
    const double fs = f_.taxaAmostragem() > 0.0 ? f_.taxaAmostragem() : tinta::FS_REF;
    const auto erro = tinta::validar(c, fs);
    const bool inv = erro != tinta::ErroChave::Ok;
    if (inv != inviavel_)
    {
        inviavel_ = inv;
        resized();
    }
    tinta::Chave ch16 = c;
    ch16.n1 = 16384;
    const bool corrigivel = tinta::validar(ch16, fs) == tinta::ErroChave::Ok && c.n1 != 16384;
    corrigir_.setButtonText(u8("Usar N1 = 16384 (δ ") + comVirgula(ch16.delta(), 2) + " Hz)");
    corrigir_.setEnabled(corrigivel);
    if (erro == tinta::ErroChave::DeltaInviavel)
        textoInviavel_ = u8("Com N1 = ") + juce::String(c.n1) + u8(" e N2 = ") + juce::String(tinta::N2_REF) +
                         u8(" nenhum δ separa as linhas: a imagem não seria legível em nenhuma lente.");
    else if (erro == tinta::ErroChave::AcimaDeNyquist)
        textoInviavel_ = u8("A linha mais aguda + δ/2 passa de fs/2: abaixe a linha mais grave ou as fileiras.");
    else
        textoInviavel_ = u8("Combinação da CHAVE fora das faixas de PARAMS.");
    const bool positivo = inteiro(a, id::tintaModo) == 1;
    veu_.setEnabled(positivo);
    veu_.definirNota(positivo ? juce::String() : u8("só em Positivo"));
    const int R = c.linhas;
    banda_ = juce::String(juce::roundToInt(c.frequencia(0))) + u8("–") + juce::String(juce::roundToInt(c.frequencia(R - 1))) + " Hz";
    delta_ = inv ? u8("— inviável") : comVirgula(c.delta(), 2) + " Hz";
    const auto tam = f_.tamanhoImagem();
    const int C = std::min(std::max(tam.x, 1), tinta::C_MAX);
    const double cps = valor(a, id::tintaColunasPorS);
    imagemTxt_ = juce::String(C) + u8(" ÷ ") + comVirgula(cps, cps < 10.0 ? 2 : 1).trimCharactersAtEnd("0").trimCharactersAtEnd(",") +
                 u8(" col/s = ") + comVirgula(C / std::max(cps, 1e-9), 0) + " s";
    mini_ = f_.miniaturaImagem(48);
    perfil_ = f_.perfilImagem(48);
    const bool caos = valor(a, id::quedaModo) > 0.5f;
    imagem_.definir(f_.imagemDoUsuario() ? u8("imagem do usuário") : u8("rosto64 (padrão)"),
                    juce::String(tam.y) + u8(" fileiras\n× ") + juce::String(tam.x) + " colunas",
                    caos ? u8("perfil = mesa ↓") : u8("carga de imagem no 05-07"));
    repaint();
}

void PainelTinta::resized()
{
    const int w = getWidth();
    const int p = 12;
    avancado_.setBounds(w - p - 80, p - 4, 80, 18);
    imagem_.setBounds(p, 33, w - 2 * p, 84);
    escrita_.setBounds(p, 141, w - 2 * p, 56);
    const bool vis = !inviavel_;
    for (auto* k : {&fLo_, &colunas_, &pincel_, &veu_})
        k->setVisible(vis);
    corrigir_.setVisible(inviavel_);
    abrirAvancado_.setVisible(inviavel_);
    const int cw = (w - 2 * p) / 2;
    fLo_.setBounds(p, 207, cw, 92);
    colunas_.setBounds(p + cw, 207, cw, 92);
    pincel_.setBounds(p, 307, cw, 92);
    veu_.setBounds(p + cw, 307, cw, 92);
    corrigir_.setBounds(p + 10, 207 + 92, w - 2 * p - 20, 26);
    abrirAvancado_.setBounds(p + 10, 207 + 124, w - 2 * p - 20, 26);
}

void PainelTinta::paint(juce::Graphics& g)
{
    Secao::paint(g);
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    const int w = getWidth();
    textoEsq(g, "Escrita", {12, 125, 100, 12}, t.f(Papel::Rotulo, 11.0f), p.ink2);
    if (inviavel_)
    {
        // EstadoInviavel: caixa role="alert" tracejada --warn com a correção em um clique.
        const juce::Rectangle<float> r(12.0f, 207.0f, static_cast<float>(w - 24), 160.0f);
        juce::Path caixa, tr;
        caixa.addRoundedRectangle(r.reduced(0.75f), p.rad);
        g.setColour(p.warnSoft);
        g.fillPath(caixa);
        const float tracos[] = {4.0f, 3.0f};
        juce::PathStrokeType(1.5f).createDashedStroke(tr, caixa, tracos, 2);
        g.setColour(p.warn);
        g.fillPath(tr);
        textoEsq(g, u8("⚠ TINTA suspensa"), r.reduced(10.0f).toNearestInt().withHeight(14), t.f(Papel::Rotulo, 12.0f, 600), p.warn);
        g.setColour(p.ink);
        g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
        g.drawFittedText(textoInviavel_, r.reduced(10.0f).toNearestInt().withTrimmedTop(20).withHeight(60),
                         juce::Justification::topLeft, 4);
    }
    // dl: Banda, δ, Imagem (borda --line, 500 11px).
    const juce::Rectangle<int> dl(12, getHeight() - 12 - 62, w - 24, 62);
    g.setColour(p.line);
    g.drawRoundedRectangle(dl.toFloat().reduced(0.5f), p.rad, 1.0f);
    const juce::String rot[] = {"Banda", u8("δ"), "Imagem"};
    const juce::String val[] = {banda_, delta_, imagemTxt_};
    for (int i = 0; i < 3; ++i)
    {
        const juce::Rectangle<int> li(dl.getX() + 8, dl.getY() + 8 + i * 16, dl.getWidth() - 16, 14);
        textoEsq(g, rot[i], li, t.f(Papel::Rotulo, 11.0f), p.ink2);
        g.setFont(t.f(Papel::Numero, 11.0f));
        g.setColour(p.ink);
        g.drawText(val[i], li, juce::Justification::centredRight, false);
    }
}

// ---- Avançado ----

Avancado::Avancado(juce::AudioProcessorValueTreeState& apvts, const juce::StringArray& ids)
{
    setTitle(u8("Avançado"));
    setWantsKeyboardFocus(true);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    fechar_.setButtonText(u8("✕ Fechar"));
    fechar_.onClick = [this] {
        if (aoFechar)
            aoFechar();
    };
    addAndMakeVisible(fechar_);
    vista_.setViewedComponent(&conteudo_, false);
    vista_.setScrollBarsShown(true, false);
    addAndMakeVisible(vista_);
    int y = 8;
    juce::String secao;
    for (const auto& id : ids)
    {
        auto* p = apvts.getParameter(id);
        if (p == nullptr)
            continue;
        const auto s = nomeSecao(id);
        if (s != secao)
        {
            secao = s;
            cabecalhos_.push_back({s, y});
            y += 24;
        }
        Linha l;
        l.id = id;
        l.rotulo = p->getName(64);
        l.secao = s;
        l.y = y;
        if (dynamic_cast<juce::AudioParameterChoice*>(p) != nullptr)
            l.controle = std::make_unique<Escolha>(apvts, id, true);
        else if (dynamic_cast<juce::AudioParameterBool*>(p) != nullptr)
            l.controle = std::make_unique<Interruptor>(apvts, id);
        else
            l.controle = std::make_unique<Campo>(apvts, id);
        conteudo_.addAndMakeVisible(*l.controle);
        linhas_.push_back(std::move(l));
        y += 30;
    }
    conteudo_.setSize(400, y + 8);
}

void Avancado::resized()
{
    fechar_.setBounds(getWidth() - 12 - 90, 10, 90, 26);
    vista_.setBounds(12, 46, getWidth() - 24, getHeight() - 58);
    const int w = vista_.getWidth() - vista_.getScrollBarThickness() - 4;
    conteudo_.setSize(w, conteudo_.getHeight());
    for (auto& l : linhas_)
        l.controle->setBounds(w - 150, l.y, dynamic_cast<Interruptor*>(l.controle.get()) != nullptr ? 40 : 140, 24);
}

void Avancado::paint(juce::Graphics& g)
{
    const auto& t = temaDe(*this);
    t.painel(g, getLocalBounds().toFloat());
    t.tituloSecao(g, u8("AVANÇADO"), {12, 14, 200, 17});
}

void Avancado::Conteudo::paint(juce::Graphics& g)
{
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    for (const auto& [s, y] : a_.cabecalhos_)
    {
        textoEsq(g, s, {0, y, getWidth(), 18}, t.f(Papel::Titulo, 11.0f, 600).withExtraKerningFactor(0.12f), p.title);
        g.setColour(p.line);
        g.fillRect(0, y + 19, getWidth(), 1);
    }
    for (const auto& l : a_.linhas_)
        textoEsq(g, l.rotulo, {0, l.y, getWidth() - 160, 24}, t.f(Papel::Rotulo, 12.0f), p.ink);
}

bool Avancado::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        if (aoFechar)
            aoFechar();
        return true;
    }
    return false;
}

void Avancado::mostrarSecao(const juce::String& prefixo)
{
    const auto alvo = nomeSecao(prefixo);
    for (const auto& [s, y] : cabecalhos_)
        if (s == alvo)
        {
            vista_.setViewPosition(0, y);
            return;
        }
    vista_.setViewPosition(0, 0);
}

} // namespace ciphra::plugin::ui
