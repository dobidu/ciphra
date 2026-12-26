#include "Presets.h"

#include "Parametros.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ciphra::plugin::presets
{

namespace
{
// Valores em unidades de PARAMS. tinta.modo: 0 Desligada, 1 Positivo, 2 Entalhe, 3 Substituição; queda.modo: 0 Plana,
// 1 Caos; queda.grade: índice em {1/8, 1/16, 1/32, 1/64, 1/8T, 1/16T, 1/32T}. `saida.ganho` de cada preset deixa o pico
// de 10 s de render ≤ −1 dBFS (medido em test_plugin_presets.cpp, AC-F3).
const std::array<Preset, 7> TABELA = {{
    {"Padrão", {}},
    {"Positivo legível", {{id::tintaModo, 1.0f}, {id::tintaColunasPorS, 1.0f}}},
    {"Entalhe", {{id::tintaModo, 2.0f}}},
    {"Véu baixo", {{id::tintaModo, 1.0f}, {id::tintaVeu, -24.0f}}},
    {"Pincel", {{id::tintaModo, 1.0f}, {id::tintaPincel, 0.7f}}},
    {"Caos na mesa", {{id::quedaModo, 1.0f}, {id::quedaMesaAmp, 0.3f}, {id::quedaMesaBeta, 0.5f}}},
    {"Rolo invertido", {{id::quedaInverter, 1.0f}, {id::quedaQuant, 0.7f}, {id::quedaGrade, 1.0f}}},
}};
} // namespace

int quantos() noexcept { return static_cast<int>(TABELA.size()); }

const Preset& preset(int i) noexcept
{
    return TABELA[static_cast<std::size_t>(i >= 0 && i < quantos() ? i : 0)];
}

juce::String nome(int i) { return juce::String::fromUTF8(preset(i).nome); }

void aplicar(juce::AudioProcessorValueTreeState& apvts, int i)
{
    const auto& pr = preset(i);
    for (auto* base : apvts.processor.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*>(base);
        if (p == nullptr)
            continue;
        const auto pid = p->getParameterID();
        if (pid == id::saidaBypass)
            continue; // bypass é do usuário/host, não do preset
        float u = p->getDefaultValue();
        for (const auto& v : pr.valores)
            if (pid == v.id)
                u = p->convertTo0to1(v.v);
        if (std::abs(p->getValue() - u) > 0.0f)
            p->setValueNotifyingHost(u);
    }
}

} // namespace ciphra::plugin::presets
