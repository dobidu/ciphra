#include "Legibilidade.h"

#include "Fft.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ciphra::analise
{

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
        nJanela_ = n;
    }

    const std::size_t hop = static_cast<std::size_t>(n - (n - n / hopFrac)); // nperseg − noverlap
    const std::size_t resto = (len - nz) % hop;
    const std::size_t lenPad = resto != 0 ? len + (hop - resto) : len; // padded=True
    const std::size_t quadros = (lenPad - nz) / hop + 1;
    const double df = fs / n;
    const int nBins = n / 2 + 1;
    const double Cd = static_cast<double>(C);

    for (std::size_t j = 0; j < quadros; ++j)
    {
        const std::size_t centro = j * hop + nz / 2;
        if (centro >= len)
            continue;
        const double p = pos[centro];
        int col = -1;
        if (loop)
        {
            if (p >= 0.0)
                col = static_cast<int>(std::floor(p - Cd * std::floor(p / Cd)));
        }
        else if (p >= 0.0 && p < Cd)
            col = static_cast<int>(std::floor(p));
        if (col < 0)
            continue;
        col = std::min(col, C - 1); // p mod C arredondado para C

        const std::size_t ini = j * hop;
        for (std::size_t k = 0; k < nz; ++k)
        {
            const double v = ini + k < len ? static_cast<double>(x[ini + k]) : 0.0;
            buf_[k] = {v * w_[k], 0.0};
        }
        fftRadix2(buf_.data(), nz);
        for (int r = 0; r < R; ++r)
        {
            const double pr = freqs[r] / df;
            int k0 = static_cast<int>(std::floor(pr));
            k0 = std::clamp(k0, 0, nBins - 2);
            const double fr = pr - k0;
            const double m0 = std::abs(buf_[static_cast<std::size_t>(k0)]) / somaW_;
            const double m1 = std::abs(buf_[static_cast<std::size_t>(k0) + 1]) / somaW_;
            saida.L[static_cast<std::size_t>(r) * static_cast<std::size_t>(C) + static_cast<std::size_t>(col)] += m0 + fr * (m1 - m0);
        }
        ++saida.conta[static_cast<std::size_t>(col)];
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
