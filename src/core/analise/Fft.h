#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <utility>
#include <vector>

namespace ciphra::analise
{

// FFT complexa radix-2 iterativa (Cooley–Tukey com bit-reversal), in-place. Plano 05-05: promovida de
// tests/espectro_teste.h (plano 02-02) para o núcleo; os testes passam a usar esta. Própria porque a licença
// do pocketfft é pendência da fase 07 (STATE). Fora do audio thread (LUPA, Medidor): o cos/sin por k custa n
// chamadas trigonométricas por FFT, aceitável aqui [medido no README-Analise].

[[nodiscard]] constexpr bool potenciaDe2(std::size_t n) noexcept
{
    return n != 0 && (n & (n - 1)) == 0;
}

// n potência de 2; com outro n não faz nada e devolve false.
inline bool fftRadix2(std::complex<double>* a, std::size_t n) noexcept
{
    if (!potenciaDe2(n))
        return false;
    for (std::size_t i = 1, j = 0; i < n; ++i)
    {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[i], a[j]);
    }
    for (std::size_t len = 2; len <= n; len <<= 1)
    {
        // Twiddles por cos/sin direto de cada k (sem recorrência) para não acumular erro.
        const std::size_t meio = len / 2;
        for (std::size_t k = 0; k < meio; ++k)
        {
            const double ang = -2.0 * std::numbers::pi * static_cast<double>(k) / static_cast<double>(len);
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
    return true;
}

// FFT radix-2 com twiddles tabelados para um n fixo (plano 05-05): a mesma estrutura de fftRadix2, mas os cos/sin
// saem de uma tabela W[j] = e^(−2πi·j/n) calculada uma vez (o w do estágio len, índice k, é W[k·n/len]). No Medidor
// os n cos/sin por FFT dominavam o custo de ρ₁ [medido no README-Analise]. Difere de fftRadix2 só no arredondamento
// dos twiddles (~1e-16). Fora do audio thread: preparar() aloca.
class FftTabelada
{
public:
    void preparar(std::size_t n)
    {
        if (n == n_ || !potenciaDe2(n))
            return;
        n_ = n;
        w_.resize(n / 2);
        for (std::size_t j = 0; j < n / 2; ++j)
        {
            const double ang = -2.0 * std::numbers::pi * static_cast<double>(j) / static_cast<double>(n);
            w_[j] = {std::cos(ang), std::sin(ang)};
        }
    }
    [[nodiscard]] std::size_t tamanho() const noexcept { return n_; }

    // a com tamanho() pontos, in-place.
    void transformar(std::complex<double>* a) const noexcept
    {
        const std::size_t n = n_;
        for (std::size_t i = 1, j = 0; i < n; ++i)
        {
            std::size_t bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(a[i], a[j]);
        }
        for (std::size_t len = 2; len <= n; len <<= 1)
        {
            const std::size_t meio = len / 2, passo = n / len;
            for (std::size_t k = 0; k < meio; ++k)
            {
                const double wr = w_[k * passo].real(), wi = w_[k * passo].imag();
                for (std::size_t i = k; i < n; i += len)
                {
                    // Produto complexo à mão: sem o caminho de NaN/Inf do operator* (Annex G), mesmo valor p/ finitos.
                    const double ar = a[i + meio].real(), ai = a[i + meio].imag();
                    const std::complex<double> v(ar * wr - ai * wi, ar * wi + ai * wr);
                    const std::complex<double> u = a[i];
                    a[i] = u + v;
                    a[i + meio] = u - v;
                }
            }
        }
    }

private:
    std::size_t n_ = 0;
    std::vector<std::complex<double>> w_;
};

} // namespace ciphra::analise
