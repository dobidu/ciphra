#pragma once

#include "Molde.h"
#include "Transporte.h"
#include "comum/TriploBuffer.h"

#include <array>
#include <atomic>
#include <cstdint>

namespace ciphra::queda
{

// Agendamento do QUEDA no tempo do host (SPEC §3.5). Plano 01-02.
// Detalhes de projeto, equações e tabela equação → linha: src/core/queda/README-Queda.md.

enum class Gatilho : std::uint8_t
{
    Nota,      // rolo começa no note-on (SPEC §3.5 item 5)
    Transporte // rolos nas posições de `padrao` (PARAMS queda.padrao)
};

inline constexpr int ROLOS_MAX = 4; // SPEC §3.5 item 7: ≤ 4 rolos simultâneos

// Nota MIDI dos golpes de gatilho Transporte: 36 (C1, bumbo no General MIDI). ADR-024 (2026-12-01) fechou a lacuna
// da SPEC §3.5; SPEC §3.5 item 9.
inline constexpr std::uint8_t NOTA_TRANSPORTE = 36;

// Valores já convertidos para unidades do núcleo; o adaptador (fase 05) lê o APVTS e preenche.
// Padrões = PARAMS.md (QUEDA).
struct Parametros
{
    bool sync = true;                  // queda.sync
    double duracaoPpq = 4.0;           // queda.duracao com sync: 1 compasso 4/4 = 4 PPQ
    double duracaoMs = 1000.0;         // queda.duracao sem sync (20–4000 ms)
    double quant = 0.0;                // queda.quant q ∈ [0, 1]
    double gradePpq = 0.125;           // queda.grade 1/32 de semibreve = 4/32 PPQ
    bool inverter = false;             // queda.inverter
    Gatilho gatilho = Gatilho::Nota;   // queda.gatilho
    std::uint16_t padrao = 0x0001;     // queda.padrao, bit j = passo j de 16 (passo 1 = bit 0)
    double dtMinMs = 3.0;              // queda.dt_min (1–20 ms)
    double peso = 1.0;                 // queda.peso
    double curva = 1.0;                // queda.curva γ
    double faixaDb = 36.0;             // queda.faixa_db D
};

// Note-on de entrada (velocidade > 0), offset em amostras dentro do bloco.
struct EventoNota
{
    int offset = 0;
    std::uint8_t nota = 60;
    std::uint8_t velocidade = 100;
};

// Golpe agendado neste bloco. O adaptador gera note-on/off (18 B por golpe; FONTES S2).
struct EventoGolpe
{
    std::int32_t offset = 0;     // amostra dentro do bloco, 0 ≤ offset < n
    std::uint8_t nota = 0;       // nota do gatilho (Nota) ou NOTA_TRANSPORTE
    std::uint8_t velocity = 1;   // SPEC §3.5 item 8 (velocidadeMidi)
    std::uint8_t zona = 0;
    std::uint8_t indice = 0;     // posição do golpe na agenda do rolo (0 = primeiro; K_MAX = 256 cabe em 8 bits)
    float v = 0.0f;              // energia normalizada, para a voz interna (fase 03)
    float x = 0.5f;
    std::uint8_t rolo = 0;       // slot do rolo (0..ROLOS_MAX−1): a UI agrupa os golpes por rolo (plano 05-06)
};

// Destino dos eventos; `dados` pode ser nulo (AC-RT2). Capacidade efetiva = min(capacidade, B).
struct SaidaEventos
{
    EventoGolpe* dados = nullptr;
    int capacidade = 0;
    int n = 0;
};

// Lista agendada de um rolo, em unidades do rolo (PPQ com sync, segundos sem sync).
struct Agenda
{
    std::array<double, K_MAX> t{};
    std::array<float, K_MAX> v{};
    std::array<float, K_MAX> x{};
    std::array<std::uint8_t, K_MAX> zona{};
    std::uint16_t n = 0;
};

// Equivalente a queda_ref.agendar (SPEC §3.5 itens 4 e 6): inversão, quantização morfável,
// ordenação estável e fusão a menos de dtMin (fica o de maior v). Todas as grandezas na
// mesma unidade (L, grade, dtMin). grade ≤ 0 desliga a quantização (como `if grade_s:`).
void agendarMolde(const Molde& m, double L, double q, double grade, bool inverter, double dtMin,
                  Agenda& saida) noexcept;

class Agendador
{
public:
    // Fora do audio thread. `orcamentoEventos` = B (R3a): máximo de golpes por bloco.
    // O adaptador deriva B = ⌊bytes reservados / 18⌋ (2048 B → 113; FONTES S2).
    void prepare(double fs, int maxBlock, int orcamentoEventos) noexcept;
    void reset() noexcept;

