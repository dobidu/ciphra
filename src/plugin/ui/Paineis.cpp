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

// "2" para 2,0; "0,25" para 0,25 (colunas/s nos textos de duração).
juce::String textoCps(double cps)
{
    return comVirgula(cps, cps < 10.0 ? 2 : 1).trimCharactersAtEnd("0").trimCharactersAtEnd(",");
}

// Imagem reduzida na tarefa de fundo (plano 05-08).
struct Reduzida
{
    std::vector<float> lum;
    int C = 0, R = 0;
    juce::String nome;
};

// Amostra lida + espectro, na tarefa de fundo (plano 05-08).
struct AmostraEEspectro
{
    cargas::AmostraLida a;
    std::shared_ptr<cargas::EspectroAmostra> e;
};

juce::String pct(double fracao)
{
    const double v = 100.0 * fracao;
    return comVirgula(v, v < 10.0 ? 1 : 0) + " %";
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
    // Preset de fábrica (R14, ADR-031 (3); plano 05-08): menu com os programas do processor. O CIPHRA-Q não tem.
    preset_.setTitle("Preset");
    preset_.setEnabled(f_.numPresets() > 0);
    preset_.setButtonText(f_.numPresets() > 0 ? f_.nomePreset(f_.presetAtual()) + u8(" ▾") : u8("Preset  —"));
    preset_.setTooltip(f_.numPresets() > 0 ? u8("Presets de fábrica") : u8("Sem presets"));
    preset_.onClick = [this] {
        juce::PopupMenu m;
        m.addSectionHeader(u8("Presets de fábrica"));
        for (int i = 0; i < f_.numPresets(); ++i)
            m.addItem(i + 1, f_.nomePreset(i), true, i == f_.presetAtual());
        juce::Component::SafePointer<Cabecalho> eu(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&preset_).withMinimumWidth(160), [eu](int r) {
            if (eu != nullptr && r > 0)
                eu->escolherPreset(r - 1);
        });
    };
    addAndMakeVisible(preset_);
    if (!q_)
    {
        addAndMakeVisible(chave_);
        chave_.onClick = [this] {
            if (chave_.estado() == IndicadorChave::Estado::Inviavel)
            {
                // Correção em um clique (EstadoInviavel): N1 = 16384, a CHAVE (ADR-008).
                if (auto* p = f_.apvts().getParameter(id::tintaChaveN1))
                    p->setValueNotifyingHost(p->convertTo0to1(1.0f)); // índice 1 = 16384 (Parametros.cpp)
            }
            else if (aoChave)
                aoChave();
            atualizar();
        };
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

void Cabecalho::escolherPreset(int i)
{
    f_.escolherPreset(i);
    atualizar();
    if (aoPreset)
        aoPreset();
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
    preset_.setBounds(x, y, q_ ? 110 : 128, bh);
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
    if (f_.numPresets() > 0)
        preset_.setButtonText(f_.nomePreset(f_.presetAtual()) + u8(" ▾"));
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
        const bool ativa = ok && chaveAtiva && chaveAtiva();
        chave_.definir(!ok ? IndicadorChave::Estado::Inviavel : (ativa ? IndicadorChave::Estado::Ativo : IndicadorChave::Estado::Viavel),
                       c.n1, c.delta(), tinta::N2_REF);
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
      varAltura_(f.apvts(), id::golpeVarCents), varInicio_(f.apvts(), id::golpeVarInicioMs),
      escolher_(u8("Escolher…"))
{
    addAndMakeVisible(ganho_);
    addAndMakeVisible(amostra_);
    addAndMakeVisible(afinacao_);
    addAndMakeVisible(varAltura_);
    addAndMakeVisible(varInicio_);
    escolher_.setTitle(u8("Escolher arquivo de amostra"));
    escolher_.setTooltip(u8("WAV, AIFF ou FLAC"));
    escolher_.onClick = [this] { escolherAmostra(); };
    if (f_.aceitaCargas())
        addAndMakeVisible(escolher_);
    sob_.aoBotao = [this](int i) { botaoCarga(i); };
    addChildComponent(sob_);
    atualizar();
}

PainelGolpe::~PainelGolpe()
{
    stopTimer();
}

std::pair<double, double> PainelGolpe::banda() const
{
    // ADR-031 (2): banda da TINTA de f_lo − δ/2 a f_{R−1} + δ/2.
    const auto c = chaveDe(f_.apvts());
    return {c.frequencia(0) - 0.5 * c.delta(), c.frequencia(c.linhas - 1) + 0.5 * c.delta()};
}

juce::String PainelGolpe::textoEnergia() const
{
    if (energia_ < 0.0)
        return {};
    const auto c = chaveDe(f_.apvts());
    const auto faixa = juce::String(juce::roundToInt(c.frequencia(0))) + u8("–") +
                       juce::String(juce::roundToInt(c.frequencia(c.linhas - 1))) + " Hz";
    return portadorFraco() ? u8("⚠ ") + pct(energia_) + u8(" em ") + faixa + u8(": imagem fraca")
                           : u8("Energia em ") + faixa + "  " + pct(energia_) + u8(" ✓");
}

void PainelGolpe::atualizar()
{
    if (f_.aceitaCargas() && f_.versaoAmostra() != versaoEsp_ && !tarefaEsp_.ocupado())
    {
        // Amostra trocada (estado, preset, outra carga): espectro novo na tarefa de fundo.
        versaoEsp_ = f_.versaoAmostra();
        double fs = 48000.0;
        auto x = std::make_shared<std::vector<float>>(f_.amostraAtual(fs));
        idEspectro_ = tarefaEsp_.pedir([x, fs](const std::function<bool()>&) -> std::shared_ptr<void> {
            return std::make_shared<cargas::EspectroAmostra>(cargas::espectro(x->data(), x->size(), fs));
        });
        startTimerHz(20);
    }
    if (esp_ != nullptr)
    {
        const auto [lo, hi] = banda();
        energia_ = cargas::energiaNaBanda(*esp_, lo, hi);
    }
    if (carga_ == Carga::Normal)
        mostrarCarga();
    repaint();
}

void PainelGolpe::mostrarCarga()
{
    const bool sobre = carga_ == Carga::LongaDemais || carga_ == Carga::Aviso;
    sob_.setVisible(sobre);
    for (juce::Component* c : {static_cast<juce::Component*>(&amostra_), static_cast<juce::Component*>(&afinacao_),
                               static_cast<juce::Component*>(&varAltura_), static_cast<juce::Component*>(&varInicio_)})
        c->setVisible(!sobre);
    escolher_.setVisible(!sobre && f_.aceitaCargas());
    amostra_.realcar(carga_ == Carga::Arrastando);
    amostra_.alertar(carga_ == Carga::Erro);
    const double fs = f_.fsAmostra();
    const auto textoFs = [](double v) { return comVirgula(v / 1000.0, std::fmod(v, 1000.0) > 0.5 ? 1 : 0) + " kHz"; };
    switch (carga_)
    {
    case Carga::Normal:
    {
        const juce::String nome = f_.amostraDoUsuario() ? (f_.nomeAmostra().isNotEmpty() ? f_.nomeAmostra() : u8("amostra do usuário"))
                                                        : u8("amostra de teste (padrão)");
        amostra_.definir(nome, comVirgula(f_.duracaoAmostra(), 2) + u8(" s · ") + textoFs(fs), u8("arraste WAV, AIFF ou FLAC"));
        break;
    }
    case Carga::Arrastando:
        amostra_.definir(u8("Solte para carregar"), arrasteDetalhe_, {});
        break;
    case Carga::Lendo:
        amostra_.definir(u8("lendo…"), arrasteNome_, {});
        break;
    case Carga::Erro:
        amostra_.definir(u8("⚠ ") + erro_, arrasteNome_, u8("arraste WAV, AIFF ou FLAC"));
        break;
    case Carga::LongaDemais:
    {
        Sobreposicao::Conteudo c;
        const double lim = static_cast<double>(cargas::AMOSTRA_MAX_N) / lida_->fs;
        c.titulo = u8("Longa demais");
        c.alerta = true;
        c.linha = lida_->nome + u8(" · ") + comVirgula(lida_->duracaoArquivo(), 1) + " s";
        // Painel do GOLPE é baixo: texto de uma linha e botões lado a lado (plano 05-08, capturas E4).
        c.texto = u8("Máximo ") + comVirgula(lim, 2) + u8(" s (2^17 amostras a ") + textoFs(lida_->fs) + ").";
        c.botoes = {u8("Usar os ") + comVirgula(lim, 2) + u8(" s iniciais"), u8("Cancelar")};
        c.botoesLadoALado = true;
        c.cancelar = 1;
        sob_.mostrar(c);
        break;
    }
    case Carga::Aviso:
    {
        Sobreposicao::Conteudo c;
        const auto cc = chaveDe(f_.apvts());
        c.titulo = u8("Portador fraco");
        c.alerta = true;
        c.linha = (lida_ != nullptr ? lida_->nome : f_.nomeAmostra()) + u8(" · ") + comVirgula(f_.duracaoAmostra(), 2) + " s";
        c.texto = pct(std::max(0.0, energia_)) + u8(" da energia em ") + juce::String(juce::roundToInt(cc.frequencia(0))) + u8("–") +
                  juce::String(juce::roundToInt(cc.frequencia(cc.linhas - 1))) + u8(" Hz: a imagem vai sair fraca.");
        c.botoes = {u8("Manter"), u8("Trocar amostra")};
        c.botoesLadoALado = true;
        c.cancelar = 0;
        sob_.mostrar(c);
        break;
    }
    }
    repaint();
}

void PainelGolpe::abrirAmostra(const juce::File& f)
{
    erro_.clear();
    arrasteNome_ = f.getFileName();
    carga_ = Carga::Lendo;
    mostrarCarga();
    idLeitura_ = tarefa_.pedir([f](const std::function<bool()>& cancelar) -> std::shared_ptr<void> {
        auto r = std::make_shared<AmostraEEspectro>();
        r->a = cargas::lerAmostra(f, cancelar);
        if (r->a.ok)
            r->e = std::make_shared<cargas::EspectroAmostra>(cargas::espectro(r->a.x.data(), r->a.x.size(), r->a.fs));
        return r;
    });
    startTimerHz(20);
}

void PainelGolpe::escolherAmostra()
{
    chooser_ = std::make_unique<juce::FileChooser>(u8("Carregar amostra no GOLPE"), juce::File(), "*.wav;*.wave;*.aif;*.aiff;*.flac");
    juce::Component::SafePointer<PainelGolpe> eu(this);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [eu](const juce::FileChooser& fc) {
                              if (eu != nullptr && fc.getResult().existsAsFile())
                                  eu->abrirAmostra(fc.getResult());
                          });
}

void PainelGolpe::aplicarAmostra()
{
    if (lida_ == nullptr || !f_.carregarAmostraUsuario(lida_->x, lida_->fs, lida_->nome))
    {
        erro_ = u8("a amostra não entrou");
        carga_ = Carga::Erro;
        mostrarCarga();
        return;
    }
    esp_ = espLida_;
    versaoEsp_ = f_.versaoAmostra();
    if (esp_ != nullptr)
    {
        const auto [lo, hi] = banda();
        energia_ = cargas::energiaNaBanda(*esp_, lo, hi);
    }
    carga_ = portadorFraco() ? Carga::Aviso : Carga::Normal; // ADR-031 (2): carrega mesmo assim
    mostrarCarga();
}

void PainelGolpe::botaoCarga(int i)
{
    if (carga_ == Carga::LongaDemais)
    {
        if (i == 0)
            aplicarAmostra(); // os primeiros 2^17 (a leitura já cortou)
        else
        {
            lida_.reset();
            carga_ = Carga::Normal;
            mostrarCarga();
        }
    }
    else if (carga_ == Carga::Aviso)
    {
        carga_ = Carga::Normal; // o aviso fica no texto da energia até trocar
        mostrarCarga();
        if (i == 1)
            escolherAmostra();
    }
}

void PainelGolpe::receber()
{
    std::uint64_t id = 0;
    if (auto r = tarefaEsp_.tomar(&id); r != nullptr && id == idEspectro_)
    {
        esp_ = std::static_pointer_cast<cargas::EspectroAmostra>(r);
        const auto [lo, hi] = banda();
        energia_ = cargas::energiaNaBanda(*esp_, lo, hi);
        repaint();
    }
    if (auto r = tarefa_.tomar(&id); r != nullptr && id == idLeitura_)
    {
        auto ae = std::static_pointer_cast<AmostraEEspectro>(r);
        if (carga_ == Carga::Arrastando)
        {
            // Lida durante o arraste: guarda; o soltar decide.
            lida_ = std::make_shared<cargas::AmostraLida>(std::move(ae->a));
            espLida_ = ae->e;
        }
        else if (!ae->a.ok)
        {
            erro_ = ae->a.motivo;
            carga_ = Carga::Erro;
            mostrarCarga();
        }
        else
        {
            lida_ = std::make_shared<cargas::AmostraLida>(std::move(ae->a));
            espLida_ = ae->e;
            if (lida_->longaDemais)
            {
                carga_ = Carga::LongaDemais;
                mostrarCarga();
            }
            else
                aplicarAmostra();
        }
    }
    if (!tarefa_.ocupado() && !tarefaEsp_.ocupado())
        stopTimer();
}

void PainelGolpe::timerCallback()
{
    receber();
}

bool PainelGolpe::esperarCarga(int ms)
{
    const bool ok = tarefa_.esperar(ms) && tarefaEsp_.esperar(ms);
    receber();
    return ok;
}

bool PainelGolpe::isInterestedInFileDrag(const juce::StringArray& arquivos)
{
    return f_.aceitaCargas() && arquivos.size() == 1 && cargas::extensaoAmostra(arquivos[0]);
}

void PainelGolpe::fileDragEnter(const juce::StringArray& arquivos, int, int)
{
    // Cargas.dc.html, F5 quadro 2: duração lida antes de soltar (só o cabeçalho).
    const juce::File f(arquivos[0]);
    arrasteNome_ = f.getFileName();
    const auto cab = cargas::cabecalhoAmostra(f);
    arrasteDetalhe_ = arrasteNome_ + (cab.ok ? u8(" · ") + comVirgula(cab.duracaoArquivo(), 2) + " s" : juce::String());
    carga_ = Carga::Arrastando;
    mostrarCarga();
}

void PainelGolpe::fileDragExit(const juce::StringArray&)
{
    if (carga_ == Carga::Arrastando)
    {
        carga_ = Carga::Normal;
        mostrarCarga();
    }
}

void PainelGolpe::filesDropped(const juce::StringArray& arquivos, int, int)
{
    abrirAmostra(juce::File(arquivos[0]));
}

void PainelGolpe::resized()
{
    // Main.dc.html: padding 10 12, gap 8; Ganho 62 × 22; amostra 36 px; grade de 3. Plano 05-08: "Escolher…" à direita
    // da zona e a linha da energia na banda abaixo dela (F5 quadro 3).
    const int w = getWidth();
    ganho_.setBounds(w - 12 - 62, 6, 62, 22);
    const int wb = f_.aceitaCargas() ? 70 : 0;
    amostra_.setBounds(12, 34, w - 24 - (wb > 0 ? wb + 6 : 0), 36);
    escolher_.setBounds(w - 12 - wb, 40, wb, 24);
    const int cw = (w - 24 - 12) / 3;
    afinacao_.setBounds(12, 104, cw, 22);
    varAltura_.setBounds(12 + cw + 6, 104, cw, 22);
    varInicio_.setBounds(12 + 2 * (cw + 6), 104, cw, 22);
    sob_.setBounds(12, 30, w - 24, getHeight() - 34);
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
    if (sob_.isVisible())
        return;
    // Energia na banda da TINTA (Cargas.dc.html, F5 quadros 3–4): ✓ ou ⚠ + texto em --warn (nunca só cor, E7).
    if (energia_ >= 0.0)
    {
        g.setFont(t.f(Papel::Rotulo, 10.5f, portadorFraco() ? 600 : 400));
        g.setColour(portadorFraco() ? p.warn : p.ink2);
        g.drawText(textoEnergia(), 12, 72, w - 24, 13, juce::Justification::centredLeft, true);
    }
    textoEsq(g, u8("Afinação"), {12, 88, cw, 13}, fr, p.ink2);
    textoEsq(g, u8("Var. altura"), {12 + cw + 6, 88, cw, 13}, fr, p.ink2);
    textoEsq(g, u8("Var. início"), {12 + 2 * (cw + 6), 88, cw, 13}, fr, p.ink2);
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

// ---- LUPA (plano 05-07) ----

namespace
{
// Leitor de tela da LUPA: papel de imagem, valor = leitura + chip + nesta lente (E7).
class AcessoLupa final : public juce::AccessibilityHandler
{
public:
    AcessoLupa(juce::Component& c, std::function<juce::String()> f)
        : juce::AccessibilityHandler(c, juce::AccessibilityRole::image, juce::AccessibilityActions{},
                                     Interfaces{std::make_unique<Valor>(std::move(f))})
    {
    }

private:
    class Valor final : public juce::AccessibilityTextValueInterface
    {
    public:
        explicit Valor(std::function<juce::String()> f) : f_(std::move(f)) {}
        bool isReadOnly() const override { return true; }
        juce::String getCurrentValueAsString() const override { return f_(); }
        void setValueAsString(const juce::String&) override {}

    private:
        std::function<juce::String()> f_;
    };
};

// "21,3 ms", "341 ms", "0,68 s"; "46,9 Hz", "2,93 Hz" (3 algarismos, vírgula decimal: canvas Lupa, readouts).
juce::String tresAlgarismos(double v)
{
    const int casas = v >= 100.0 ? 0 : (v >= 10.0 ? 1 : 2);
    return comVirgula(v, casas);
}

juce::String textoHz(double f)
{
    if (f >= 1000.0)
    {
        const double k = f / 1000.0;
        return comVirgula(k, std::abs(k - std::round(k)) < 1e-9 ? 0 : 1) + " k";
    }
    return juce::String(juce::roundToInt(f));
}

constexpr int LUPA_X = 46, LUPA_W = 404; // Main.dc.html / Lupa.dc.html: rótulos de 32 px + 4, gráfico de 404
constexpr double LENTE_S = 8.0;          // "nesta lente": a mesma janela do Medidor (ADR-028)
} // namespace

EspectroLupa::EspectroLupa(PainelLupa& p) : p_(p)
{
    setTitle("LUPA");
    setDescription(u8("Revelação: espectrograma da saída"));
    setWantsKeyboardFocus(true);
}

void EspectroLupa::paint(juce::Graphics& g)
{
    const auto& t = temaDe(*this);
    const auto& pa = t.p();
    const auto r = getLocalBounds().toFloat();
    g.setColour(pa.slide);
    g.fillRect(r);
    if (p_.raster_.isValid() && p_.rev_.quadros() > 0)
        g.drawImage(p_.raster_, r.reduced(1.0f), juce::RectanglePlacement::stretchToFit);
    else
    {
        g.setColour(pa.fundoLinha.withMultipliedAlpha(1.8f));
        for (float y = r.getY(); y < r.getBottom(); y += 3.0f)
            g.fillRect(r.getX(), y, r.getWidth(), 1.0f);
        g.setColour(pa.ink2);
        g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
        g.drawText(u8("aguardando áudio"), getLocalBounds(), juce::Justification::centred, false);
    }
    // Banda da TINTA: tracejado em --note e o rótulo "TINTA f_lo–f_hi Hz" (Lupa.dc.html).
    const auto c = chaveDe(p_.f_.apvts());
    const double fLo = c.frequencia(0), fHi = c.frequencia(c.linhas - 1);
    const auto& v = p_.rev_.vista();
    const double fMin = p_.rev_.kMin() * p_.rev_.fs() / p_.rev_.vista().n;
    const double fMax = (p_.rev_.kMin() + p_.rev_.bins() - 1) * p_.rev_.fs() / v.n;
    if (fMax > fMin && fHi >= fMin && fLo <= fMax)
    {
        const auto yDe = [&](double f) {
            return static_cast<float>(r.getBottom() - 1.0 - (f - fMin) / (fMax - fMin) * (r.getHeight() - 2.0));
        };
        const float y0 = std::clamp(yDe(fHi), r.getY(), r.getBottom()), y1 = std::clamp(yDe(fLo), r.getY(), r.getBottom());
        g.setColour(pa.note);
        const float traco[] = {3.0f, 3.0f};
        g.drawDashedLine({r.getX(), y0, r.getRight(), y0}, traco, 2, 1.0f);
        g.drawDashedLine({r.getX(), y1, r.getRight(), y1}, traco, 2, 1.0f);
        const auto txt = "TINTA " + juce::String(juce::roundToInt(fLo)) + u8("–") + juce::String(juce::roundToInt(fHi)) + " Hz";
        const auto fonteTxt = t.f(Papel::Numero, 10.0f, 500);
        const float w = juce::GlyphArrangement::getStringWidth(fonteTxt, txt) + 8.0f;
        juce::Rectangle<float> caixa(r.getRight() - 4.0f - w, std::max(r.getY() + 1.0f, y0 - 15.0f), w, 13.0f);
        g.setColour(pa.slide);
        g.fillRect(caixa);
        g.setColour(pa.note);
        g.setFont(fonteTxt);
        g.drawText(txt, caixa, juce::Justification::centred, false);
    }
    // Borda: acento com a LUPA em foco (CHAVE + Enquadrar), --line no resto (Lupa.dc.html, plotBorder).
    g.setColour(p_.naChave() ? pa.acc : pa.line);
    g.drawRect(r, 1.0f);
    if (hasKeyboardFocus(false))
        t.drawFocusOutline(g, r);
}

bool EspectroLupa::keyPressed(const juce::KeyPress& k)
{
    const int c = k.getKeyCode();
    if (c == juce::KeyPress::leftKey)
        p_.passoN(-1);
    else if (c == juce::KeyPress::rightKey)
        p_.passoN(+1);
    else if (c == juce::KeyPress::upKey)
        p_.definirContraste(p_.vista().contrasteDb + 6.0f);
    else if (c == juce::KeyPress::downKey)
        p_.definirContraste(p_.vista().contrasteDb - 6.0f);
    else if (k.isKeyCode('E') || k.isKeyCode('e') || k.getTextCharacter() == 'e' || k.getTextCharacter() == 'E')
        p_.definirEnquadrar(!p_.vista().enquadrar);
    else if (k.isKeyCode('F') || k.isKeyCode('f') || k.getTextCharacter() == 'f' || k.getTextCharacter() == 'F')
        p_.definirNormalizar(!p_.vista().normalizar);
    else
        return false;
    return true;
}

void EspectroLupa::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    // Roda percorre os N (docs/ui/README); um passo por "dente" (~0,25 em deltaY no JUCE).
    rodaAcumulada_ += w.deltaY;
    if (std::abs(rodaAcumulada_) >= 0.2f)
    {
        p_.passoN(rodaAcumulada_ > 0.0f ? +1 : -1);
        rodaAcumulada_ = 0.0f;
    }
}

std::unique_ptr<juce::AccessibilityHandler> EspectroLupa::createAccessibilityHandler()
{
    return std::make_unique<AcessoLupa>(*this, [this] {
        return p_.textoLeitura() + ". " + p_.textoChip() + ". " + p_.textoLente();
    });
}

PainelLupa::PainelLupa(FonteEditor& f) : Secao("LUPA"), f_(f)
{
    pad_ = 10;
    vista_ = f_.vistaLupa();
    enquadrar_.setButtonText(u8("↕ Enquadrar"));
    enquadrar_.setTitle("Enquadrar a TINTA");
    enquadrar_.setClickingTogglesState(false);
    enquadrar_.onClick = [this] { definirEnquadrar(!vista_.enquadrar); };
    addAndMakeVisible(enquadrar_);
    for (std::size_t i = 0; i < botoesN_.size(); ++i)
    {
        auto b = std::make_unique<juce::TextButton>();
        b->setClickingTogglesState(false);
        b->getProperties().set(PROP_SEGMENTO, i == 0 ? 1 : (i == botoesN_.size() - 1 ? 3 : 2));
        b->getProperties().set(PROP_FONTE_NUM, true);
        b->setWantsKeyboardFocus(true);
        b->onClick = [this, i] { definirN(valoresN()[i]); };
        addAndMakeVisible(*b);
        botoesN_[i] = std::move(b);
    }
    addAndMakeVisible(espectro_);
    contraste_.setSliderStyle(juce::Slider::LinearHorizontal);
    contraste_.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    contraste_.setRange(estadoui::CONTRASTE_MIN_DB, estadoui::CONTRASTE_MAX_DB, 1.0);
    contraste_.setTitle("Contraste");
    contraste_.setHelpText(u8("faixa −120 a −12 dB"));
    contraste_.textFromValueFunction = [](double v) {
        return (v < 0.0 ? u8("−") : juce::String()) + juce::String(juce::roundToInt(std::abs(v))) + " dB";
    };
    contraste_.onValueChange = [this] { definirContraste(static_cast<float>(contraste_.getValue())); };
    addAndMakeVisible(contraste_);
    normalizar_.setButtonText("Normalizar por fileira");
    normalizar_.setTitle("Normalizar por fileira");
    normalizar_.onClick = [this] { definirNormalizar(normalizar_.getToggleState()); };
    addAndMakeVisible(normalizar_);
    addAndMakeVisible(leg_);
    addAndMakeVisible(ocu_);
    addAndMakeVisible(mar_);
    // Ordem de Tab dentro da LUPA: Enquadrar, N, espectro, Contraste, Normalizar (E7).
    enquadrar_.setExplicitFocusOrder(1);
    for (std::size_t i = 0; i < botoesN_.size(); ++i)
        botoesN_[i]->setExplicitFocusOrder(2 + static_cast<int>(i));
    espectro_.setExplicitFocusOrder(6);
    contraste_.setExplicitFocusOrder(7);
    normalizar_.setExplicitFocusOrder(8);
    // Modo arquivo (AC-4): "◂ ao vivo" volta; aparece só com um arquivo aberto.
    aoVivo_.setButtonText(u8("◂ ao vivo"));
    aoVivo_.setTitle(u8("Voltar à LUPA ao vivo"));
    aoVivo_.onClick = [this] { voltarAoVivo(); };
    aoVivo_.setExplicitFocusOrder(9);
    addChildComponent(aoVivo_);
    // A FIFO pode ter pedaços de um editor anterior: a lacuna de n0 limpa a revelação no primeiro tique.
    aplicarVista(false);
    atualizar();
    startTimerHz(60);
}

PainelLupa::~PainelLupa()
{
    stopTimer();
    chooser_.reset();
    leitor_.reset(); // para a thread de leitura (cancelamento entre blocos)
}

void PainelLupa::resized()
{
    // Lupa.dc.html (456 de largura, padding 10, gap 6): título + Enquadrar | N à direita; leitura + chip; gráfico com
    // rótulos à esquerda (32 + 4) e embaixo. Desvio do canvas (ADR-029, três medidores): Contraste e Normalizar
    // ganham uma linha própria acima dos medidores, e o gráfico perde 20 px.
    enquadrar_.setBounds(60, 12, 88, 24);
    aoVivo_.setBounds(152, 12, 74, 24);
    const auto vals = valoresN();
    std::array<int, 4> larg{};
    for (std::size_t i = 0; i < larg.size(); ++i)
        larg[i] = vals[i] == n1() ? 98 : (i == 3 ? 50 : 46);
    int x = getWidth() - 10 - (larg[0] + larg[1] + larg[2] + larg[3]);
    for (std::size_t i = 0; i < botoesN_.size(); ++i)
    {
        botoesN_[i]->setBounds(x, 10, larg[i], 28);
        x += larg[i];
    }
    const int yMed = getHeight() - 10 - 40;
    const int yCtl = yMed - 8 - 24;
    const int yPlot = 64, hPlot = yCtl - 6 - 12 - yPlot;
    espectro_.setBounds(LUPA_X, yPlot, LUPA_W, hPlot);
    contraste_.setBounds(LUPA_X + 62, yCtl, 92, 24);
    normalizar_.setBounds(LUPA_X + 226, yCtl, 170, 24);
    // Três medidores de 124 px (ADR-029).
    leg_.setBounds(LUPA_X, yMed, 124, 40);
    ocu_.setBounds(LUPA_X + 136, yMed, 124, 40);
    mar_.setBounds(LUPA_X + 272, yMed, 124, 40);
    sujo_ = true;
}

void PainelLupa::paint(juce::Graphics& g)
{
    Secao::paint(g);
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    // Leitura (11 px --fNum, --ink2) e chip (600 10 px, borda tracejada fora de foco; acento em foco).
    g.setColour(p.ink2);
    g.setFont(t.f(Papel::Numero, 11.0f, 400));
    g.drawText(textoLeitura(), juce::Rectangle<int>(LUPA_X, 44, 260, 14), juce::Justification::centredLeft, false);
    const auto chip = textoChip();
    const bool foco = naChave() || chip.startsWith("CHAVE") || chip == "EM FOCO";
    const auto fc = t.f(Papel::Rotulo, 10.0f, 600).withExtraKerningFactor(0.08f);
    const float wc = juce::GlyphArrangement::getStringWidth(fc, chip) + 14.0f;
    const juce::Rectangle<float> rc(static_cast<float>(getWidth() - 10) - wc, 42.0f, wc, 17.0f);
    const auto corChip = foco ? p.acc : p.ink2;
    if (foco)
    {
        juce::Path pc;
        pc.addRoundedRectangle(rc, p.rad);
        t.brilho(g, pc);
        g.setColour(corChip);
        g.drawRoundedRectangle(rc.reduced(0.5f), p.rad, 1.0f);
    }
    else
    {
        juce::Path pc, tr;
        pc.addRoundedRectangle(rc.reduced(0.5f), p.rad);
        const float traco[] = {3.0f, 2.0f};
        juce::PathStrokeType(1.0f).createDashedStroke(tr, pc, traco, 2);
        g.setColour(corChip);
        g.fillPath(tr);
    }
    g.setColour(corChip);
    g.setFont(fc);
    g.drawText(chip, rc, juce::Justification::centred, false);
    // Rótulos de frequência (à esquerda) e de tempo (embaixo), 10 px --fNum, --ink2.
    const auto rp = espectro_.getBounds();
    g.setColour(p.ink2);
    g.setFont(t.f(Papel::Numero, 10.0f, 400));
    const auto& v = revelacao().vista();
    const double fMin = revelacao().kMin() * revelacao().fs() / v.n, fMax = (revelacao().kMin() + revelacao().bins() - 1) * revelacao().fs() / v.n;
    for (int i = 0; i <= 4; ++i)
    {
        const double f = fMin + (fMax - fMin) * i / 4.0;
        const int y = rp.getBottom() - juce::roundToInt(rp.getHeight() * i / 4.0);
        g.drawText(textoHz(f), juce::Rectangle<int>(10, y - 6, 32, 12), juce::Justification::centredRight, false);
    }
    const double dur = revelacao().quadros() > 0 ? static_cast<double>(revelacao().quadros()) * revelacao().hop() / revelacao().fs() : v.duracaoS;
    for (int i = 0; i <= 4; ++i)
    {
        const double s = modoArquivo_ ? dur * i / 4.0 : -dur + dur * i / 4.0; // arquivo: desde 0
        const juce::String txt = (s < -0.05 ? u8("−") : juce::String()) + comVirgula(std::abs(s), dur < 10.0 ? 1 : 0) + " s";
        const int xx = rp.getX() + juce::roundToInt(rp.getWidth() * i / 4.0);
        const auto just = i == 0 ? juce::Justification::centredLeft
                                 : (i == 4 ? juce::Justification::centredRight : juce::Justification::centred);
        const int w = 44;
        const int x0 = i == 0 ? xx : (i == 4 ? xx - w : xx - w / 2);
        g.drawText(txt, juce::Rectangle<int>(x0, rp.getBottom() + 2, w, 12), just, false);
    }
    // Linha de controles: "Contraste" + valor; aviso quando o Enquadrar corta a imagem nos 64 s do anel.
    const auto rCtl = contraste_.getBounds();
    g.setColour(p.ink2);
    g.setFont(t.f(Papel::Rotulo, 11.0f, 500));
    g.drawText("Contraste", juce::Rectangle<int>(LUPA_X, rCtl.getY(), 60, 24), juce::Justification::centredLeft, false);
    g.setColour(p.ink);
    g.setFont(t.f(Papel::Numero, 12.0f, 500));
    g.drawText(contraste_.getTextFromValue(contraste_.getValue()), juce::Rectangle<int>(rCtl.getRight() + 4, rCtl.getY(), 60, 24),
               juce::Justification::centredLeft, false);
    const auto aviso = avisoArquivo_.isNotEmpty() ? avisoArquivo_ : avisoCorte_;
    if (aviso.isNotEmpty())
    {
        g.setColour(p.warn);
        g.setFont(t.f(Papel::Rotulo, 10.0f, 500));
        g.drawText(aviso, juce::Rectangle<int>(rp.getX(), rCtl.getBottom() + 1, rp.getWidth(), 8),
                   juce::Justification::centredRight, false);
    }
}

std::vector<int> PainelLupa::valoresN() const
{
    // A CHAVE sempre na lista (docs/ui/README: 16384 marcado CHAVE): com N1 = 8192 ele toma o lugar do 16384.
    const int c = n1();
    if (c == 8192)
        return {1024, 4096, 8192, 32768};
    return {1024, 4096, 16384, 32768};
}

int PainelLupa::n1() const
{
    return chaveDe(f_.apvts()).n1;
}

bool PainelLupa::enquadrarPossivel() const
{
    return vista_.n >= n1();
}

bool PainelLupa::naChave() const
{
    return vista_.n == n1() && vista_.enquadrar && enquadrarPossivel();
}

void PainelLupa::definirN(int n)
{
    const auto vals = valoresN();
    if (std::find(vals.begin(), vals.end(), n) == vals.end())
        return;
    vista_.n = n;
    if (!enquadrarPossivel())
        vista_.enquadrar = false; // Enquadrar só com N ≥ N1 (docs/ui/README)
    aplicarVista();
}

void PainelLupa::passoN(int d)
{
    const auto vals = valoresN();
    auto it = std::find(vals.begin(), vals.end(), vista_.n);
    int i = it == vals.end() ? 0 : static_cast<int>(it - vals.begin());
    i = std::clamp(i + d, 0, static_cast<int>(vals.size()) - 1);
    definirN(vals[static_cast<std::size_t>(i)]);
}

void PainelLupa::definirEnquadrar(bool sim)
{
    vista_.enquadrar = sim && enquadrarPossivel();
    aplicarVista();
}

void PainelLupa::definirContraste(float db)
{
    const float c = std::clamp(db, estadoui::CONTRASTE_MIN_DB, estadoui::CONTRASTE_MAX_DB);
    if (std::abs(c - vista_.contrasteDb) < 1e-6f)
        return;
    vista_.contrasteDb = c;
    f_.definirVistaLupa(vista_);
    contraste_.setValue(c, juce::dontSendNotification);
    sujo_ = true;
    tique(true);
}

void PainelLupa::definirNormalizar(bool sim)
{
    vista_.normalizar = sim;
    f_.definirVistaLupa(vista_);
    normalizar_.setToggleState(sim, juce::dontSendNotification);
    sujo_ = true;
    tique(true);
}

void PainelLupa::irParaChave()
{
    vista_.n = n1();
    vista_.enquadrar = true;
    aplicarVista();
}

void PainelLupa::aplicarVista(bool salvar)
{
    const double fs = f_.taxaAmostragem() > 0.0 ? f_.taxaAmostragem() : tinta::FS_REF;
    if (std::abs(fs - fsPreparado_) > 0.5)
    {
        // 64 s de anel (ADR-030), com a posição da imagem por amostra.
        rev_.preparar(fs, static_cast<std::size_t>(lupa::ANEL_S * fs), true);
        fsPreparado_ = fs;
        esperado_ = -1;
    }
    {
        const auto vals = valoresN();
        if (std::find(vals.begin(), vals.end(), vista_.n) == vals.end())
            vista_.n = vals[0];
        if (!enquadrarPossivel())
            vista_.enquadrar = false;
    }
    lupa::Vista v;
    v.n = vista_.n;
    avisoCorte_.clear();
    if (vista_.enquadrar)
    {
        // Enquadrar (VOCABULARIO): f_lo − δ a f_hi + δ × a duração da imagem C/c, limitada aos 64 s do anel.
        const auto c = chaveDe(f_.apvts());
        v.fMin = std::max(0.0, c.frequencia(0) - c.delta());
        v.fMax = std::min(fs * 0.5, c.frequencia(c.linhas - 1) + c.delta());
        lerTabela();
        int C = 0;
        if (auto* tb = f_.imagensUi())
            C = tb->leitura().colunas;
        if (C < 1)
            C = std::max(1, f_.tamanhoImagem().x);
        const double cps = std::max(1e-6, static_cast<double>(valor(f_.apvts(), id::tintaColunasPorS)));
        const double dur = C / cps;
        v.duracaoS = std::min(dur, lupa::ANEL_S);
        if (dur > lupa::ANEL_S + 1e-9)
            avisoCorte_ = u8("imagem de ") + juce::String(juce::roundToInt(dur)) + u8(" s: mostra os últimos 64 s");
    }
    else
    {
        v.fMin = 0.0;
        v.fMax = fs * 0.5;
        v.duracaoS = lupa::VISTA_PADRAO_S;
    }
    rev_.definirVista(v, false);
    if (modoArquivo_ && arquivo_ != nullptr)
        pedirArquivo({}, arquivo_); // mesma amostra, vista nova (a STFT roda na thread de leitura)
    // Botões: N com a marca CHAVE; Enquadrar desabilitado (tracejado pelo tema) abaixo de N1.
    const auto vals = valoresN();
    const int c1 = n1();
    for (std::size_t i = 0; i < botoesN_.size(); ++i)
    {
        auto& b = *botoesN_[i];
        const int n = vals[i];
        b.setButtonText(n == c1 ? juce::String(n) + "  CHAVE" : juce::String(n));
        b.setTitle(n == c1 ? juce::String(n) + ", a CHAVE" : juce::String(n));
        b.setToggleState(n == vista_.n, juce::dontSendNotification);
    }
    enquadrar_.setEnabled(enquadrarPossivel());
    enquadrar_.setToggleState(vista_.enquadrar, juce::dontSendNotification);
    contraste_.setValue(vista_.contrasteDb, juce::dontSendNotification);
    normalizar_.setToggleState(vista_.normalizar, juce::dontSendNotification);
    if (salvar)
        f_.definirVistaLupa(vista_);
    resized();
    sujo_ = true;
    tique(true);
    repaint();
}

bool PainelLupa::lerTabela()
{
    auto* tb = f_.imagensUi();
    if (tb == nullptr)
        return false;
    if (tb->atualizar() || !temTabela_)
    {
        const auto& t = tb->leitura();
        I_ = lupa::imagemI(t);
        temTabela_ = t.linhas > 0 && t.colunas > 0;
        return true;
    }
    return false;
}

void PainelLupa::timerCallback()
{
    tique(false);
}

void PainelLupa::tique(bool forcar)
{
    if (fsPreparado_ <= 0.0)
        aplicarVista(false);
    // Drena a FIFO da LUPA (leitora única: a message thread). Lacuna em n0 (bypass, FIFO cheia, editor anterior):
    // a revelação recomeça (o relógio da imagem pode ter saltado).
    PedacoLupa pd;
    while (f_.alimento().receberLupa(pd))
    {
        if (esperado_ >= 0 && pd.n0 != esperado_)
            rev_.limpar();
        rev_.empurrar(pd.x.data(), static_cast<std::size_t>(pd.n), pd.p0, pd.dp);
        esperado_ = pd.n0 + pd.n;
        loop_ = pd.loop;
        ++recebidos_;
    }
    if (leitor_ != nullptr)
        if (auto r = leitor_->tomar())
            receberArquivo(std::move(r));
    ++tiques_;
    // Ritmo (docs/ui/README): 60 Hz; 10 Hz com CPU alta (limiar de 70 % do 05-06, D12); 4 Hz em N = 32768.
    const bool cpuAlta = f_.alimento().carga() > 0.70f;
    const int divisor = vista_.n >= 32768 ? 15 : (cpuAlta ? 6 : 1);
    if (forcar || tiques_ % divisor == 0)
    {
        if (rev_.atualizar() || sujo_)
        {
            rasterizar();
            espectro_.repaint();
        }
    }
    if (!forcar && tiques_ % 30 == 0) // "nesta lente" a 2 Hz
        calcularLente();
}

double PainelLupa::valorDb(int bin, int quadro) const
{
    const double d = revelacao().db(bin, quadro);
    if (vista_.normalizar && static_cast<std::size_t>(bin) < medianas_.size())
        return d - medianas_[static_cast<std::size_t>(bin)];
    return d;
}

void PainelLupa::rasterizar()
{
    sujo_ = false;
    const auto r = espectro_.getBounds().reduced(1);
    if (r.isEmpty())
        return;
    const int W = r.getWidth(), H = r.getHeight();
    if (!raster_.isValid() || raster_.getWidth() != W || raster_.getHeight() != H)
        raster_ = juce::Image(juce::Image::RGB, W, H, true);
    const auto& rv = revelacao();
    const int nb = rv.bins(), Q = rv.quadros();
    if (vista_.normalizar)
        rv.medianas(medianas_);
    else
        medianas_.clear();
    // 1.º passo: máximo de cada bloco de células por pixel (cada célula entra uma vez) e o topo da vista.
    pool_.assign(static_cast<std::size_t>(W) * static_cast<std::size_t>(H), -1e9f);
    float topo = -1e9f;
    for (int x = 0; x < W; ++x)
    {
        // Ao vivo, os quadros mais novos à direita; a vista inteira ocupa a largura quando já está cheia.
        const int q0 = Q * x / W, q1 = std::max(q0 + 1, Q * (x + 1) / W);
        for (int y = 0; y < H; ++y)
        {
            float m = -1e9f;
            if (Q > 0 && nb > 0)
            {
                const int b0 = nb * (H - 1 - y) / H, b1 = std::max(b0 + 1, nb * (H - y) / H);
                for (int q = q0; q < std::min(q1, Q); ++q)
                    for (int b = b0; b < std::min(b1, nb); ++b)
                        m = std::max(m, static_cast<float>(valorDb(b, q)));
            }
            pool_[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x)] = m;
            topo = std::max(topo, m);
        }
    }
    topo_ = topo > -1e8f ? topo : 0.0;
    // 2.º passo: Contraste = piso em dB abaixo do topo da vista (VOCABULARIO): abaixo dele escuro (--slide), o topo
    // = --spec (ADR-022).
    const auto& p = temaDe(*this).p();
    const float piso = vista_.contrasteDb;
    const auto t0 = static_cast<float>(topo_);
    juce::Image::BitmapData bd(raster_, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            const float m = pool_[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x)] - t0;
            const float a = std::clamp((m - piso) / -piso, 0.0f, 1.0f);
            bd.setPixelColour(x, y, p.slide.interpolatedWith(p.spec, a));
        }
}

