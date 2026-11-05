#pragma once

#include "ImageTable.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace ciphra::tinta
{

// Envelope de coluna (SPEC §4.3) em taxa de controle (SPEC §4.6). Plano 02-01.
//
// Exato (tinta_ref.tinta), na amostra absoluta n desde o reset:
//   pos = n·c/fs − 0,5;  i0 = clip(⌊pos⌋, 0, C−1);  i1 = clip(i0 + 1, 0, C−1)
//   w = ½ − ½·cos(π·(pos − ⌊pos⌋));  env_r = (1 − w)·A[r, i0] + w·A[r, i1]
// Em taxa de controle: env_r é calculado exatamente nos pontos n = 32·j (grade absoluta,
// então o resultado não depende do tamanho de bloco) e interpolado linearmente entre eles.
// O cosseno elevado tem derivada nula nas bordas da coluna (C¹), então a rampa linear erra
// no máximo h²/8·max|env''| = (32·c/fs)²·π²/16 por unidade de amplitude: 1,1e-6 com
// c = 2 a 48 kHz (medido no teste AC-3).

inline constexpr int PASSO_CONTROLE = 32;   // SPEC §4.6: envelopes a cada 32 amostras
inline constexpr double C_MIN = 0.25;       // PARAMS tinta.colunas_por_s (0,25–δ/2)

// c ∈ [0,25; δ/2] (SPEC §4.3: banda do envelope < δ/2).
constexpr bool colunasValidas(double c, double delta) noexcept
{
    return c >= C_MIN && c <= 0.5 * delta;
}

// env_r exato na amostra absoluta n, para r < t.linhas.
inline void envelopeExato(const ImageTable& t, double c, double fs, std::int64_t n, double* env) noexcept
{
    const double pos = static_cast<double>(n) * c / fs - 0.5;
    const double fl = std::floor(pos);
    const int ultima = t.colunas - 1;
    // Clamp em double antes do cast: pos enorme não estoura int.
    const int i0 = static_cast<int>(std::clamp(fl, 0.0, static_cast<double>(ultima)));
    const int i1 = std::min(i0 + 1, ultima);
    const double frac = std::clamp(pos - fl, 0.0, 1.0);
    const double w = 0.5 - 0.5 * std::cos(std::numbers::pi * frac);
    for (int r = 0; r < t.linhas; ++r)
        env[r] = (1.0 - w) * t.amp(i0, r) + w * t.amp(i1, r);
}

} // namespace ciphra::tinta
