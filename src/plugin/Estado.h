#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <cstdint>
#include <optional>
#include <vector>

// Estado versionado do CIPHRA (SPEC §6, ADR-023; plano 05-01). Blob v1, little-endian:
//   "CPHS" (4 B) · int32 esquema = 1
//   int32 n · n bytes: ValueTree do APVTS (ValueTree::writeToStream; IDs estáveis de PARAMS, base 16 §4)
//   uint8 imagemDoUsuario · [int32 W · int32 H · int32 n · n bytes gzip de W·H float32]
//   uint8 amostraDoUsuario · [float64 fs · int32 N · int32 n · n bytes gzip de N float32]
//   int32 n · n bytes: estado de UI (reservado; vazio até o 05-04, ADR-022)
// v0 = blob do AudioProcessor::copyXmlToBinary com o XML do APVTS (sem imagem nem amostra): migrado para v1.
// A fonte vai inteira em float32 (ADR-023): recarregar dá saída bit-exata (AC-F2).
namespace ciphra::plugin::estado
{

inline constexpr char MAGICO[4] = {'C', 'P', 'H', 'S'};
inline constexpr std::int32_t ESQUEMA = 1;
inline constexpr int IMAGEM_MAX_LADO = 4096;        // = Fundicao::IMAGEM_MAX
inline constexpr std::int32_t AMOSTRA_MAX_N = 1 << 17; // = golpe::AMOSTRA_MAX
inline constexpr std::int32_t BLOCO_MAX_BYTES = 64 * 1024 * 1024; // sanidade contra blobs corrompidos

struct Imagem
{
    std::vector<float> lum;
    int W = 0, H = 0;
};

struct Amostra
{
    std::vector<float> x;
    double fs = 48000.0;
};

struct Conteudo
{
    juce::ValueTree parametros;
    std::optional<Imagem> imagem;   // vazio = padrão (rosto64)
    std::optional<Amostra> amostra; // vazio = padrão (amostra de teste)
    juce::MemoryBlock ui;
};

// Serializa (message thread).
void escrever(const Conteudo& c, juce::MemoryBlock& destino);

// Lê v1, ou migra v0. Devolve vazio (e `motivo`) se o blob for vazio, truncado, de esquema desconhecido ou
// inválido: o chamador não aplica nada. Nunca lança exceção para fora (fronteira do host).
std::optional<Conteudo> ler(const void* dados, int tamanho, juce::String& motivo);

} // namespace ciphra::plugin::estado
