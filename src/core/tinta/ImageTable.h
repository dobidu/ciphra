#pragma once

#include "Chave.h"

#include <array>
#include <cstdint>
#include <type_traits>

namespace ciphra::tinta
{

// Tabela da imagem pronta para o audio thread (SPEC §5: R ≤ 128, C ≤ 1024, slot de 512 KB).
// Construída fora do audio thread e publicada por comum::TriploBuffer<ImageTable>.
// Plano 02-01.

inline constexpr int C_MAX = 1024; // SPEC §5

enum class Brilho : std::uint8_t
{
    Linear, // tinta.brilho = Linear
    Log,    // 60 dB de faixa: A > 0 → 10^(−3(1−A)); 0 continua 0 (tinta_ref.tinta)
    Gama    // A^2,2 (tinta_ref.tinta)
};

struct ImageTable
{
    // Amplitude por coluna e fileira, em coluna-major: a[c·R_MAX + r]. Fileira 0 = grave
    // (a imagem chega com linha 0 = topo e é espelhada, como img[::-1] em tinta_ref.tinta).
    // Coluna-major porque o envelope lê todas as fileiras de uma ou duas colunas por vez.
    std::array<float, static_cast<std::size_t>(R_MAX) * C_MAX> a{};
    std::array<double, R_MAX> freq{}; // f_r em Hz (Chave::frequencia)
    std::array<double, R_MAX> fase{}; // φ_r em rad
    int linhas = 0;                   // R; 0 = sem imagem (silêncio)
    int colunas = 0;                  // C
    double delta = 0.0;               // δ em Hz (limite c ≤ δ/2, SPEC §4.3)
    double rmsTinta = 0.0;            // RMS global de Σ_r env_r·sin/√R (VÉU, ADR-018; calculado em construir)

    float amp(int c, int r) const noexcept { return a[static_cast<std::size_t>(c) * R_MAX + static_cast<std::size_t>(r)]; }
};

static_assert(std::is_trivially_copyable_v<ImageTable>); // triplo buffer copia slots inteiros

// Fora do audio thread. img: R × C em float, row-major, linha 0 = topo, valores em [0, 1].
// fases: R valores em rad. Devolve false (e não toca em `saida`) se a Chave for inválida
// para fs_ref ou se R, C estiverem fora das faixas. A imagem já chega em R × C: reamostrar é da
// FUNDIÇÃO (fase 04).
bool construir(const float* img, int R, int C, Brilho brilho, const Chave& chave,
               const double* fases, ImageTable& saida) noexcept;

// Fases iniciais pseudoaleatórias em [0, 2π) com semente (ADR-014; PARAMS tinta.semente_fase).
// Usa comum::Prng (SplitMix64), não o PCG64 do numpy: a mesma semente NÃO dá as fases de
// tinta_ref (plano 02-01). Os testes de fidelidade injetam as fases do golden.
void fasesDeSemente(std::uint64_t semente, int R, double* saida) noexcept;

// Fases de Schroeder φ_r = −π·r(r−1)/R reduzidas a [0, 2π) (ADR-017: modo Substituição; FONTES
// "Fases de Schroeder"; bancobp_ref.fases_schroeder). Plano 04-03.
void fasesSchroeder(int R, double* saida) noexcept;

} // namespace ciphra::tinta
