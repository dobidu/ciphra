#include "Niveis.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace ciphra::golpe
{

namespace
{
constexpr int TAPS_MAX = 511;

// I0 de Bessel modificada por série de potências (Kaiser): Σ ((x/2)^k / k!)².
double besselI0(double x) noexcept
{
    double soma = 1.0, termo = 1.0;
    const double q = 0.25 * x * x;
    for (int k = 1; k < 200; ++k)
    {
        termo *= q / (static_cast<double>(k) * k);
        soma += termo;
        if (termo < 1e-17 * soma)
            break;
    }
    return soma;
}

// h[k] = 2·fc·sinc(2·fc·(k − M))·w_Kaiser[k], k = 0..N−1, M = (N−1)/2; fc em ciclos/amostra.
// Normalizado para soma = ganhoDc.
void projetar(double fc, int taps, double ganhoDc, std::array<double, TAPS_MAX>& h) noexcept
{
    const int M = (taps - 1) / 2;
    const double i0b = besselI0(KAISER_BETA);
    double soma = 0.0;
    for (int k = 0; k < taps; ++k)
    {
        const double t = static_cast<double>(k - M);
        const double s = t == 0.0 ? 1.0 : std::sin(2.0 * std::numbers::pi * fc * t) / (2.0 * std::numbers::pi * fc * t);
        const double u = t / M;
        const double w = besselI0(KAISER_BETA * std::sqrt(std::max(0.0, 1.0 - u * u))) / i0b;
        h[static_cast<std::size_t>(k)] = 2.0 * fc * s * w;
        soma += h[static_cast<std::size_t>(k)];
    }
    for (int k = 0; k < taps; ++k)
        h[static_cast<std::size_t>(k)] *= ganhoDc / soma;
}

float amostraOriginal(const float* src, int n, long long i) noexcept
{
    return (i >= 0 && i < n) ? src[i] : 0.0f;
}
} // namespace

int nivelPara(double r, double fs, int nNiveis) noexcept
{
    if (!(r > 1.0) || nNiveis <= 1)
        return 0;
    // Conteúdo do nível L vai até k_L·fs_a (k_0 = ½: a amostra original; k_L = 1,2/2^(L+1): fim da
    // transição do FIR). Na saída isso vira r·fs·k_L; a dobra cai em fs − r·fs·k_L, que precisa
    // ficar ≥ F = min(20 kHz, fs/2) (banda audível, [recomendação] do 03-01-ALIASING §5).
    const double limite = fs - std::min(20000.0, 0.5 * fs);
    for (int L = 0; L < nNiveis; ++L)
    {
        const double k = L == 0 ? 0.5 : 1.2 / static_cast<double>(1 << (L + 1));
        if (r * fs * k <= limite)
            return L;
    }
    return nNiveis - 1;
}

bool construirNiveis(const float* src, int n, double fs, Amostra& saida) noexcept
{
    if (src == nullptr || n < 1 || n > AMOSTRA_MAX || !(fs > 0.0))
        return false;

    std::array<double, TAPS_MAX> h{};
    int inicio = 0;
    for (int L = 0; L < NIVEIS_MAX; ++L)
    {
        const int taps = TAPS_NIVEL[L];
        const int M = (taps - 1) / 2;
        Nivel nv;
        nv.inicio = inicio;
        float* dst = saida.dados.data() + inicio + MARGEM;
        if (L == 0)
        {
            // 2×: u[2i] = x[i], zeros nos ímpares; passa-baixa em fs_a/2 = 0,25 ciclo/amostra na
            // taxa 2·fs_a; ganho DC 2 (metade das amostras de u são zero).
            projetar(0.25, taps, 2.0, h);
            nv.comprimento = 2 * n;
            nv.fs = 2.0 * fs;
            for (int m = 0; m < nv.comprimento; ++m)
            {
                double acc = 0.0;
                // u[m − k + M] ≠ 0 só quando (m − k + M) é par.
                for (int k = (m + M) & 1; k < taps; k += 2)
                {
                    const long long j = static_cast<long long>(m) - k + M;
                    acc += h[static_cast<std::size_t>(k)] * amostraOriginal(src, n, j / 2);
                }
                dst[m] = static_cast<float>(acc);
            }
        }
        else
        {
            // A partir do nível 0 (taxa 2·fs_a): passa-baixa em fs_a/2^(L+1) = 1/2^(L+2) ciclo/amostra,
            // decimação por D = 2^(L−1). Taxa final 2·fs_a/D = 8 × corte: tons até o corte ficam em
            // ≤ 1/8 da taxa do nível, onde as imagens da Hermite ficam ≥ ~40 dB abaixo (03-01-ALIASING §4).
            const int D = 1 << (L - 1);
            const auto& n0 = saida.niveis[0];
            const float* x0 = saida.dados.data() + n0.inicio + MARGEM;
            projetar(1.0 / static_cast<double>(1 << (L + 2)), taps, 1.0, h);
            nv.comprimento = (n0.comprimento + D - 1) / D;
            nv.fs = n0.fs / D;
            for (int m = 0; m < nv.comprimento; ++m)
            {
                double acc = 0.0;
                const long long c = static_cast<long long>(m) * D + M;
                for (int k = 0; k < taps; ++k)
                    acc += h[static_cast<std::size_t>(k)] * amostraOriginal(x0, n0.comprimento, c - k);
                dst[m] = static_cast<float>(acc);
            }
        }
        for (int i = 0; i < MARGEM; ++i)
        {
            dst[-1 - i] = 0.0f;
            dst[nv.comprimento + i] = 0.0f;
        }
        saida.niveis[static_cast<std::size_t>(L)] = nv;
        inicio += nv.comprimento + 2 * MARGEM + 1;
    }
    saida.nNiveis = NIVEIS_MAX;
    saida.comprimento = n;
    saida.fs = fs;
    return true;
}

} // namespace ciphra::golpe