void PainelLupa::calcularLente(std::int64_t fim)
{
    if (modoArquivo_)
        return; // em modo arquivo a lente vem da thread de leitura (arquivo inteiro)
    lerTabela();
    lente_ = {};
    motivoLente_ = u8("sem imagem");
    auto* tb = f_.imagensUi();
    {
        const auto c = chaveDe(f_.apvts());
        if (tinta::validar(c, f_.taxaAmostragem() > 0.0 ? f_.taxaAmostragem() : tinta::FS_REF) != tinta::ErroChave::Ok)
        {
            motivoLente_ = u8("CHAVE inviável");
            return;
        }
    }
    if (tb == nullptr || !temTabela_)
        return;
    const auto& t = tb->leitura();
    const std::int64_t ini0 = rev_.total() - static_cast<std::int64_t>(rev_.guardadas());
    if (fim < 0 || fim > rev_.total())
        fim = rev_.total();
    const std::int64_t ini = std::max(ini0, fim - static_cast<std::int64_t>(LENTE_S * rev_.fs()));
    std::vector<float> x;
    std::vector<double> pos;
    motivoLente_ = u8("medindo");
    if (fim - ini < vista_.n)
        return;
    rev_.trecho(ini, static_cast<std::size_t>(fim - ini), x, pos);
    lente_ = lupa::rhoTrecho(x.data(), pos.data(), x.size(), rev_.fs(), vista_.n, lupa::HOP_FRAC * 2, t, I_, loop_, legCalc_);
    motivoLente_ = lente_.valido ? juce::String() : u8("sem coluna da imagem");
}

