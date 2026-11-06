#pragma once

// Métrica de legibilidade da referência em C++ de teste — plano 02-02, AC-1.
// Reproduz reference/tinta_ref.py: `legivel` (|STFT| Hann, interpolada nas linhas, média por
// coluna) e `rho` (Pearson). Só testes: aloca à vontade e não entra no núcleo (a LUPA da fase 05
// terá FFT e thread próprias). FFT própria: pocketfft tem licença pendente da fase 07 (STATE).

#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace ciphra::teste
{

// FFT complexa radix-2 iterativa (Cooley–Tukey com bit-reversal), n potência de 2, in-place.
inline void fftRadix2(std::vector<std::complex<double>>& a)
{
    const std::size_t n = a.size();
    if (n == 0 || (n & (n - 1)) != 0)
        throw std::invalid_argument("fftRadix2: n precisa ser potência de 2");
    for (std::size_t i = 1, j = 0; i < n; ++i)
    {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[i], a[j]);
    }
    const double pi = 3.14159265358979323846;
    for (std::size_t len = 2; len <= n; len <<= 1)
    {
        // Twiddles por cos/sin direto de cada k (sem recorrência) para não acumular erro.
        const std::size_t meio = len / 2;
        for (std::size_t k = 0; k < meio; ++k)
        {
            const double ang = -2.0 * pi * static_cast<double>(k) / static_cast<double>(len);
            const std::complex<double> w(std::cos(ang), std::sin(ang));
            for (std::size_t i = k; i < n; i += len)
            {
                const std::complex<double> u = a[i];
                const std::complex<double> v = a[i + meio] * w;
                a[i] = u + v;
                a[i + meio] = u - v;
            }
        }
    }
}

// legivel(x, fs, n, freqs, dur, C, hop_frac) de tinta_ref.py. Equivalências com
// scipy.signal.stft(x, fs, window="hann", nperseg=n, noverlap=n − n/hop_frac, boundary=None):
//   * janela Hann periódica (get_window com fftbins=True): w[k] = ½ − ½·cos(2πk/n);
//   * escala "spectrum": Z = FFT(x·w)/Σw (irrelevante para ρ, mantida por fidelidade);
//   * padded=True (padrão): zeros no fim até (L − n) ser múltiplo do hop;
//   * centros dos quadros tt_j = (n/2 + j·hop)/fs;
//   * np.interp(freqs, f, |Z|) com f_k = k·fs/n (linear; freqs dentro de [0, fs/2]);
//   * coluna c = média dos quadros com edges[c] ≤ tt < edges[c+1], edges = linspace(0, dur, C+1);
//     coluna sem quadro fica 0.
// Retorna R × C em ordem fileira-maior (fileira 0 = grave), como a matriz do Python.
inline std::vector<double> legivel(const std::vector<float>& x, double fs, int n,
                                   const std::vector<double>& freqs, double dur, int C,
                                   int hopFrac = 8)
{
    const int R = static_cast<int>(freqs.size());
    const std::size_t hop = static_cast<std::size_t>(n - (n - n / hopFrac)); // nperseg − noverlap
    std::vector<double> xs(x.begin(), x.end());
    if (xs.size() < static_cast<std::size_t>(n))
        throw std::invalid_argument("legivel: sinal menor que a janela");
    const std::size_t resto = (xs.size() - static_cast<std::size_t>(n)) % hop;
    if (resto != 0)
        xs.resize(xs.size() + (hop - resto), 0.0); // padded=True
    const std::size_t quadros = (xs.size() - static_cast<std::size_t>(n)) / hop + 1;

    const double pi = 3.14159265358979323846;
    std::vector<double> w(static_cast<std::size_t>(n));
    double somaW = 0.0;
    for (int k = 0; k < n; ++k)
    {
        w[static_cast<std::size_t>(k)] = 0.5 - 0.5 * std::cos(2.0 * pi * k / n);
        somaW += w[static_cast<std::size_t>(k)];
    }

    // Bordas das colunas como np.linspace(0, dur, C+1): start + i·(stop − start)/num_intervalos.
    std::vector<double> edges(static_cast<std::size_t>(C) + 1);
    const double passo = dur / C;
    for (int i = 0; i <= C; ++i)
        edges[static_cast<std::size_t>(i)] = i * passo;
    edges[static_cast<std::size_t>(C)] = dur;

    std::vector<double> soma(static_cast<std::size_t>(R) * C, 0.0);
    std::vector<int> conta(static_cast<std::size_t>(C), 0);
    std::vector<std::complex<double>> buf(static_cast<std::size_t>(n));
    const double df = fs / n;
    const int nBins = n / 2 + 1;

    for (std::size_t j = 0; j < quadros; ++j)
    {
        const double tt = (static_cast<double>(n) / 2.0 + static_cast<double>(j * hop)) / fs;
        int col = -1;
        for (int c = 0; c < C; ++c)
            if (tt >= edges[static_cast<std::size_t>(c)] && tt < edges[static_cast<std::size_t>(c) + 1])
            {
                col = c;
                break;
            }
        if (col < 0)
            continue;
        const std::size_t ini = j * hop;
        for (int k = 0; k < n; ++k)
            buf[static_cast<std::size_t>(k)] = {xs[ini + static_cast<std::size_t>(k)] * w[static_cast<std::size_t>(k)], 0.0};
        fftRadix2(buf);
        for (int r = 0; r < R; ++r)
        {
            const double pos = freqs[static_cast<std::size_t>(r)] / df;
            int k0 = static_cast<int>(std::floor(pos));
            if (k0 < 0)
                k0 = 0;
            if (k0 > nBins - 2)
                k0 = nBins - 2;
            const double fr = pos - k0;
            const double m0 = std::abs(buf[static_cast<std::size_t>(k0)]) / somaW;
            const double m1 = std::abs(buf[static_cast<std::size_t>(k0) + 1]) / somaW;
            soma[static_cast<std::size_t>(r) * C + col] += m0 + fr * (m1 - m0);
        }
        ++conta[static_cast<std::size_t>(col)];
    }
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < C; ++c)
            if (conta[static_cast<std::size_t>(c)] > 0)
                soma[static_cast<std::size_t>(r) * C + c] /= conta[static_cast<std::size_t>(c)];
    return soma;
}

// rho(a, b) de tinta_ref.py: correlação de Pearson das matrizes achatadas (+1e-20 no denominador).
inline double rho(const std::vector<double>& a, const std::vector<double>& b)
{
    if (a.size() != b.size() || a.empty())
        throw std::invalid_argument("rho: tamanhos diferentes");
    double ma = 0.0, mb = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        ma += a[i];
        mb += b[i];
    }
    ma /= static_cast<double>(a.size());
    mb /= static_cast<double>(b.size());
    double ab = 0.0, aa = 0.0, bb = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        const double da = a[i] - ma, db = b[i] - mb;
        ab += da * db;
        aa += da * da;
        bb += db * db;
    }
    return ab / (std::sqrt(aa) * std::sqrt(bb) + 1e-20);
}

} // namespace ciphra::teste
