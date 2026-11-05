#pragma once

#include "BancoOsc.h"
#include "Colunas.h"
#include "ImageTable.h"
#include "comum/TriploBuffer.h"

#include <array>
#include <cstdint>
#include <memory>

namespace ciphra::tinta
{

// Modo de escrita Positivo (SPEC §4.4), sem VÉU nem PINCEL (fase 04):
//   y[n] = x[n] + G·(1/√R)·Σ_r env_r[n]·sin(2π·f_r·n/fs + φ_r)
// A escala 1/√R é a de tinta_ref.tinta. Soma a mesma tinta em todos os canais (in-place).
// Plano 02-01. Detalhes, equações e tabela equação → linha: README-Tinta.md.
class EscritaPositivo
{
public:
    // Fora do audio thread (aloca o buffer de trabalho de maxBlock amostras).
    void prepare(double fs, int maxBlock, int nCanais);
    // Zera a linha do tempo (n = 0) e reancora os fasores. Sem alocação.
    void reset() noexcept;

    // A ImageTable chega por triplo buffer (SPEC §5). Chamar só em prepareToPlay, com o
    // processamento parado (contrato RT-06 do 01-02). O dono aloca o TriploBuffer no heap
    // (1,5 MB) fora do audio thread.
    void ligarImagem(comum::TriploBuffer<ImageTable>* imagens) noexcept { imagens_ = imagens; }

    // Chamados no audio thread, no início do bloco, pelo adaptador (fase 05).
    // c ∈ [0,25; δ_max/2] (PARAMS tinta.colunas_por_s); fora disso é recusado (devolve false).
    // No process, c ainda é limitado a δ/2 da tabela atual (SPEC §4.3, "limite superior imposto").
    bool setColunasPorS(double c) noexcept;
    void setGanho(double g) noexcept { ganho_ = g; }

    // Audio thread. io[ch] pode ser nulo (canal pulado); io nulo ou n = 0 só avança o tempo.
    void process(float* const* io, int nCanais, int n) noexcept;

    std::int64_t amostraAtual() const noexcept { return n_; }
    const BancoOsc& banco() const noexcept { return banco_; }

private:
    void aplicarTabela(const ImageTable& t) noexcept;
    void pontosDeControle(const ImageTable& t, double c, std::int64_t g) noexcept;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    int nCanais_ = 0;
    double c_ = 2.0;     // tinta.colunas_por_s (ADR-009)
    double ganho_ = 1.0; // G (VÉU na fase 04)
    std::int64_t n_ = 0; // amostra absoluta desde o reset

    comum::TriploBuffer<ImageTable>* imagens_ = nullptr;
    BancoOsc banco_;
    // Assinatura da tabela que configurou o banco (R, f_r, φ_r): troca só de amplitudes
    // mantém os fasores contínuos.
    int linhasBanco_ = 0;
    std::array<double, R_MAX> freqBanco_{};
    std::array<double, R_MAX> faseBanco_{};

    // Pontos de controle do envelope: envA = env(g), denv = (env(g + 32) − envA)/32.
    std::int64_t gAtual_ = -1;
    double cAtual_ = 0.0;
    std::array<double, R_MAX> envA_{};
    std::array<double, R_MAX> envB_{};
    std::array<double, R_MAX> denv_{};

    std::unique_ptr<double[]> trabalho_; // maxBlock amostras, alocado em prepare
};

} // namespace ciphra::tinta