juce::String PainelLupa::textoChip() const
{
    // Lupa.dc.html, chips por quadro: N < N1 fora de foco; N = N1 sem Enquadrar "CHAVE · ENQUADRE ↕"; em foco.
    const int c = n1();
    if (vista_.n < c)
        return vista_.n <= 1024 ? "FORA DE FOCO" : "AINDA FORA DE FOCO";
    if (vista_.enquadrar)
        return "EM FOCO";
    return vista_.n == c ? u8("CHAVE · ENQUADRE ↕") : u8("ENQUADRE ↕");
}

juce::String PainelLupa::textoLeitura() const
{
    const double fs = revelacao().fs();
    const double dtMs = vista_.n / fs * 1000.0, df = fs / vista_.n;
    juce::String s = u8("Δt ") + (dtMs >= 1000.0 ? comVirgula(dtMs / 1000.0, 2) + " s" : tresAlgarismos(dtMs) + " ms") +
                     u8(" · Δf ") + tresAlgarismos(df) + " Hz";
    if (vista_.enquadrar && !modoArquivo_)
        s += u8(" · ") + juce::String(juce::roundToInt(revelacao().vista().duracaoS)) + " s";
    if (vista_.normalizar)
        s += u8(" · por fileira");
    if (modoArquivo_ && arquivo_ != nullptr)
        s += u8(" · arquivo ") + comVirgula(static_cast<double>(arquivo_->x.size()) / arquivo_->fs, 1) + " s";
    return s;
}

