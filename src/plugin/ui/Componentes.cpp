#include "Componentes.h"

#include "Parametros.h"

#include <cmath>

// APIs conferidas no fonte do JUCE 9.0.5 (FONTES, plano 05-06): Slider (juce_Slider.h; keyPressed com setas
// pelo intervalo em juce_Slider.cpp:1029, sem Page/Home/End: acrescentados aqui), AudioProcessorValueTreeState::
// {Slider,Button,ComboBox}Attachment e ParameterAttachment (juce_ParameterAttachments.h), AccessibilityHandler,
// AccessibilityValueInterface e AccessibilityTextValueInterface (juce_AccessibilityHandler.h,
// juce_AccessibilityValueInterface.h).
namespace ciphra::plugin::ui
{

const Tema& temaDe(const juce::Component& c)
{
    if (auto* t = dynamic_cast<const Tema*>(&c.getLookAndFeel()))
        return *t;
    static const Tema reserva(estadoui::Tema::Fosforo); // componente fora de um editor (testes)
    return reserva;
}

namespace
{
const juce::String TRACO = juce::String::fromUTF8("—");

// Rótulo de acessibilidade fixo (texto + valor) para componentes de leitura.
class AcessoTexto final : public juce::AccessibilityHandler
{
public:
    AcessoTexto(juce::Component& c, juce::AccessibilityRole papel, std::function<juce::String()> valor)
        : juce::AccessibilityHandler(c, papel, juce::AccessibilityActions{},
                                     Interfaces{std::make_unique<Valor>(std::move(valor))})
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
} // namespace

// ---- SliderCiphra ----

SliderCiphra::SliderCiphra(juce::AudioProcessorValueTreeState& apvts, const juce::String& id,
                           juce::Slider::SliderStyle estilo)
    : param_(apvts.getParameter(id))
{
    jassert(param_ != nullptr);
    setComponentID(id); // um controle por ID de PARAMS (teste de attachment, plano 05-06)
    setSliderStyle(estilo);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    if (estilo == juce::Slider::RotaryHorizontalVerticalDrag)
        setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    // Arrasto: vertical no knob e no campo (Notas: "Knob: arrasto vertical; Shift = fino").
    setMouseDragSensitivity(200);
    setVelocityModeParameters(0.3, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    anexo_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, *this);
    setDoubleClickReturnValue(true, static_cast<double>(param_->convertFrom0to1(param_->getDefaultValue())));
    // O AccessibilityHandler do Slider lê o valor por getTextFromValue (juce_Slider.cpp, SliderAccessibilityHandler):
    // o mesmo texto curto com unidade da tela (E7). A edição digitada aceita vírgula e o sinal tipográfico.
    textFromValueFunction = [this](double v) { return textoDe(v); };
    valueFromTextFunction = [](const juce::String& t) {
        return t.replaceCharacter(',', '.').replace(juce::String::fromUTF8("−"), "-").retainCharacters("0123456789.-+eE")
            .getDoubleValue();
    };
    setWantsKeyboardFocus(true);
    setTitle(param_->getName(64));
    setName(param_->getName(64));
    parametroSync_ = apvts.getParameter(id::quedaSync);
    const auto& r = param_->getNormalisableRange();
    setHelpText(juce::String::fromUTF8("faixa ") + param_->getText(0.0f, 32) + " " + param_->getLabel() +
                juce::String::fromUTF8(" a ") + param_->getText(1.0f, 32) + " " + param_->getLabel());
    juce::ignoreUnused(r);
}

double SliderCiphra::passo() const
{
    const auto& r = param_->getNormalisableRange();
    if (r.interval > 0.0f)
        return static_cast<double>(r.interval);
    return (getMaximum() - getMinimum()) / 100.0; // 1 % da faixa [recomendação]
}

bool SliderCiphra::keyPressed(const juce::KeyPress& k)
{
    // E7: Page ±10 passos, Home/End nos limites; setas pelo Slider do JUCE (±1 intervalo).
    const auto mudar = [this](double v) {
        setValue(juce::jlimit(getMinimum(), getMaximum(), v), juce::sendNotificationSync);
        return true;
    };
    if (k == juce::KeyPress::pageUpKey)
        return mudar(getValue() + 10.0 * passo());
    if (k == juce::KeyPress::pageDownKey)
        return mudar(getValue() - 10.0 * passo());
    if (k == juce::KeyPress::homeKey)
        return mudar(getMinimum());
    if (k == juce::KeyPress::endKey)
        return mudar(getMaximum());
    if (!k.getModifiers().isAnyModifierKeyDown())
    {
        if (k == juce::KeyPress::upKey || k == juce::KeyPress::rightKey)
            return mudar(getValue() + passo());
        if (k == juce::KeyPress::downKey || k == juce::KeyPress::leftKey)
            return mudar(getValue() - passo());
    }
    return juce::Slider::keyPressed(k);
}

void SliderCiphra::mouseUp(const juce::MouseEvent& e)
{
    juce::Slider::mouseUp(e);
    if (!e.mouseWasDraggedSinceMouseDown() && e.getNumberOfClicks() == 1 && aoClicarSemArrastar &&
        getSliderStyle() == juce::Slider::LinearBarVertical)
        aoClicarSemArrastar();
}

juce::String SliderCiphra::textoValor() const
{
    return textoDe(getValue());
}

juce::String SliderCiphra::textoDe(double v) const
{
    // Texto curto do canvas ("0,80", "1,00 ×", "3000 Hz", "2,00 col/s"): casas pela largura da faixa [recomendação:
    // ≥ 100 → 0, ≥ 10 → 1, senão 2], inteiro para parâmetros inteiros, unidade de PARAMS (label). Duração L como
    // fração de compasso com queda.sync ligado, senão em ms (PARAMS, queda.duracao). Vírgula decimal.
    juce::String t;
    if (getComponentID() == id::quedaDuracao)
    {
        const bool sync = parametroSync_ != nullptr && parametroSync_->getValue() > 0.5f;
        const auto u = static_cast<float>(v);
        if (sync)
        {
            const double c = duracaoCompassos(u);
            t = c >= 1.0 ? comVirgula(c, std::abs(c - std::round(c)) < 1e-6 ? 0 : 2) + " comp."
                         : "1/" + juce::String(juce::roundToInt(1.0 / c)) + " comp.";
        }
        else
            t = juce::String(juce::roundToInt(duracaoMs(u))) + " ms";
        return t;
    }
    const auto& r = param_->getNormalisableRange();
    const double faixa = static_cast<double>(r.end - r.start);
    if (dynamic_cast<juce::AudioParameterInt*>(param_) != nullptr || r.interval >= 1.0f)
        t = juce::String(juce::roundToInt(v));
    else
        t = comVirgula(v, faixa >= 100.0 ? 0 : (faixa >= 10.0 ? 1 : 2));
    const auto u = param_->getLabel();
    if (u.isNotEmpty())
        t << (u == "x" ? juce::String::fromUTF8(" ×") : " " + u);
    if (t.startsWithChar('-'))
        t = juce::String::fromUTF8("−") + t.substring(1); // sinal de menos tipográfico (canvas: "−12 dB")
    return t;
}

// ---- EdicaoValor ----

EdicaoValor::EdicaoValor(SliderCiphra& s) : s_(s)
{
    setEditable(false, false, false);
    setVisible(false);
    setJustificationType(juce::Justification::centredRight);
    onTextChange = [this] {
        auto t = getText().replaceCharacter(',', '.').replace(juce::String::fromUTF8("−"), "-").retainCharacters(
            "0123456789.-+eE");
        if (t.isNotEmpty())
            s_.setValue(juce::jlimit(s_.getMinimum(), s_.getMaximum(), t.getDoubleValue()), juce::sendNotificationSync);
        setVisible(false);
    };
    onEditorHide = [this] { setVisible(false); };
}

void EdicaoValor::abrir()
{
    setFont(temaDe(*this).f(Papel::Numero, 12.0f));
    setText(s_.textoValor().upToFirstOccurrenceOf(" ", false, false), juce::dontSendNotification);
    setVisible(true);
    toFront(true);
    showEditor();
}

// ---- Knob ----

Knob::Knob(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String rotulo, int diametro)
    : s_(apvts, id, juce::Slider::RotaryHorizontalVerticalDrag), edicao_(s_), rotulo_(std::move(rotulo)), d_(diametro)
{
    addAndMakeVisible(s_);
    addChildComponent(edicao_);
    s_.onValueChange = [this] { repaint(); };
    setTitle(rotulo_);
}

void Knob::atualizar() { repaint(); }

void Knob::resized()
{
    s_.setBounds((getWidth() - d_) / 2, 0, d_, d_);
    edicao_.setBounds(0, d_ + 15, getWidth(), 16);
}

void Knob::paint(juce::Graphics& g)
{
    // Canvas: rótulo 500 11px --fLabel --ink2; valor 500 12px --fNum --ink; nota 400 10px --fLabel --ink2.
    const auto& t = temaDe(*this);
    const float a = isEnabled() ? 1.0f : 0.55f;
    int y = d_ + 4;
    g.setColour(t.p().ink2.withMultipliedAlpha(a));
    g.setFont(t.f(Papel::Rotulo, d_ >= 44 ? 11.0f : 10.0f));
    g.drawText(rotulo_, 0, y, getWidth(), 12, juce::Justification::centred, false);
    y += 15;
    g.setColour(t.p().ink.withMultipliedAlpha(a));
    g.setFont(t.f(Papel::Numero, d_ >= 44 ? 12.0f : 11.0f));
    g.drawText(s_.textoValor(), 0, y, getWidth(), 14, juce::Justification::centred, false);
    if (nota_.isNotEmpty())
    {
        g.setColour(t.p().ink2);
        g.setFont(t.f(Papel::Rotulo, 10.0f, 400));
        g.drawText(nota_, 0, y + 16, getWidth(), 12, juce::Justification::centred, false);
    }
}

// ---- Campo ----

Campo::Campo(juce::AudioProcessorValueTreeState& apvts, const juce::String& id)
    : s_(apvts, id, juce::Slider::LinearBarVertical), edicao_(s_)
{
    addAndMakeVisible(s_);
    addChildComponent(edicao_);
    s_.textFromValueFunction = nullptr; // o attachment já instalou o texto do parâmetro
    s_.aoClicarSemArrastar = [this] { edicao_.abrir(); };
    s_.setSliderSnapsToMousePosition(false);
}

void Campo::resized()
{
    s_.setBounds(getLocalBounds());
    edicao_.setBounds(getLocalBounds());
}

// ---- Barra ----

Barra::Barra(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String rotulo)
    : s_(apvts, id, juce::Slider::LinearHorizontal), rotulo_(std::move(rotulo))
{
    addAndMakeVisible(s_);
    s_.setSliderSnapsToMousePosition(false);
    s_.onValueChange = [this] { repaint(); };
}

void Barra::resized()
{
    s_.setBounds(112, 0, getWidth() - 112 - 40, getHeight());
}

void Barra::paint(juce::Graphics& g)
{
    // Canvas (caosCtl): rótulo 104 px 500 11px --fLabel; valor 32 px à direita 500 12px --fNum.
    const auto& t = temaDe(*this);
    g.setColour(t.p().ink);
    g.setFont(t.f(Papel::Rotulo, 11.0f));
    g.drawText(rotulo_, 0, 0, 104, getHeight(), juce::Justification::centredLeft, false);
    g.setFont(t.f(Papel::Numero, 12.0f));
    g.drawText(s_.textoValor(), getWidth() - 36, 0, 36, getHeight(), juce::Justification::centredRight, false);
}

// ---- Segmentado ----

Segmentado::Segmentado(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String nomeGrupo,
                       int colunas, int vao)
    : param_(apvts.getParameter(id)), colunas_(colunas), vao_(vao)
{
    jassert(param_ != nullptr);
    setComponentID(id);
    setTitle(nomeGrupo);
    setFocusContainerType(juce::Component::FocusContainerType::focusContainer);
    juce::StringArray itens;
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(param_))
        itens = c->choices;
    else
        itens = {param_->getText(0.0f, 32), param_->getText(1.0f, 32)};
    const int n = itens.size();
    for (int i = 0; i < n; ++i)
    {
        auto b = std::make_unique<juce::TextButton>(itens[i]);
        b->setClickingTogglesState(true);
        b->setRadioGroupId(0x5E6 + i / 1000); // um grupo por segmentado
        b->getProperties().set(PROP_SEGMENTO, colunas_ > 0 ? 0 : (n == 1 ? 0 : (i == 0 ? 1 : (i == n - 1 ? 3 : 2))));
        b->setTitle(itens[i]);
        b->setWantsKeyboardFocus(true);
        b->onClick = [this, i] {
            if (botoes_[static_cast<std::size_t>(i)]->getToggleState() && anexo_ != nullptr)
                anexo_->setValueAsCompleteGesture(static_cast<float>(i));
        };
        addAndMakeVisible(*b);
        botoes_.push_back(std::move(b));
    }
    anexo_ = std::make_unique<juce::ParameterAttachment>(*param_, [this](float v) { aplicar(v); }, nullptr);
    anexo_->sendInitialUpdate();
}

Segmentado::~Segmentado() = default;

void Segmentado::aplicar(float valorReal)
{
    atual_ = juce::jlimit(0, static_cast<int>(botoes_.size()) - 1, static_cast<int>(std::lround(valorReal)));
    for (std::size_t i = 0; i < botoes_.size(); ++i)
        botoes_[i]->setToggleState(static_cast<int>(i) == atual_, juce::dontSendNotification);
    if (aoMudar)
        aoMudar(atual_);
}

void Segmentado::resized()
{
    const int n = static_cast<int>(botoes_.size());
    if (n == 0)
        return;
    if (colunas_ <= 0)
    {
        const int w = getWidth() / n;
        for (int i = 0; i < n; ++i)
            botoes_[static_cast<std::size_t>(i)]->setBounds(i * w - (i > 0 ? 1 : 0), 0, (i == n - 1 ? getWidth() - i * w : w) + (i > 0 ? 1 : 0),
                                                           getHeight());
        return;
    }
    const int linhas = (n + colunas_ - 1) / colunas_;
    const int w = (getWidth() - (colunas_ - 1) * vao_) / colunas_;
    const int h = (getHeight() - (linhas - 1) * vao_) / linhas;
    for (int i = 0; i < n; ++i)
        botoes_[static_cast<std::size_t>(i)]->setBounds((i % colunas_) * (w + vao_), (i / colunas_) * (h + vao_), w, h);
}

std::unique_ptr<juce::AccessibilityHandler> Segmentado::createAccessibilityHandler()
{
    return std::make_unique<AcessoTexto>(*this, juce::AccessibilityRole::group, [this] {
        return botoes_.empty() ? juce::String() : botoes_[static_cast<std::size_t>(atual_)]->getButtonText();
    });
}

// ---- Interruptor / BotaoAlternar / Escolha ----

Interruptor::Interruptor(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& texto)
    : juce::ToggleButton(texto)
{
    auto* p = apvts.getParameter(id);
    setComponentID(id);
    setTitle(p != nullptr ? p->getName(64) : id);
    setWantsKeyboardFocus(true);
    anexo_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, *this);
}

