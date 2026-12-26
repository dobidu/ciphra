#pragma once

#include "comum/FifoSpsc.h"
#include "comum/TriploBuffer.h"
#include "golpe/Amostra.h"
#include "queda/Molde.h"
#include "tinta/Chave.h"
#include "tinta/ImageTable.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

namespace ciphra::fundicao
{

// Pedido de Molde (PARAMS queda.*, legenda F/G). Trivialmente copiável: viaja por FIFO SPSC.
struct PedidoMolde
{
    enum class Modo : std::uint8_t
    {
        Plana,
        Caos
    };
    Modo modo = Modo::Plana; // queda.modo
    double e = 0.8;          // queda.restituicao
    double L_s = 1.0;        // duração usada no truncamento do Plana (SPEC §3.1)
    double dtMin_s = 0.003;  // queda.dt_min
    double deriva = 0.35;    // queda.deriva (Caos)
    double amp = 0.15;       // queda.mesa_amp (Caos)
    double beta = 0.2;       // queda.mesa_beta (Caos)
    int zonas = 4;           // queda.zonas (Caos)
    std::uint64_t semente = 1; // queda.semente (Caos: x0)
};

// Pedido de ImageTable (PARAMS tinta.*). A imagem fonte vem de carregarImagem.
struct PedidoImagem
{
    tinta::Chave chave{};                         // tinta.chave_n1, m, f_lo, linhas (R)
    tinta::Brilho brilho = tinta::Brilho::Linear; // tinta.brilho
    std::uint64_t sementeFase = 7;                // tinta.semente_fase
};

// Contadores (leitura de qualquer thread).
struct Contadores
{
    std::uint64_t pedidos = 0;     // pedidos recebidos pela thread (FIFO + cargas)
    std::uint64_t coalescidos = 0; // pedidos substituídos por um mais novo antes de construir
    std::uint64_t construidos = 0; // publicações
    std::uint64_t recusados = 0;   // construções recusadas (parâmetros ou imagem inválidos): nada publicado
    std::uint64_t descartadosFifo = 0; // FIFO cheia: pendentes substituídos por outro mais novo (base 20 C5)
};

// FUNDIÇÃO (SPEC §2, §5; ADR-010): thread de trabalho que constrói Molde, ImageTable e Amostra fora do
// audio thread e publica por triplo buffer (é o único produtor de cada um). Sem JUCE. Plano 04-05.
//
// Lado audio (noexcept, sem alocação, sem lock): pedirMolde, pedirImagem, bombear → FIFO SPSC com coalescer
// (o mais novo fica pendente se a fila encher; o pendente substituído é contado). Lado UI/estado (não RT; mutex só entre threads não RT): carregarImagem, carregarAmostra.
// A thread acorda a cada `periodoPolling` (sem condition variable: notificar do audio thread não é RT-safe,
// base 20 A2), drena a FIFO, guarda só o último pedido de cada tipo (coalescer, SPEC §5) e constrói quando o
// tipo ficou DEBOUNCE sem pedido novo (PARAMS, legenda F: debounce de 50 ms) ou quando o pedido pendente mais antigo
// esperou ESPERA_MAX (mudança contínua). O audio thread nunca espera:
// lê o último publicado (base 20 A3).
class Fundicao
{
public:
    static constexpr std::chrono::milliseconds DEBOUNCE{50}; // PARAMS, legenda F
    // Espera máxima de um pedido pendente: sob mudança contínua (automação) o debounce puro nunca venceria e a
    // FUNDIÇÃO nunca construiria. [recomendação] 4 × DEBOUNCE (plano 04-05, desvio registrado).
    static constexpr std::chrono::milliseconds ESPERA_MAX{200};
    static constexpr int IMAGEM_MAX = 4096;                  // lado máximo da imagem fonte (W, H)

    Fundicao() = default;
    ~Fundicao() { parar(); }
    Fundicao(const Fundicao&) = delete;
    Fundicao& operator=(const Fundicao&) = delete;