juce::String PainelLupa::textoLente() const
{
    if (!lente_.valido)
        return u8("nesta lente — ") + (motivoLente_.isNotEmpty() ? motivoLente_ : u8("medindo"));
    return u8("nesta lente ") + comVirgula(lente_.rho, 2) + u8(" · ┃ = CHAVE");
}

// ---- LUPA sobre arquivo (AC-4, ADR-030) ----

void PainelLupa::pedirArquivo(const juce::File& f, std::shared_ptr<const lupa::Arquivo> dados)
{
    if (leitor_ == nullptr)
        leitor_ = std::make_unique<lupa::LeitorArquivo>();
    lupa::LeitorArquivo::Pedido pd;
    pd.arquivo = f;
    pd.dados = std::move(dados);
    pd.vista = rev_.vista(); // faixa e N da vista atual; a duração vira a do arquivo
    pd.vista.n = vista_.n;
    pd.c = std::max(1e-6, static_cast<double>(valor(f_.apvts(), id::tintaColunasPorS)));
    pd.loop = valor(f_.apvts(), id::tintaLoop) > 0.5f;
    pd.n1 = n1();
    lerTabela();
    if (auto* tb = f_.imagensUi(); tb != nullptr && temTabela_)
        pd.tabela = std::make_shared<const tinta::ImageTable>(tb->leitura()); // cópia na message thread
    leitor_->pedir(std::move(pd));
}