BotaoAlternar::BotaoAlternar(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String textoLigado,
                             juce::String textoDesligado)
    : lig_(std::move(textoLigado)), des_(std::move(textoDesligado))
{
    setClickingTogglesState(true);
    setComponentID(id);
    auto* p = apvts.getParameter(id);
    setTitle(p != nullptr ? p->getName(64) : id);
    setWantsKeyboardFocus(true);
    anexo_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, *this);
    setButtonText(getToggleState() ? lig_ : des_);
}

void BotaoAlternar::buttonStateChanged()
{
    juce::TextButton::buttonStateChanged();
    setButtonText(getToggleState() ? lig_ : des_);
}

void BotaoAlternar::clicked()
{
    juce::TextButton::clicked();
    setButtonText(getToggleState() ? lig_ : des_);
}

Escolha::Escolha(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, bool fonteNumerica)
{
    auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id));
    jassert(p != nullptr);
    if (p != nullptr)
    {
        addItemList(p->choices, 1);
        setTitle(p->getName(64));
    }
    setComponentID(id);
    getProperties().set(PROP_FONTE_NUM, fonteNumerica);
    setWantsKeyboardFocus(true);
    anexo_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, id, *this);
}

// ---- IndicadorChave ----

IndicadorChave::IndicadorChave() : juce::Button("CHAVE")
{
    setWantsKeyboardFocus(true);
    setTitle("CHAVE");
}

