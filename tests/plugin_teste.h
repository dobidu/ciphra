#pragma once
// Utilidades dos testes do adaptador (plano 05-01).
#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/Tema.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <thread>

namespace ciphra::teste
{

// JUCE precisa do MessageManager para ValueTree/APVTS. Um por processo (base 17 §1: testes headless).
inline void iniciarJuce()
{
    // Plano 05-05: um editor cria objetos DeletedAtShutdown, cuja lista é um estático local de
    // juce_DeletedAtShutdown.cpp. Se ela nascer depois do inicializador abaixo, morre antes dele, e o
    // deleteAll() do ~MessageManager lê a lista destruída (segfault na saída). Criar e destruir um
    // DeletedAtShutdown antes força a lista a nascer primeiro (e morrer depois).
    struct Ancora : juce::DeletedAtShutdown
    {
    };
    // Plano 05-06: o mesmo vale para os caches estáticos de fontes e de texto do JUCE (StoredMemoryFonts em
    // juce_Typeface.cpp, GlyphCacheRegistry em juce_GraphicsContext.cpp), que nascem no primeiro paint de um
    // editor e são tocados pelo deleteAll(). Carregar uma fonte embutida e desenhar texto antes os faz nascer
    // primeiro. Num host o inicializador não é estático e o problema não existe.
    static const bool ancorada = [] {
        Ancora a;
        juce::Image img(juce::Image::ARGB, 16, 16, true);
        juce::Graphics g(img);
        g.setFont(ciphra::plugin::ui::fonte(ciphra::plugin::estadoui::Tema::Fosforo, ciphra::plugin::ui::Papel::Rotulo, 10.0f));
        g.drawText("a", 0, 0, 16, 16, juce::Justification::centred, false);
        g.drawFittedText("a", 0, 0, 16, 16, juce::Justification::centred, 1);
        g.drawSingleLineText("a", 0, 10);
        return true;
    }();
    (void)ancorada;
    static juce::ScopedJuceInitialiser_GUI juce;
}

// Define um parâmetro pelo valor real (não normalizado), como o host faria pela automação.
template <class Proc>
void definir(Proc& p, const char* id, float valor)
{
    auto* par = p.parametros().getParameter(id);
    REQUIRE(par != nullptr);
    par->setValueNotifyingHost(par->convertTo0to1(valor));
}

// Espera a FUNDIÇÃO ficar ociosa: pelo menos `minimo` construções e nenhuma nova por `quieto`
// (> debounce + espera máxima). Devolve false no prazo.
template <class Proc>
bool esperarFundicao(const Proc& p, std::uint64_t minimo,
                            std::chrono::milliseconds quieto = std::chrono::milliseconds{400},
                            std::chrono::milliseconds prazo = std::chrono::milliseconds{8000})
{
    using Relogio = std::chrono::steady_clock;
    const auto fim = Relogio::now() + prazo;
    auto ult = p.contadoresFundicao().construidos;
    auto desde = Relogio::now();
    while (Relogio::now() < fim)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
        const auto c = p.contadoresFundicao().construidos;
        if (c != ult)
        {
            ult = c;
            desde = Relogio::now();
        }
        else if (c >= minimo && Relogio::now() - desde >= quieto)
            return true;
    }
    return false;
}

} // namespace ciphra::teste