void PainelLupa::abrirArquivo(const juce::File& f)
{
    avisoArquivo_ = u8("lendo ") + f.getFileName() + u8("…");
    pedirArquivo(f, nullptr);
    repaint();
}

void PainelLupa::receberArquivo(std::unique_ptr<lupa::LeitorArquivo::Resultado> r)
{
    if (r == nullptr || r->dados == nullptr)
        return;
    const auto& a = *r->dados;
    if (!a.ok || r->rev == nullptr)
    {
        // Recusa (fs ≠ 48 kHz, formato, arquivo ruim): aviso com o motivo; o modo atual continua.
        avisoArquivo_ = a.nome + u8(": ") + a.motivo;
        repaint();
        return;
    }
    arquivo_ = r->dados;
    revArq_ = std::move(r->rev);
    lente_ = r->lente;
    motivoLente_ = lente_.valido ? juce::String() : (temTabela_ ? u8("sem coluna da imagem") : u8("sem imagem"));
    rho1Arq_ = r->rho1;
    rho2Arq_ = r->rho2;
    modoArquivo_ = true;
    avisoArquivo_ = a.cortado ? u8("arquivo de ") + juce::String(juce::roundToInt(static_cast<double>(a.amostrasNoArquivo) / a.fs)) +
                                    u8(" s: mostra os primeiros 64 s")
                              : juce::String();
    aoVivo_.setVisible(true);
    sujo_ = true;
    rasterizar();
    espectro_.repaint();
    atualizarMedidores();
    repaint();
}

