#pragma once

#include <array>
#include <cmath>
#include <numbers>

namespace ciphra::tinta
{

// Passa-baixa de 2.ª ordem em SVF TPT (base 10 §5: Zavalishin cap. 4; Simper), saída LP v2, em double.
// Com k = √2 é Butterworth: H(s) = 1/(s² + √2·s + 1) pela bilinear pré-distorcida no corte
// (g = tan(π·fc/fs)), a mesma H(z) de scipy.signal.butter(2, fc) (que pré-distorce no corte).
// Uso: envelope Ē da Substituição (SPEC §4.4; LP com corte δ/4, bancobp_ref.sos_lp_envelope). Plano 04-02.
// Um estado por canal, até CANAIS_MAX.
class PassaBaixaTPT
{
public:
    static constexpr int CANAIS_MAX = 2;
    static constexpr double K_BUTTERWORTH = std::numbers::sqrt2;
    // Mesmo limiar do BancoBP (AC-RT4; plano 04-01, D3).
    static constexpr double LIMIAR_ESTADO = 1e-30;

    // Recusa fc ≤ 0 ou fc ≥ 0,49·fs (base 13 §7). Sem alocação.
    bool configurar(double fc, double fs) noexcept
    {
        if (!(fc > 0.0) || !(fs > 0.0) || fc >= 0.49 * fs)
        {
            ok_ = false;
            return false;
        }
        const double g = std::tan(std::numbers::pi * fc / fs);
        a1_ = 1.0 / (1.0 + g * (g + K_BUTTERWORTH));
        a2_ = g * a1_;
        a3_ = g * a2_;
        ok_ = true;
        return true;
    }

    void reset() noexcept
    {
        ic1_.fill(0.0);
        ic2_.fill(0.0);
    }

    [[nodiscard]] bool configurado() const noexcept { return ok_; }

    // Uma amostra do canal ch; devolve v2 (LP).
    double amostra(int ch, double x) noexcept
    {
        double& c1 = ic1_[static_cast<std::size_t>(ch)];
        double& c2 = ic2_[static_cast<std::size_t>(ch)];
        const double v3 = x - c2;
        const double v1 = a1_ * c1 + a2_ * v3;
        const double v2 = c2 + a2_ * c1 + a3_ * v3;
        c1 = 2.0 * v1 - c1;
        c2 = 2.0 * v2 - c2;
        return v2;
    }

    void limparEstadosPequenos(int ch) noexcept
    {
        double& c1 = ic1_[static_cast<std::size_t>(ch)];
        double& c2 = ic2_[static_cast<std::size_t>(ch)];
        if (c1 < LIMIAR_ESTADO && c1 > -LIMIAR_ESTADO)
            c1 = 0.0;
        if (c2 < LIMIAR_ESTADO && c2 > -LIMIAR_ESTADO)
            c2 = 0.0;
    }

    // Diagnóstico do AC-RT4 (fora do caminho quente).
    [[nodiscard]] int estadosSubnormais(int ch) const noexcept
    {
        return (std::fpclassify(ic1_[static_cast<std::size_t>(ch)]) == FP_SUBNORMAL ? 1 : 0)
             + (std::fpclassify(ic2_[static_cast<std::size_t>(ch)]) == FP_SUBNORMAL ? 1 : 0);
    }

private:
    bool ok_ = false;
    double a1_ = 0.0, a2_ = 0.0, a3_ = 0.0;
    std::array<double, CANAIS_MAX> ic1_{};
    std::array<double, CANAIS_MAX> ic2_{};
};

} // namespace ciphra::tinta