    // Fora do audio thread. Os triplos buffers já preparados (RT-02); a FUNDIÇÃO passa a ser o único escritor
    // deles. Inicia a thread. `moldes` e `imagens` não nulos; `amostras` pode ser nulo (RT-26, plano 06-01: o
    // CIPHRA-Q não tem GOLPE): carregarAmostra ainda copia, mas nada é construído nem publicado.
    // imagensMedidor (opcional, plano 05-05): a mesma ImageTable é publicada também ali, para o Medidor. Cada
    // triplo buffer tem um só leitor (RT-24): `imagens` o audio thread, `imagensMedidor` a thread do Medidor.
    void iniciar(comum::TriploBuffer<queda::Molde>* moldes, comum::TriploBuffer<tinta::ImageTable>* imagens,
                 comum::TriploBuffer<golpe::Amostra>* amostras,
                 comum::TriploBuffer<tinta::ImageTable>* imagensMedidor = nullptr,
                 std::chrono::milliseconds periodoPolling = std::chrono::milliseconds{5});
    // Para a thread (idempotente). Pedidos pendentes são abandonados.
    void parar();
    // Opcional (plano 05-06): o mesmo Molde é publicado também aqui, para a UI desenhar a trajetória (ROLO).
    // Leitor único = a message thread (RT-24). Chamar com a FUNDIÇÃO parada, antes de iniciar.
    void ligarMoldesUi(comum::TriploBuffer<queda::Molde>* moldesUi) noexcept { moldesUi_ = moldesUi; }
    // Opcional (plano 05-07): a mesma ImageTable também aqui, para a LUPA ("nesta lente", ρ do PNG). Leitor único =
    // a message thread (RT-24). Chamar com a FUNDIÇÃO parada, antes de iniciar.
    void ligarImagensUi(comum::TriploBuffer<tinta::ImageTable>* imagensUi) noexcept { imagensUi_ = imagensUi; }

    // ---- audio thread (ou qualquer thread única produtora de pedidos) ----
    // FIFO com política Coalescer (SPEC §5: "coalescer, só o último pedido vale"): se cheia, o pedido fica
    // pendente e substitui o pendente anterior; `bombear()` (uma vez por bloco) tenta empurrá-lo. Nada bloqueia.
    bool pedirMolde(const PedidoMolde& p) noexcept { return fifoMolde_.enviar(p); }
    bool pedirImagem(const PedidoImagem& p) noexcept { return fifoImagem_.enviar(p); }
    void bombear() noexcept
    {
        fifoMolde_.bombear();
        fifoImagem_.bombear();
    }

    // ---- UI / estado (não RT) ----
    // Copia a luminância W × H (row-major, linha 0 = topo, [0, 1]) e agenda ImageTable e, no modo Caos, Molde.
    bool carregarImagem(const float* lum, int W, int H);
    // Copia a amostra mono e agenda a construção dos níveis (golpe::construirNiveis).
    bool carregarAmostra(const float* x, int n, double fs);

    [[nodiscard]] Contadores contadores() const noexcept;

private:
    using Relogio = std::chrono::steady_clock;
    void laco();
    void construirMolde();
    void construirImagem();
    void construirAmostra();
    bool imagemReamostrada(int R); // reamostra a fonte atual para R × C em imgRC_ (C = min(W, C_MAX))

    comum::TriploBuffer<queda::Molde>* moldes_ = nullptr;
    comum::TriploBuffer<tinta::ImageTable>* imagens_ = nullptr;
    comum::TriploBuffer<tinta::ImageTable>* imagensMedidor_ = nullptr;
    comum::TriploBuffer<queda::Molde>* moldesUi_ = nullptr;
    comum::TriploBuffer<tinta::ImageTable>* imagensUi_ = nullptr;
    comum::TriploBuffer<golpe::Amostra>* amostras_ = nullptr;
    std::chrono::milliseconds periodo_{5};

    comum::FifoSpsc<PedidoMolde, 64, comum::Politica::Coalescer> fifoMolde_;
    comum::FifoSpsc<PedidoImagem, 64, comum::Politica::Coalescer> fifoImagem_;

    // Área de preparo (UI → FUNDIÇÃO), protegida por mutex: o audio thread nunca a toca.
    std::mutex mutexPreparo_;
    std::vector<float> imgFonte_;
    int imgW_ = 0, imgH_ = 0;
    std::uint64_t versaoImagem_ = 0;
    std::vector<float> amostraFonte_;
    double amostraFs_ = 48000.0;
    std::uint64_t versaoAmostra_ = 0;

    // Estado da thread de trabalho (só ela toca).
    struct Pendente
    {
        bool ativo = false;
        Relogio::time_point primeiro{}; // primeiro pedido ainda não construído
        Relogio::time_point ultimo{};
    };
    PedidoMolde ultMolde_{};
    PedidoImagem ultImagem_{};
    bool temPedidoImagem_ = false;
    Pendente pendMolde_, pendImagem_, pendAmostra_;
    std::uint64_t versaoImagemVista_ = 0, versaoAmostraVista_ = 0;
    std::vector<float> imgLocal_, imgRC_, tmp_;
    int imgLocalW_ = 0, imgLocalH_ = 0, rcR_ = 0, rcC_ = 0;
    std::vector<float> amostraLocal_;
    double amostraLocalFs_ = 48000.0;

    std::atomic<bool> rodando_{false};
    std::thread thread_;
    std::atomic<std::uint64_t> nPedidos_{0}, nCoalescidos_{0}, nConstruidos_{0}, nRecusados_{0};
};

} // namespace ciphra::fundicao