void PainelLupa::voltarAoVivo()
{
    modoArquivo_ = false;
    revArq_.reset();
    arquivo_.reset();
    avisoArquivo_.clear();
    rho1Arq_ = rho2Arq_ = {};
    lente_ = {};
    aoVivo_.setVisible(false);
    sujo_ = true;
    tique(true);
    calcularLente();
    repaint();
}

bool PainelLupa::esperarArquivo(int prazoMs)
{
    const auto fim = juce::Time::getMillisecondCounterHiRes() + prazoMs;
    while (juce::Time::getMillisecondCounterHiRes() < fim)
    {
        if (leitor_ == nullptr)
            return false;
        auto r = leitor_->tomar();
        if (r != nullptr)
        {
            receberArquivo(std::move(r));
            return true;
        }
        juce::Thread::sleep(2);
    }
    return false;
}

void PainelLupa::escolherArquivo()
{
    chooser_ = std::make_unique<juce::FileChooser>(u8("Abrir arquivo na LUPA"), juce::File(), "*.wav;*.wave;*.flac");
    juce::Component::SafePointer<PainelLupa> eu(this);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [eu](const juce::FileChooser& fc) {
                              if (eu != nullptr && fc.getResult().existsAsFile())
                                  eu->abrirArquivo(fc.getResult());
                          });
}

bool PainelLupa::isInterestedInFileDrag(const juce::StringArray& arquivos)
{
    for (const auto& a : arquivos)
    {
        const auto e = juce::File(a).getFileExtension().toLowerCase();
        if (e == ".wav" || e == ".wave" || e == ".flac")
            return true;
    }
    return false;
}

void PainelLupa::filesDropped(const juce::StringArray& arquivos, int, int)
{
    for (const auto& a : arquivos)
        if (isInterestedInFileDrag(juce::StringArray(a)))
        {
            abrirArquivo(juce::File(a));
            return;
        }
}

// ---- Exportar revelação (AC-3 = AC-L1) ----

std::vector<std::uint8_t> PainelLupa::pixelsPng(int& largura, int& altura)
{
    auto& r = revelacao();
    r.atualizar();
    if (vista_.normalizar)
        r.medianas(medianas_);
    else
        medianas_.clear();
    largura = r.quadros();
    altura = r.bins();
    double topo = -1e300;
    for (int b = 0; b < altura; ++b)
        for (int q = 0; q < largura; ++q)
            topo = std::max(topo, valorDb(b, q));
    topo_ = largura > 0 && altura > 0 ? topo : 0.0;
    std::vector<std::uint8_t> px(static_cast<std::size_t>(std::max(largura, 0)) * static_cast<std::size_t>(std::max(altura, 0)));
    for (int y = 0; y < altura; ++y)
        for (int q = 0; q < largura; ++q) // fileira 0 do PNG = frequência mais alta (AC-3); dB relativo ao topo
            px[static_cast<std::size_t>(y) * static_cast<std::size_t>(largura) + static_cast<std::size_t>(q)] =
                lupa::pixelDb(valorDb(altura - 1 - y, q) - topo_, vista_.contrasteDb);
    return px;
}

std::vector<lupa::TextoPng> PainelLupa::metadadosPng()
{
    auto& r = revelacao();
    const auto c = chaveDe(f_.apvts());
    const double cps = static_cast<double>(valor(f_.apvts(), id::tintaColunasPorS));
    auto num = [](double v, int casas) { return juce::String(v, casas).toStdString(); };
    std::vector<lupa::TextoPng> t;
    t.push_back({"CIPHRA:N", std::to_string(vista_.n)});
    t.push_back({"CIPHRA:fs", std::to_string(juce::roundToInt(r.fs()))});
    t.push_back({"CIPHRA:contraste_db", std::to_string(juce::roundToInt(vista_.contrasteDb))});
    t.push_back({"CIPHRA:normalizar", vista_.normalizar ? "1" : "0"});
    // dB do pixel = topo + Contraste·(1 − pixel/255) (com Normalizar, relativo à mediana de cada bin).
    t.push_back({"CIPHRA:topo_db", num(topo_, 6)});
    t.push_back({"CIPHRA:chave", "N1=" + std::to_string(c.n1) + " m=" + std::to_string(c.m) + " f_lo=" + num(c.fLo, 3) +
                                     " R=" + std::to_string(c.linhas) + " c=" + num(cps, 3) + " delta=" + num(c.delta(), 6)});
    t.push_back({"CIPHRA:vista", "k_min=" + std::to_string(r.kMin()) + " bins=" + std::to_string(r.bins()) +
                                     " hop=" + std::to_string(r.hop()) + " quadros=" + std::to_string(r.quadros())});
    // ρ₁ (N1, hop N1/8) e ρ₂ (1024, hop 256) do trecho da vista, como o Medidor (plano 05-05); só com imagem.
    lupa::Rho r1, r2;
    if (modoArquivo_)
    {
        r1 = rho1Arq_;
        r2 = rho2Arq_;
    }
    else if (lerTabela(), temTabela_ && r.quadros() > 0)
    {
        const auto ini = std::max(r.inicioQuadro(0), r.total() - static_cast<std::int64_t>(r.guardadas()));
        const auto fim = r.inicioQuadro(r.quadros() - 1) + vista_.n;
        if (fim > ini)
        {
            std::vector<float> x;
            std::vector<double> pos;
            r.trecho(ini, static_cast<std::size_t>(fim - ini), x, pos);
            const auto& tb = f_.imagensUi()->leitura();
            r1 = lupa::rhoTrecho(x.data(), pos.data(), x.size(), r.fs(), c.n1, 8, tb, I_, loop_, legCalc_);
            r2 = lupa::rhoTrecho(x.data(), pos.data(), x.size(), r.fs(), 1024, 4, tb, I_, loop_, legCalc_);
        }
    }
    if (r1.valido)
        t.push_back({"CIPHRA:rho1", num(r1.rho, 6)});
    if (r2.valido)
        t.push_back({"CIPHRA:rho2", num(r2.rho, 6)});
    t.push_back({"CIPHRA:modo", modoArquivo_ ? "arquivo" : "ao vivo"});
#ifdef JucePlugin_VersionString
    t.push_back({"Software", std::string("CIPHRA ") + JucePlugin_VersionString});
#else
    t.push_back({"Software", "CIPHRA"});
#endif
    return t;
}

