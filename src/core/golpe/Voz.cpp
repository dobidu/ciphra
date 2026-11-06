#include "Voz.h"

#include "Hermite.h"
#include "Niveis.h"

#include <cmath>
#include <numbers>

namespace ciphra::golpe
{

void Voz::prepare(double fs) noexcept
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    fadeAmostras_ = static_cast<int>(std::lround(0.001 * fs_)); // SPEC §3.6: fade de 1 ms
    if (fadeAmostras_ < 1)
        fadeAmostras_ = 1;
    reset();
}

void Voz::reset() noexcept
{
    ativa_ = false;
    amostra_ = nullptr;
    fadeRestante_ = 0;
    s_ = 0.0;
    k_ = 0;
}

void Voz::disparar(const Amostra* amostra, const ParamsVoz& p) noexcept
{
    if (amostra == nullptr || amostra->comprimento < 1 || !(p.razao > 0.0) || !std::isfinite(p.razao))
        return;
    amostra_ = amostra;
    p_ = p;
    if (!(p_.atraso >= 0.0) || !std::isfinite(p_.atraso))
        p_.atraso = 0.0;
    // 1 polo TPT com pré-warp: g = tan(π·fc/fs), G = g/(1+g) (base 10 §4; Zavalishin §3.8, §3.10).
    filtro_ = p_.corteHz > 0.0 && p_.corteHz < 0.5 * fs_;
    if (filtro_)
    {
        const double g = std::tan(std::numbers::pi * p_.corteHz / fs_);
        G_ = g / (1.0 + g);
    }
    // Nível por oitava escolhido no disparo (plano 03-02; r fixo por golpe, SPEC §3.6): o menor
    // nível cuja dobra fica fora da banda audível (Niveis.h). fs_L/fs_a é potência de 2 exata,
    // então no caminho bruto passo = r.
    nivel_ = nivelPara(p_.razao, fs_, amostra->nNiveis);
    const Nivel& nv = amostra->niveis[static_cast<std::size_t>(nivel_)];
    base_ = amostra->base(nivel_);
    passo_ = p_.razao * (nv.fs / amostra->fs);
    s_ = 0.0;
    limite_ = static_cast<double>(nv.comprimento) + 1.0; // a partir daí os 4 pontos são zero
    k_ = 0;
    fadeRestante_ = 0;
    ativa_ = true;
}

void Voz::soltar() noexcept
{
    if (ativa_ && fadeRestante_ == 0)
        fadeRestante_ = fadeAmostras_;
}

void Voz::process(float* saida, int n) noexcept
{
    if (!ativa_ || n <= 0)
        return;
    const float* x0 = base_;
    const double r = passo_;
    const double atraso = p_.atraso;
    const double F = static_cast<double>(fadeAmostras_);

    for (int m = 0; m < n; ++m, ++k_)
    {
        const double kd = static_cast<double>(k_);
        if (kd < atraso)
        {
            // Antes do início: saída 0, filtro parado (golpe_ref: viva = k ≥ atraso); o fade
            // conta amostras desde soltar() mesmo aqui, como no oráculo.
            if (fadeRestante_ > 0 && --fadeRestante_ == 0)
            {
                ++k_;
                ativa_ = false;
                return;
            }
            continue;
        }
        // Posição sem acumulação (p = (k − atraso)·r): independente do tamanho de bloco.
        const double p = (kd - atraso) * r;
        if (p >= limite_)
        {
            ativa_ = false;
            return;
        }
        const double fl = std::floor(p);
        const int i = static_cast<int>(fl);
        const double eta = p - fl;
        const double x = hermite4(x0[i - 1], x0[i], x0[i + 1], x0[i + 2], eta);

        double y = x;
        if (filtro_)
        {
            const double v = (x - s_) * G_; // base 10 §4: v = (x − s)·G; y = v + s; s ← y + v
            y = v + s_;
            s_ = y + v;
        }
        double ganho = p_.ganho;
        if (fadeRestante_ > 0)
        {
            ganho *= (fadeRestante_ - 1) / F; // 1 − (j+1)/F, j = amostras desde soltar()
            --fadeRestante_;
            if (fadeRestante_ == 0)
            {
                if (saida != nullptr)
                    saida[m] += static_cast<float>(ganho * y);
                ++k_;
                ativa_ = false;
                return;
            }
        }
        if (saida != nullptr)
            saida[m] += static_cast<float>(ganho * y);
    }
}

} // namespace ciphra::golpe
