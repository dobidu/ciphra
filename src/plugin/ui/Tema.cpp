#include <cmath>
#include "Tema.h"

#include "CiphraFontes.h"
#include "Componentes.h"

#include <map>

// APIs conferidas no fonte do JUCE 9.0.5 (FONTES, plano 05-06): LookAndFeel_V4 (juce_LookAndFeel_V4.h),
// Typeface::createSystemTypefaceFor(const void*, size_t) (juce_Typeface.h:167), FontOptions::withTypeface,
// withPointHeight, withVariableSetting, withKerningFactor (juce_FontOptions.h:134/168/215), FontVariableSetting
// (juce_FontFeatures.h:155), DropShadow::drawForPath (juce_DropShadowEffect.h).
namespace ciphra::plugin::ui
{

namespace
{
juce::Colour rgba(int r, int g, int b, float a) { return juce::Colour(static_cast<juce::uint8>(r), static_cast<juce::uint8>(g),
                                                                     static_cast<juce::uint8>(b), a); }
} // namespace

Paleta paletaFosforo()
{
    // Main.dc.html, renderVals, objeto B.
    Paleta p;
    p.bg = juce::Colour(0xFF070A09);      // --bg
    p.panel = juce::Colour(0xFF0E1311);   // --panel
    p.line = juce::Colour(0xFF24342C);    // --line
    p.ink = juce::Colour(0xFFD4EADC);     // --ink
    p.ink2 = juce::Colour(0xFF8DAA9A);    // --ink2
    p.dis = juce::Colour(0xFF7F9B8C);     // --dis
    p.acc = juce::Colour(0xFF5BF59A);     // --acc
    p.accInk = juce::Colour(0xFF03140A);  // --accInk
    p.accSoft = rgba(91, 245, 154, 0.06f); // --accSoft
    p.title = juce::Colour(0xFF5BF59A);   // --title
    p.traj = juce::Colour(0xFF9FD9B6);    // --traj
    p.slide = juce::Colour(0xFF030504);   // --slide
    p.spec = juce::Colour(0xFF5BF59A);    // --spec
    p.note = juce::Colour(0xFFF2C14E);    // --note
    p.warn = juce::Colour(0xFFFFB066);    // --warn
    p.warnSoft = rgba(255, 176, 102, 0.07f); // --warnSoft
    p.fundoLinha = rgba(91, 245, 154, 0.025f); // --bgimg (varredura 0 1px / 3px)
    p.hachura = rgba(91, 245, 154, 0.10f);     // --hatch
    p.chao = rgba(91, 245, 154, 0.10f);        // --groundFill
    p.hachuraMedidor = rgba(212, 234, 220, 0.14f); // --meterHatch
    p.rad = 4.0f;                              // --rad
    p.brilho = true;                           // --glow
    p.grade = false;
    return p;
}

Paleta paletaCaderno()
{
    // Main.dc.html, renderVals, objeto A.
    Paleta p;
    p.bg = juce::Colour(0xFFECE7D8);
    p.panel = juce::Colour(0xFFF8F5EC);
    p.line = juce::Colour(0xFFC9C1AA);
    p.ink = juce::Colour(0xFF23221E);
    p.ink2 = juce::Colour(0xFF57524A);
    p.dis = juce::Colour(0xFF5F5A4E);
    p.acc = juce::Colour(0xFF1B4D8F);
    p.accInk = juce::Colour(0xFFFFFFFF);
    p.accSoft = rgba(27, 77, 143, 0.07f);
    p.title = juce::Colour(0xFF23221E);
    p.traj = juce::Colour(0xFF23221E);
    p.slide = juce::Colour(0xFFFDFCF8);
    p.spec = juce::Colour(0xFF1E1D1A);
    p.note = juce::Colour(0xFFA3341E);
    p.warn = juce::Colour(0xFF8A4300);
    p.warnSoft = rgba(176, 96, 20, 0.08f);
    p.fundoLinha = rgba(110, 96, 60, 0.13f); // grade de 8 px
    p.hachura = juce::Colour(0xFF8F8670);    // --hatch (traços a 135°, passo 5 px)
    p.chao = rgba(35, 34, 30, 0.10f);
    p.hachuraMedidor = rgba(0, 0, 0, 0.12f);
    p.rad = 2.0f;
    p.brilho = false;
    p.grade = true;
    return p;
}

// ---- Fontes embutidas ----

namespace
{
enum class Arquivo
{
    ArchivoNarrow, JetBrainsMono, Caveat, PlexCondRegular, PlexCondMedium, PlexCondSemiBold, PlexMonoRegular,
    PlexMonoMedium
};

// Cache dos typefaces embutidos: singleton DeletedAtShutdown (JUCE, juce_Singleton.h e juce_DeletedAtShutdown.h)
// para morrer no desligamento do JUCE, antes do cache interno de fontes em memória (StoredMemoryFonts,
// juce_Typeface.cpp). Um std::map estático morria depois dele (segfault na saída, visto no teste [ui]).
class CacheFontes final : public juce::DeletedAtShutdown
{
public:
    ~CacheFontes() override { clearSingletonInstance(); }
    std::map<Arquivo, juce::Typeface::Ptr> mapa;
    JUCE_DECLARE_SINGLETON_SINGLETHREADED_MINIMAL_INLINE(CacheFontes)
};

juce::Typeface::Ptr carregar(Arquivo a)
{
    // Message thread (a UI só desenha nela). Typeface::Ptr é contado por referência.
    auto& cache = CacheFontes::getInstance()->mapa;
    if (auto it = cache.find(a); it != cache.end())
        return it->second;
    const char* dados = nullptr;
    int n = 0;
    switch (a)
    {
        case Arquivo::ArchivoNarrow: dados = CiphraFontes::ArchivoNarrowwght_ttf; n = CiphraFontes::ArchivoNarrowwght_ttfSize; break;
        case Arquivo::JetBrainsMono: dados = CiphraFontes::JetBrainsMonowght_ttf; n = CiphraFontes::JetBrainsMonowght_ttfSize; break;
        case Arquivo::Caveat: dados = CiphraFontes::Caveatwght_ttf; n = CiphraFontes::Caveatwght_ttfSize; break;
        case Arquivo::PlexCondRegular: dados = CiphraFontes::IBMPlexSansCondensedRegular_ttf; n = CiphraFontes::IBMPlexSansCondensedRegular_ttfSize; break;
        case Arquivo::PlexCondMedium: dados = CiphraFontes::IBMPlexSansCondensedMedium_ttf; n = CiphraFontes::IBMPlexSansCondensedMedium_ttfSize; break;
        case Arquivo::PlexCondSemiBold: dados = CiphraFontes::IBMPlexSansCondensedSemiBold_ttf; n = CiphraFontes::IBMPlexSansCondensedSemiBold_ttfSize; break;
        case Arquivo::PlexMonoRegular: dados = CiphraFontes::IBMPlexMonoRegular_ttf; n = CiphraFontes::IBMPlexMonoRegular_ttfSize; break;
        case Arquivo::PlexMonoMedium: dados = CiphraFontes::IBMPlexMonoMedium_ttf; n = CiphraFontes::IBMPlexMonoMedium_ttfSize; break;
    }
    auto tf = juce::Typeface::createSystemTypefaceFor(dados, static_cast<std::size_t>(n));
    cache[a] = tf;
    return tf;
}
} // namespace

juce::Font fonte(estadoui::Tema t, Papel papel, float px, int peso)
{
    const bool fosforo = t == estadoui::Tema::Fosforo;
    Arquivo a = Arquivo::ArchivoNarrow;
    bool variavel = true;
    if (fosforo)
    {
        // B: --fLabel Archivo Narrow; --fTitle, --fNum e --fNote JetBrains Mono.
        a = papel == Papel::Rotulo ? Arquivo::ArchivoNarrow : Arquivo::JetBrainsMono;
    }
    else
    {
        // A: --fLabel e --fTitle IBM Plex Sans Condensed; --fNum IBM Plex Mono; --fNote Caveat.
        variavel = papel == Papel::Nota;
        if (papel == Papel::Nota)
            a = Arquivo::Caveat;
        else if (papel == Papel::Numero)
            a = peso >= 500 ? Arquivo::PlexMonoMedium : Arquivo::PlexMonoRegular;
        else
            a = peso >= 600 ? Arquivo::PlexCondSemiBold : (peso >= 500 ? Arquivo::PlexCondMedium : Arquivo::PlexCondRegular);
    }
    auto tf = carregar(a);
    auto op = juce::FontOptions{}.withPointHeight(px);
    if (tf != nullptr)
    {
        op = op.withTypeface(tf);
        if (variavel)
            op = op.withVariableSetting(juce::FontVariableSetting("wght", static_cast<float>(peso)));
    }
    return juce::Font(op);
}

juce::String comVirgula(double v, int casas)
{
    // juce::String(double, n) só fixa as casas com n > 0 (juce_String.h, JUCE 9.0.5); com 0 escreve o número inteiro
    // ("341.333…"). Corrigido no 05-07: 0 casas = arredondado ao inteiro.
    if (casas <= 0)
        return juce::String(static_cast<juce::int64>(std::llround(v)));
    return juce::String(v, casas).replaceCharacter('.', ',');
}

// ---- Tema ----

Tema::Tema(estadoui::Tema t) : tema_(t), p_(t == estadoui::Tema::Fosforo ? paletaFosforo() : paletaCaderno())
{
    using juce::Colour;
    setColour(juce::ResizableWindow::backgroundColourId, p_.bg);
    setColour(juce::Label::textColourId, p_.ink);
    setColour(juce::Label::textWhenEditingColourId, p_.ink);
    setColour(juce::Label::outlineWhenEditingColourId, p_.acc);
    setColour(juce::TextEditor::backgroundColourId, p_.panel);
    setColour(juce::TextEditor::textColourId, p_.ink);
    setColour(juce::TextEditor::highlightColourId, p_.accSoft.withAlpha(0.4f));
    setColour(juce::TextEditor::outlineColourId, p_.line);
    setColour(juce::TextEditor::focusedOutlineColourId, p_.acc);
    setColour(juce::CaretComponent::caretColourId, p_.acc);
    setColour(juce::PopupMenu::backgroundColourId, p_.panel);
    setColour(juce::PopupMenu::textColourId, p_.ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, p_.acc);
    setColour(juce::PopupMenu::highlightedTextColourId, p_.accInk);
    setColour(juce::ComboBox::textColourId, p_.ink);
    setColour(juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::outlineColourId, p_.line);
    setColour(juce::ComboBox::arrowColourId, p_.ink);
    setColour(juce::TextButton::textColourOffId, p_.ink);
    setColour(juce::TextButton::textColourOnId, p_.accInk);
    setColour(juce::AlertWindow::backgroundColourId, p_.panel);
    setColour(juce::AlertWindow::textColourId, p_.ink);
    setColour(juce::AlertWindow::outlineColourId, p_.line);
    setColour(juce::ScrollBar::thumbColourId, p_.ink2);
    setColour(juce::TooltipWindow::backgroundColourId, p_.panel);
    setColour(juce::TooltipWindow::textColourId, p_.ink);
    setColour(juce::TooltipWindow::outlineColourId, p_.line);
    setColour(juce::Slider::textBoxTextColourId, p_.ink);
}

void Tema::brilho(juce::Graphics& g, const juce::Path& forma, float raio, float alfa) const
{
    if (!p_.brilho)
        return;
    juce::DropShadow(p_.acc.withAlpha(alfa), static_cast<int>(raio), {}).drawForPath(g, forma);
}

void Tema::fundo(juce::Graphics& g, juce::Rectangle<int> r) const
{
    g.setColour(p_.bg);
    g.fillRect(r);
    g.setColour(p_.fundoLinha);
    if (p_.grade)
    {
        // A: linear-gradient de 1 px a cada 8 px nos dois eixos.
        for (int x = r.getX(); x < r.getRight(); x += 8)
            g.fillRect(x, r.getY(), 1, r.getHeight());
        for (int y = r.getY(); y < r.getBottom(); y += 8)
            g.fillRect(r.getX(), y, r.getWidth(), 1);
    }
    else
    {
        // B: repeating-linear-gradient(0deg, … 0 1px, transparent 1px 3px): linha de 1 px a cada 3 px.
        for (int y = r.getY(); y < r.getBottom(); y += 3)
            g.fillRect(r.getX(), y, r.getWidth(), 1);
    }
}

void Tema::painel(juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour(p_.panel);
    g.fillRoundedRectangle(r, p_.rad);
    g.setColour(p_.line);
    g.drawRoundedRectangle(r.reduced(0.5f), p_.rad, 1.0f);
}

void Tema::tituloSecao(juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, float px) const
{
    // h2: 600 13px var(--fTitle), letter-spacing .16em, color --title, text-shadow --textGlow.
    auto fo = f(Papel::Titulo, px, 600).withExtraKerningFactor(0.16f);
    if (p_.brilho)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText(fo, s, static_cast<float>(r.getX()), static_cast<float>(r.getCentreY()) + fo.getAscent() * 0.5f - 1.0f);
        juce::Path p;
        ga.createPath(p);
        juce::DropShadow(p_.acc.withAlpha(0.5f), 8, {}).drawForPath(g, p);
    }
    g.setColour(p_.title);
    g.setFont(fo);
    g.drawText(s, r, juce::Justification::centredLeft, false);
}

