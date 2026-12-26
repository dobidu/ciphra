#pragma once

#include "Paineis.h"

#include <memory>

// Editores próprios (plano 05-06): E1 do CIPHRA (960 × 600, Main.dc.html) e E6 do CIPHRA-Q (600 × 360, Q.dc.html).
// Tamanho fixo (redimensionar fica fora do 05-06). Timers na message thread: ROLO a 30 Hz, medidores e cabeçalho
// a 10 Hz (o Medidor publica a cada 0,5 s; 10 Hz basta, ADR-028). Tab: cabeçalho → QUEDA → GOLPE → ROLO →
// (LUPA) → TINTA (E7, ordem explícita das seções).
namespace ciphra::plugin::ui
{

class EditorBase : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    EditorBase(juce::AudioProcessor& p, FonteEditor& f, bool q);
    ~EditorBase() override;

    void paint(juce::Graphics& g) override;
    void definirTema(estadoui::Tema t);
    estadoui::Tema temaAtual() const noexcept { return tema_->qual(); }
    void tique(); // ROLO e o passo lento juntos (testes e capturas chamam direto)
    void abrirAvancado(const juce::String& prefixo);
    void fecharAvancado();
    bool avancadoAberto() const noexcept { return avancado_ != nullptr && avancado_->isVisible(); }

    Cabecalho& cabecalho() noexcept { return *cab_; }
    PainelQueda& queda() noexcept { return *queda_; }
    PainelRolo& rolo() noexcept { return *rolo_; }
    Avancado* avancado() noexcept { return avancado_.get(); }

protected:
    void mostrarMenu();
    void iniciar(); // liga o timer de 30 Hz (fim do construtor da classe concreta)
    virtual void atualizarLento() {}
    virtual void menuLupa(bool exportar) { (void)exportar; } // Exportar revelação (true) ou Abrir arquivo (false)
    FonteEditor& f_;
    bool q_;
    std::unique_ptr<Tema> tema_;
    std::unique_ptr<Cabecalho> cab_;
    std::unique_ptr<PainelQueda> queda_;
    std::unique_ptr<PainelRolo> rolo_;
    std::unique_ptr<Avancado> avancado_;
    juce::TooltipWindow dicas_{this, 600};

private:
    void timerCallback() override;
    void atualizarTudoLento();
    int contador_ = 0;
};

class EditorCIPHRA final : public EditorBase
{
public:
    EditorCIPHRA(juce::AudioProcessor& p, FonteEditor& f);
    ~EditorCIPHRA() override;
    void resized() override;

    PainelGolpe& golpe() noexcept { return *golpe_; }
    PainelLupa& lupa() noexcept { return *lupa_; }
    PainelTinta& tinta() noexcept { return *tinta_; }

private:
    void atualizarLento() override;
    void menuLupa(bool exportar) override { exportar ? lupa_->escolherExportar() : lupa_->escolherArquivo(); }
    std::unique_ptr<PainelGolpe> golpe_;
    std::unique_ptr<PainelLupa> lupa_;
    std::unique_ptr<PainelTinta> tinta_;
};

} // namespace ciphra::plugin::ui
