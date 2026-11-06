#include "BancoOsc.h"

#include <cmath>
#include <numbers>

namespace ciphra::tinta
{

void BancoOsc::configurar(const ImageTable& t, double fs, std::int64_t n) noexcept
{
    configurar(t, fs, n, t.fase.data());
}

void BancoOsc::configurar(const ImageTable& t, double fs, std::int64_t n, const double* fases) noexcept
{
    fs_ = fs;
    linhas_ = t.linhas;
    for (int r = 0; r < linhas_; ++r)
    {
        omega_[r] = 2.0 * std::numbers::pi * t.freq[r] / fs; // ω_r = 2π f_r/fs (SPEC §4.4)
        fase_[r] = fases[r];
        wr_[r] = std::cos(omega_[r]);
        wi_[r] = std::sin(omega_[r]);
    }
    reancorar(n);
}

void BancoOsc::reancorar(std::int64_t n) noexcept
{
    const double dois_pi = 2.0 * std::numbers::pi;
    for (int r = 0; r < linhas_; ++r)
    {
        // ω·n reduzido mod 2π em double antes de somar φ (precisão: ulp(ω·n) ≈ 6e-11 rad com
        // n = 10 min a 48 kHz, ver README-Tinta).
        const double ang = std::fmod(omega_[r] * static_cast<double>(n), dois_pi) + fase_[r];
        zr_[r] = std::cos(ang);
        zi_[r] = std::sin(ang);
    }
}

void BancoOsc::gerar(const double* env0, const double* denv, int k0, int len, double* saida) noexcept
{
    const int R = linhas_;
    double* __restrict zr = zr_.data();
    double* __restrict zi = zi_.data();
    const double* __restrict wr = wr_.data();
    const double* __restrict wi = wi_.data();
    for (int i = 0; i < len; ++i)
    {
        const double k = static_cast<double>(k0 + i);
        double acc = 0.0;
        for (int r = 0; r < R; ++r)
        {
            acc += (env0[r] + k * denv[r]) * zi[r]; // env_r·sin(ω_r n + φ_r)
            const double a = zr[r] * wr[r] - zi[r] * wi[r];
            const double b = zr[r] * wi[r] + zi[r] * wr[r];
            zr[r] = a;
            zi[r] = b;
        }
        saida[i] = acc;
    }
}

void BancoOsc::renormalizar() noexcept
{
    for (int r = 0; r < linhas_; ++r)
    {
        const double g = 1.5 - 0.5 * (zr_[r] * zr_[r] + zi_[r] * zi_[r]);
        zr_[r] *= g;
        zi_[r] *= g;
    }
}

double BancoOsc::modulo(int r) const noexcept
{
    return std::hypot(zr_[r], zi_[r]);
}

} // namespace ciphra::tinta
