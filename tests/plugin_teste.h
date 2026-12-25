#pragma once
// Utilidades dos testes do adaptador (plano 05-01).
#include <juce_audio_processors/juce_audio_processors.h>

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
    static const bool ancorada = [] {
        Ancora a;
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
