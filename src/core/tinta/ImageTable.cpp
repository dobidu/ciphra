#include "ImageTable.h"

#include "comum/Prng.h"

#include <cmath>
#include <numbers>

namespace ciphra::tinta
{

bool construir(const float* img, int R, int C, Brilho brilho, const Chave& chave,
               const double* fases, ImageTable& saida) noexcept
{
    if (img == nullptr || fases == nullptr || R < R_MIN || R > R_MAX || C < 1 || C > C_MAX)
        return false;
    Chave k = chave;
    k.linhas = R;
    // Valida contra fs_ref; o limite de Nyquist do host é checado de novo no prepare/UI.
    if (validar(k, FS_REF) != ErroChave::Ok)
        return false;

    saida.linhas = R;
    saida.colunas = C;
    saida.delta = k.delta();
    for (int r = 0; r < R; ++r)
    {
        saida.freq[r] = k.frequencia(r);
        saida.fase[r] = fases[r];
    }
    for (int c = 0; c < C; ++c)
    {
        for (int r = 0; r < R; ++r)
        {
            // A = img[::-1, :]: fileira r (grave = 0) vem da linha R−1−r (topo = 0). tinta_ref.tinta
            const double v = img[static_cast<std::size_t>(R - 1 - r) * C + c];
            double A = v;
            if (brilho == Brilho::Log)
                A = v > 0.0 ? std::pow(10.0, -(1.0 - v) * 3.0) : 0.0; // tinta_ref: 60 dB de faixa
            else if (brilho == Brilho::Gama)
                A = std::pow(v, 2.2);
            saida.a[static_cast<std::size_t>(c) * R_MAX + r] = static_cast<float>(A);
        }
    }
    // RMS global da tinta Σ_r env_r·sin(·)/√R (VÉU, ADR-018; veu_ref.rms_tinta_analitico): média de env_r²
    // com o envelope em cosseno elevado (Colunas.h) = meias colunas das pontas + (3/8)(a² + b²) + (1/4)·a·b por
    // transição, dividida por C; independente de c.
    double soma = 0.0;
    for (int r = 0; r < R; ++r)
    {
        const double a0 = saida.amp(0, r), aU = saida.amp(C - 1, r);
        double s = 0.5 * a0 * a0 + 0.5 * aU * aU;
        for (int c = 0; c + 1 < C; ++c)
        {
            const double a = saida.amp(c, r), b = saida.amp(c + 1, r);
            s += 0.375 * (a * a + b * b) + 0.25 * a * b;
        }
        soma += s / C;
    }
    saida.rmsTinta = std::sqrt(soma / (2.0 * R));
    return true;
}

void fasesDeSemente(std::uint64_t semente, int R, double* saida) noexcept
{
    comum::Prng prng(semente);
    for (int r = 0; r < R; ++r)
        saida[r] = prng.uniforme01() * 2.0 * std::numbers::pi; // [0, 2π), ADR-014
}

void fasesSchroeder(int R, double* saida) noexcept
{
    const double doisPi = 2.0 * std::numbers::pi;
    for (int r = 0; r < R; ++r)
    {
        const double rd = static_cast<double>(r);
        double f = std::fmod(-std::numbers::pi * rd * (rd - 1.0) / static_cast<double>(R), doisPi);
        if (f < 0.0)
            f += doisPi; // np.mod: resultado em [0, 2π)
        saida[r] = f;
    }
}

} // namespace ciphra::tinta
