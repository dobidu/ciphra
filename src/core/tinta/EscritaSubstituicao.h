#pragma once

#include "BancoBP.h"
#include "BancoOsc.h"
#include "Colunas.h"
#include "EnvelopeColunas.h"
#include "ImageTable.h"
#include "PassaBaixaTPT.h"
#include "comum/TriploBuffer.h"

#include <array>
#include <cstdint>
#include <memory>

namespace ciphra::tinta
{

// Modo de escrita Substituição, padrão da v1 (SPEC §4.4; ADR-009). Plano 04-02.
//   y[n] = x[n] − Σ_r BP_r(x)[n] + √2·Ē[n]·Σ_r E_r[n]·sin(2π·f_r·n/fs + φ_r)
//   Ē[n] = √(max(LP{(1/R)·Σ_r BP_r(x)²}[n], 0) + 1e-20), LP = Butterworth de 2.ª ordem com corte δ/4
// φ_r = fases de Schroeder −π·r(r−1)/R mod 2π (ADR-017, plano 04-03), calculadas de R; t.fase não é usada.
// LP causal (PassaBaixaTPT). A referência (gravura_ref, varredura_ref) usa sosfiltfilt, que não é
// realizável no audio thread; o oráculo é bancobp_ref.substituicao(causal=True). O 1e-20 sob a raiz é
// o da referência (mantido para a igualdade com o golden).
// Por canal (≤ 2): banco BP e Ē próprios; a tinta Σ E_r·sin é a mesma em todos os canais.
// Contrato de thread igual ao do Entalhe (RT-07, RT-14): setters no audio thread, no início do bloco.
class EscritaSubstituicao
{
public:
    // Fora do audio thread (aloca o buffer da tinta de maxBlock amostras).
    void prepare(double fs, int maxBlock, int nCanais);
    void reset() noexcept;

    void ligarImagem(comum::TriploBuffer<ImageTable>* imagens) noexcept { imagens_ = imagens; }
    bool setColunasPorS(double c) noexcept;
    bool setBanda(double B) noexcept;

    // Audio thread. io[ch] pode ser nulo (canal pulado); io nulo ou n = 0 só avança o tempo.
    void process(float* const* io, int nCanais, int n) noexcept;

    [[nodiscard]] std::int64_t amostraAtual() const noexcept { return n_; }
    [[nodiscard]] const BancoBP& banco() const noexcept { return bp_; }
    [[nodiscard]] const PassaBaixaTPT& passaBaixa() const noexcept { return lp_; }

private:
    void aplicarTabela(const ImageTable& t) noexcept;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    int nCanais_ = 0;
    double c_ = 2.0; // ADR-009
    double B_ = 4.0; // ADR-009
    std::int64_t n_ = 0;

    comum::TriploBuffer<ImageTable>* imagens_ = nullptr;
    BancoBP bp_;
    BancoOsc osc_;
    PassaBaixaTPT lp_;
    // Assinatura da configuração: R, f_r, B efetiva, δ; faseBanco_ = fases de Schroeder em uso.
    int linhasBanco_ = 0;
    double bBanco_ = 0.0;
    double deltaBanco_ = 0.0;
    std::array<double, R_MAX> freqBanco_{};
    std::array<double, R_MAX> faseBanco_{};

    EnvelopeColunas env_;
    alignas(64) std::array<double, R_MAX> saidaBP_{};
    std::unique_ptr<double[]> tinta_; // maxBlock amostras, alocado em prepare
};

} // namespace ciphra::tinta
