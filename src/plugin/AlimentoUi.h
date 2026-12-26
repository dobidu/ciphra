#pragma once

#include <juce_core/juce_core.h>

#include "comum/FifoSpsc.h"
#include "comum/TriploBuffer.h"
#include "queda/Agendador.h"
#include "queda/Molde.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>

// O que o editor (plano 05-06) lê do audio thread, comum ao CIPHRA e ao CIPHRA-Q. SPEC §5:
//   golpes do bloco → FIFO SPSC de slots fixos, DescartarMaisNovo e contagem (base 20 C5, C6);
//   Molde → triplo buffer próprio da UI, publicado pela FUNDIÇÃO (leitor único = message thread, RT-24);
//   carga do bloco, rolos ativos, duração do rolo e transporte → atômicos lock-free (base 20 C1).
// Com nenhum editor aberto o audio thread não copia nada nem mede nada (como o Medidor, ADR-028).
namespace ciphra::plugin
{

struct GolpeUi
{
    std::int64_t amostra = 0;   // amostra absoluta (contador do processor desde o prepare)
    float v = 0.0f;             // energia normalizada (EventoGolpe::v)
    std::uint8_t velocity = 1;  // velocity MIDI
    std::uint8_t indice = 0;    // posição na agenda do rolo (EventoGolpe::indice)
    std::uint8_t rolo = 0;      // slot do rolo (EventoGolpe::rolo)
};

// Pedaço do fluxo da LUPA (plano 05-07, SPEC §5 "Blocos para a LUPA"): média dos canais da saída final (depois do
// ganho de saída e da guarda: a LUPA mostra o que se ouve) e o relógio da imagem (05-03, ADR-026).
struct PedacoLupa
{
    static constexpr int N = 256;
    std::array<float, N> x;  // sem inicializador: o produtor escreve as n primeiras (sem zerar 1 KB, cf. RT-27)
    std::int64_t n0 = 0;     // amostra absoluta da 1.ª amostra (detecta lacunas)
    double p0 = 0.0;         // posição da imagem (colunas) na 1.ª amostra
    double dp = 0.0;         // avanço por amostra (c/fs)
    int n = 0;               // amostras válidas
    bool loop = false;       // tinta.loop
};

class AlimentoUi
{
public:
    // ≈ 21 s de golpes a 48 golpes/s; a UI drena a 30 Hz [recomendação].
    static constexpr std::size_t FIFO_N = 1024;
    // LUPA: 512 pedaços de 256 = 2,7 s a 48 kHz; a LUPA drena a 60 Hz (docs/ui/README) [recomendação].
    static constexpr std::size_t FIFO_LUPA_N = 512;

    AlimentoUi() { moldes_.prepare(queda::Molde{}); } // uma vez só: Molde tem tamanho fixo (sem re-prepare)

    // ---- message thread ----
    // Contagem de editores (dois editores abertos mantêm a alimentação até o último fechar).
    void ligar(bool sim) noexcept
    {
        const int antes = editores_.fetch_add(sim ? 1 : -1, std::memory_order_acq_rel);
        ligado_.store(antes + (sim ? 1 : -1) > 0, std::memory_order_release);
    }
    bool receber(GolpeUi& g) noexcept { return fifo_.consumir(g); }
    bool receberLupa(PedacoLupa& p) noexcept { return lupa_.consumir(p); }
    comum::TriploBuffer<queda::Molde>& moldes() noexcept { return moldes_; }

    // ---- qualquer thread ----
    bool ligado() const noexcept { return ligado_.load(std::memory_order_acquire); }
    std::uint64_t descartados() const noexcept { return fifo_.descartes(); }
    std::uint64_t descartadosLupa() const noexcept { return lupa_.descartes(); }
    float carga() const noexcept { return carga_.load(std::memory_order_relaxed); } // proporção 0..1 (EMA)
    int rolosAtivos() const noexcept { return rolosAtivos_.load(std::memory_order_relaxed); }
    double duracaoRoloAmostras() const noexcept { return amostrasRolo_.load(std::memory_order_relaxed); }
    // 0 = sem informação do host; 1 = tocando; 2 = parado.
    int transporte() const noexcept { return transporte_.load(std::memory_order_relaxed); }
    double fs() const noexcept { return fs_.load(std::memory_order_relaxed); }

