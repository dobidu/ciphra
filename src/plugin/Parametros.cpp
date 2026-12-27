#include "Parametros.h"

#include <algorithm>
#include <cmath>
#include <memory>

// Assinaturas conferidas em JUCE 9.0.5 (verificado em 2026-12-01, FONTES F12):
//   juce_audio_processors_headless/utilities/juce_AudioParameter{Float,Int,Bool,Choice}.h (construtor com Attributes),
//   juce_AudioProcessorParameterWithID.h (ParameterID(id, versionHint)),
//   juce_core/maths/juce_NormalisableRange.h (setSkewForCentre).
namespace ciphra::plugin
{

double duracaoCompassos(float u) noexcept
{
    const int passo = std::clamp(static_cast<int>(std::lround(static_cast<double>(u) * (DURACAO_PASSOS - 1))), 0,
                                 DURACAO_PASSOS - 1);
    return DURACAO_COMPASSOS[passo];
}

double duracaoMs(float u) noexcept
{
    const double v = std::clamp(static_cast<double>(u), 0.0, 1.0);
    return 20.0 * std::pow(200.0, v); // PARAMS: 20–4000 ms
}

double gradePpq(int indice) noexcept
{
    // 1/8, 1/16, 1/32, 1/64 de semibreve (4 PPQ) e tercinas de 1/8, 1/16, 1/32 (2/3 do valor).
    static constexpr double ppq[GRADES] = {0.5, 0.25, 0.125, 0.0625, 0.5 * 2.0 / 3.0, 0.25 * 2.0 / 3.0,
                                           0.125 * 2.0 / 3.0};
    return ppq[std::clamp(indice, 0, GRADES - 1)];
}

namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using juce::AudioParameterBool;
using juce::AudioParameterChoice;
using juce::AudioParameterFloat;
using juce::AudioParameterFloatAttributes;
using juce::AudioParameterInt;
using juce::NormalisableRange;
using juce::ParameterID;

ParameterID pid(const char* s) { return ParameterID{s, VERSAO_PARAMETROS}; }

// Nomes, unidades e escolhas são UTF-8 no fonte ("Substituição", "VÉU"): juce::String(const char*) os leria como
// ASCII (mojibake no host). Achado pelo teste AC-1 (plano 05-01).
juce::String u8(const char* s) { return juce::String::fromUTF8(s); }

juce::StringArray u8(std::initializer_list<const char*> itens)
{
    juce::StringArray a;
    for (const char* i : itens)
        a.add(u8(i));
    return a;
}

std::unique_ptr<AudioParameterFloat> flutuante(const char* id, const char* nome, float lo, float hi, float padrao,
                                               const char* unidade, float centro = -1.0f)
{
    NormalisableRange<float> r(lo, hi);
    if (centro > lo && centro < hi)
        r.setSkewForCentre(centro);
    // Plano 06-04 (param-conversions do clap-validator): sem interval o JUCE mostra 7 casas
    // (juce_AudioParameterFloat.cpp:54), mais do que um float guarda a 20 kHz, e valor → texto → valor → texto
    // não fecha. Casas pela magnitude da faixa, abaixo da resolução do float em todo o intervalo [recomendação].
    const float m = std::max(std::abs(lo), std::abs(hi));
    const int casas = m >= 1000.0f ? 1 : (m >= 10.0f ? 2 : 3);
    auto texto = [casas](float v, int comprimento) {
        const juce::String t(v, casas);
        return comprimento > 0 ? t.substring(0, comprimento) : t;
    };
    return std::make_unique<AudioParameterFloat>(
        pid(id), u8(nome), r, padrao,
        AudioParameterFloatAttributes().withLabel(u8(unidade)).withStringFromValueFunction(texto));
}

// Inversa do texto de queda.duracao ("c compasso / m ms"), plano 06-04. O ms é contínuo e inversível
// (20·200^u, PARAMS); os compassos são 7 passos de u. A volta parte do ms e mantém u no passo mostrado: assim
// valor → texto → valor → texto fecha também perto da borda de um passo (o ms arredondado pode cair do outro
// lado). Texto só com "ms" ou só com "compasso" (digitado no host) também é aceito. Message thread.
float duracaoDeTexto(const juce::String& t)
{
    const auto uDeMs = [](double ms) {
        return static_cast<float>(std::log(std::clamp(ms, 20.0, 4000.0) / 20.0) / std::log(200.0));
    };
    const auto passoDeCompassos = [](double c) {
        int melhor = 0;
        for (int p = 1; p < DURACAO_PASSOS; ++p)
            if (std::abs(std::log(std::max(c, 1e-6) / DURACAO_COMPASSOS[p]))
                < std::abs(std::log(std::max(c, 1e-6) / DURACAO_COMPASSOS[melhor])))
                melhor = p;
        return melhor;
    };
    const auto passoDeU = [](float u) {
        return std::clamp(static_cast<int>(std::lround(static_cast<double>(u) * (DURACAO_PASSOS - 1))), 0,
                          DURACAO_PASSOS - 1);
    };
    const int barra = t.indexOfChar('/');
    const bool temCompasso = t.contains("compasso");
    const bool temMs = t.containsIgnoreCase("ms");
    if (!temMs)
    {
        if (temCompasso)
            return static_cast<float>(passoDeCompassos(t.getDoubleValue())) / (DURACAO_PASSOS - 1);
        return std::clamp(t.getFloatValue(), 0.0f, 1.0f);
    }
    float u = uDeMs((barra >= 0 ? t.substring(barra + 1) : t).getDoubleValue());
    if (temCompasso && barra >= 0)
    {
        const int alvo = passoDeCompassos(t.getDoubleValue());
        if (passoDeU(u) != alvo)
        {
            // Salta para a borda do passo do lado de u e ajusta por ULP até entrar (lround: meio sobe).
            const bool abaixo = passoDeU(u) < alvo;
            u = static_cast<float>((alvo + (abaixo ? -0.5 : 0.5)) / (DURACAO_PASSOS - 1));
            for (int i = 0; i < 64 && passoDeU(u) != alvo; ++i)
                u = std::nextafter(u, abaixo ? 2.0f : -1.0f);
        }
    }
    return u;
}

std::unique_ptr<AudioParameterInt> inteiro(const char* id, const char* nome, int lo, int hi, int padrao)
{
    return std::make_unique<AudioParameterInt>(pid(id), u8(nome), lo, hi, padrao);
}

std::unique_ptr<AudioParameterBool> booleano(const char* id, const char* nome, bool padrao)
{
    return std::make_unique<AudioParameterBool>(pid(id), u8(nome), padrao);
}

std::unique_ptr<AudioParameterChoice> escolha(const char* id, const char* nome, std::initializer_list<const char*> itens,
                                              int padrao)
{
    return std::make_unique<AudioParameterChoice>(pid(id), u8(nome), u8(itens), padrao);
}
} // namespace

