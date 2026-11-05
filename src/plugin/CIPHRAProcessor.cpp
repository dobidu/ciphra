#include "CIPHRAProcessor.h"

CIPHRAProcessor::CIPHRAProcessor()
    : juce::AudioProcessor(BusesProperties().withOutput("Saida", juce::AudioChannelSet::stereo(), true))
{
}

void CIPHRAProcessor::prepareToPlay(double, int)
{
    // Fase 00: nada a preparar. O núcleo (src/core) entra nas fases 01–04.
}

bool CIPHRAProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& saida = layouts.getMainOutputChannelSet();
    return saida == juce::AudioChannelSet::stereo() || saida == juce::AudioChannelSet::mono();
}

void CIPHRAProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals semDenormais; // CLAUDE.md, FTZ/DAZ no adaptador
    buffer.clear();                       // fase 00: saída em silêncio (plano 00-01)
    midi.clear();                         // sem MIDI out até a fase 01
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CIPHRAProcessor();
}
