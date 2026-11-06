#include "BancoBP.h"

#include <cmath>
#include <numbers>

namespace ciphra::tinta
{

bool BancoBP::configurar(const double* freqs, int R, double B, double fs) noexcept
{
    if (freqs == nullptr || R < 0 || R > R_MAX || !(B > 0.0) || !(fs > 0.0))
    {
        linhas_ = 0;
        return false;
    }
    for (int r = 0; r < R; ++r)
        if (!(freqs[r] > 0.0) || freqs[r] >= 0.49 * fs) // base 13 §7
        {
            linhas_ = 0;
            return false;
        }
    for (int r = 0; r < R; ++r)
    {
        const double g = std::tan(std::numbers::pi * freqs[r] / fs); // pré-distorção em f_r (base 10 §5)
        const double k = B / freqs[r];                                // 1/Q, Q = f_r/B (SPEC §4.4)
        a1_[r] = 1.0 / (1.0 + g * (g + k));
        a2_[r] = g * a1_[r];
        a3_[r] = g * a2_[r];
        k_[r] = k;
    }
    linhas_ = R;
    return true;
}

int BancoBP::estadosSubnormais(int ch) const noexcept
{
    int n = 0;
    for (int r = 0; r < linhas_; ++r)
    {
        n += std::fpclassify(ic1_[static_cast<std::size_t>(ch)][static_cast<std::size_t>(r)]) == FP_SUBNORMAL ? 1 : 0;
        n += std::fpclassify(ic2_[static_cast<std::size_t>(ch)][static_cast<std::size_t>(r)]) == FP_SUBNORMAL ? 1 : 0;
    }
    return n;
}

void BancoBP::reset() noexcept
{
    for (auto& c : ic1_)
        c.fill(0.0);
    for (auto& c : ic2_)
        c.fill(0.0);
}

} // namespace ciphra::tinta