    // O Molde chega por triplo buffer (SPEC §5). O triplo buffer é preparado fora do
    // audio thread, antes de process (contrato RT-02); aqui só se lê.
    // Chamar só em prepareToPlay, com o processamento parado (RT-06).
    void ligarMoldes(comum::TriploBuffer<Molde>* moldes) noexcept { moldes_ = moldes; }

    // Chamado NO AUDIO THREAD, no início do bloco, pelo adaptador (cópia trivial, lendo os atômicos
    // do APVTS). Chamar de outra thread durante process é data race (RT-06, 01-02-RT-REPORT).
    void setParametros(const Parametros& p) noexcept;

    // Audio thread. n ∈ [0, maxBlock]; notas ordenadas por offset (como MidiBuffer); saida pode ser nula.
    void process(const Transporte& t, const EventoNota* notas, int nNotas, int n,
                 SaidaEventos* saida) noexcept;

    // Leitura de qualquer thread (UI): golpes descartados pelo orçamento (base 20 C5).
    std::uint64_t descartados() const noexcept { return descartados_.load(std::memory_order_relaxed); }
    // Golpes pulados por caírem antes do bloco (reancoragem); nunca disparados em rajada.
    std::uint64_t atrasados() const noexcept { return atrasados_.load(std::memory_order_relaxed); }

    int rolosAtivos() const noexcept;
    std::int64_t amostraAtual() const noexcept { return amostra_; }

private:
    struct Rolo
    {
        bool ativo = false;
        Gatilho origem = Gatilho::Nota;
        std::uint8_t nota = 0;
        bool sync = true;
        std::int64_t inicio = 0;     // amostra do gatilho (critério de roubo)
        std::int64_t amostraBase = 0; // âncora: amostra(i) = amostraBase + round((t_i − posBase)·spu)
        double posBase = 0.0;
        double spu = 1.0;             // amostras por unidade (60·fs/bpm com sync; fs sem sync)
        std::uint16_t idx = 0;
        Agenda ag;
    };

    struct Disparo
    {
        std::int64_t amostra = 0;
        Gatilho origem = Gatilho::Nota;
        std::uint8_t nota = 0;
    };

    static std::int64_t amostraDe(const Rolo& r, int i) noexcept;
    std::int64_t amostraDoPpq(double ppq) const noexcept;
    void disparar(const Disparo& d, std::int64_t pularAntesDe) noexcept;
    void emitir(std::int64_t de, std::int64_t ate, int capacidade, SaidaEventos* saida) noexcept;
    void enumerarTransporte(double p0, int n, bool descontinuidade) noexcept;
    void cancelarTransporte() noexcept;

    static constexpr int DISPAROS_MAX = 64;

    double fs_ = 48000.0;
    int maxBlock_ = 0;
    int orcamento_ = 0;

    comum::TriploBuffer<Molde>* moldes_ = nullptr;
    Parametros par_{};
    std::array<Rolo, ROLOS_MAX> rolos_{};
    std::array<Disparo, DISPAROS_MAX> disparos_{};
    int nDisparos_ = 0;
    int emitidos_ = 0;

    std::int64_t amostra_ = 0; // linha do tempo interna contínua (SPEC §3.5 item 1)

    // Tempo do host (último bloco com transporte válido)
    bool tempoValido_ = false;
    double ppqAnt_ = 0.0;
    double bpmAnt_ = 120.0;
    int nAnt_ = 0;
    bool tisValido_ = false;
    std::int64_t tisAnt_ = 0;
    double bpmConhecido_ = 120.0; // [pendente] BPM sem host: 120 até o primeiro PositionInfo
    double origemGrade_ = 0.0;
    double passoPpq_ = 0.25;

    // Âncora global PPQ → amostra para posições de transporte
    double ppqRef_ = 0.0;
    std::int64_t amostraRef_ = 0;
    double sppq_ = 24000.0;
    double ultimoAlvo_ = -1.0e300;

    static_assert(std::atomic<std::uint64_t>::is_always_lock_free); // base 20 C1
    std::atomic<std::uint64_t> descartados_{0};
    std::atomic<std::uint64_t> atrasados_{0};
};

} // namespace ciphra::queda
