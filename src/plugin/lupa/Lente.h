#pragma once

#include "analise/Legibilidade.h"
#include "tinta/ImageTable.h"

#include <cstddef>
#include <vector>

// ρ entre a imagem e a leitura nas linhas de um trecho (plano 05-07): "Legibilidade nesta lente" (N da LUPA) e os
// ρ₁/ρ₂ dos metadados do PNG. Mesmo cálculo do Medidor (Medidor::calcularJanela, plano 05-05): I = amplitudes da
// ImageTable (fileira 0 = grave), freqs das linhas da ImageTable, colunas presentes pelo relógio da imagem.
// Fora do audio thread (Legibilidade aloca no primeiro uso de cada n).
namespace ciphra::lupa
{

struct Rho
{
    bool valido = false; // false: sem imagem, trecho curto (< n) ou nenhuma coluna da imagem no trecho
    double rho = 0.0;
};

// Amplitudes da ImageTable como R × C fileira-maior (fileira 0 = grave), como o Medidor monta I.
inline std::vector<double> imagemI(const tinta::ImageTable& t)
{
    const int R = t.linhas, C = t.colunas;
    std::vector<double> I(static_cast<std::size_t>(std::max(R, 0)) * static_cast<std::size_t>(std::max(C, 0)));
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < C; ++c)
            I[static_cast<std::size_t>(r) * static_cast<std::size_t>(C) + static_cast<std::size_t>(c)] = t.amp(c, r);
    return I;
}

// n: tamanho da STFT (potência de 2); hopFrac: hop = n/hopFrac (8 para ρ₁ com a CHAVE, 4 para ρ₂ e a LUPA).
inline Rho rhoTrecho(const float* x, const double* pos, std::size_t len, double fs, int n, int hopFrac,
                     const tinta::ImageTable& t, const std::vector<double>& I, bool loop, analise::Legibilidade& leg)
{
    Rho r;
    if (t.linhas < 1 || t.colunas < 1 || x == nullptr || pos == nullptr || len < static_cast<std::size_t>(n) ||
        I.size() != static_cast<std::size_t>(t.linhas) * static_cast<std::size_t>(t.colunas))
        return r;
    analise::Leitura l;
    if (!leg.ler(x, len, fs, n, hopFrac, t.freq.data(), t.linhas, pos, loop, t.colunas, l))
        return r;
    int presentes = 0;
    for (int k : l.conta)
        presentes += k > 0 ? 1 : 0;
    if (presentes == 0)
        return r;
    r.rho = analise::Legibilidade::rho(l, I.data());
    r.valido = true;
    return r;
}

} // namespace ciphra::lupa
