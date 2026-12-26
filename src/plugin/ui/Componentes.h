#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "Tema.h"

#include <functional>
#include <memory>
#include <vector>

// Folha de componentes E5 (docs/ui/canvas/Componentes.dc.html), ligados ao APVTS por attachments (IDs de PARAMS).
// Teclado e acessibilidade (E7, Notas.dc.html): setas ±1 passo, Page ±10, Home/End nos limites; duplo clique =
// padrão; clique no valor abre o campo numérico; cada controle expõe nome, valor com unidade e faixa ao leitor de
// tela (juce::AccessibilityHandler: os widgets do JUCE já trazem um; os componentes próprios ganham o seu).
// Plano 05-06.
namespace ciphra::plugin::ui
{

// Tema atual do editor, consultado no paint (os componentes não guardam cores).
const Tema& temaDe(const juce::Component& c);

// Slider com o teclado de E7 e o padrão do parâmetro no duplo clique.
class SliderCiphra : public juce::Slider
{
public:
    SliderCiphra(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::Slider::SliderStyle estilo);
    bool keyPressed(const juce::KeyPress& k) override;
    void mouseUp(const juce::MouseEvent& e) override;
    juce::RangedAudioParameter& parametro() noexcept { return *param_; }
    // Texto do valor com a unidade do PARAMS (ex.: "0,80", "−12 dB", "2,00 col/s").
    juce::String textoValor() const;
    juce::String textoDe(double v) const;

    std::function<void()> aoClicarSemArrastar; // abre a edição do valor

private:
    double passo() const;
    juce::RangedAudioParameter* param_;
    juce::RangedAudioParameter* parametroSync_ = nullptr; // queda.sync, para o texto da Duração
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> anexo_;
};

// Rótulo editável que aparece sobre o valor: digita e aplica pelo valueFromText do parâmetro.
class EdicaoValor : public juce::Label
{
public:
    explicit EdicaoValor(SliderCiphra& s);
    void abrir();

private:
    SliderCiphra& s_;
};

// Knob 48 px (44 na TINTA, 40 no Q) com rótulo, valor e nota opcional ("só em Positivo").
class Knob : public juce::Component
{
public:
    Knob(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String rotulo, int diametro = 48);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void definirNota(juce::String nota) { nota_ = std::move(nota); repaint(); }
    void atualizar(); // repinta o valor
    SliderCiphra& slider() noexcept { return s_; }

private:
    SliderCiphra s_;
    EdicaoValor edicao_;
    juce::String rotulo_, nota_;
    int d_;
};

// Campo numérico com unidade (input do canvas), arrasto vertical; clique edita, duplo clique = padrão.
class Campo : public juce::Component
{
public:
    Campo(juce::AudioProcessorValueTreeState& apvts, const juce::String& id);
    void resized() override;
    SliderCiphra& slider() noexcept { return s_; }

private:
    SliderCiphra s_;
    EdicaoValor edicao_;
};

// Barra horizontal (controles do Caos).
class Barra : public juce::Component
{
public:
    Barra(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String rotulo);
    void paint(juce::Graphics& g) override;
    void resized() override;
    SliderCiphra& slider() noexcept { return s_; }

private:
    SliderCiphra s_;
    juce::String rotulo_;
};

// Segmentado ligado a um parâmetro de escolha ou booleano (role="group" no canvas).
class Segmentado : public juce::Component
{
public:
    // `colunas` = 0: uma linha; senão, grade com espaçamento `vao` (Escrita 2 × 2).
    Segmentado(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String nomeGrupo,
               int colunas = 0, int vao = 0);
    ~Segmentado() override;
    void resized() override;
    int selecionado() const noexcept { return atual_; }
    std::function<void(int)> aoMudar;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    void aplicar(float valorReal);
    juce::RangedAudioParameter* param_;
    std::vector<std::unique_ptr<juce::TextButton>> botoes_;
    std::unique_ptr<juce::ParameterAttachment> anexo_;
    int atual_ = 0, colunas_ = 0, vao_ = 0;
};

// Interruptor 32 × 18 (ToggleButton) ligado a um booleano.
class Interruptor : public juce::ToggleButton
{
public:
    Interruptor(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& texto = {});

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> anexo_;
};

// Botão de alternar com texto (MIDI out ✓, Bypass) ligado a um booleano.
class BotaoAlternar : public juce::TextButton
{
public:
    BotaoAlternar(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::String textoLigado,
                  juce::String textoDesligado);
    using juce::TextButton::clicked;
    void buttonStateChanged() override;
    void clicked() override;

private:
    juce::String lig_, des_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> anexo_;
};

// Lista suspensa (Grade, Gatilho) ligada a um parâmetro de escolha.
class Escolha : public juce::ComboBox
{
public:
    Escolha(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, bool fonteNumerica);

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> anexo_;
};

// Indicador CHAVE / δ (cabeçalho e Componentes: viável, ativo, inviável). TextButton com desenho próprio.
class IndicadorChave : public juce::Button
{
public:
    enum class Estado { Viavel, Ativo, Inviavel };
    IndicadorChave();
    void definir(Estado e, int n1, double delta, int n2);
    Estado estado() const noexcept { return e_; }
    void paintButton(juce::Graphics& g, bool realce, bool baixo) override;
    juce::String descricao() const; // aria-label do canvas

private:
    Estado e_ = Estado::Viavel;
    int n1_ = 16384, n2_ = 1024;
    double delta_ = 11.71875;
};

// Medidor em barra (Legibilidade, Ocultação, Margem; ADR-028/029). Nunca só por cor: Ocultação hachurada, alerta
// com ⚠ e borda tracejada, inválido com "—" e o motivo.
class Medidor : public juce::Component
{
public:
    enum class Tipo { Legibilidade, Ocultacao, Margem };
    explicit Medidor(Tipo t);
    void paint(juce::Graphics& g) override;
    // valor: o número mostrado; barra 0..1; marca (Legibilidade: posição do traço da CHAVE, < 0 sem traço);
    // alerta: estilo ⚠; textoValor e sub já formatados.
    void definir(bool valido, float barra, float marca, bool alerta, juce::String textoValor, juce::String sub,
                 juce::String descricaoAcessivel);
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    const juce::String& textoValor() const noexcept { return valor_; }
    const juce::String& sub() const noexcept { return sub_; }
    bool alerta() const noexcept { return alerta_; }
    bool valido() const noexcept { return valido_; }

private:
    Tipo t_;
    bool valido_ = false, alerta_ = false;
    float barra_ = 0.0f, marca_ = -1.0f;
    juce::String valor_ = juce::String::fromUTF8("—"), sub_, desc_;
};

// Zona de soltar (só visual no 05-06; a carga é do 05-07): tracejada, nome e detalhes.
class ZonaSoltar : public juce::Component
{
public:
    ZonaSoltar() { setWantsKeyboardFocus(false); }
    void paint(juce::Graphics& g) override;
    void definir(juce::String nome, juce::String detalhe, juce::String dica);
    std::function<void(juce::Graphics&, juce::Rectangle<int>)> miniatura; // desenho opcional à esquerda
    int larguraMiniatura = 0;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    juce::String nome_, detalhe_, dica_;
};

} // namespace ciphra::plugin::ui
