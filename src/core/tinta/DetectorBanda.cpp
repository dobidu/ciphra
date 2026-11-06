#include "DetectorBanda.h"

#include <complex>
#include <numbers>

namespace ciphra::tinta
{

bool DetectorBanda::configurar(double fLo, double fHi, double delta, double fs) noexcept
{
    ok_ = false;
    if (!(fs > 0.0) || !(fLo > 0.0) || !(fHi > fLo) || fHi >= 0.49 * fs || !(delta > 0.0))
        return false;
    if (!lpR_.configurar(0.25 * delta, fs) || !lpL_.configurar(FC_LENTO, fs))
        return false;

    // scipy.signal.butter(4, [fLo, fHi], 'band', fs) (iirfilter): frequências normalizadas a fs = 2 e
    // pré-distorcidas: w = 2·fs_n·tan(π·Wn/fs_n) com fs_n = 2, Wn = 2f/fs → w = 4·tan(π·f/fs).
    using cd = std::complex<double>;
    constexpr int N = SECOES; // ordem do protótipo
    const double w1 = 4.0 * std::tan(std::numbers::pi * fLo / fs);
    const double w2 = 4.0 * std::tan(std::numbers::pi * fHi / fs);
    const double bw = w2 - w1, wo = std::sqrt(w1 * w2);
    // buttap: p_m = −exp(jπ·m/(2N)), m = −N+1, −N+3, …, N−1; k = 1, sem zeros.
    std::array<cd, 2 * N> pz{};
    int np = 0;
    cd prodDen(1.0, 0.0);
    for (int m = -N + 1; m < N; m += 2)
    {
        const cd p = -std::exp(cd(0.0, std::numbers::pi * m / (2.0 * N)));
        const cd plp = p * (bw / 2.0);                // lp2bp_zpk
        const cd raiz = std::sqrt(plp * plp - wo * wo);
        for (const cd pb : {plp + raiz, plp - raiz})
        {
            prodDen *= (4.0 - pb);                    // bilinear_zpk, fs2 = 2·fs_n = 4
            pz[static_cast<std::size_t>(np++)] = (4.0 + pb) / (4.0 - pb);
        }
    }
    // k_z = bw^N · Π(4 − z_bp)/Π(4 − p_bp), z_bp = N zeros em 0 → 4^N.
    ganho_ = (std::pow(bw, N) * std::pow(4.0, N) / prodDen).real();
    // Polos com Im > 0 (um de cada par conjugado) → seções 1 − 2Re(p)z⁻¹ + |p|²z⁻².
    int s = 0;
    for (const cd& p : pz)
        if (p.imag() > 0.0 && s < SECOES)
        {
            a1_[static_cast<std::size_t>(s)] = -2.0 * p.real();
            a2_[static_cast<std::size_t>(s)] = std::norm(p);
            ++s;
        }
    if (s != SECOES)
        return false;
    reset();
    ok_ = true;
    return true;
}

void DetectorBanda::reset() noexcept
{
    z1_.fill(0.0);
    z2_.fill(0.0);
    lpR_.reset();
    lpL_.reset();
    lpRapido_ = lpLento_ = 0.0;
}

void DetectorBanda::limparEstadosPequenos() noexcept
{
    for (int s = 0; s < SECOES; ++s)
    {
        auto& a = z1_[static_cast<std::size_t>(s)];
        auto& b = z2_[static_cast<std::size_t>(s)];
        if (a < LIMIAR_ESTADO && a > -LIMIAR_ESTADO)
            a = 0.0;
        if (b < LIMIAR_ESTADO && b > -LIMIAR_ESTADO)
            b = 0.0;
    }
    lpR_.limparEstadosPequenos(0);
    lpL_.limparEstadosPequenos(0);
}

int DetectorBanda::estadosSubnormais() const noexcept
{
    int n = lpR_.estadosSubnormais(0) + lpL_.estadosSubnormais(0);
    for (int s = 0; s < SECOES; ++s)
    {
        n += std::fpclassify(z1_[static_cast<std::size_t>(s)]) == FP_SUBNORMAL ? 1 : 0;
        n += std::fpclassify(z2_[static_cast<std::size_t>(s)]) == FP_SUBNORMAL ? 1 : 0;
    }
    return n;
}

} // namespace ciphra::tinta
