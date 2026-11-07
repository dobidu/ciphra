#pragma once

#include "golpe/Amostra.h"
#include "tinta/Escrita.h"
#include "tinta/ImageTable.h"

#include <memory>
#include <vector>

namespace ciphra::render
{

// Render offline dos estímulos de escuta (plano 04-06; protocolo docs/escuta/PROTOCOLO-AC-E1.md). Só o núcleo,
// sem JUCE; mono, 48 kHz, blocos de 512.
inline constexpr double FS = 48000.0;
inline constexpr int BLOCO = 512;

struct ParamsPortador
{
    double segundos = 32.0;
    double inicioRolosS = 0.0; // silêncio antes do primeiro rolo
    double e = 0.8;            // queda.restituicao (Plana)
    double afinacaoSt = 0.0;   // golpe.afinacao
    std::uint32_t semente = 1; // queda.semente (variação do GOLPE)
};

// Portador: Agendador (molde Plana, L = 1 s, gatilho Nota sem host, uma nota por segundo a partir de inicioRolosS)
// + PoolVozes com a Amostra dada (níveis por oitava).
std::vector<float> renderPortador(const ParamsPortador& p, const golpe::Amostra& amostra);

struct ParamsTinta
{
    tinta::ModoEscrita modo = tinta::ModoEscrita::Substituicao;
    double smrDb = -12.0;          // tinta.veu (Positivo)
    double pincel = 0.0;           // tinta.pincel (Positivo)
    double colunasPorS = 2.0;      // ADR-009
    double banda = 4.0;            // ADR-009
    long trocaEm = -1;             // amostra em que muda para `modoDepois` (−1: sem troca)
    tinta::ModoEscrita modoDepois = tinta::ModoEscrita::Substituicao;
};

// Aplica tinta::Escrita ao portador (cópia), com a ImageTable dada.
std::vector<float> aplicarTinta(const std::vector<float>& portador, const tinta::ImageTable& tabela, const ParamsTinta& p);

// ImageTable do rosto64 (img 64×64 row-major, linha 0 = topo) com a CHAVE padrão e fases de semente 7 (ADR-014).
std::unique_ptr<tinta::ImageTable> tabelaRosto(const std::vector<float>& rosto64);

std::vector<float> trecho(const std::vector<float>& x, double inicioS, double duracaoS);

} // namespace ciphra::render
