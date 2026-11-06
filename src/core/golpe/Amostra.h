#pragma once

#include <array>
#include <type_traits>

namespace ciphra::golpe
{

// Amostra do GOLPE (SPEC §3.6, §5): mono, tamanho máximo fixo para caber num slot do triplo
// buffer sem contêiner que cresça (mesmo padrão da ImageTable, plano 02-01).
// AMOSTRA_MAX = 2^18 = 262 144 amostras (5,46 s a 48 kHz, 1 MB por slot): [recomendação] do
// plano 03-01; golpes de drill duram dezenas de ms. Mudar exige plano.
inline constexpr int AMOSTRA_MAX = 1 << 18;
// Margem de zeros antes e depois: a Hermite lê x[i−1..i+2] com i ∈ [0, L] (base 10 §7:
// leitura sempre com amostras válidas, nunca índice fora do buffer).
inline constexpr int MARGEM = 4;

struct Amostra
{
    std::array<float, AMOSTRA_MAX + 2 * MARGEM> dados{}; // dados[MARGEM + i] = x[i]
    int comprimento = 0;                                 // L
    double fs = 48000.0;                                 // fs da amostra (Hz)

    // x[i] para i ∈ [−MARGEM, L + MARGEM); fora de [0, L) é zero.
    [[nodiscard]] float x(int i) const noexcept { return dados[static_cast<std::size_t>(MARGEM + i)]; }
};

static_assert(std::is_trivially_copyable_v<Amostra>, "Amostra vai em slot de TriploBuffer (SPEC §5)");

// Fora do audio thread. Copia n amostras e zera as margens. Recusa n ∉ [1, AMOSTRA_MAX], fs ≤ 0
// ou dados nulos sem tocar na saída.
inline bool carregar(const float* src, int n, double fs, Amostra& saida) noexcept
{
    if (src == nullptr || n < 1 || n > AMOSTRA_MAX || !(fs > 0.0))
        return false;
    for (int i = 0; i < MARGEM; ++i)
        saida.dados[static_cast<std::size_t>(i)] = 0.0f;
    for (int i = 0; i < n; ++i)
        saida.dados[static_cast<std::size_t>(MARGEM + i)] = src[i];
    for (int i = 0; i < MARGEM; ++i)
        saida.dados[static_cast<std::size_t>(MARGEM + n + i)] = 0.0f;
    saida.comprimento = n;
    saida.fs = fs;
    return true;
}

} // namespace ciphra::golpe
