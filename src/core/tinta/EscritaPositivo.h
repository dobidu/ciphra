#pragma once

#include "BancoOsc.h"
#include "Colunas.h"
#include "DetectorBanda.h"
#include "EnvelopeColunas.h"
#include "ImageTable.h"
#include "comum/TriploBuffer.h"

#include <array>
#include <cstdint>
#include <memory>

namespace ciphra::tinta
{

// Modo de escrita Positivo (SPEC §4.4):
//   y[n] = x[n] + G[n]·(1/√R)·Σ_r env_r[n]·sin(2π·f_r·n/fs + φ_r)
// A escala 1/√R é a de tinta_ref.tinta. Soma a mesma tinta em todos os canais (in-place). Plano 02-01.
// G: constante (setGanho) com o VÉU desligado; com o VÉU ligado (plano 04-03, ADR-018),
//   G[n] = env[n]·10^(SMR/20)/RMS_tinta, env = (1 − p)·E_lento + p·E_rápido (PINCEL p), detector sobre a média
//   dos canais de entrada (DetectorBanda), RMS_tinta da ImageTable. Oráculo: reference/veu_ref.positivo_veu.
// Detalhes, equações e tabela equação → linha: README-Tinta.md.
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
    // Plano 05-03 (ADR-026): a Escrita é o único leitor do triplo buffer; ela chama atualizar() e avisa aqui
    // (tabelaNova). Com leitor externo, process não chama atualizar(). Chamar só no prepare.
    void usarLeitorExterno(bool externo) noexcept { leitorExterno_ = externo; }
    void tabelaNova() noexcept
    {
        if (imagens_ != nullptr)
            aplicarTabela(imagens_->leitura());
    }
    // Relógio da imagem e loop vindos da Escrita (ADR-026). Nulo = relógio próprio (p = n·c/fs), sem loop.
    void ligarRelogio(const RelogioImagem* relogio, const bool* loop) noexcept
    {
        relogioExt_ = relogio;
        loopExt_ = loop;
        env_.invalidar();
    }

    // Chamados no audio thread, no início do bloco, pelo adaptador (fase 05).
    // c ∈ [0,25; δ_max/2] (PARAMS tinta.colunas_por_s); fora disso é recusado (devolve false).
    // No process, c ainda é limitado a δ/2 da tabela atual (SPEC §4.3, "limite superior imposto").
    bool setColunasPorS(double c) noexcept;
    void setGanho(double g) noexcept { ganho_ = g; }
    // VÉU (ADR-018). Desligado por padrão (G = setGanho, como no 02-01); a Escrita liga.
    void ligarVeu(bool ligado) noexcept { veu_ = ligado; }
    // SMR em dB, PARAMS tinta.veu: −36..+6; fora disso é recusado.
    bool setVeu(double smrDb) noexcept;
    // PINCEL p, PARAMS tinta.pincel: 0..1; fora disso é recusado.
    bool setPincel(double p) noexcept;

    // Audio thread. io[ch] pode ser nulo (canal pulado); io nulo ou n = 0 só avança o tempo.
    void process(float* const* io, int nCanais, int n) noexcept;
    // Audio thread: alimenta só o detector do VÉU com a entrada (sem escrever), para mantê-lo aquecido quando
    // o Positivo não é o modo ativo (tinta::Escrita, plano 04-03). Chamar depois de process(nullptr, …, n).
    void observar(const float* const* io, int nCanais, int n) noexcept;

    std::int64_t amostraAtual() const noexcept { return n_; }
    const BancoOsc& banco() const noexcept { return banco_; }
    const DetectorBanda& detector() const noexcept { return det_; }

private:
    void aplicarTabela(const ImageTable& t) noexcept;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    int nCanais_ = 0;
    double c_ = 2.0;     // tinta.colunas_por_s (ADR-009)
    double ganho_ = 1.0; // G com o VÉU desligado
    bool veu_ = false;
    double smrLin_ = 0.25118864315095801; // 10^(−12/20), PARAMS tinta.veu padrão
    double pincel_ = 0.0;                 // PARAMS tinta.pincel padrão
    DetectorBanda det_;
    double detLo_ = 0.0, detHi_ = 0.0, detDelta_ = 0.0; // banda que configurou o detector
    std::int64_t n_ = 0; // amostra absoluta desde o reset
    RelogioImagem relogio_;                  // relógio próprio (modo isolado): p = n·c/fs, contínuo ao mudar c
    const RelogioImagem* relogioExt_ = nullptr;
    const bool* loopExt_ = nullptr;
    bool leitorExterno_ = false;
    bool reancorarPendente_ = false; // RT-09 (plano 04-03): reancoragem preguiçosa depois de io nulo

    comum::TriploBuffer<ImageTable>* imagens_ = nullptr;
    BancoOsc banco_;
    // Assinatura da tabela que configurou o banco (R, f_r, φ_r): troca só de amplitudes
    // mantém os fasores contínuos.
    int linhasBanco_ = 0;
    std::array<double, R_MAX> freqBanco_{};
    std::array<double, R_MAX> faseBanco_{};

    // Pontos de controle do envelope (EnvelopeColunas, extraído no plano 04-01).
    EnvelopeColunas env_;

    std::unique_ptr<double[]> trabalho_; // maxBlock amostras, alocado em prepare
};

} // namespace ciphra::tinta