    // ---- prepareToPlay (processamento parado) ----
    void prepare(double fs) noexcept
    {
        fs_.store(fs, std::memory_order_relaxed);
        carga_.store(0.0f, std::memory_order_relaxed);
    }

    // ---- audio thread (noexcept, sem alocação, sem lock) ----
    // Início do bloco: devolve o relógio (ticks) só se houver editor; senão 0.
    std::int64_t inicioBloco() const noexcept
    {
        return ligado() ? juce::Time::getHighResolutionTicks() : 0;
    }

    void golpes(const queda::EventoGolpe* e, int n, std::int64_t base) noexcept
    {
        if (!ligado())
            return;
        for (int i = 0; i < n; ++i)
        {
            const auto& g = e[i];
            fifo_.enviar(GolpeUi{base + g.offset, g.v, g.velocity, g.indice, g.rolo}); // cheia: descarta e conta
        }
    }

    // Saída final do bloco para a LUPA, em pedaços de 256 (cheia: descarta o novo e conta, base 20 C5). `base` =
    // amostra absoluta da 1.ª amostra do bloco. Sem editor: retorna sem copiar.
    void lupa(const float* x, int n, double p0, double dp, bool loop, std::int64_t base) noexcept
    {
        if (!ligado() || x == nullptr)
            return;
        for (int ini = 0; ini < n; ini += PedacoLupa::N)
        {
            PedacoLupa p;
            p.n = std::min(PedacoLupa::N, n - ini);
            std::copy_n(x + ini, p.n, p.x.data());
            p.n0 = base + ini;
            p.p0 = p0 + static_cast<double>(ini) * dp;
            p.dp = dp;
            p.loop = loop;
            lupa_.enviar(p);
        }
    }

    // Fim do bloco. `t0` = valor de inicioBloco(); n amostras; Ls = duração do rolo em segundos (Ponte).
    void fimBloco(std::int64_t t0, int n, int rolosAtivos, double Ls, bool hostDisponivel, bool tocando) noexcept
    {
        if (t0 == 0 || !ligado())
            return;
        const double fs = fs_.load(std::memory_order_relaxed);
        const double dt = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0);
        const double orcamento = n > 0 && fs > 0.0 ? n / fs : 0.0;
        if (orcamento > 0.0)
        {
            // EMA por bloco, α = 0,05 (~20 blocos) [recomendação]. Um só escritor: load + store basta.
            const float atual = static_cast<float>(dt / orcamento);
            const float antes = carga_.load(std::memory_order_relaxed);
            carga_.store(antes + 0.05f * (atual - antes), std::memory_order_relaxed);
        }
        rolosAtivos_.store(rolosAtivos, std::memory_order_relaxed);
        amostrasRolo_.store(Ls * fs, std::memory_order_relaxed);
        transporte_.store(hostDisponivel ? (tocando ? 1 : 2) : 0, std::memory_order_relaxed);
    }

private:
    static_assert(std::atomic<float>::is_always_lock_free);
    static_assert(std::atomic<double>::is_always_lock_free);
    static_assert(std::atomic<int>::is_always_lock_free);
    static_assert(std::is_trivially_copyable_v<GolpeUi>);
    static_assert(std::is_trivially_copyable_v<PedacoLupa>);

    comum::FifoSpsc<GolpeUi, FIFO_N, comum::Politica::DescartarMaisNovo> fifo_;
    comum::TriploBuffer<queda::Molde> moldes_;
    comum::FifoSpsc<PedacoLupa, FIFO_LUPA_N, comum::Politica::DescartarMaisNovo> lupa_;
    // Escritos pelo audio thread: linha de cache própria, longe do contador de editores (RT-29, 05-05).
    alignas(64) std::atomic<float> carga_{0.0f};
    std::atomic<int> rolosAtivos_{0};
    std::atomic<double> amostrasRolo_{0.0};
    std::atomic<int> transporte_{0};
    alignas(64) std::atomic<int> editores_{0};
    std::atomic<bool> ligado_{false};
    std::atomic<double> fs_{48000.0};
};

} // namespace ciphra::plugin