void IndicadorChave::definir(Estado e, int n1, double delta, int n2)
{
    if (e == e_ && n1 == n1_ && n2 == n2_ && std::abs(delta - delta_) < 1e-9)
        return;
    e_ = e;
    n1_ = n1;
    n2_ = n2;
    delta_ = delta;
    setDescription(descricao());
    repaint();
}

juce::String IndicadorChave::descricao() const
{
    // aria-label do canvas (Main.dc.html, cabeçalho).
    if (e_ == Estado::Inviavel)
        return juce::String::fromUTF8("CHAVE inviável: N1 ") + juce::String(n1_) + " com N2 " + juce::String(n2_) +
               ", nenhum delta separa as linhas";
    return "CHAVE: N1 " + juce::String(n1_) + ", delta " + comVirgula(delta_, 2) + juce::String::fromUTF8(" Hz, combinação viável");
}

void IndicadorChave::paintButton(juce::Graphics& g, bool realce, bool)
{
    // Main.dc.html (viável/inviável) e Componentes.dc.html (ativo = preenchido com o acento).
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    const auto r = getLocalBounds().toFloat().reduced(0.75f);
    const bool inv = e_ == Estado::Inviavel, ativo = e_ == Estado::Ativo;
    juce::Path caixa;
    caixa.addRoundedRectangle(r, p.rad);
    if (inv)
    {
        g.setColour(p.warnSoft);
        g.fillPath(caixa);
        juce::Path tr;
        const float tracos[] = {4.0f, 3.0f};
        juce::PathStrokeType(1.5f).createDashedStroke(tr, caixa, tracos, 2);
        g.setColour(p.warn);
        g.fillPath(tr);
    }
    else
    {
        t.brilho(g, caixa);
        g.setColour(ativo ? p.acc : p.panel);
        g.fillPath(caixa);
        g.setColour(p.acc);
        g.strokePath(caixa, juce::PathStrokeType(1.0f));
    }
    if (realce)
    {
        g.setColour(p.accSoft.withMultipliedAlpha(2.0f));
        g.fillPath(caixa);
    }
    const juce::Colour cor = inv ? p.warn : (ativo ? p.accInk : p.acc);
    const juce::Colour tinta = ativo ? p.accInk : p.ink;
    const juce::Colour tinta2 = ativo ? p.accInk : p.ink2;
    float x = 10.0f;
    const float cy = r.getCentreY();
    // Ícone: chave (círculo + haste) ou triângulo de alerta (svg do canvas, 16 × 16).
    juce::Path ic;
    if (inv)
    {
        ic.addTriangle(x + 8.0f, cy - 6.0f, x + 15.0f, cy + 6.0f, x + 1.0f, cy + 6.0f);
        g.setColour(cor);
        g.strokePath(ic, juce::PathStrokeType(1.5f));
        g.drawLine(x + 8.0f, cy - 1.5f, x + 8.0f, cy + 2.0f, 1.6f);
        g.fillEllipse(x + 7.2f, cy + 3.3f, 1.6f, 1.6f);
    }
    else
    {
        ic.addEllipse(x + 1.8f, cy - 3.2f, 6.4f, 6.4f);
        ic.startNewSubPath(x + 8.2f, cy);
        ic.lineTo(x + 15.0f, cy);
        ic.startNewSubPath(x + 12.5f, cy);
        ic.lineTo(x + 12.5f, cy + 3.0f);
        ic.startNewSubPath(x + 14.5f, cy);
        ic.lineTo(x + 14.5f, cy + 2.5f);
        g.setColour(cor);
        g.strokePath(ic, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    x += 16.0f + 8.0f;
    const auto pedaco = [&](const juce::String& s, juce::Font f, juce::Colour c) {
        const float w = juce::GlyphArrangement::getStringWidth(f, s);
        g.setFont(f);
        g.setColour(c);
        g.drawText(s, juce::Rectangle<float>(x, r.getY(), w + 2.0f, r.getHeight()), juce::Justification::centredLeft, false);
        x += w + 7.0f;
    };
    pedaco("CHAVE", t.f(Papel::Rotulo, 11.0f, 600).withExtraKerningFactor(0.12f), cor);
    if (inv)
    {
        pedaco("N1 " + juce::String(n1_) + juce::String::fromUTF8(" · N2 ") + juce::String(n2_), t.f(Papel::Numero, 12.0f), tinta);
        pedaco(juce::String::fromUTF8("δ —"), t.f(Papel::Numero, 12.0f), tinta2);
        pedaco(juce::String::fromUTF8("inviável"), t.f(Papel::Rotulo, 11.0f, 600), cor);
    }
    else
    {
        pedaco("N1 " + juce::String(n1_), t.f(Papel::Numero, 12.0f), tinta);
        pedaco(juce::String::fromUTF8("δ ") + comVirgula(delta_, 2) + " Hz", t.f(Papel::Numero, 12.0f), tinta2);
        pedaco(juce::String::fromUTF8("✓ viável"), t.f(Papel::Rotulo, 11.0f), tinta2);
    }
    if (hasKeyboardFocus(false))
        t.drawFocusOutline(g, r.expanded(1.0f));
}

// ---- Medidor ----

Medidor::Medidor(Tipo t) : t_(t)
{
    setWantsKeyboardFocus(false);
    setTitle(t == Tipo::Legibilidade ? "Legibilidade" : (t == Tipo::Ocultacao ? juce::String::fromUTF8("Ocultação")
                                                                                : juce::String("Margem")));
}

void Medidor::definir(bool valido, float barra, float marca, bool alerta, juce::String textoValor, juce::String sub,
                      juce::String descricaoAcessivel)
{
    valido_ = valido;
    barra_ = juce::jlimit(0.0f, 1.0f, barra);
    marca_ = marca;
    alerta_ = alerta;
    valor_ = std::move(textoValor);
    sub_ = std::move(sub);
    desc_ = std::move(descricaoAcessivel);
    setDescription(desc_);
    repaint();
    if (auto* h = getAccessibilityHandler())
        h->notifyAccessibilityEvent(juce::AccessibilityEvent::valueChanged);
}

void Medidor::paint(juce::Graphics& g)
{
    // Main.dc.html (LUPA, medidores 112 px): título 500 11px --fLabel, valor 500 12px --fNum; barra 6 px com borda
    // --ink2; Legibilidade: preenchimento --acc (brilho) + traço da CHAVE (2 × 12 --ink); Ocultação: fundo
    // --meterHatch + preenchimento --ink; sub 400 10px --ink2. Alerta: ⚠ + tracejado --warn (Componentes).
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    const float w = static_cast<float>(getWidth());
    g.setFont(t.f(Papel::Rotulo, 11.0f));
    g.setColour(alerta_ ? p.warn : p.ink);
    g.drawText(getTitle(), 0, 0, getWidth(), 13, juce::Justification::centredLeft, false);
    g.setFont(t.f(Papel::Numero, 12.0f));
    g.setColour(alerta_ ? p.warn : p.ink);
    g.drawText(valor_, 0, 0, getWidth(), 13, juce::Justification::centredRight, false);

    const juce::Rectangle<float> barra(0.0f, 17.0f, w, 6.0f);
    if (t_ == Tipo::Ocultacao || t_ == Tipo::Margem)
        t.hachurar(g, barra, p.hachuraMedidor.withAlpha(std::max(p.hachuraMedidor.getFloatAlpha(), 0.12f)), 4.0f);
    if (valido_)
    {
        juce::Path cheio;
        cheio.addRectangle(barra.withWidth(std::max(2.0f, barra_ * w)));
        if (t_ == Tipo::Legibilidade)
        {
            t.brilho(g, cheio);
            g.setColour(p.acc);
        }
        else
            g.setColour(alerta_ ? p.warn : p.ink);
        g.fillPath(cheio);
    }
    if (alerta_)
    {
        juce::Path borda, tr;
        borda.addRectangle(barra);
        const float tracos[] = {3.0f, 2.0f};
        juce::PathStrokeType(1.5f).createDashedStroke(tr, borda, tracos, 2);
        g.setColour(p.warn);
        g.fillPath(tr);
    }
    else
    {
        g.setColour(p.ink2);
        g.drawRect(barra, 1.0f);
    }
    if (valido_ && marca_ >= 0.0f)
    {
        g.setColour(p.ink);
        g.fillRect(juce::jlimit(0.0f, w - 2.0f, marca_ * w - 1.0f), 13.0f, 2.0f, 12.0f);
    }
    g.setFont(t.f(Papel::Rotulo, 10.0f, 400));
    g.setColour(alerta_ ? p.warn : p.ink2);
    g.drawText(sub_, 0, 27, getWidth(), 12, juce::Justification::centredLeft, false);
}

std::unique_ptr<juce::AccessibilityHandler> Medidor::createAccessibilityHandler()
{
    return std::make_unique<AcessoTexto>(*this, juce::AccessibilityRole::staticText, [this] { return desc_; });
}

// ---- ZonaSoltar ----

void ZonaSoltar::definir(juce::String nome, juce::String detalhe, juce::String dica)
{
    nome_ = std::move(nome);
    detalhe_ = std::move(detalhe);
    dica_ = std::move(dica);
    setDescription(nome_ + ", " + detalhe_.replace("\n", " ") + ". " + dica_);
    repaint();
}

void ZonaSoltar::realcar(bool sim)
{
    if (sim != realce_)
    {
        realce_ = sim;
        repaint();
    }
}

void ZonaSoltar::alertar(bool sim)
{
    if (sim != alerta_)
    {
        alerta_ = sim;
        repaint();
    }
}

void ZonaSoltar::paint(juce::Graphics& g)
{
    // Botão tracejado do canvas (borda 1px dashed --ink2): nome 500 12px --fNum; detalhe 400 11px --fLabel --ink2.
    // Arrastando (Cargas.dc.html, quadro 2): borda cheia no acento e fundo --accSoft.
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    juce::Path caixa, tr;
    caixa.addRoundedRectangle(r, p.rad);
    if (realce_)
    {
        g.setColour(p.accSoft);
        g.fillPath(caixa);
        g.setColour(p.acc);
        g.strokePath(caixa, juce::PathStrokeType(1.5f));
    }
    else
    {
        const float tracos[] = {4.0f, 3.0f};
        juce::PathStrokeType(1.0f).createDashedStroke(tr, caixa, tracos, 2);
        g.setColour(alerta_ ? p.warn : p.ink2);
        g.fillPath(tr);
    }
    int x = 8;
    if (miniatura && larguraMiniatura > 0)
    {
        miniatura(g, juce::Rectangle<int>(8, 8, larguraMiniatura, getHeight() - 16));
        x += larguraMiniatura + 10;
    }
    const bool compacto = getHeight() < 48;
    g.setColour(alerta_ ? p.warn : p.ink);
    g.setFont(t.f(Papel::Numero, 12.0f));
    if (compacto)
    {
        g.drawText(nome_, x, getHeight() / 2 - 13, getWidth() - x - 6, 14, juce::Justification::centredLeft, true);
        g.setColour(p.ink2);
        g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
        g.drawText(detalhe_, x, getHeight() / 2 + 2, getWidth() - x - 6, 12, juce::Justification::centredLeft, true);
        return;
    }
    // C4 do 05-08 (plano 06-03): na zona estreita da TINTA (miniatura à esquerda) "Solte para escrever" e
    // "⚠ arquivo ilegível (PNG/JPG)" não cabem numa linha a 12 px. Se o nome não couber, ele quebra em até 3 linhas a
    // 11 px e o detalhe desce para 1 linha; nada de reticências no nome. [recomendação], sem fonte no canvas.
    const int w = getWidth() - x - 6;
    int yDetalhe = 26, linhasDetalhe = 2;
    if (juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), nome_) > static_cast<float>(w))
    {
        g.setFont(t.f(Papel::Numero, 11.0f));
        // Estimativa de linhas pela largura a 11 px; a quebra por palavra perde ~1/3 de linha no pior caso.
        const float largura = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), nome_);
        const int linhas = largura > 1.5f * static_cast<float>(w) ? 3 : 2;
        g.drawFittedText(nome_, x, 6, w, 14 * linhas, juce::Justification::topLeft, linhas, 1.0f);
        yDetalhe = 8 + 14 * linhas;
        linhasDetalhe = 1;
    }
    else
        g.drawText(nome_, x, 8, w, 14, juce::Justification::centredLeft, true);
    g.setColour(p.ink2);
    g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
    g.drawFittedText(detalhe_, x, yDetalhe, w, 14 * linhasDetalhe, juce::Justification::topLeft, linhasDetalhe);
    g.drawText(dica_, x, getHeight() - 20, getWidth() - x - 6, 14, juce::Justification::centredLeft, true);
}

