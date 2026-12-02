#include "SaidaMidi.h"

#include <algorithm>

namespace ciphra::plugin
{

void SaidaMidi::liberarPendentes(juce::MidiBuffer& midi) noexcept
{
    int livres = BYTES_RESERVADOS - midi.data.size();
    int k = 0;
    for (; k < nPendentes_ && livres >= BYTES_POR_MENSAGEM; ++k)
    {
        const juce::uint8 off[3] = {0x80, pendentes_[static_cast<std::size_t>(k)], 0};
        midi.addEvent(off, 3, 0);
        livres -= BYTES_POR_MENSAGEM;
    }
    // Os que não couberam seguem pendentes (raro: MIDI in quase enchendo os 2048 B).
    std::copy(pendentes_.begin() + k, pendentes_.begin() + nPendentes_, pendentes_.begin());
    nPendentes_ -= k;
}

void SaidaMidi::escrever(juce::MidiBuffer& midi, const queda::EventoGolpe* eventos, int nEventos, int n,
                         bool ligado) noexcept
{
    liberarPendentes(midi);
    if (!ligado || eventos == nullptr || nEventos <= 0 || n <= 0)
        return;
    const int livres = BYTES_RESERVADOS - midi.data.size();
    const int cabem = std::max(0, std::min(livres / BYTES_POR_GOLPE, CAPACIDADE - nPendentes_));
    const int k = std::min(nEventos, cabem);
    for (int i = 0; i < k; ++i)
    {
        const auto& e = eventos[i];
        const juce::uint8 on[3] = {0x90, e.nota, e.velocity};
        midi.addEvent(on, 3, e.offset);
        if (e.offset + 1 < n)
        {
            const juce::uint8 off[3] = {0x80, e.nota, 0};
            midi.addEvent(off, 3, e.offset + 1);
        }
        else
            pendentes_[static_cast<std::size_t>(nPendentes_++)] = e.nota;
    }
    if (k < nEventos)
        descartados_.fetch_add(static_cast<std::uint64_t>(nEventos - k), std::memory_order_relaxed);
}

} // namespace ciphra::plugin
