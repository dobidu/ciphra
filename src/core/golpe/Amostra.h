#pragma once

#include <array>
#include <cstddef>
#include <type_traits>

namespace ciphra::golpe
{

// Amostra do GOLPE (SPEC §3.6, §5): mono, tamanho máximo fixo para caber num slot do triplo
// buffer sem contêiner que cresça (mesmo padrão da ImageTable, plano 02-01).
// AMOSTRA_MAX = 2^17 = 131 072 amostras originais (2,73 s a 48 kHz). O 03-01 usava 2^18; o 03-02
// reduziu porque os níveis ocupam 5,5× a amostra (≈ 2,9 MB por slot, ≈ 8,7 MB no triplo buffer).
// Golpes de drill duram dezenas de ms ([recomendação]).
inline constexpr int AMOSTRA_MAX = 1 << 17;
// Margem de zeros antes e depois de cada nível: a Hermite lê x[i−1..i+2] com i ∈ [0, L] (base 10 §7:
// leitura sempre com amostras válidas, nunca índice fora do buffer).
inline constexpr int MARGEM = 4;
// Níveis por oitava (plano 03-02; decisão "mitigar" do 03-01-ALIASING.md); ver Niveis.h.
inline constexpr int NIVEIS_MAX = 4;
// 2 + 2 + 1 + ½ = 5,5 × AMOSTRA_MAX, mais margens e arredondamento para cima de cada nível.
inline constexpr int CAPACIDADE =
    2 * AMOSTRA_MAX + 2 * AMOSTRA_MAX + AMOSTRA_MAX + AMOSTRA_MAX / 2 + NIVEIS_MAX * (2 * MARGEM + 1);

struct Nivel
{
    int inicio = 0;      // índice em `dados` do primeiro zero de margem
    int comprimento = 0; // amostras do nível
    double fs = 48000.0; // taxa do nível (Hz)
};

struct Amostra
{
    std::array<float, CAPACIDADE> dados{};
    std::array<Nivel, NIVEIS_MAX> niveis{};
    int nNiveis = 0;       // 1: caminho bruto (`carregar`); 4: `construirNiveis`
    int comprimento = 0;   // amostras originais (L)
    double fs = 48000.0;   // fs original da amostra (fs_a)

    // x[i] do nível L para i ∈ [−MARGEM, comprimento + MARGEM); fora de [0, comprimento) é zero.
    [[nodiscard]] const float* base(int nivel) const noexcept
    {
        return dados.data() + niveis[static_cast<std::size_t>(nivel)].inicio + MARGEM;
    }
    [[nodiscard]] float x(int nivel, int i) const noexcept { return base(nivel)[i]; }
    // Nível 0 (no caminho bruto, a amostra original).
    [[nodiscard]] float x(int i) const noexcept { return x(0, i); }
};

static_assert(std::is_trivially_copyable_v<Amostra>, "Amostra vai em slot de TriploBuffer (SPEC §5)");

// Fora do audio thread. Caminho bruto: um nível, a amostra original na taxa original (plano 03-01).
// Recusa n ∉ [1, AMOSTRA_MAX], fs ≤ 0 ou dados nulos sem tocar na saída.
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
    saida.niveis[0] = Nivel{0, n, fs};
    saida.nNiveis = 1;
    saida.comprimento = n;
    saida.fs = fs;
    return true;
}

} // namespace ciphra::golpe
