#pragma once

#include "analise/Legibilidade.h"
#include "analise/Margem.h"
#include "comum/FifoSpsc.h"
#include "comum/TriploBuffer.h"
#include "tinta/ImageTable.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

namespace ciphra::medidor
{

// Pedaço de blocos de áudio que o audio thread entrega ao Medidor (FIFO SPSC; base 20 C5/C6). Trivialmente
// copiável e de tamanho fixo: um bloco do host vira ⌈n/PEDACO⌉ pedaços.
inline constexpr int PEDACO = 256;
struct Pedaco
{
    // Sem `{}` (RT-27, plano 06-01): o produtor escreve só as p.n amostras válidas, e o consumidor só lê essas;
    // zerar 2 KB por pedaço no audio thread era custo sem uso. A cópia para o anel da FifoSpsc segue sendo do
    // pedaço inteiro (cópia trivial, src/core/comum/FifoSpsc.h; mudar isso tocaria o núcleo).
    std::array<float, PEDACO> portador; // média dos canais do portador, antes da TINTA (referência da Margem)
    std::array<float, PEDACO> saida;    // média dos canais da saída da TINTA
    std::int64_t n0 = 0;                  // índice da 1.ª amostra no fluxo do produtor (detecta lacunas)
    double p0 = 0.0;                      // posição da imagem (colunas) na 1.ª amostra (relógio do 05-03)
    double dp = 0.0;                      // avanço por amostra (c/fs)
    int n = 0;                            // amostras válidas
    int n1 = 16384;                       // tinta.chave_n1 (amostras @ fs_ref)
    bool loop = false;                    // tinta.loop
};

// Números publicados (ADR-028). Lidos por qualquer thread com numeros().
struct Numeros
{
    bool valido = false;       // há uma janela de 8 s calculada desde que ligou
    bool rhoValido = false;    // havia imagem e coluna presente na janela
    bool margemValida = false; // fs = 48 kHz e quadros dentro da borda dos dados (Kabal §2.1, §5.1)
    double rho1 = 0.0;         // Legibilidade (N1 da CHAVE)
    double rho2 = 0.0;         // Ocultação (N2 = 1024)
    double margemP5Db = 0.0;   // Margem do pior 5 % dos quadros, pior variante (dB; positivo = abaixo do limiar)
    double fracaoPerturbada = 0.0; // NMR > 1,5 dB (Kabal eq. 118), pior variante
    std::int64_t fimJanela = 0;    // índice (fluxo do produtor) da amostra seguinte à janela
    std::uint64_t calculo = 0;     // número de cálculos feitos até esta publicação
};

// Medidor ao vivo (ADR-028, AC-L3; plano 05-05). Thread própria, como a FUNDIÇÃO; sem JUCE.
//
// Lado áudio (noexcept, sem alocação, sem lock): empurrar() copia o bloco em pedaços para a FIFO SPSC; FIFO cheia
// → descarta e conta (base 20 C5). Desligado, empurrar() só conta as amostras (custo de um load atômico).
// Thread: acorda a cada `periodo` (sem condition variable: notificar do audio thread não é RT-safe, base 20 A2),
// drena a FIFO para o anel de JANELA_S; com o Medidor ligado e o anel cheio, a cada PERIODO_S de áudio calcula
// ρ₁, ρ₂ e a Margem (analise::) sobre a janela e publica por seqlock em atômicos. Lacuna no fluxo (descarte,
// ligar depois de desligado) reinicia a janela.
// A ImageTable vem do triplo buffer que a FUNDIÇÃO publica para o Medidor (leitor único: esta thread, RT-24).
class Medidor
{
public:
    static constexpr double JANELA_S = 8.0;  // ADR-028
    static constexpr double PERIODO_S = 0.5; // ADR-028
    static constexpr std::size_t FIFO_N = 1024; // 1024 × 256 amostras = 5,5 s a 48 kHz: cobre um cálculo (~0,2 s)
    static constexpr int N2 = 1024;          // Ocultação: janela comum (AC-T4)

    Medidor() = default;
    ~Medidor() { parar(); }
    Medidor(const Medidor&) = delete;
    Medidor& operator=(const Medidor&) = delete;

    // Não RT, com a thread parada (para se estiver rodando). Aloca FIFO, anel e áreas de cálculo.
    void prepare(double fs, int maxBlock);
    // Não RT. imagens: triplo buffer já preparado (RT-02), lido só por esta thread. Inicia a thread.
    void iniciar(comum::TriploBuffer<tinta::ImageTable>* imagens,
                 std::chrono::milliseconds periodo = std::chrono::milliseconds{5});
    void parar(); // idempotente