std::unique_ptr<juce::AccessibilityHandler> ZonaSoltar::createAccessibilityHandler()
{
    return std::make_unique<AcessoTexto>(*this, juce::AccessibilityRole::staticText, [this] { return getDescription(); });
}

// ---- Sobreposicao (plano 05-08) ----

Sobreposicao::Sobreposicao()
{
    setWantsKeyboardFocus(true);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    const int rs[3] = {64, 96, 128};
    for (int i = 0; i < 3; ++i)
    {
        auto& b = fileirasB_[static_cast<std::size_t>(i)];
        b.setButtonText(juce::String(rs[i]));
        b.setTitle(juce::String(rs[i]) + " fileiras");
        b.setClickingTogglesState(true);
        b.setRadioGroupId(5108);
        b.getProperties().set(PROP_SEGMENTO, i == 0 ? 1 : (i == 2 ? 3 : 2));
        b.getProperties().set(PROP_FONTE_NUM, true);
        b.onClick = [this, i, r = rs[i]] {
            if (fileirasB_[static_cast<std::size_t>(i)].getToggleState() && aoFileiras)
                aoFileiras(r);
        };
        addChildComponent(b);
    }
}

void Sobreposicao::mostrar(const Conteudo& c)
{
    c_ = c;
    if (static_cast<int>(botoes_.size()) != static_cast<int>(c_.botoes.size()))
    {
        botoes_.clear();
        for (std::size_t i = 0; i < c_.botoes.size(); ++i)
        {
            auto b = std::make_unique<juce::TextButton>();
            b->onClick = [this, i] {
                if (aoBotao)
                    aoBotao(static_cast<int>(i));
            };
            addAndMakeVisible(*b);
            botoes_.push_back(std::move(b));
        }
    }
    for (std::size_t i = 0; i < c_.botoes.size(); ++i)
    {
        botoes_[i]->setButtonText(c_.botoes[i]);
        botoes_[i]->setTitle(c_.botoes[i]);
    }
    const int rs[3] = {64, 96, 128};
    for (int i = 0; i < 3; ++i)
    {
        auto& b = fileirasB_[static_cast<std::size_t>(i)];
        b.setVisible(c_.fileiras > 0);
        b.setEnabled(c_.fileirasOk[static_cast<std::size_t>(i)]);
        b.setToggleState(c_.fileiras == rs[i], juce::dontSendNotification);
    }
    setTitle(c_.titulo);
    setDescription(c_.linha + ". " + c_.texto);
    resized();
    repaint();
}

