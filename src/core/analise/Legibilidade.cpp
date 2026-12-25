#include "Legibilidade.h"

#include "Fft.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ciphra::analise
{

namespace
{
constexpr double EPS_COLUNA = 1e-9;
}

bool Legibilidade::ler(const float* x, std::size_t len, double fs, int n, int hopFrac, const double* freqs, int R,
                       const double* pos, bool loop, int C, Leitura& saida)
{
    saida.R = R;
    saida.C = C;
    saida.L.assign(static_cast<std::size_t>(std::max(R, 0)) * static_cast<std::size_t>(std::max(C, 0)), 0.0);
    saida.conta.assign(static_cast<std::size_t>(std::max(C, 0)), 0);
    const std::size_t nz = static_cast<std::size_t>(std::max(n, 0));
    if (!potenciaDe2(nz) || hopFrac < 1 || len < nz || R < 1 || C < 1 || x == nullptr || pos == nullptr || freqs == nullptr)
        return false;

    if (nJanela_ != n)
    {
        // Hann periódica (scipy get_window com fftbins=True): w[k] = ½ − ½·cos(2πk/n).
        w_.resize(nz);
        somaW_ = 0.0;
        for (std::size_t k = 0; k < nz; ++k)
        {
            w_[k] = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(k) / static_cast<double>(n));
            somaW_ += w_[k];
        }
        buf_.resize(nz);
        fft_.preparar(nz);
        nJanela_ = n;
    }

    const std::size_t hop = static_cast<std::size_t>(n - (n - n / hopFrac)); // nperseg − noverlap
    const std::size_t resto = (len - nz) % hop;
    const std::size_t lenPad = resto != 0 ? len + (hop - resto) : len; // padded=True
    const std::size_t quadros = (lenPad - nz) / hop + 1;
    const double df = fs / n;
    const int nBins = n / 2 + 1;
    const double Cd = static_cast<double>(C);

    // Quadros que contam e a sua coluna.
    quadros_.clear();
    for (std::size_t j = 0; j < quadros; ++j)
    {
        const std::size_t centro = j * hop + nz / 2;
        if (centro >= len)
            continue;
        // ⌊p + ε⌋ com ε = 1e-9 coluna: a posição que chega somada por bloco (p0 + k·dp) pode ficar 1 ulp abaixo de
        // uma borda exata. Para o relógio p = n·c/fs do oráculo não muda nada: o valor mais próximo de um inteiro
        // sem ser inteiro dista ≥ 1/(fs/c) ≫ ε [recomendação].
        const double p = pos[centro] + EPS_COLUNA;
        int col = -1;
        if (loop)
        {
            if (p >= 0.0)
                col = static_cast<int>(std::floor(p - Cd * std::floor(p / Cd)));
        }
        else if (p >= 0.0 && pos[centro] < Cd)
            col = static_cast<int>(std::floor(p));
        if (col < 0)
            continue;
        quadros_.push_back({j * hop, std::min(col, C - 1)}); // p mod C arredondado para C
    }

    // Dois quadros reais por FFT complexa: z = x_a + i·x_b → X_a[k] = (Z[k] + Z*[n−k])/2, X_b[k] = (Z[k] − Z*[n−k])/(2i)
    // (simetria hermitiana da DFT de sinal real). Metade das FFTs; difere da FFT de cada quadro só no arredondamento.
    auto amostra = [&](std::size_t idx) { return idx < len ? static_cast<double>(x[idx]) : 0.0; };
    auto acumular = [&](int col, auto bin) {
        for (int r = 0; r < R; ++r)
        {
            const double pr = freqs[r] / df;
            const int k0 = std::clamp(static_cast<int>(std::floor(pr)), 0, nBins - 2);
            const double fr = pr - k0;
            const double m0 = std::abs(bin(k0)) / somaW_;
            const double m1 = std::abs(bin(k0 + 1)) / somaW_;
            saida.L[static_cast<std::size_t>(r) * static_cast<std::size_t>(C) + static_cast<std::size_t>(col)] += m0 + fr * (m1 - m0);
        }
        ++saida.conta[static_cast<std::size_t>(col)];
    };
    for (std::size_t q = 0; q < quadros_.size(); q += 2)
    {
        const auto qa = quadros_[q];
        const bool par = q + 1 < quadros_.size();
        const auto qb = par ? quadros_[q + 1] : qa;
        for (std::size_t k = 0; k < nz; ++k)
            buf_[k] = {amostra(qa.ini + k) * w_[k], par ? amostra(qb.ini + k) * w_[k] : 0.0};
        fft_.transformar(buf_.data());
        if (!par)
        {
            acumular(qa.col, [&](int k) { return buf_[static_cast<std::size_t>(k)]; });
            continue;
        }
        auto espelho = [&](int k) { return std::conj(buf_[(nz - static_cast<std::size_t>(k)) & (nz - 1)]); };
        acumular(qa.col, [&](int k) { return 0.5 * (buf_[static_cast<std::size_t>(k)] + espelho(k)); });
        acumular(qb.col, [&](int k) {
            const std::complex<double> d = buf_[static_cast<std::size_t>(k)] - espelho(k);
            return std::complex<double>(0.5 * d.imag(), -0.5 * d.real()); // d/(2i)
        });
    }
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < C; ++c)
        {
            const int k = saida.conta[static_cast<std::size_t>(c)];
            if (k > 0)
                saida.L[static_cast<std::size_t>(r) * static_cast<std::size_t>(C) + static_cast<std::size_t>(c)] /= k;
        }
    return true;
}

double Legibilidade::rho(const Leitura& l, const double* I)
{
    if (I == nullptr || l.R < 1 || l.C < 1)
        return 0.0;
    double ma = 0.0, mb = 0.0;
    std::size_t m = 0;
    for (int r = 0; r < l.R; ++r)
        for (int c = 0; c < l.C; ++c)
            if (l.conta[static_cast<std::size_t>(c)] > 0)
            {
                const std::size_t i = static_cast<std::size_t>(r) * static_cast<std::size_t>(l.C) + static_cast<std::size_t>(c);
                ma += l.L[i];
                mb += I[i];
                ++m;
            }
    if (m == 0)
        return 0.0;
    ma /= static_cast<double>(m);
    mb /= static_cast<double>(m);
    double ab = 0.0, aa = 0.0, bb = 0.0;
    for (int r = 0; r < l.R; ++r)
        for (int c = 0; c < l.C; ++c)
            if (l.conta[static_cast<std::size_t>(c)] > 0)
            {
                const std::size_t i = static_cast<std::size_t>(r) * static_cast<std::size_t>(l.C) + static_cast<std::size_t>(c);
                const double da = l.L[i] - ma, db = I[i] - mb;
                ab += da * db;
                aa += da * da;
                bb += db * db;
            }
    return ab / (std::sqrt(aa) * std::sqrt(bb) + 1e-20); // tinta_ref.rho: ‖a‖·‖b‖ + 1e-20
}

} // namespace ciphra::analise