std::vector<std::unique_ptr<juce::RangedAudioParameter>> criarParametros()
{
    struct Lista
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> v;
        void add(std::unique_ptr<juce::RangedAudioParameter> p) { v.push_back(std::move(p)); }
    } l;
    // ---- QUEDA (PARAMS.md) ----
    l.add(escolha(id::quedaModo, "Superfície", {"Plana", "Caos"}, 0));
    {
        // Posição u ∈ [0, 1]; leitura por queda.sync (Parametros.h).
        auto texto = [](float u, int) {
            return juce::String(duracaoCompassos(u), 4) + " compasso / " + juce::String(duracaoMs(u), 0) + " ms";
        };
        l.add(std::make_unique<AudioParameterFloat>(
            pid(id::quedaDuracao), u8("Duração L"), NormalisableRange<float>(0.0f, 1.0f), DURACAO_PADRAO_U,
            AudioParameterFloatAttributes().withStringFromValueFunction(texto).withValueFromStringFunction(
                [](const juce::String& t) { return duracaoDeTexto(t); })));
    }
    l.add(booleano(id::quedaSync, "Sincronizar", true));
    l.add(flutuante(id::quedaRestituicao, "Restituição e", 0.05f, 0.98f, 0.80f, ""));
    l.add(flutuante(id::quedaPeso, "Peso", 0.25f, 4.0f, 1.0f, "x", 1.0f));
    l.add(flutuante(id::quedaDeriva, "Deriva", 0.0f, 1.0f, 0.35f, ""));
    l.add(flutuante(id::quedaMesaAmp, "Relevo da mesa", 0.0f, 0.5f, 0.15f, ""));
    l.add(flutuante(id::quedaMesaBeta, "Mesa → restituição", 0.0f, 1.0f, 0.2f, ""));
    l.add(flutuante(id::quedaQuant, "Quantização q", 0.0f, 1.0f, 0.0f, ""));
    l.add(escolha(id::quedaGrade, "Grade", {"1/8", "1/16", "1/32", "1/64", "1/8T", "1/16T", "1/32T"}, 2));
    l.add(flutuante(id::quedaCurva, "Curva de velocity γ", 0.25f, 4.0f, 1.0f, "", 1.0f));
    l.add(flutuante(id::quedaFaixaDb, "Faixa dinâmica D", 12.0f, 60.0f, 36.0f, "dB"));
    l.add(booleano(id::quedaInverter, "Inverter", false));
    l.add(escolha(id::quedaGatilho, "Gatilho", {"Nota", "Transporte"}, 0));
    l.add(inteiro(id::quedaPadrao, "Posições (Transporte)", 0, 0xFFFF, 0x0001)); // máscara de 16 passos; passo 1 = bit 0
    l.add(flutuante(id::quedaDtMin, "Piso de intervalo", 1.0f, 20.0f, 3.0f, "ms"));
    l.add(inteiro(id::quedaSemente, "Semente", 0, 65535, 1));
    l.add(inteiro(id::quedaZonas, "Zonas", 1, 8, 4));
    // ---- GOLPE ----
    l.add(booleano(id::golpeLigado, "Voz interna", true));
    l.add(flutuante(id::golpeAfinacao, "Afinação", -24.0f, 24.0f, 0.0f, "st"));
    l.add(flutuante(id::golpeVarCents, "Variação de altura", 0.0f, 100.0f, 30.0f, "cents"));
    l.add(flutuante(id::golpeVarInicioMs, "Variação de início", 0.0f, 10.0f, 2.0f, "ms"));
    l.add(flutuante(id::golpeLpBase, "Corte base", 200.0f, 20000.0f, 12000.0f, "Hz", 2000.0f));
    l.add(flutuante(id::golpeLpVel, "Corte × energia", 0.0f, 1.0f, 0.5f, ""));
    l.add(flutuante(id::golpeGanho, "Ganho", -60.0f, 6.0f, 0.0f, "dB"));
    // ---- TINTA ----
    l.add(escolha(id::tintaModo, "Escrita", {"Desligada", "Positivo", "Entalhe", "Substituição"}, 3));
    l.add(escolha(id::tintaChaveN1, "CHAVE N1", {"8192", "16384", "32768"}, 1));
    l.add(inteiro(id::tintaM, "Espaçamento m", 3, 16, 4));
    l.add(flutuante(id::tintaFLo, "Linha mais grave", 500.0f, 12000.0f, 3000.0f, "Hz", 3000.0f));
    l.add(inteiro(id::tintaLinhas, "Fileiras R", 16, 128, 64));
    l.add(flutuante(id::tintaColunasPorS, "Colunas/s c", 0.25f, static_cast<float>(DELTA_MAX_HZ / 2.0), 2.0f,
                    "col/s", 2.0f));
    l.add(escolha(id::tintaBrilho, "Mapeamento", {"Linear", "Log (60 dB)", "Gama 2,2"}, 0));
    l.add(flutuante(id::tintaVeu, "VÉU (SMR)", -36.0f, 6.0f, -12.0f, "dB"));
    l.add(flutuante(id::tintaPincel, "PINCEL p", 0.0f, 1.0f, 0.0f, ""));
    l.add(flutuante(id::tintaBandaBp, "Banda B", 1.0f, static_cast<float>(DELTA_MAX_HZ / 2.0), 4.0f, "Hz", 4.0f));
    l.add(inteiro(id::tintaInicio, "Início", 1, 999, 1));
    l.add(booleano(id::tintaLoop, "Repetir imagem", false));
    l.add(inteiro(id::tintaSementeFase, "Semente de fase", 0, 65535, 7));
    l.add(escolha(id::tintaPortador, "Portador", {"GOLPE", "Sidechain", "Ambos"}, 0));
    // ---- Saída ----
    l.add(flutuante(id::saidaGanho, "Ganho de saída", -60.0f, 6.0f, 0.0f, "dB"));
    l.add(booleano(id::saidaMidi, "MIDI out", true));
    l.add(booleano(id::saidaBypass, "Bypass", false));
    return std::move(l.v);
}

juce::AudioProcessorValueTreeState::ParameterLayout criarLayout()
{
    auto todos = criarParametros();
    Layout l;
    l.add(std::make_move_iterator(todos.begin()), std::make_move_iterator(todos.end()));
    return l;
}

bool pertenceAoQ(const juce::String& id)
{
    // ADR-027: os 18 de QUEDA, saida.midi, saida.bypass e tinta.linhas.
    return id.startsWith("queda.") || id == id::saidaMidi || id == id::saidaBypass || id == id::tintaLinhas;
}

juce::AudioProcessorValueTreeState::ParameterLayout criarLayoutQ()
{
    auto todos = criarParametros();
    Layout l;
    for (auto& p : todos)
        if (pertenceAoQ(p->getParameterID()))
            l.add(std::move(p));
    return l;
}

void alinharAoEstado(juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* base : apvts.processor.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*>(base);
        if (p == nullptr)
            continue;
        const auto* bruto = apvts.getRawParameterValue(p->getParameterID());
        if (bruto == nullptr)
            continue;
        const float alvo = p->convertTo0to1(bruto->load());
        if (std::abs(p->getValue() - alvo) > 0.0f)
            p->setValue(alvo);
    }
}

} // namespace ciphra::plugin
