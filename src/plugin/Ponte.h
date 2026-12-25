#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Fundicao.h"
#include "golpe/PoolVozes.h"
#include "queda/Agendador.h"
#include "tinta/Escrita.h"

#include <array>
#include <atomic>
#include <cstdint>

// Ponte APVTS → núcleo (plano 05-01). Uma vez por bloco, NO AUDIO THREAD (ou em prepareToPlay, com o
// processamento parado): lê os atômicos do APVTS (base 20 C1), monta as estruturas do núcleo e chama os
// setters na única thread que os pode chamar (contratos RT-06, RT-07, RT-13, RT-14, RT-16). Parâmetros F
// viram pedidos à FUNDIÇÃO, e bombear() roda uma vez por bloco (RT-17). Sem alocação, lock ou String.
namespace ciphra::plugin
{

struct Alvos
{
    queda::Agendador* agendador = nullptr;
    golpe::PoolVozes* pool = nullptr;
    tinta::Escrita* escrita = nullptr;
    fundicao::Fundicao* fundicao = nullptr;
};

// Valores que o próprio adaptador usa no bloco (não vão para o núcleo).
struct SaidaPonte
{
    float ganhoSaida = 1.0f; // saida.ganho, linear
    bool midiOut = true;     // saida.midi
    bool bypass = false;     // saida.bypass
    bool golpeLigado = true; // golpe.ligado
    int portador = 0;        // tinta.portador: 0 GOLPE, 1 Sidechain, 2 Ambos (só GOLPE até o 05-02)
    int chaveN1 = 16384;     // tinta.chave_n1 (para o Medidor ler com a CHAVE; plano 05-05)
    bool loop = false;       // tinta.loop (coluna da imagem no Medidor; plano 05-05)
};

// BPM quando o host não informa: 120 (ADR-024, lacuna da SPEC §3.5 fechada).
inline constexpr double BPM_SEM_HOST = 120.0;

class Ponte
{
public:
    // Message thread, no construtor do processor: resolve os ponteiros dos atômicos (sem busca por string
    // no caminho quente).
    void ligar(juce::AudioProcessorValueTreeState& apvts);

    // Força reaplicar tudo no próximo aplicar() (prepareToPlay).
    void reiniciar() noexcept { primeira_ = true; }

    // Audio thread. `bpm` do PositionInfo do bloco, ou BPM_SEM_HOST. `t` dá o relógio externo da tinta (ADR-026).
    void aplicar(const Alvos& a, double bpm, const queda::Transporte& t = {}) noexcept;

    const SaidaPonte& saida() const noexcept { return saida_; }

    // Leitura de qualquer thread.
    std::uint64_t limitacoes() const noexcept { return limitacoes_.load(std::memory_order_relaxed); }
    std::uint64_t recusasNucleo() const noexcept { return recusas_.load(std::memory_order_relaxed); }

    // Teste: duração L (s) do último PedidoMolde enviado.
    double ultimoLs() const noexcept { return ultMolde_.L_s; }

private:
    enum P : int
    {
        QModo, QDuracao, QSync, QRestituicao, QPeso, QDeriva, QMesaAmp, QMesaBeta, QQuant, QGrade, QCurva,
        QFaixaDb, QInverter, QGatilho, QPadrao, QDtMin, QSemente, QZonas,
        GLigado, GAfinacao, GVarCents, GVarInicio, GLpBase, GLpVel, GGanho,
        TModo, TChaveN1, TM, TFLo, TLinhas, TColunas, TBrilho, TVeu, TPincel, TBanda, TInicio, TLoop, TSementeFase,
        TPortador,
        SGanho, SMidi, SBypass,
        N_PARAMS
    };
    static_assert(std::atomic<float>::is_always_lock_free, "base 20 C1");

    std::array<std::atomic<float>*, N_PARAMS> p_{};
    std::array<float, N_PARAMS> v_{};
    std::array<float, N_PARAMS> padrao_{}; // PARAMS; vale quando o parâmetro não existe no layout (CIPHRA-Q)

    bool primeira_ = true;
    fundicao::PedidoMolde ultMolde_{};
    fundicao::PedidoImagem ultImagem_{};
    int ultModoTinta_ = -1;
    double ultC_ = -1.0, ultB_ = -1.0, ultVeu = 1e9, ultPincel = -1.0;
    bool cPendente_ = false, bPendente_ = false;
    double cTinta_ = 2.0;
    SaidaPonte saida_{};
    std::atomic<std::uint64_t> limitacoes_{0};
    std::atomic<std::uint64_t> recusas_{0};
};

} // namespace ciphra::plugin
