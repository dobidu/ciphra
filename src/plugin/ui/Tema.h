#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "EstadoUi.h"

// Temas da UI (ADR-022): B, Fósforo (padrão) e A, Caderno. Cores, raios e fontes vêm das variáveis CSS do
// `renderVals` de docs/ui/canvas/Main.dc.html (objetos `A` e `B`; nome da variável em cada campo) e de Q.dc.html.
// Fontes embutidas (resources/fontes, SIL OFL 1.1; FONTES.md, ADR-029). Plano 05-06.
namespace ciphra::plugin::ui
{

enum class Papel
{
    Rotulo, // --fLabel
    Titulo, // --fTitle
    Numero, // --fNum
    Nota    // --fNote
};

struct Paleta
{
    juce::Colour bg, panel, line, ink, ink2, dis, acc, accInk, accSoft, title, traj, slide, spec, note, warn, warnSoft;
    juce::Colour fundoLinha; // --bgimg: grade (A) ou varredura (B)
    juce::Colour hachura;    // --hatch: chão da Plana
    juce::Colour chao;       // --groundFill: chão do Caos
    juce::Colour hachuraMedidor; // --meterHatch
    float rad = 2.0f;        // --rad
    bool brilho = false;     // --glow ≠ none (só no Fósforo)
    bool grade = true;       // --bgimg: grade de 8 px (A) ou linhas de varredura de 3 px (B)
};

Paleta paletaFosforo();
Paleta paletaCaderno();

// Fonte do papel no tema, com o tamanho em px de CSS (= em-square em px lógicos: Font::setPointHeight,
// juce_Font.h:276, JUCE 9.0.5) e o peso CSS (400–700).
juce::Font fonte(estadoui::Tema t, Papel papel, float px, int peso = 500);

class Tema : public juce::LookAndFeel_V4
{
public:
    explicit Tema(estadoui::Tema t);

    estadoui::Tema qual() const noexcept { return tema_; }
    const Paleta& p() const noexcept { return p_; }
    juce::Font f(Papel papel, float px, int peso = 500) const { return fonte(tema_, papel, px, peso); }

    // Brilho do Fósforo (--glow: 0 0 8px rgba(acc, .55)); no Caderno não faz nada.
    void brilho(juce::Graphics& g, const juce::Path& forma, float raio = 8.0f, float alfa = 0.55f) const;
    void fundo(juce::Graphics& g, juce::Rectangle<int> r) const;                 // --bg + --bgimg
    void painel(juce::Graphics& g, juce::Rectangle<float> r) const;              // section: --panel + borda --line
    void tituloSecao(juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, float px = 13.0f) const;
    void hachurar(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float passo) const; // 135°

    // LookAndFeel
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1,
                          juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool realce, bool baixo) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool realce, bool baixo) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool realce, bool baixo) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool baixo, int bx, int by, int bw, int bh,
                      juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont(juce::TextButton&, int altura) override;
    juce::Font getLabelFont(juce::Label&) override;
    juce::Font getAlertWindowMessageFont() override;
    juce::Font getAlertWindowTitleFont() override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
    void drawFocusOutline(juce::Graphics& g, juce::Rectangle<float> r) const; // foco de teclado visível (E7)

private:
    estadoui::Tema tema_;
    Paleta p_;
};

// Propriedades usadas pelo desenho dos botões (juce::NamedValueSet do componente):
//   "segmento": 0 único, 1 primeiro, 2 meio, 3 último (cantos arredondados do segmentado);
//   "fonte": "num" para a fonte numérica; "alerta": true para o estilo tracejado de alerta.
inline const juce::Identifier PROP_SEGMENTO{"segmento"};
inline const juce::Identifier PROP_FONTE_NUM{"fonteNum"};
inline const juce::Identifier PROP_ALERTA{"alerta"};
inline const juce::Identifier PROP_SEM_BORDA{"semBorda"};

// Texto com vírgula decimal (canvas: "0,80", "11,72 Hz").
juce::String comVirgula(double v, int casas);

} // namespace ciphra::plugin::ui