void Tema::hachurar(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float passo) const
{
    juce::Graphics::ScopedSaveState s(g);
    g.reduceClipRegion(r.toNearestInt());
    g.setColour(c);
    const float alt = r.getHeight();
    for (float x = r.getX() - alt; x < r.getRight(); x += passo)
        g.drawLine(x, r.getBottom(), x + alt, r.getY(), 1.0f);
}

void Tema::drawFocusOutline(juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour(p_.acc);
    g.drawRoundedRectangle(r.reduced(0.5f), p_.rad + 1.0f, 1.5f);
}

void Tema::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1,
                            juce::Slider& s)
{
    // Knob do canvas (Main.dc.html, renderVals `knob`/`arc`): trilho r = 18 (3 px, --line), arco do valor (--acc,
    // brilho), miolo r = 12 (--panel, borda --ink2), ponteiro até r = 9 (2 px, --ink). Escalado para o lado do quadro.
    const float lado = static_cast<float>(std::min(w, h));
    const float k = lado / 48.0f;
    const juce::Point<float> c(static_cast<float>(x) + w * 0.5f, static_cast<float>(y) + h * 0.5f);
    const float ang = a0 + pos * (a1 - a0);
    juce::Path trilho;
    trilho.addCentredArc(c.x, c.y, 18.0f * k, 18.0f * k, 0.0f, a0, a1, true);
    g.setColour(p_.line);
    g.strokePath(trilho, juce::PathStrokeType(3.0f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.005f)
    {
        juce::Path arco;
        arco.addCentredArc(c.x, c.y, 18.0f * k, 18.0f * k, 0.0f, a0, ang, true);
        juce::Path traco;
        juce::PathStrokeType(3.0f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(traco, arco);
        brilho(g, traco, 3.0f, 0.75f);
        g.setColour(s.isEnabled() ? p_.acc : p_.dis);
        g.fillPath(traco);
    }
    g.setColour(p_.panel);
    g.fillEllipse(c.x - 12.0f * k, c.y - 12.0f * k, 24.0f * k, 24.0f * k);
    g.setColour(p_.ink2);
    g.drawEllipse(c.x - 12.0f * k, c.y - 12.0f * k, 24.0f * k, 24.0f * k, 1.0f);
    const juce::Point<float> ponta = c.getPointOnCircumference(9.0f * k, ang);
    g.setColour(p_.ink);
    g.drawLine({c, ponta}, 2.0f * k);
    if (s.hasKeyboardFocus(false))
        drawFocusOutline(g, juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w),
                                                   static_cast<float>(h)));
}

