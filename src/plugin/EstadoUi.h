#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <cstring>

// Estado de UI (ADR-022: fora do APVTS, salvo no estado do plugin). Vai no bloco `ui` do blob "CPHS" v1, que a
// ADR-023 deixou reservado: o esquema do CPHS não muda. Formato do bloco, little-endian (plano 05-06):
//   "CPUI" (4 B) · int32 versão = 1 · int32 tema (0 = Fósforo, 1 = Caderno)
// Bloco vazio, curto, de outro mágico ou de versão desconhecida → padrão (Fósforo, ADR-022). A vista da LUPA
// (N, Enquadrar, Contraste, Normalizar) entra aqui no 05-07, numa versão 2 que ainda lê a 1.
namespace ciphra::plugin::estadoui
{

enum class Tema : std::int32_t
{
    Fosforo = 0, // padrão (ADR-022)
    Caderno = 1
};

inline constexpr char MAGICO[4] = {'C', 'P', 'U', 'I'};
inline constexpr std::int32_t VERSAO = 1;

inline juce::MemoryBlock escrever(Tema t)
{
    juce::MemoryOutputStream out;
    out.write(MAGICO, 4);
    out.writeInt(VERSAO);
    out.writeInt(static_cast<int>(t));
    return out.getMemoryBlock();
}

inline Tema ler(const juce::MemoryBlock& b) noexcept
{
    if (b.getSize() < 12 || std::memcmp(b.getData(), MAGICO, 4) != 0)
        return Tema::Fosforo;
    juce::MemoryInputStream in(b, false);
    in.skipNextBytes(4);
    if (in.readInt() != VERSAO)
        return Tema::Fosforo;
    const int t = in.readInt();
    return t == static_cast<int>(Tema::Caderno) ? Tema::Caderno : Tema::Fosforo;
}

} // namespace ciphra::plugin::estadoui
