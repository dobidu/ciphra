#pragma once

#include "analise/Fft.h"

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

// Revelação da LUPA (SPEC §4.7; plano 05-07): |STFT_N| em dB de um fluxo mono, só na faixa e na duração da vista.
// C++ puro, sem JUCE, para testar sem editor. Roda na message thread (ao vivo) ou na thread de leitura de arquivo;
// nunca no audio thread: preparar() e definirVista() alocam.
//
// Convenções (as mesmas da analise::Legibilidade, que é igual a scipy.signal.stft / tinta_ref, plano 05-05):
//   janela de Hann periódica w[k] = ½ − ½·cos(2πk/N); magnitude |X_k|/Σw; dB = 20·log10(|X_k|/Σw + 1e-12);
//   quadro j cobre as amostras [j·hop, j·hop + N) do fluxo desde o último limpar(); hop = N/4 [recomendação].
namespace ciphra::lupa
{

inline constexpr std::array<int, 4> N_LUPA{1024, 4096, 16384, 32768}; // docs/ui/README: troca seca, 4 valores
inline constexpr double ANEL_S = 64.0;          // ADR-030: histórico ao vivo de 64 s; Enquadrar limitado a ele
inline constexpr double VISTA_PADRAO_S = 8.0;    // duração da vista sem Enquadrar [recomendação]
inline constexpr int HOP_FRAC = 4;               // hop = N/4 [recomendação]
inline constexpr double EPS_MAG = 1e-12;         // piso numérico antes do log (≈ −240 dB)

struct Vista
{
    int n = 1024;
    double fMin = 0.0;     // Hz (cheia: 0)
    double fMax = 24000.0; // Hz (cheia: fs/2)
    double duracaoS = VISTA_PADRAO_S;
};

class Revelacao
{
public:
    // capacidade: amostras guardadas (ao vivo: ANEL_S·fs; arquivo: o arquivo inteiro). Aloca e limpa.
    // comPosicao: guarda a posição da imagem por amostra em float (ao vivo: o relógio pode saltar, ADR-026; 6e-5
    // coluna de erro em 1024 colunas [recomendação]). Sem ela (arquivo), p(i) = p0 + i·dp do primeiro empurrar.
    void preparar(double fs, std::size_t capacidade, bool comPosicao = true);
    // Esvazia o fluxo e a matriz (lacuna no fluxo ao vivo; arquivo novo).
    void limpar() noexcept;
    // Acrescenta n amostras; a posição da imagem da amostra i é p0 + i·dp (relógio do 05-03, ADR-026).
    void empurrar(const float* x, std::size_t n, double p0, double dp);

    // Ao vivo (fixaNoInicio = false): os últimos duracaoS segundos. Arquivo (true): desde a amostra 0.
    // A duração é limitada à capacidade. Recalcula a matriz no próximo atualizar().
    void definirVista(const Vista& v, bool fixaNoInicio);
    const Vista& vista() const noexcept { return vista_; }

    // Calcula os quadros completos que ainda não estão na matriz. Devolve true se a matriz mudou.
    bool atualizar();

    // ---- Matriz da vista: bins() × quadros(); bin b ↔ k = kMin() + b (b = 0, o mais grave); quadro q = 0 o mais
    // antigo. ----
    int bins() const noexcept { return nb_; }
    int quadros() const noexcept;
    int kMin() const noexcept { return kMin_; }
    int hop() const noexcept { return hop_; }
    double fs() const noexcept { return fs_; }
    double db(int bin, int quadro) const noexcept;
    // Amostra absoluta (desde o limpar) do início do quadro q da vista.
    std::int64_t inicioQuadro(int quadro) const noexcept;
    // Mediana temporal (dB) de cada bin, sobre os quadros da vista (Normalizar por fileira, SPEC §4.7).
    void medianas(std::vector<float>& saida) const;

    // ---- Fluxo ----
    std::int64_t total() const noexcept { return total_; }
    std::size_t guardadas() const noexcept;
    // Cópia linear das últimas `len` amostras guardadas (len ≤ guardadas()) e das posições.
    void ultimas(std::size_t len, std::vector<float>& x, std::vector<double>& pos) const;
    // Cópia linear a partir da amostra absoluta `ini` (ini ≥ total − guardadas, ini + len ≤ total).
    void trecho(std::int64_t ini, std::size_t len, std::vector<float>& x, std::vector<double>& pos) const;

private:
    void calcularQuadro(std::int64_t j);
    std::int64_t fimCompleto() const noexcept; // 1 + último quadro completo (0 sem quadro)
    std::int64_t primeiroDisponivel() const noexcept;

    double fs_ = 48000.0;
    std::size_t cap_ = 0;
    std::vector<float> x_;
    std::vector<float> pos_;
    bool comPos_ = true;
    double p0Global_ = 0.0, dpGlobal_ = 0.0;
    std::int64_t total_ = 0;

    Vista vista_{};
    bool fixa_ = false;
    int n_ = 0, hop_ = 0, kMin_ = 0, nb_ = 0, capQ_ = 1;
    std::vector<double> w_;
    double somaW_ = 1.0;
    analise::FftTabelada fft_;
    std::vector<std::complex<double>> buf_;
    std::vector<double> m_;       // capQ_ × nb_, quadro j no slot j % capQ_ (double: AC-1 ≤ 1e-9 dB; ≤ ~6 MB)
    std::int64_t prox_ = 0;       // próximo quadro a calcular
    std::int64_t primeiro_ = 0;   // primeiro quadro calculado depois da última mudança de vista/limpar
};

} // namespace ciphra::lupa
