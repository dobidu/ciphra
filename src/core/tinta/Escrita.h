#pragma once

#include "BancoBP.h"
#include "BancoOsc.h"
#include "Colunas.h"
#include "EnvelopeColunas.h"
#include "EscritaPositivo.h"
#include "ImageTable.h"
#include "PassaBaixaTPT.h"
#include "comum/TriploBuffer.h"

#include <array>
#include <cstdint>
#include <memory>

namespace ciphra::tinta
{

// PARAMS tinta.modo.
enum class ModoEscrita : std::uint8_t
{
    Desligada,
    Positivo,
    Entalhe,
    Substituicao
};

// Escrita da TINTA com os quatro modos de PARAMS tinta.modo e troca por crossfade de 50 ms (plano 04-03).
//
// - Positivo: EscritaPositivo com o VÉU ligado (ADR-018). Quando não é o modo ativo, o tempo avança e o detector
//   do VÉU continua alimentado (observar), para entrar sem transitório de nível.
// - Entalhe e Substituição: um núcleo BP compartilhado (BancoBP + LP de Ē + BancoOsc com fases de Schroeder,
//   ADR-017). As duas saídas saem das mesmas saídas por linha, então trocar entre elas não reinicia filtros.
//   Mesmas equações de EscritaEntalhe e EscritaSubstituicao (SPEC §4.4), que ficam como referência nos testes.
//   O núcleo roda enquanto o modo ativo ou o de saída for BP; ao voltar de ocioso, parte zerado (frio).
// - Troca (PARAMS: "troca com fade de 50 ms"): T = round(0,05·fs) amostras, ganho igual em cosseno elevado,
//   g_novo = 0,5 − 0,5·cos(π·k/T), g_velho = 1 − g_novo. Ganho igual, não potência igual: as duas saídas
//   compartilham o portador x (correlação ≈ 1); potência igual daria ≈ +3 dB no meio (medido no teste).
//   setModo vale a partir da amostra 0 do próximo process. Um pedido durante uma troca fica guardado e
//   começa quando a troca atual termina (o último pedido vence).
// Contrato de thread: setters no audio thread, no início do bloco (RT-07, RT-14). Canais ≤ 2.
class Escrita
{
public:
    // Fora do audio thread (aloca buffers de maxBlock por canal).
    void prepare(double fs, int maxBlock, int nCanais);
    void reset() noexcept;

    void ligarImagem(comum::TriploBuffer<ImageTable>* imagens) noexcept;

    void setModo(ModoEscrita m) noexcept { pedido_ = m; }
    bool setColunasPorS(double c) noexcept;
    bool setBanda(double B) noexcept;
    bool setVeu(double smrDb) noexcept { return positivo_.setVeu(smrDb); }
    bool setPincel(double p) noexcept { return positivo_.setPincel(p); }

    // Audio thread. io[ch] pode ser nulo; io nulo ou n = 0 só avança o tempo.
    void process(float* const* io, int nCanais, int n) noexcept;

    [[nodiscard]] ModoEscrita modo() const noexcept { return modo_; }
    [[nodiscard]] bool emTroca() const noexcept { return fadeRestante_ > 0; }
    [[nodiscard]] int amostrasDeTroca() const noexcept { return fadeTotal_; }
    // Diagnóstico (testes): quantas vezes o núcleo BP partiu do zero; estados subnormais.
    [[nodiscard]] int reinicializacoesBanco() const noexcept { return reinicios_; }
    [[nodiscard]] int estadosSubnormais() const noexcept;

private:
    static bool ehBP(ModoEscrita m) noexcept { return m == ModoEscrita::Entalhe || m == ModoEscrita::Substituicao; }
    void aplicarTabelaBP(const ImageTable& t) noexcept;
    // Núcleo BP: escreve Entalhe em outE e/ou Substituição em outS (nulos = não pedido) a partir de in.
    void renderBP(const ImageTable& t, float* const* in, int nc, int n, float* const* outE, float* const* outS) noexcept;
    void renderModo(ModoEscrita m, const ImageTable* t, float* const* in, int nc, int n, float* const* out) noexcept;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    int nCanais_ = 0;
    double c_ = 2.0; // ADR-009
    double B_ = 4.0; // ADR-009
    std::int64_t n_ = 0;

    ModoEscrita modo_ = ModoEscrita::Substituicao; // PARAMS: padrão Substituição (ADR-009)
    ModoEscrita pedido_ = ModoEscrita::Substituicao;
    ModoEscrita velho_ = ModoEscrita::Substituicao;
    int fadeTotal_ = 2400;
    int fadeRestante_ = 0;

    comum::TriploBuffer<ImageTable>* imagens_ = nullptr;
    EscritaPositivo positivo_;

    // Núcleo BP compartilhado (Entalhe, Substituição).
    BancoBP bp_;
    PassaBaixaTPT lp_;
    BancoOsc osc_;
    EnvelopeColunas env_;
    const ImageTable* tabelaBP_ = nullptr; // slot da ImageTable visto na última passada (troca → invalidar)
    int linhasBanco_ = 0;
    double bBanco_ = 0.0;
    double deltaBanco_ = 0.0;
    std::array<double, R_MAX> freqBanco_{};
    std::array<double, R_MAX> faseSch_{};
    bool bancoAtivo_ = false;
    bool oscAncorado_ = false;
    int reinicios_ = 0;
    alignas(64) std::array<double, R_MAX> saidaBP_{};
    alignas(64) std::array<double, R_MAX> peso_{};

    // Buffers de trabalho (prepare): entrada, saídas do modo velho e do novo, tinta da Substituição.
    std::unique_ptr<float[]> mem_;
    std::array<float*, 2> in_{}, outVelho_{}, outNovo_{}, outAux_{};
    std::unique_ptr<double[]> tinta_;
};

} // namespace ciphra::tinta
