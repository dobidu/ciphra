#pragma once

#include "BancoBP.h"
#include "Colunas.h"
#include "EnvelopeColunas.h"
#include "ImageTable.h"
#include "comum/TriploBuffer.h"

#include <array>
#include <cstdint>

namespace ciphra::tinta
{

// Modo de escrita Entalhe (SPEC §4.4): y[n] = x[n] − Σ_r E_r[n]·BP_r(x)[n]. Nenhuma energia somada;
// a imagem aparece escura sobre o portador. Plano 04-01. In-place, um banco BP por canal (≤ 2).
// E_r: envelope de coluna em taxa de controle (EnvelopeColunas, igual ao Positivo).
// Contrato de thread igual ao EscritaPositivo (RT-07): setters no audio thread, no início do bloco.
class EscritaEntalhe
{
public:
    void prepare(double fs, int maxBlock, int nCanais) noexcept;
    void reset() noexcept;

    void ligarImagem(comum::TriploBuffer<ImageTable>* imagens) noexcept { imagens_ = imagens; }
    // c ∈ [0,25; δ_max/2] (PARAMS tinta.colunas_por_s); no process, c ≤ δ/2 da tabela.
    bool setColunasPorS(double c) noexcept;
    // B ∈ [1; δ_max/2] Hz (PARAMS tinta.banda_bp); no process, B ≤ δ/2 da tabela (SPEC §4.4).
    bool setBanda(double B) noexcept;

    // Audio thread. io[ch] pode ser nulo (canal pulado); io nulo ou n = 0 só avança o tempo.
    void process(float* const* io, int nCanais, int n) noexcept;

    [[nodiscard]] std::int64_t amostraAtual() const noexcept { return n_; }
    [[nodiscard]] const BancoBP& banco() const noexcept { return bp_; }

private:
    void aplicarTabela(const ImageTable& t) noexcept;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    int nCanais_ = 0;
    double c_ = 2.0;  // ADR-009
    double B_ = 4.0;  // ADR-009 (B = 4 Hz)
    std::int64_t n_ = 0;

    comum::TriploBuffer<ImageTable>* imagens_ = nullptr;
    BancoBP bp_;
    // Assinatura da configuração do banco (R, f_r, B efetiva).
    int linhasBanco_ = 0;
    double bBanco_ = 0.0;
    std::array<double, R_MAX> freqBanco_{};

    EnvelopeColunas env_;
    std::array<double, R_MAX> peso_{};
};

} // namespace ciphra::tinta