void Tema::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                            juce::Slider::SliderStyle estilo, juce::Slider& s)
{
    const juce::Rectangle<float> r(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h));
    if (estilo == juce::Slider::LinearBarVertical)
    {
        // Campo numérico com unidade (input do canvas: borda --line, texto à direita em --fNum 12 px).
        g.setColour(s.hasKeyboardFocus(false) ? p_.acc : p_.line);
        g.drawRoundedRectangle(r.reduced(0.5f), p_.rad, 1.0f);
        g.setColour(s.isEnabled() ? p_.ink : p_.dis);
        g.setFont(f(Papel::Numero, 12.0f));
        const auto* sc = dynamic_cast<const SliderCiphra*>(&s);
        g.drawText(sc != nullptr ? sc->textoValor() : s.getTextFromValue(s.getValue()), r.reduced(6.0f, 0.0f),
                   juce::Justification::centredRight, false);
        return;
    }
    // Barra horizontal dos controles do Caos (trilho 4 px --line, preenchimento --acc com brilho, marcador 2 × 12 --ink).
    juce::ignoreUnused(minPos, maxPos);
    const float cy = r.getCentreY();
    const juce::Rectangle<float> trilho(r.getX(), cy - 2.0f, r.getWidth(), 4.0f);
    g.setColour(p_.line);
    g.fillRect(trilho);
    juce::Path cheio;
    cheio.addRectangle(trilho.withRight(pos));
    brilho(g, cheio, 8.0f);
    g.setColour(s.isEnabled() ? p_.acc : p_.dis);
    g.fillPath(cheio);
    g.setColour(p_.ink);
    g.fillRect(pos - 1.0f, cy - 6.0f, 2.0f, 12.0f);
    if (s.hasKeyboardFocus(false))
        drawFocusOutline(g, r);
}

