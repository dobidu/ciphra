#pragma once

#include "Fft.h"

#include <complex>
#include <cstddef>
#include <vector>

namespace ciphra::analise
{

// Imagem lida de um trecho de áudio: |STFT_n| interpolada nas linhas e média por coluna (SPEC §4.7; plano 05-05).
// soma: R × C fileira-maior (fileira 0 = grave, como tinta_ref.legivel), já dividida pela contagem; conta: quadros
// por coluna (0 = a coluna não passou no trecho).
struct Leitura
{
    int R = 0, C = 0;
    std::vector<double> L;
    std::vector<int> conta;
};

// Legibilidade ρ₁ (N1) e Ocultação ρ₂ (N2) numa janela (VOCABULARIO; ADR-028). Porta de reference/analise_ref.py,
// que generaliza tinta_ref.legivel / rho para o relógio da imagem (ADR-026). Fora do audio thread: aloca no
// primeiro uso de cada n e reutiliza depois.
class Legibilidade
{
public:
    // x: len amostras; pos: posição da imagem em colunas por amostra (relógio do 05-03), mesmo len.
    // Equivalências com scipy.signal.stft(x, fs, "hann", nperseg=n, noverlap=n − n/hopFrac, boundary=None):
    //   Hann periódica, escala 1/Σw, padded (zeros no fim até (len − n) ser múltiplo do hop), centro do quadro na
    //   amostra j·hop + n/2. Coluna do quadro = ⌊p + 1e-9⌋ do centro (sem loop: 0 ≤ p < C; loop: ⌊p mod C⌋, p ≥ 0),
    //   como tinta/Colunas.h envelopePosicao; quadro com centro fora do trecho ou fora da imagem é ignorado.
    //   np.interp linear nas freqs das linhas (f_k = k·fs/n).
    // Devolve false (e esvazia a saída) se n não for potência de 2, len < n ou R, C < 1.
    bool ler(const float* x, std::size_t len, double fs, int n, int hopFrac, const double* freqs, int R,
             const double* pos, bool loop, int C, Leitura& saida);

    // Pearson entre L e I (R × C fileira-maior, fileira 0 = grave) só nas colunas com conta > 0
    // (analise_ref.rho_presentes; todas presentes → tinta_ref.rho, com o mesmo +1e-20 no denominador).
    // Sem coluna presente: 0.
    [[nodiscard]] static double rho(const Leitura& l, const double* I);

private:
    int nJanela_ = 0;
    std::vector<double> w_;
    double somaW_ = 0.0;
    std::vector<std::complex<double>> buf_;
    FftTabelada fft_;
    struct Quadro
    {
        std::size_t ini;
        int col;
    };
    std::vector<Quadro> quadros_;
};

} // namespace ciphra::analise