bool PainelLupa::exportarPng(const juce::File& destino, juce::String* erro)
{
    int w = 0, h = 0;
    const auto px = pixelsPng(w, h);
    if (w < 1 || h < 1)
    {
        if (erro != nullptr)
            *erro = u8("a revelação ainda está vazia");
        return false;
    }
    const auto png = lupa::pngCinza(px, w, h, metadadosPng());
    if (png.isEmpty() || !destino.replaceWithData(png.getData(), png.getSize()))
    {
        if (erro != nullptr)
            *erro = u8("não deu para gravar ") + destino.getFullPathName();
        return false;
    }
    return true;
}

void PainelLupa::escolherExportar()
{
    chooser_ = std::make_unique<juce::FileChooser>(u8("Exportar revelação"), juce::File(), "*.png");
    juce::Component::SafePointer<PainelLupa> eu(this);
    chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles |
                              juce::FileBrowserComponent::warnAboutOverwriting,
                          [eu](const juce::FileChooser& fc) {
                              if (eu == nullptr || fc.getResult() == juce::File())
                                  return;
                              juce::String erro;
                              if (!eu->exportarPng(fc.getResult().withFileExtension("png"), &erro))
                                  juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                                                   .withIconType(juce::MessageBoxIconType::WarningIcon)
                                                                   .withTitle(u8("Exportar revelação"))
                                                                   .withMessage(erro)
                                                                   .withButton("OK", 1)
                                                                   .withAssociatedComponent(eu.getComponent()),
                                                               nullptr);
                          });
}

void PainelLupa::atualizar()
{
    // A CHAVE ou a duração da imagem mudaram: a vista (N1 na lista, Enquadrar) acompanha.
    {
        const auto vals = valoresN();
        bool rotuloCerto = true;
        for (std::size_t i = 0; i < botoesN_.size(); ++i)
            rotuloCerto = rotuloCerto && botoesN_[i]->getButtonText().startsWith(juce::String(vals[i]));
        const bool chaveNaLista = botoesN_[2]->getButtonText().contains("CHAVE") || botoesN_[3]->getButtonText().contains("CHAVE");
        if (!rotuloCerto || !chaveNaLista || (enquadrar_.isEnabled() != enquadrarPossivel()))
            aplicarVista();
    }
    atualizarMedidores();
    repaint(0, 40, getWidth(), 22);
}

void PainelLupa::atualizarMedidores()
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
    const juce::String lente = textoLente();
    if (medindo)
    {
        const juce::String sub = trocando ? u8("medindo · CHAVE nova") : u8("medindo · janela de 8 s");
        leg_.definir(false, 0.0f, -1.0f, false, traco, sub, "Legibilidade: medindo; " + lente);
        ocu_.definir(false, 0.0f, -1.0f, false, traco, sub, u8("Ocultação: medindo"));
        mar_.definir(false, 0.0f, -1.0f, false, traco, sub, "Margem: medindo");
        return;
    }
    if (n.rhoValido)
    {
        const auto rho1 = static_cast<float>(n.rho1), rho2 = static_cast<float>(n.rho2);
        // Lupa.dc.html: o número é ρ com a CHAVE; a barra é "nesta lente" e o traço ┃ marca o valor na CHAVE.
        const float barra = lente_.valido ? std::max(0.0f, static_cast<float>(lente_.rho)) : std::max(0.0f, rho1);
        leg_.definir(true, barra, std::clamp(rho1, 0.0f, 1.0f), false, u8("ρ ") + comVirgula(rho1, 2), lente,
                     "Legibilidade: rho " + comVirgula(rho1, 2) + " com a CHAVE; " + lente);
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
    : Secao("TINTA"), f_(f), avancado_(u8("Avançado ▸")), escolher_(u8("Escolher arquivo…")), escrita_(f.apvts(), id::tintaModo, "Escrita", 2, 4),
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
    escolher_.setTitle(u8("Escolher arquivo de imagem"));
    escolher_.setTooltip(u8("PNG ou JPG"));
    escolher_.onClick = [this] { escolherImagem(); };
    if (f_.aceitaCargas())
        addAndMakeVisible(escolher_);
    sob_.aoBotao = [this](int i) { botaoCarga(i); };
    sob_.aoFileiras = [this](int r) { escolherFileiras(r); };
    addChildComponent(sob_);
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
    if (carga_ == Carga::Normal)
    {
        const juce::String nome = f_.imagemDoUsuario() ? (f_.nomeImagem().isNotEmpty() ? f_.nomeImagem() : u8("imagem do usuário"))
                                                       : u8("rosto64 (padrão)");
        imagem_.definir(nome, juce::String(tam.y) + u8(" fileiras × ") + juce::String(tam.x) + " colunas" +
                                  (caos ? u8("\nperfil = mesa ↓") : juce::String()),
                        f_.aceitaCargas() ? juce::String() : u8("arraste PNG ou JPG"));
    }
    repaint();
}

// ---- TINTA: carga de imagem (F4; plano 05-08, ADR-031) ----

PainelTinta::~PainelTinta()
{
    stopTimer();
}

void PainelTinta::abrirImagem(const juce::File& f)
{
    erro_.clear();
    lida_.reset();
    arrasteNome_ = f.getFileName();
    carga_ = Carga::Lendo;
    mostrarCarga();
    idLeitura_ = tarefa_.pedir([f](const std::function<bool()>&) -> std::shared_ptr<void> {
        return std::make_shared<cargas::ImagemLida>(cargas::lerImagem(f));
    });
    startTimerHz(20);
}

void PainelTinta::abrirImagem(std::shared_ptr<cargas::ImagemLida> l)
{
    if (l == nullptr)
        return;
    arrasteNome_ = l->nome;
    if (!l->ok)
    {
        erro_ = l->motivo;
        carga_ = Carga::Erro;
        mostrarCarga();
        return;
    }
    lida_ = std::move(l);
    // Cargas.dc.html: "colunas demais" julga a proporção com 64 fileiras (quadro 5); "grande demais" pelo lado
    // (ADR-031 (7)); senão o recorte, com as fileiras atuais se estiverem em {64, 96, 128} e couberem.
    const auto p64 = cargas::propor(lida_->W, lida_->H, 64);
    if (p64.erro == cargas::Erro::ColunasDemais)
    {
        rEscolhido_ = 64;
        carga_ = Carga::ColunasDemais;
    }
    else if (p64.erro == cargas::Erro::GrandeDemais)
        carga_ = Carga::GrandeDemais;
    else
    {
        const int atual = inteiro(f_.apvts(), id::tintaLinhas);
        rEscolhido_ = 64;
        for (int r : cargas::FILEIRAS_RECORTE)
            if (r == atual && cargas::colunasPara(lida_->W, lida_->H, r) <= cargas::COLUNAS_MAX)
                rEscolhido_ = r;
        carga_ = Carga::Recorte;
    }
    mostrarCarga();
}

void PainelTinta::escolherImagem()
{
    chooser_ = std::make_unique<juce::FileChooser>(u8("Escrever imagem na TINTA"), juce::File(), "*.png;*.jpg;*.jpeg");
    juce::Component::SafePointer<PainelTinta> eu(this);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [eu](const juce::FileChooser& fc) {
                              if (eu != nullptr && fc.getResult().existsAsFile())
                                  eu->abrirImagem(fc.getResult());
                          });
}

void PainelTinta::escolherFileiras(int R)
{
    if (carga_ != Carga::Recorte || lida_ == nullptr)
        return;
    if (cargas::colunasPara(lida_->W, lida_->H, R) > cargas::COLUNAS_MAX)
        return;
    rEscolhido_ = R;
    mostrarCarga();
}

void PainelTinta::escrever(int R, bool recortar)
{
    if (lida_ == nullptr)
        return;
    carga_ = Carga::Escrevendo;
    mostrarCarga();
    auto l = lida_;
    idEscrita_ = tarefa_.pedir([l, R, recortar](const std::function<bool()>&) -> std::shared_ptr<void> {
        auto red = std::make_shared<Reduzida>();
        red->R = R;
        red->nome = l->nome;
        if (recortar)
            red->lum = cargas::recortarColunas(l->lum, l->W, l->H, R);
        else
            red->lum = cargas::reduzir(l->lum, l->W, l->H, cargas::colunasPara(l->W, l->H, R), R);
        red->C = R > 0 ? static_cast<int>(red->lum.size()) / R : 0;
        return red;
    });
    startTimerHz(20);
}

void PainelTinta::botaoCarga(int i)
{
    const auto cancelar = [this] {
        lida_.reset();
        carga_ = Carga::Normal;
        mostrarCarga();
        atualizar();
    };
    switch (carga_)
    {
    case Carga::Recorte: // Cancelar | Escrever
        if (i == 1)
            escrever(rEscolhido_, false);
        else
            cancelar();
        break;
    case Carga::GrandeDemais: // Reduzir para R × C | Cancelar
        if (i == 0)
            escrever(cargas::propor(lida_->W, lida_->H, 64).rReduzir, false);
        else
            cancelar();
        break;
    case Carga::ColunasDemais: // Recortar em 1024 colunas | Usar R' fileiras (se couber) | Cancelar
    {
        const auto pr = cargas::propor(lida_->W, lida_->H, 64);
        const juce::String rotulo = i < sob_.nBotoes() ? sob_.botao(i).getButtonText() : juce::String();
        if (i == 0)
            escrever(64, true);
        else if (pr.rCaber > 0 && rotulo.startsWith("Usar"))
            escrever(pr.rCaber, false);
        else
            cancelar();
        break;
    }
    case Carga::Normal:
    case Carga::Arrastando:
    case Carga::Lendo:
    case Carga::Escrevendo:
    case Carga::Erro:
        break;
    }
}

