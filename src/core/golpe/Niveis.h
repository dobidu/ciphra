#pragma once

#include "Amostra.h"

namespace ciphra::golpe
{

// Níveis por oitava da Amostra (plano 03-02; decisão "mitigar" de 03-01-ALIASING.md §5, variantes
// B + C). FORA do audio thread (FUNDIÇÃO na fase 04): custo O(n·taps), sem alocação.
//   nível 0: interpolação 2× (zeros intercalados + passa-baixa em fs_a/2), taxa 2·fs_a;
//   nível L ≥ 1: a partir do nível 0, passa-baixa em fs_a/2^(L+1) e decimação por 2^(L−1),
//   taxa 2·fs_a/2^(L−1) = 8 × corte (L = 1: 2·fs_a; 2: fs_a; 3: fs_a/2).
// O nível 0 deixa as imagens da Hermite ~20 dB menores (03-01-ALIASING §4 C); nos níveis ≥ 1 os tons
// até o corte ficam em ≤ 1/8 da taxa. Filtros FIR sinc com janela de Kaiser, fase zero (centrados).
// Memória: 2 + 2 + 1 + ½ = 5,5 × a amostra original.
// Recusa as mesmas entradas que `carregar` sem tocar na saída.
bool construirNiveis(const float* src, int n, double fs, Amostra& saida) noexcept;

// Parâmetros do projeto dos FIR (expostos para teste e README).
inline constexpr double KAISER_BETA = 10.0;
// Taps por nível (ímpares): transição 0,8–1,2·corte com rejeição ≥ 90 dB (fórmula de Kaiser,
// N ≈ (A − 7,95)/(14,36·Δf) + 1; Δf em ciclos/amostra na taxa 2·fs_a de entrada do filtro).
inline constexpr int TAPS_NIVEL[NIVEIS_MAX] = {65, 129, 255, 511};

// Menor nível cuja dobra fica fora da banda audível: r·fs·k_L ≤ fs − min(20 kHz, fs/2), com
// k_0 = ½ e k_L = 1,2/2^(L+1); r ≤ 1 → 0; acima do último nível, o último.
int nivelPara(double r, double fs, int nNiveis) noexcept;

} // namespace ciphra::golpe
