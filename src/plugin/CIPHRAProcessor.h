#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "AlimentoUi.h"
#include "FonteEditor.h"
#include "Fundicao.h"
#include "Medidor.h"
#include "Ponte.h"
#include "SaidaMidi.h"
#include "comum/TriploBuffer.h"
#include "golpe/Amostra.h"
#include "golpe/PoolVozes.h"
#include "queda/Agendador.h"
#include "queda/Molde.h"
#include "tinta/Escrita.h"
#include "tinta/ImageTable.h"

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

// Adaptador fino (CLAUDE.md, "JUCE só em src/plugin/"). Plano 05-01: cadeia QUEDA → GOLPE → TINTA com a
// FUNDIÇÃO, APVTS de PARAMS e estado versionado. Detalhes em src/plugin/README-Plugin.md.
// Assinaturas conferidas em JUCE 9.0.5,
// modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h (FONTES F12).
class CIPHRAProcessor final : public juce::AudioProcessor, public ciphra::plugin::FonteEditor
{
public:
    CIPHRAProcessor();
    ~CIPHRAProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override; // editor próprio E1 (plano 05-06, src/plugin/ui/)
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Presets de fábrica (R14, AC-F3; ADR-031 (3)): programas do AudioProcessor (Presets.h). Message thread.
    int getNumPrograms() override;
    int getCurrentProgram() override { return preset_.load(std::memory_order_relaxed); }
    void setCurrentProgram(int indice) override;
    const juce::String getProgramName(int indice) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destino) override;
    void setStateInformation(const void* dados, int tamanho) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    // ---- Message thread / estado (não RT) ----
    // Imagem de luminância W × H (row-major, linha 0 = topo, [0, 1]) e amostra mono do usuário.
    bool carregarImagem(const float* lum, int W, int H);
    bool carregarAmostra(const float* x, int n, double fs);
    juce::AudioProcessorValueTreeState& parametros() noexcept { return apvts_; }

    // ---- Medidor ao vivo (ADR-028, AC-L3; plano 05-05) ----
    // Liga com o editor (createEditor) e desliga quando ele é destruído; também por API (testes, 05-06).
    // Qualquer thread. Contagem: dois editores abertos mantêm o Medidor ligado até o último fechar.
    void ligarMedidor(bool sim) noexcept override;
    const ciphra::medidor::Medidor& medidor() const noexcept { return *medidor_; }
    // Só testes (parar a thread para encher a FIFO de propósito).
    ciphra::medidor::Medidor& medidorParaTeste() noexcept { return *medidor_; }
    ciphra::medidor::Numeros numerosMedidor() const noexcept override { return medidor_->numeros(); }

    // ---- Editor (FonteEditor, plano 05-06): message thread ----
    juce::AudioProcessorValueTreeState& apvts() noexcept override { return apvts_; }
    ciphra::plugin::AlimentoUi& alimento() noexcept override { return alimentoUi_; }
    ciphra::plugin::estadoui::Tema tema() const noexcept override { return tema_.load(std::memory_order_relaxed); }
    void definirTema(ciphra::plugin::estadoui::Tema t) noexcept override { tema_.store(t, std::memory_order_relaxed); }
    ciphra::plugin::estadoui::VistaLupa vistaLupa() const noexcept override
    {
        ciphra::plugin::estadoui::VistaLupa v;
        v.n = lupaN_.load(std::memory_order_relaxed);
        const int fl = lupaFlags_.load(std::memory_order_relaxed);
        v.enquadrar = (fl & 1) != 0;
        v.normalizar = (fl & 2) != 0;
        v.contrasteDb = lupaContraste_.load(std::memory_order_relaxed);
        return v;
    }
    void definirVistaLupa(const ciphra::plugin::estadoui::VistaLupa& v) noexcept override
    {
        lupaN_.store(v.n, std::memory_order_relaxed);
        lupaFlags_.store((v.enquadrar ? 1 : 0) | (v.normalizar ? 2 : 0), std::memory_order_relaxed);
        lupaContraste_.store(v.contrasteDb, std::memory_order_relaxed);
    }
    ciphra::comum::TriploBuffer<ciphra::tinta::ImageTable>* imagensUi() noexcept override { return imagensUi_.get(); }
    juce::Point<int> tamanhoImagem() const override;
    std::vector<float> perfilImagem(int colunas) const override;
    juce::Image miniaturaImagem(int lado) const override;
    bool imagemDoUsuario() const override;
    double taxaAmostragem() const noexcept override { return alimentoUi_.fs(); }
    bool temMedidor() const noexcept override { return true; }
    std::int64_t amostrasMedidor() const noexcept override { return medidor_->amostrasProduzidas(); }
    bool temAmostra() const noexcept override { return true; }
    double duracaoAmostra() const override;
    double fsAmostra() const override;
    // Cargas (plano 05-08, ADR-031).
    bool aceitaCargas() const noexcept override { return true; }
    bool carregarImagemUsuario(const std::vector<float>& lum, int C, int R, const juce::String& nome) override;
    bool carregarAmostraUsuario(const std::vector<float>& x, double fs, const juce::String& nome) override;
    juce::String nomeImagem() const override;
    juce::String nomeAmostra() const override;
    bool amostraDoUsuario() const override;
    std::uint64_t versaoAmostra() const noexcept override { return versaoAmostra_.load(std::memory_order_acquire); }
    std::vector<float> amostraAtual(double& fs) const override;
    int numPresets() const override;
    juce::String nomePreset(int i) const override;
    int presetAtual() const noexcept override { return preset_.load(std::memory_order_relaxed); }
    void escolherPreset(int i) override { setCurrentProgram(i); }

    // ---- Diagnóstico (qualquer thread) ----
    ciphra::fundicao::Contadores contadoresFundicao() const noexcept;
    std::uint64_t notasDescartadas() const noexcept { return notasDescartadas_.load(std::memory_order_relaxed); }
    std::uint64_t midiDescartados() const noexcept { return saidaMidi_.descartados(); }
    int noteOffsPendentes() const noexcept { return saidaMidi_.pendentes(); }
    // Blocos com tinta.portador = Sidechain/Ambos e o sidechain desligado ou ausente (ADR-024).
    std::uint64_t portadorAusente() const noexcept { return portadorAusente_.load(std::memory_order_relaxed); }

    // tinta.portador (PARAMS, ordem da escolha).
    static constexpr int PORTADOR_GOLPE = 0, PORTADOR_SIDECHAIN = 1, PORTADOR_AMBOS = 2;

    // Guarda de segurança (ADR-025): |y| > 8 (+18 dBFS) ou não finito → bloco em silêncio, TINTA reiniciada.
    static constexpr float LIMIAR_GUARDA = 8.0f;
    std::uint64_t guardaAtivada() const noexcept { return guardaAtivada_.load(std::memory_order_relaxed); }
    // Benchmark (plano 06-02, AC-P1): carga atingida. Lê estado do audio thread sem sincronização: chamar só
    // entre blocos, na mesma thread que chama processBlock (como o CIPHRA_bench faz). Fora do caminho quente.
    int rolosAtivosEntreBlocos() const noexcept { return agendador_ ? agendador_->rolosAtivos() : 0; }
    int vozesAtivasEntreBlocos() const noexcept { return pool_ ? pool_->ativas() : 0; }
    const ciphra::plugin::Ponte& ponte() const noexcept { return ponte_; }
    // Message thread: motivo do último setStateInformation recusado (vazio se aplicou).
    const juce::String& ultimoErroEstado() const noexcept { return ultimoErroEstado_; }

    // Capacidade de note-ons de entrada por bloco (RT-05: excesso descartado e contado).
    static constexpr int NOTAS_MAX = 128;
    // Orçamento B de golpes por bloco do Agendador (R3a: ⌊2048/18⌋; FONTES S2).
    static constexpr int ORCAMENTO_GOLPES = 2048 / 18;
    // Bytes de um golpe no MidiBuffer: note-on + note-off, 2 × (4 + 2 + 3) (README-Queda, R3a).
    static constexpr int BYTES_POR_GOLPE = ciphra::plugin::SaidaMidi::BYTES_POR_GOLPE;
    static constexpr int BYTES_POR_MENSAGEM = ciphra::plugin::SaidaMidi::BYTES_POR_MENSAGEM;
    // Bytes que os wrappers reservam no MidiBuffer (FONTES S2; juce_audio_plugin_client_VST3.cpp:3844,
    // AU_1.mm:276, AUv3.mm:563, AAX.cpp:1938, conferido em 2026-12-01).
    static constexpr int BYTES_MIDI_RESERVADOS = ciphra::plugin::SaidaMidi::BYTES_RESERVADOS;