void Sobreposicao::resized()
{
    const int w = getWidth(), h = getHeight();
    int y = 2 + 16 + (c_.linha.isEmpty() ? 0 : 16);
    if (c_.fileiras > 0)
    {
        const int bw = std::min(44, (w - 64) / 3);
        for (int i = 0; i < 3; ++i)
            fileirasB_[static_cast<std::size_t>(i)].setBounds(w - 3 * bw + i * bw, y + 2, bw, 22);
        y += 28;
    }
    yPares_ = y;
    y += static_cast<int>(c_.pares.size()) * 16;
    yTexto_ = y + 2;
    const int n = static_cast<int>(botoes_.size());
    if (n == 0)
        return;
    if (c_.botoesLadoALado)
    {
        const int bw = (w - 6 * (n - 1)) / n;
        for (int i = 0; i < n; ++i)
            botoes_[static_cast<std::size_t>(i)]->setBounds(i * (bw + 6), h - 26, bw, 26);
    }
    else
        for (int i = 0; i < n; ++i)
            botoes_[static_cast<std::size_t>(i)]->setBounds(0, h - (n - i) * 28 + 2, w, 26);
}

void Sobreposicao::paint(juce::Graphics& g)
{
    const auto& t = temaDe(*this);
    const auto& p = t.p();
    g.setColour(p.panel);
    g.fillRect(getLocalBounds());
    auto fr = t.f(Papel::Rotulo, 12.0f, 600);
    g.setFont(fr);
    g.setColour(c_.alerta ? p.warn : p.ink);
    g.drawText((c_.alerta ? juce::String::fromUTF8("⚠ ") : juce::String()) + c_.titulo, 0, 2, getWidth(), 16,
               juce::Justification::centredLeft, true);
    if (c_.linha.isNotEmpty())
    {
        g.setFont(t.f(Papel::Numero, 11.0f));
        g.setColour(p.ink2);
        g.drawText(c_.linha, 0, 18, getWidth(), 14, juce::Justification::centredLeft, true);
    }
    if (c_.fileiras > 0)
    {
        g.setFont(t.f(Papel::Rotulo, 11.0f));
        g.setColour(p.ink2);
        g.drawText("Fileiras", 0, fileirasB_[0].getY(), 60, 22, juce::Justification::centredLeft, false);
    }
    for (std::size_t i = 0; i < c_.pares.size(); ++i)
    {
        const int y = yPares_ + static_cast<int>(i) * 16;
        g.setFont(t.f(Papel::Rotulo, 11.0f));
        g.setColour(p.ink2);
        g.drawText(c_.pares[i].first, 0, y, 64, 14, juce::Justification::centredLeft, false);
        g.setFont(t.f(Papel::Numero, 11.0f));
        g.setColour(p.ink);
        g.drawText(c_.pares[i].second, 60, y, getWidth() - 60, 14, juce::Justification::centredRight, true);
    }
    if (c_.texto.isNotEmpty())
    {
        const int fim = botoes_.empty() ? getHeight() : botoes_.front()->getY() - 4;
        g.setFont(t.f(Papel::Rotulo, 11.0f, 400));
        g.setColour(p.ink);
        g.drawFittedText(c_.texto, 0, yTexto_, getWidth(), std::max(14, fim - yTexto_), juce::Justification::topLeft, 5, 1.0f);
    }
}

bool Sobreposicao::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey && c_.cancelar >= 0 && c_.cancelar < static_cast<int>(botoes_.size()) && aoBotao)
    {
        aoBotao(c_.cancelar);
        return true;
    }
    return false;
}

std::unique_ptr<juce::AccessibilityHandler> Sobreposicao::createAccessibilityHandler()
{
    return std::make_unique<AcessoTexto>(*this, juce::AccessibilityRole::group, [this] { return getDescription(); });
}

} // namespace ciphra::plugin::ui