void PainelTinta::mostrarCarga()
{
    const bool sobre = carga_ == Carga::Recorte || carga_ == Carga::GrandeDemais || carga_ == Carga::ColunasDemais;
    sob_.setVisible(sobre);
    imagem_.setVisible(!sobre);
    escrita_.setVisible(!sobre);
    escolher_.setVisible(!sobre && f_.aceitaCargas());
    imagem_.realcar(carga_ == Carga::Arrastando);
    imagem_.alertar(carga_ == Carga::Erro);
    const auto dims = [this] {
        // Dimensões antes do nome: se não couber, corta o nome, não o tamanho.
        return lida_ != nullptr ? juce::String(lida_->W) + u8(" × ") + juce::String(lida_->H) + u8(" px · ") + lida_->nome
                                : arrasteNome_;
    };
    const double cps = std::max(1e-9, static_cast<double>(valor(f_.apvts(), id::tintaColunasPorS)));
    switch (carga_)
    {
    case Carga::Normal:
        atualizar();
        break;
    case Carga::Arrastando:
        imagem_.definir(u8("Solte para escrever"), arrasteDetalhe_, {});
        break;
    case Carga::Lendo:
        imagem_.definir(u8("lendo…"), arrasteNome_, {});
        break;
    case Carga::Escrevendo:
        imagem_.definir(u8("escrevendo…"), arrasteNome_, {});
        break;
    case Carga::Erro:
        imagem_.definir(u8("⚠ ") + erro_, arrasteNome_, f_.aceitaCargas() ? juce::String() : u8("arraste PNG ou JPG"));
        break;
    case Carga::Recorte:
    {
        // Cargas.dc.html, F4 quadro 3: fileiras escolhidas, colunas pela proporção, leituras ao vivo.
        auto ch = chaveDe(f_.apvts());
        ch.linhas = rEscolhido_;
        const int C = cargas::colunasPara(lida_->W, lida_->H, rEscolhido_);
        Sobreposicao::Conteudo c;
        c.titulo = u8("Recorte · ") + juce::String(rEscolhido_) + u8(" × ") + juce::String(C);
        c.linha = dims();
        c.fileiras = rEscolhido_;
        for (int k = 0; k < 3; ++k)
            c.fileirasOk[static_cast<std::size_t>(k)] =
                cargas::colunasPara(lida_->W, lida_->H, cargas::FILEIRAS_RECORTE[k]) <= cargas::COLUNAS_MAX;
        const double d = C / cps;
        c.pares = {{"Colunas", juce::String(C)},
                   {"Banda", juce::String(juce::roundToInt(ch.frequencia(0))) + u8("–") +
                                 juce::String(juce::roundToInt(ch.frequencia(rEscolhido_ - 1))) + " Hz"},
                   {u8("Duração"), comVirgula(d, d < 100.0 ? 1 : 0) + u8(" s a ") + textoCps(cps) + " col/s"}};
        c.botoes = {u8("Cancelar"), u8("Escrever")};
        c.botoesLadoALado = true;
        c.cancelar = 0;
        sob_.mostrar(c);
        break;
    }
    case Carga::GrandeDemais:
    {
        // F4 quadro 4: "Sempre com saída proposta, nunca só recusa."
        const auto pr = cargas::propor(lida_->W, lida_->H, 64);
        Sobreposicao::Conteudo c;
        c.titulo = u8("Imagem grande demais");
        c.alerta = true;
        c.linha = dims();
        c.texto = u8("A TINTA escreve no máximo 128 fileiras × 1024 colunas.");
        c.botoes = {u8("Reduzir para ") + juce::String(pr.rReduzir) + u8(" × ") +
                        juce::String(cargas::colunasPara(lida_->W, lida_->H, pr.rReduzir)),
                    u8("Cancelar")};
        c.cancelar = 1;
        sob_.mostrar(c);
        break;
    }
    case Carga::ColunasDemais:
    {
        // F4 quadro 5: a proporção é o problema; duas saídas (+ Cancelar, plano 05-08).
        const auto pr = cargas::propor(lida_->W, lida_->H, 64);
        const double razao = static_cast<double>(lida_->W) / lida_->H;
        Sobreposicao::Conteudo c;
        c.titulo = u8("Colunas demais");
        c.alerta = true;
        c.linha = dims();
        c.texto = u8("Com 64 fileiras, a proporção ") + comVirgula(razao, std::abs(razao - std::round(razao)) < 0.05 ? 0 : 1) +
                  u8(" : 1 pede ") + juce::String(pr.C) + u8(" colunas (máximo 1024, ou ") + comVirgula(pr.C / cps, 0) +
                  u8(" s a ") + textoCps(cps) + u8(" col/s).");
        c.botoes = {u8("Recortar em 1024 colunas")};
        if (pr.rCaber > 0)
            c.botoes.push_back(u8("Usar ") + juce::String(pr.rCaber) + u8(" fileiras"));
        c.botoes.push_back(u8("Cancelar"));
        c.cancelar = static_cast<int>(c.botoes.size()) - 1;
        sob_.mostrar(c);
        break;
    }
    }
    repaint();
}

void PainelTinta::receber()
{
    std::uint64_t id = 0;
    if (auto r = tarefa_.tomar(&id); r != nullptr)
    {
        if (id == idLeitura_)
        {
            auto l = std::static_pointer_cast<cargas::ImagemLida>(r);
            if (carga_ == Carga::Arrastando)
            {
                // Lida durante o arraste: mostra as dimensões antes de soltar (F4 quadro 2).
                lida_ = l->ok ? l : nullptr;
                if (l->ok)
                    arrasteDetalhe_ = l->nome + u8(" · ") + juce::String(l->W) + u8(" × ") + juce::String(l->H) + " px";
                mostrarCarga();
            }
            else if (carga_ == Carga::Lendo)
                abrirImagem(l);
        }
        else if (id == idEscrita_ && carga_ == Carga::Escrevendo)
        {
            auto red = std::static_pointer_cast<Reduzida>(r);
            if (red->lum.empty() || !f_.carregarImagemUsuario(red->lum, red->C, red->R, red->nome))
            {
                erro_ = u8("a imagem não entrou");
                carga_ = Carga::Erro;
            }
            else
            {
                lida_.reset();
                carga_ = Carga::Normal;
            }
            mostrarCarga();
            atualizar();
        }
    }
    if (!tarefa_.ocupado())
        stopTimer();
}

void PainelTinta::timerCallback()
{
    receber();
}

bool PainelTinta::esperarCarga(int ms)
{
    const bool ok = tarefa_.esperar(ms);
    receber();
    return ok;
}

bool PainelTinta::isInterestedInFileDrag(const juce::StringArray& arquivos)
{
    return f_.aceitaCargas() && arquivos.size() == 1 && cargas::extensaoImagem(arquivos[0]);
}

void PainelTinta::fileDragEnter(const juce::StringArray& arquivos, int, int)
{
    const juce::File f(arquivos[0]);
    arrasteNome_ = f.getFileName();
    arrasteDetalhe_ = arrasteNome_;
    lida_.reset();
    carga_ = Carga::Arrastando;
    mostrarCarga();
    idLeitura_ = tarefa_.pedir([f](const std::function<bool()>&) -> std::shared_ptr<void> {
        return std::make_shared<cargas::ImagemLida>(cargas::lerImagem(f));
    });
    startTimerHz(20);
}

void PainelTinta::fileDragExit(const juce::StringArray&)
{
    if (carga_ == Carga::Arrastando)
    {
        lida_.reset();
        idLeitura_ = 0;
        carga_ = Carga::Normal;
        mostrarCarga();
    }
}

void PainelTinta::filesDropped(const juce::StringArray& arquivos, int, int)
{
    if (lida_ != nullptr && lida_->nome == juce::File(arquivos[0]).getFileName())
    {
        carga_ = Carga::Lendo;
        abrirImagem(lida_);
        return;
    }
    if (tarefa_.ocupado() && idLeitura_ != 0)
    {
        carga_ = Carga::Lendo; // a leitura do arraste continua; receber() segue
        mostrarCarga();
        return;
    }
    abrirImagem(juce::File(arquivos[0]));
}

void PainelTinta::resized()
{
    const int w = getWidth();
    const int p = 12;
    avancado_.setBounds(w - p - 80, p - 4, 80, 18);
    imagem_.setBounds(p, 33, w - 2 * p, 84);
    // Plano 05-08: "Escolher arquivo…" na linha de dica da zona, à direita da miniatura (Cargas.dc.html, quadro 1).
    escolher_.setBounds(p + 8 + 48 + 10, 33 + 84 - 22, w - 2 * p - 8 - 48 - 10 - 6, 18);
    escrita_.setBounds(p, 141, w - 2 * p, 56);
    sob_.setBounds(p, 33, w - 2 * p, 164);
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