private:
    struct FonteImagem
    {
        std::vector<float> lum;
        int W = 0, H = 0;
        bool usuario = false;
        juce::String nome; // nome do arquivo (CPUI v3); vazio no padrão
    };
    struct FonteAmostra
    {
        std::vector<float> x;
        double fs = 48000.0;
        bool usuario = false;
        juce::String nome;
    };

    static FonteImagem imagemPadrao();
    static FonteAmostra amostraPadrao();
    void carregarPadroes();
    void enviarFontesParaFundicao(); // não RT; com mutexFontes_ tomado pelo chamador
    ciphra::plugin::Alvos alvos() noexcept;
    void preencherTransporte(ciphra::queda::Transporte& t, double& bpm) noexcept;

    juce::AudioProcessorValueTreeState apvts_;
    ciphra::plugin::Ponte ponte_;

    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::queda::Molde>> moldes_;
    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::tinta::ImageTable>> imagens_;
    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::golpe::Amostra>> amostras_;
    std::unique_ptr<ciphra::queda::Agendador> agendador_;
    std::unique_ptr<ciphra::golpe::PoolVozes> pool_;
    std::unique_ptr<ciphra::tinta::Escrita> escrita_;
    std::unique_ptr<ciphra::fundicao::Fundicao> fundicao_;
    // ImageTable para o Medidor (a FUNDIÇÃO publica nos dois; leitor único por buffer, RT-24) e o Medidor.
    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::tinta::ImageTable>> imagensMedidor_;
    std::unique_ptr<ciphra::medidor::Medidor> medidor_;
    // ImageTable para a LUPA (plano 05-07): preparado uma vez no construtor (tamanho fixo), leitor = message thread.
    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::tinta::ImageTable>> imagensUi_;
    std::atomic<int> leitoresMedidor_{0};
    // Editor (plano 05-06): golpes, Molde da UI, carga e transporte; tema (estado de UI, ADR-022).
    ciphra::plugin::AlimentoUi alimentoUi_;
    std::int64_t amostrasTotal_ = 0; // audio thread: amostras desde o prepare (instante absoluto dos golpes)
    std::atomic<ciphra::plugin::estadoui::Tema> tema_{ciphra::plugin::estadoui::Tema::Fosforo};
    // Vista da LUPA (CPUI v2): escrita pela message thread, lida por getStateInformation (qualquer thread). Campos
    // independentes: uma leitura no meio de uma troca mistura dois estados válidos, sem efeito no áudio.
    std::atomic<int> lupaN_{1024}, lupaFlags_{0};
    std::atomic<float> lupaContraste_{-60.0f};
    static_assert(std::atomic<int>::is_always_lock_free && std::atomic<float>::is_always_lock_free &&
                      std::atomic<std::uint64_t>::is_always_lock_free,
                  "base 20 C1");
    std::atomic<int> preset_{0};                // programa de fábrica atual (CPUI v3)
    std::atomic<std::uint64_t> versaoAmostra_{0}; // trocas da amostra (o GOLPE recalcula o espectro)
    std::atomic<bool> preparado_{false}; // RT-18: escrito em prepare/release, lido no processBlock
    bool midiOutPermitido_ = true;       // ADR-032: false no Standalone; fixado no construtor, só lido depois

    // Áreas de trabalho do audio thread (alocadas em prepareToPlay).
    std::vector<float> mono_;
    std::array<std::vector<float>, 2> sidechain_; // cópia do sidechain do bloco (pré-alocada)
    std::vector<float> portadorMono_, saidaMono_; // médias dos canais para o Medidor (pré-alocadas)
    std::vector<float> lupaMono_;                 // média dos canais da saída final para a LUPA (pré-alocada)
    std::array<ciphra::queda::EventoGolpe, ORCAMENTO_GOLPES> eventos_{};
    std::array<ciphra::queda::EventoNota, NOTAS_MAX> notas_{};
    ciphra::plugin::SaidaMidi saidaMidi_; // MIDI out (R3a, note-off pendente, RT-20)
    float ganhoAnterior_ = 1.0f;

    std::atomic<std::uint64_t> notasDescartadas_{0};
    std::atomic<std::uint64_t> portadorAusente_{0};
    std::atomic<std::uint64_t> guardaAtivada_{0};

    // Fontes de imagem e amostra (o que vai para o estado). Só threads não RT; o audio thread nunca toca.
    mutable std::mutex mutexFontes_;
    FonteImagem fonteImagem_;
    FonteAmostra fonteAmostra_;

    juce::String ultimoErroEstado_; // message thread: motivo do último setStateInformation recusado

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CIPHRAProcessor)
};
