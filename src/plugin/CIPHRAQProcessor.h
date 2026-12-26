#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "AlimentoUi.h"
#include "FonteEditor.h"
#include "Fundicao.h"
#include "Ponte.h"
#include "SaidaMidi.h"
#include "comum/TriploBuffer.h"
#include "queda/Agendador.h"
#include "queda/Molde.h"
#include "tinta/ImageTable.h"

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

// CIPHRA-Q (ADR-003, ADR-027; plano 05-04): MIDI FX que roda só o QUEDA (Agendador + FUNDIÇÃO para o molde e a MESA)
// e emite os golpes como MIDI, para samplers externos. Sem áudio. 21 parâmetros (QUEDA, saida.midi, saida.bypass,
// tinta.linhas). Mesma ponte, mesma SaidaMidi e mesmo formato de estado do CIPHRA. Detalhes em README-Plugin.md.
class CIPHRAQProcessor final : public juce::AudioProcessor, public ciphra::plugin::FonteEditor
{
public:
    CIPHRAQProcessor();
    ~CIPHRAQProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override; // editor próprio E6 (plano 05-06, src/plugin/ui/)
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    // Nome não vazio: o validator do VST3 SDK reprova programa sem nome (plano 06-01, "Programlist ... has no name").
    const juce::String getProgramName(int) override { return juce::String::fromUTF8(u8"Padrão"); }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destino) override;
    void setStateInformation(const void* dados, int tamanho) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    // Message thread: imagem da MESA (luminância W × H, linha 0 = topo, [0, 1]).
    bool carregarImagem(const float* lum, int W, int H);
    juce::AudioProcessorValueTreeState& parametros() noexcept { return apvts_; }

    ciphra::fundicao::Contadores contadoresFundicao() const noexcept { return fundicao_->contadores(); }
    std::uint64_t midiDescartados() const noexcept { return saidaMidi_.descartados(); }
    int noteOffsPendentes() const noexcept { return saidaMidi_.pendentes(); }
    const juce::String& ultimoErroEstado() const noexcept { return ultimoErroEstado_; }

    // ---- Editor (FonteEditor, plano 05-06): message thread ----
    juce::AudioProcessorValueTreeState& apvts() noexcept override { return apvts_; }
    ciphra::plugin::AlimentoUi& alimento() noexcept override { return alimentoUi_; }
    ciphra::plugin::estadoui::Tema tema() const noexcept override { return tema_.load(std::memory_order_relaxed); }
    void definirTema(ciphra::plugin::estadoui::Tema t) noexcept override { tema_.store(t, std::memory_order_relaxed); }
    juce::Point<int> tamanhoImagem() const override;
    std::vector<float> perfilImagem(int colunas) const override;
    juce::Image miniaturaImagem(int lado) const override;
    bool imagemDoUsuario() const override;
    double taxaAmostragem() const noexcept override { return alimentoUi_.fs(); }

    static constexpr int NOTAS_MAX = 128;
    static constexpr int ORCAMENTO_GOLPES = ciphra::plugin::SaidaMidi::CAPACIDADE;

private:
    void imagemPadrao(); // com mutexFontes_
    ciphra::plugin::Alvos alvos() noexcept { return {agendador_.get(), nullptr, nullptr, fundicao_.get()}; }

    juce::AudioProcessorValueTreeState apvts_;
    ciphra::plugin::Ponte ponte_;
    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::queda::Molde>> moldes_;
    std::unique_ptr<ciphra::comum::TriploBuffer<ciphra::tinta::ImageTable>> imagens_;
    std::unique_ptr<ciphra::queda::Agendador> agendador_;
    std::unique_ptr<ciphra::fundicao::Fundicao> fundicao_;
    std::atomic<bool> preparado_{false};

    std::array<ciphra::queda::EventoGolpe, ORCAMENTO_GOLPES> eventos_{};
    std::array<ciphra::queda::EventoNota, NOTAS_MAX> notas_{};
    ciphra::plugin::SaidaMidi saidaMidi_;
    std::atomic<std::uint64_t> notasDescartadas_{0};
    ciphra::plugin::AlimentoUi alimentoUi_; // golpes, Molde da UI, carga e transporte (plano 05-06)
    std::int64_t amostrasTotal_ = 0;        // audio thread
    std::atomic<ciphra::plugin::estadoui::Tema> tema_{ciphra::plugin::estadoui::Tema::Fosforo};

    mutable std::mutex mutexFontes_;
    std::vector<float> imagem_;
    int imgW_ = 0, imgH_ = 0;
    bool imagemDoUsuario_ = false;
    juce::String ultimoErroEstado_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CIPHRAQProcessor)
};