void Tema::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool realce, bool baixo)
{
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    const bool alerta = static_cast<bool>(b.getProperties()[PROP_ALERTA]);
    const bool semBorda = static_cast<bool>(b.getProperties()[PROP_SEM_BORDA]);
    const int seg = static_cast<int>(b.getProperties().getWithDefault(PROP_SEGMENTO, 0));
    const float rad = p_.rad;
    const bool esq = seg == 0 || seg == 1, dir = seg == 0 || seg == 3;
    juce::Path forma;
    forma.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), rad, rad, esq, dir, esq, dir);
    if (alerta)
    {
        // Alerta: ⚠ + tracejado (E7: estados nunca só por cor). warnSoft de fundo, borda tracejada --warn 1,5 px.
        g.setColour(p_.warnSoft);
        g.fillPath(forma);
        juce::Path tracejado;
        const float tracos[] = {4.0f, 3.0f};
        juce::PathStrokeType(1.5f).createDashedStroke(tracejado, forma, tracos, 2);
        g.setColour(p_.warn);
        g.fillPath(tracejado);
    }
    else if (on && b.getClickingTogglesState())
    {
        brilho(g, forma);
        g.setColour(p_.acc);
        g.fillPath(forma);
    }
    else if (!semBorda)
    {
        g.setColour(p_.line);
        g.strokePath(forma, juce::PathStrokeType(1.0f));
    }
    if ((realce || baixo) && b.isEnabled() && !semBorda)
    {
        g.setColour(p_.accSoft.withMultipliedAlpha(baixo ? 3.0f : 2.0f));
        g.fillPath(forma);
    }
    if (b.hasKeyboardFocus(false))
        drawFocusOutline(g, r);
}