    // Qualquer thread. Desligado: nada é calculado e o audio thread não copia nada.
    void ligar(bool sim) noexcept { ligado_.store(sim, std::memory_order_release); }
    [[nodiscard]] bool ligado() const noexcept { return ligado_.load(std::memory_order_acquire); }

    // ---- audio thread (produtor único) ----
    // portador e saida: n amostras mono (n ≤ maxBlock). p0: posição da imagem na 1.ª amostra; dp: c/fs.
    void empurrar(const float* portador, const float* saida, int n, double p0, double dp, bool loop, int n1) noexcept;

    // ---- leitura (qualquer thread não RT) ----
    // numeros() repete a leitura se o seqlock estiver em escrita: nunca chamar do audio thread (RT-28).
    [[nodiscard]] Numeros numeros() const noexcept;
    [[nodiscard]] std::uint64_t calculos() const noexcept { return calculos_.load(std::memory_order_acquire); }
    [[nodiscard]] std::uint64_t descartados() const noexcept { return fifo_ ? fifo_->descartes() : 0; }
    [[nodiscard]] std::size_t pendentes() const noexcept { return fifo_ ? fifo_->tamanhoAproximado() : 0; }
    [[nodiscard]] double ultimoCustoMs() const noexcept { return custoMs_.load(std::memory_order_relaxed); }
    [[nodiscard]] double fs() const noexcept { return fs_; }
    [[nodiscard]] std::int64_t amostrasProduzidas() const noexcept { return nProd_.load(std::memory_order_acquire); }

    // Fora de thread de áudio, com a thread parada ou de dentro dela: cálculo de uma janela (o mesmo do laço).
    // Exposto para os testes compararem com o offline.
    static void calcularJanela(const float* portador, const float* saida, const double* pos, std::size_t len, double fs,
                               int n1, bool loop, const tinta::ImageTable* t, analise::Legibilidade& leg,
                               analise::Margem* margem, Numeros& out);

private:
    using Fifo = comum::FifoSpsc<Pedaco, FIFO_N, comum::Politica::DescartarMaisNovo>;
    void laco();
    void drenar();
    void calcular();
    void publicar(const Numeros& n) noexcept;

    double fs_ = 48000.0;
    std::unique_ptr<Fifo> fifo_;
    comum::TriploBuffer<tinta::ImageTable>* imagens_ = nullptr;
    std::chrono::milliseconds periodo_{5};

    // Produtor (audio thread). Linha de cache própria: a thread do Medidor escreve nos membros vizinhos (RT-29).
    alignas(64) std::atomic<std::int64_t> nProd_{0}; // escrito só pelo produtor; lido para diagnóstico

    // Thread do Medidor.
    std::size_t janela_ = 0;                // amostras
    std::size_t passo_ = 0;                 // amostras entre cálculos
    std::vector<float> anelP_, anelS_;      // anel de janela_ amostras
    std::vector<double> anelPos_;
    std::size_t escrita_ = 0, cheio_ = 0, desdeCalculo_ = 0;
    std::int64_t esperado_ = -1;            // n0 do próximo pedaço; −1 = janela vazia
    int n1_ = 16384;
    bool loop_ = false;
    bool estavaLigado_ = false;
    std::vector<float> linP_, linS_;        // janela linearizada
    std::vector<double> linPos_;
    analise::Legibilidade leg_;
    std::unique_ptr<analise::Margem> margem_;

    alignas(64) std::atomic<bool> ligado_{false}; // lido pelo audio thread a cada bloco
    std::atomic<bool> rodando_{false};
    std::thread thread_;
    std::atomic<std::uint64_t> calculos_{0};
    std::atomic<double> custoMs_{0.0};

    // Publicação por seqlock: escritor único (esta thread), leitores quaisquer (não RT; repetem se rasgou).
    alignas(64) std::atomic<std::uint32_t> seq_{0};
    std::atomic<bool> pValido_{false}, pRhoValido_{false}, pMargemValida_{false};
    std::atomic<double> pRho1_{0.0}, pRho2_{0.0}, pP5_{0.0}, pFracao_{0.0};
    std::atomic<std::int64_t> pFim_{0};
    std::atomic<std::uint64_t> pCalculo_{0};
    static_assert(std::atomic<double>::is_always_lock_free, "base 20 C1");
    static_assert(std::atomic<std::int64_t>::is_always_lock_free, "base 20 C1");
};

} // namespace ciphra::medidor
