#pragma once

#include "ImageTable.h"

#include <array>
#include <cstddef>

namespace ciphra::tinta
{

// Banco de passa-bandas de 2.ª ordem nas linhas da CHAVE (SPEC §4.4), plano 04-01.
// SVF TPT (base 10 §5: Zavalishin cap. 4; Simper): g = tan(π·f_r/fs), k = B/f_r (Q = f_r/B),
//   a1 = 1/(1 + g(g + k)), a2 = g·a1, a3 = g·a2;
//   v3 = x − ic2; v1 = a1·ic1 + a2·v3; v2 = ic2 + a2·ic1 + a3·v3; ic1 ← 2v1 − ic1; ic2 ← 2v2 − ic2;
//   BP normalizado = k·v1 (ganho 1 em f_r).
// Estado e coeficientes em double (Q ≈ 930 com B = 4 Hz; CLAUDE.md "BP de alto Q em double";
// base 13 §6). Mesma H(z) de reference/bancobp_ref.sos_bp. Até CANAIS_MAX canais independentes.
class BancoBP
{
public:
    static constexpr int CANAIS_MAX = 2;

    // Coeficientes para as R linhas (R ≤ R_MAX). Recusa (devolve false e desliga o banco) se alguma
    // f_r ≥ 0,49·fs ou não positiva, ou B ≤ 0 (base 13 §7: g limitado a fc ≤ 0,49·fs).
    // Custo: R × tan; sem alocação (pode rodar no audio thread na troca de tabela).
    bool configurar(const double* freqs, int R, double B, double fs) noexcept;
    // Zera o estado dos integradores (sem alocação).
    void reset() noexcept;

    [[nodiscard]] int linhas() const noexcept { return linhas_; }
    // Proteção contra denormais (AC-RT4; base 13 §5, base 20 D2) para hosts sem FTZ: zera os estados
    // com |valor| < LIMIAR_ESTADO. Chamar uma vez por bloco (R × 2 comparações por canal). O offset DC de
    // −200 dB da base 13 §5 não serve aqui: o BP tem zero em DC e em Nyquist, e o estado ic1 decai mesmo
    // com o offset (plano 04-01, desvio registrado). 1e-30 ≈ −600 dB: abaixo de qualquer efeito audível,
    // e longe da faixa subnormal (< 2,2e-308), que não é alcançada dentro de um bloco.
    static constexpr double LIMIAR_ESTADO = 1e-30;
    void limparEstadosPequenos(int ch) noexcept
    {
        double* c1 = ic1_[static_cast<std::size_t>(ch)].data();
        double* c2 = ic2_[static_cast<std::size_t>(ch)].data();
        for (int r = 0; r < linhas_; ++r)
        {
            if (c1[r] < LIMIAR_ESTADO && c1[r] > -LIMIAR_ESTADO)
                c1[r] = 0.0;
            if (c2[r] < LIMIAR_ESTADO && c2[r] > -LIMIAR_ESTADO)
                c2[r] = 0.0;
        }
    }
    // Quantos estados do canal ch são subnormais agora (diagnóstico do AC-RT4; fora do caminho quente).
    [[nodiscard]] int estadosSubnormais(int ch) const noexcept;

    // Uma amostra do canal ch: atualiza as R linhas e devolve Σ_r peso_r·BP_r(x).
    double amostraPonderada(int ch, double x, const double* peso) noexcept
    {
        double acc = 0.0;
        double* __restrict c1 = ic1_[static_cast<std::size_t>(ch)].data();
        double* __restrict c2 = ic2_[static_cast<std::size_t>(ch)].data();
        const auto nl = static_cast<std::size_t>(linhas_);
        for (std::size_t r = 0; r < nl; ++r)
        {
            const double v3 = x - c2[r];
            const double v1 = a1_[r] * c1[r] + a2_[r] * v3;
            const double v2 = c2[r] + a2_[r] * c1[r] + a3_[r] * v3;
            c1[r] = 2.0 * v1 - c1[r];
            c2[r] = 2.0 * v2 - c2[r];
            acc += peso[r] * (k_[r] * v1);
        }
        return acc;
    }

    // Uma amostra do canal ch com a saída BP de cada linha (testes e Substituição no 04-02).
    void amostraPorLinha(int ch, double x, double* saida) noexcept
    {
        double* c1 = ic1_[static_cast<std::size_t>(ch)].data();
        double* c2 = ic2_[static_cast<std::size_t>(ch)].data();
        const auto nl = static_cast<std::size_t>(linhas_);
        for (std::size_t r = 0; r < nl; ++r)
        {
            const double v3 = x - c2[r];
            const double v1 = a1_[r] * c1[r] + a2_[r] * v3;
            const double v2 = c2[r] + a2_[r] * c1[r] + a3_[r] * v3;
            c1[r] = 2.0 * v1 - c1[r];
            c2[r] = 2.0 * v2 - c2[r];
            saida[r] = k_[r] * v1;
        }
    }

private:
    int linhas_ = 0;
    alignas(64) std::array<double, R_MAX> a1_{};
    alignas(64) std::array<double, R_MAX> a2_{};
    alignas(64) std::array<double, R_MAX> a3_{};
    alignas(64) std::array<double, R_MAX> k_{};
    alignas(64) std::array<std::array<double, R_MAX>, CANAIS_MAX> ic1_{};
    alignas(64) std::array<std::array<double, R_MAX>, CANAIS_MAX> ic2_{};
};

} // namespace ciphra::tinta