juce::Font Tema::getTextButtonFont(juce::TextButton& b, int)
{
    const bool num = static_cast<bool>(b.getProperties()[PROP_FONTE_NUM]);
    const bool on = b.getToggleState() && b.getClickingTogglesState();
    return num ? f(Papel::Numero, 12.0f) : f(Papel::Rotulo, b.getHeight() >= 27 ? 12.0f : 11.0f, on ? 600 : 500);
}

void Tema::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool on = b.getToggleState() && b.getClickingTogglesState();
    const bool alerta = static_cast<bool>(b.getProperties()[PROP_ALERTA]);
    g.setFont(getTextButtonFont(b, b.getHeight()));
    g.setColour(!b.isEnabled() ? p_.dis : (alerta ? p_.warn : (on ? p_.accInk : p_.ink)));
    g.drawText(b.getButtonText(), b.getLocalBounds().reduced(4, 0), juce::Justification::centred, false);
}

void Tema::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    // Interruptor do canvas: 32 × 18, raio 9, borda --ink2; bolinha 12 px; ligado = --acc (com brilho).
    const auto r = b.getLocalBounds().toFloat();
    const float h = std::min(18.0f, r.getHeight());
    const float w = h * 32.0f / 18.0f;
    const juce::Rectangle<float> pilula(r.getX(), r.getCentreY() - h * 0.5f, w, h);
    const bool on = b.getToggleState();
    juce::Path p;
    p.addRoundedRectangle(pilula.reduced(0.5f), h * 0.5f);
    if (on)
    {
        brilho(g, p);
        g.setColour(p_.acc);
        g.fillPath(p);
    }
    else
    {
        g.setColour(p_.ink2);
        g.strokePath(p, juce::PathStrokeType(1.0f));
    }
    const float d = h - 6.0f;
    const float bx = on ? pilula.getRight() - 3.0f - d : pilula.getX() + 3.0f;
    g.setColour(on ? p_.accInk : p_.ink2);
    g.fillEllipse(bx, pilula.getY() + 3.0f, d, d);
    if (b.getButtonText().isNotEmpty())
    {
        g.setColour(b.isEnabled() ? p_.ink : p_.dis);
        g.setFont(f(Papel::Rotulo, 12.0f));
        g.drawText(b.getButtonText(), r.withLeft(pilula.getRight() + 8.0f), juce::Justification::centredLeft, false);
    }
    if (b.hasKeyboardFocus(false))
        drawFocusOutline(g, pilula.expanded(2.0f));
}

