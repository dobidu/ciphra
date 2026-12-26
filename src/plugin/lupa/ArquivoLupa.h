#pragma once

#include "Lente.h"
#include "Revelacao.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

// LUPA sobre arquivo (AC-L2, ADR-030; plano 05-07): WAV ou FLAC (16/24 bits inteiro ou float32) a 48 kHz, mono ou
// média dos canais. Leitura, STFT e ρ numa thread de trabalho; a message thread busca o resultado no timer da LUPA.
// fs ≠ 48 kHz é recusado (ADR-030: a CHAVE vale a 48 kHz, sem reamostrador). Só os primeiros ARQUIVO_MAX_S segundos
// entram (a vista e a leitura; mesmo limite do anel ao vivo, ADR-030) [recomendação].
namespace ciphra::lupa
{

inline constexpr double ARQUIVO_MAX_S = ANEL_S;
inline constexpr double FS_ARQUIVO = 48000.0; // ADR-030
// Mensagem da ADR-030 (UTF-8).
inline const char* const MSG_FS_48K = "A CHAVE vale a 48 kHz: reamostre o arquivo";

struct Arquivo
{
    bool ok = false;
    juce::String motivo; // por que não abriu (vazio se ok)
    juce::String nome, formato;
    double fs = 0.0;
    int canais = 0;
    int bits = 0;
    bool flutuante = false;
    std::int64_t amostrasNoArquivo = 0;
    bool cortado = false;   // mais longo que ARQUIVO_MAX_S: só o começo entrou
    std::vector<float> x;   // mono (média dos canais), até ARQUIVO_MAX_S·fs amostras
};

// Lê o arquivo (qualquer thread que não a de áudio). `cancelar` é consultado entre blocos de leitura.
Arquivo lerArquivo(const juce::File& f, const std::function<bool()>& cancelar = {});
// O mesmo, de um fluxo já aberto (testes: arquivo truncado ou lixo); `nome` só para as mensagens.
Arquivo lerArquivo(std::unique_ptr<juce::InputStream> in, const juce::String& nome,
                   const std::function<bool()>& cancelar = {});

// Leitura nas linhas de um arquivo desde a amostra 0, com o relógio p(n) = n·c/fs (como o AC-T5 e tinta_ref.legivel):
// analise::Legibilidade com hop n/hopFrac. freqs: R frequências (fileira 0 = grave). Devolve false se não deu para
// ler (n inválido, trecho curto).
bool lerLinhas(const float* x, std::size_t len, double fs, int n, int hopFrac, const double* freqs, int R, int C,
               double c, bool loop, analise::Leitura& saida, analise::Legibilidade& leg);

class LeitorArquivo : private juce::Thread
{
public:
    struct Pedido
    {
        juce::File arquivo;                     // lido se `dados` for nulo
        std::shared_ptr<const Arquivo> dados;   // já lido (troca de N/vista em modo arquivo)
        Vista vista;                            // fMin/fMax/n da LUPA; a duração vira a do arquivo
        double c = 2.0;                         // tinta.colunas_por_s
        bool loop = false;                      // tinta.loop
        int n1 = 16384;                         // ρ₁ com a CHAVE
        std::shared_ptr<const tinta::ImageTable> tabela; // I e freqs (nulo: sem ρ)
    };
    struct Resultado
    {
        std::uint64_t id = 0;
        std::shared_ptr<const Arquivo> dados;
        std::unique_ptr<Revelacao> rev; // nulo se o arquivo não abriu
        Rho lente, rho1, rho2;          // lente: N da vista, hop N/8 (como ao vivo); ρ₁: N1, hop N1/8; ρ₂: 1024, hop 256
    };

    LeitorArquivo();
    ~LeitorArquivo() override;

    // Substitui o pedido pendente (o último vence) e acorda a thread. Devolve o id do pedido.
    std::uint64_t pedir(Pedido p);
    // Resultado pronto (nulo se não há): message thread.
    std::unique_ptr<Resultado> tomar();
    bool ocupado() const noexcept { return ocupado_.load(std::memory_order_acquire); }

    // O trabalho inteiro, síncrono (a thread chama; testes também).
    static Resultado processar(const Pedido& p, const std::function<bool()>& cancelar = {});

private:
    void run() override;

    juce::CriticalSection cs_; // só message thread ↔ thread de leitura; nunca no audio thread
    std::optional<Pedido> pendente_;
    std::unique_ptr<Resultado> pronto_;
    std::uint64_t proximoId_ = 0;
    std::atomic<bool> ocupado_{false};
};

} // namespace ciphra::lupa
