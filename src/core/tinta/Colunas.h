#pragma once

#include "ImageTable.h"
#include "comum/Exato.h"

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

// Envelope na POSIÇÃO p da imagem, em colunas (ADR-026, plano 05-03). pos = p − 0,5 e o cosseno elevado como acima.
//   dentro da imagem: 0 ≤ p < C; sem loop, as bordas são presas como em tinta_ref (i0, i1 ∈ [0, C−1]).
//   loop: p ≥ 0 é tomado mod C e a transição C−1 → 0 é em cosseno elevado (i0 = ⌊pos⌋ mod C, i1 = i0 + 1 mod C).
// Devolve se p está dentro da imagem; o envelope é escrito sempre (presas as bordas quando fora), e quem chama
// decide (a Escrita leva a tinta a 0 fora da imagem pela rampa de w).
inline bool envelopePosicao(const ImageTable& t, double p, bool loop, double* env) noexcept
{
    const int C = t.colunas;
    if (C < 1)
        return false;
    bool dentro = p >= 0.0 && (loop || p < static_cast<double>(C));
    int i0 = 0, i1 = 0;
    double frac = 0.0;
    if (loop && p >= 0.0)
    {
        const double pl = p - static_cast<double>(C) * std::floor(p / static_cast<double>(C)); // p mod C ∈ [0, C)
        const double pos = pl - 0.5;
        const double fl = std::floor(pos);
        frac = pos - fl;
        const int k = static_cast<int>(fl); // −1 … C−1
        i0 = (k + C) % C;
        i1 = (k + 1) % C;
    }
    else
    {
        const double pos = p - 0.5;
        const double fl = std::floor(pos);
        const int ultima = C - 1;
        // Clamp em double antes do cast: pos enorme não estoura int.
        i0 = static_cast<int>(std::clamp(fl, 0.0, static_cast<double>(ultima)));
        i1 = std::min(i0 + 1, ultima);
        frac = std::clamp(pos - fl, 0.0, 1.0);
    }
    const double w = 0.5 - 0.5 * std::cos(std::numbers::pi * frac);
    for (int r = 0; r < t.linhas; ++r)
        env[r] = (1.0 - w) * t.amp(i0, r) + w * t.amp(i1, r);
    return dentro;
}

// env_r exato na amostra absoluta n, para r < t.linhas (relógio implícito p = n·c/fs; modos isolados e testes).
inline void envelopeExato(const ImageTable& t, double c, double fs, std::int64_t n, double* env) noexcept
{
    envelopePosicao(t, static_cast<double>(n) * c / fs, false, env);
}

// Relógio da imagem (ADR-026): posição em colunas na amostra absoluta g, p(g) = pA + (g − nA)·c/fs.
// Com âncora (0, 0) dá exatamente n·c/fs (a conta de envelopeExato): o padrão não muda.
struct RelogioImagem
{
    double pA = 0.0;
    std::int64_t nA = 0;
    double c = 2.0; // ADR-009
    double fs = 48000.0;
    std::uint32_t versao = 0; // muda a cada reancoragem (invalida os pontos de controle)

    [[nodiscard]] double posicao(std::int64_t g) const noexcept
    {
        return pA + static_cast<double>(g - nA) * c / fs;
    }
    // Reancora em n mantendo a posição (mudança de c sem salto, relógio interno).
    void mudarC(double cNovo, std::int64_t n) noexcept
    {
        if (comum::igualExato(cNovo, c))
            return;
        pA = posicao(n);
        nA = n;
        c = cNovo;
        ++versao;
    }
    void ancorar(double p, std::int64_t n) noexcept
    {
        pA = p;
        nA = n;
        ++versao;
    }
};

} // namespace ciphra::tinta