void Tema::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{
    const juce::Rectangle<float> r(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
    g.setColour(c.hasKeyboardFocus(true) ? p_.acc : p_.line);
    g.drawRoundedRectangle(r.reduced(0.5f), p_.rad, 1.0f);
    // ▾ (aria-hidden no canvas)
    juce::Path seta;
    const float ax = static_cast<float>(w) - 12.0f, ay = static_cast<float>(h) * 0.5f;
    seta.addTriangle(ax - 3.5f, ay - 2.0f, ax + 3.5f, ay - 2.0f, ax, ay + 2.5f);
    g.setColour(c.isEnabled() ? p_.ink : p_.dis);
    g.fillPath(seta);
}

void Tema::positionComboBoxText(juce::ComboBox& c, juce::Label& l)
{
    l.setBounds(4, 0, c.getWidth() - 18, c.getHeight());
    l.setFont(getComboBoxFont(c));
}

juce::Font Tema::getComboBoxFont(juce::ComboBox& c)
{
    return static_cast<bool>(c.getProperties()[PROP_FONTE_NUM]) ? f(Papel::Numero, 12.0f) : f(Papel::Rotulo, 12.0f);
}

juce::Font Tema::getPopupMenuFont() { return f(Papel::Rotulo, 13.0f); }
juce::Font Tema::getLabelFont(juce::Label& l)
{
    juce::ignoreUnused(l);
    return f(Papel::Rotulo, 12.0f);
}
juce::Font Tema::getAlertWindowMessageFont() { return f(Papel::Rotulo, 13.0f, 400); }
juce::Font Tema::getAlertWindowTitleFont() { return f(Papel::Titulo, 14.0f, 600); }

void Tema::drawPopupMenuBackground(juce::Graphics& g, int w, int h)
{
    g.fillAll(p_.panel);
    g.setColour(p_.line);
    g.drawRect(0, 0, w, h);
}

} // namespace ciphra::plugin::ui
