#pragma once

#include "ImageTable.h"

#include <array>
#include <cstdint>

namespace ciphra::tinta
{

// Banco de osciladores em quadratura (SPEC §4.4, §4.6; ADR-006). Plano 02-01.
//
// Linha r: s_r[n] = sin(ω_r·n + φ_r), ω_r = 2π·f_r/fs, n = amostra absoluta desde o reset.
// Fasor z_r = e^{j(ω_r·n + φ_r)} em double, avançado por rotação z ← z·e^{jω_r}
// (4 mult + 2 add por linha por amostra; SPEC §4.6). A saída é Im(z) = sin(·).
// |z| é renormalizado no fim de cada bloco por z ← z·(1,5 − 0,5·|z|²) (um passo de Newton
// para 1/|z|; erro quadrático no desvio, então |z| não deriva).
class BancoOsc
{
public:
    // Fora do caminho quente (troca de tabela, reset): define ω_r e reancora os fasores na
    // amostra absoluta n. Custo: R pares sin/cos.
    void configurar(const ImageTable& t, double fs, std::int64_t n) noexcept;
    // Idem com fases explícitas (R valores em rad) no lugar de t.fase: modos com fases próprias
    // (Substituição, ADR-017). Plano 04-03.
    void configurar(const ImageTable& t, double fs, std::int64_t n, const double* fases) noexcept;
    void reancorar(std::int64_t n) noexcept;

    // Soma da tinta em `len` amostras: saida[i] = Σ_r (env0_r + (k0 + i)·denv_r)·sin_r[n + i],
    // com o envelope linear entre pontos de controle (Colunas.h). Avança os fasores.
    void gerar(const double* env0, const double* denv, int k0, int len, double* saida) noexcept;

    void renormalizar() noexcept;

    int linhas() const noexcept { return linhas_; }
    double modulo(int r) const noexcept; // |z_r|, para teste

private:
    int linhas_ = 0;
    double fs_ = 48000.0;
    // Estrutura de arrays: o laço interno corre em r e vetoriza.
    alignas(64) std::array<double, R_MAX> zr_{};
    alignas(64) std::array<double, R_MAX> zi_{};
    alignas(64) std::array<double, R_MAX> wr_{};
    alignas(64) std::array<double, R_MAX> wi_{};
    std::array<double, R_MAX> omega_{};
    std::array<double, R_MAX> fase_{};
};

} // namespace ciphra::tinta
