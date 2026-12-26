#pragma once

#include "Componentes.h"
#include "FonteEditor.h"
#include "queda/Agendador.h"
#include "queda/Molde.h"

#include <array>
#include <deque>

// Seções dos editores E1 (Main.dc.html) e E6 (Q.dc.html): cabeçalho, QUEDA, GOLPE, ROLO, LUPA (área reservada e
// medidores), TINTA e o painel Avançado. Medidas em px do canvas. Plano 05-06.
namespace ciphra::plugin::ui
{

// Base: painel com fundo de seção (--panel, borda --line) e título.
class Secao : public juce::Component
{
public:
    explicit Secao(juce::String titulo, float pxTitulo = 13.0f) : titulo_(std::move(titulo)), pxTitulo_(pxTitulo)
    {
        setTitle(titulo_);
        setFocusContainerType(juce::Component::FocusContainerType::focusContainer);
    }
    void paint(juce::Graphics& g) override;

protected:
    juce::String titulo_;
    float pxTitulo_;
    int pad_ = 12;
};

// Botão de texto sem borda ("Avançado ▸").
class BotaoLink : public juce::TextButton
{
public:
    explicit BotaoLink(const juce::String& t) : juce::TextButton(t) { getProperties().set(PROP_SEM_BORDA, true); }
    void paintButton(juce::Graphics& g, bool realce, bool baixo) override;
};

// ---- Cabeçalho ----
class Cabecalho : public juce::Component
{
public:
    Cabecalho(FonteEditor& f, bool q);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar(); // timer do editor
    std::function<void()> aoMenu;
    IndicadorChave& indicador() noexcept { return chave_; }
    bool paradoVisivel() const noexcept { return parado_; }
    juce::String textoCpu() const;

private:
    FonteEditor& f_;
    bool q_;
    juce::TextButton preset_;
    IndicadorChave chave_;
    std::unique_ptr<Campo> saida_;
    BotaoAlternar midi_, bypass_;
    juce::TextButton menu_;
    bool parado_ = false, cpuAlta_ = false;
    float cpu_ = 0.0f;
    juce::Rectangle<int> rParado_, rCpu_, rSaida_, rSoMidi_;
};

// ---- QUEDA ----
class PainelQueda : public Secao
{
public:
    PainelQueda(juce::AudioProcessorValueTreeState& apvts, bool q);
    void paint(juce::Graphics& g) override;
    void resized() override;
    std::function<void()> aoAvancado;
    bool caos() const noexcept { return superficie_.selecionado() == 1; }

private:
    juce::AudioProcessorValueTreeState& apvts_;
    bool q_;
    BotaoLink avancado_;
    Segmentado superficie_;
    Knob duracao_, restituicao_, quant_;
    Interruptor inverter_;
    Campo peso_;
    Escolha grade_, gatilho_;
    Barra deriva_, relevo_, mesaBeta_;
};

// ---- GOLPE ----
class PainelGolpe : public Secao
{
public:
    PainelGolpe(FonteEditor& f);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar();

private:
    FonteEditor& f_;
    Campo ganho_, afinacao_, varAltura_, varInicio_;
    ZonaSoltar amostra_;
};

// ---- ROLO ----
class PainelRolo : public Secao
{
public:
    PainelRolo(FonteEditor& f, bool q);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar(); // drena a FIFO de golpes e pega o Molde novo (timer do editor, 30 Hz)

    // Para testes e capturas.
    int golpesRecebidos() const noexcept { return recebidos_; }
    int golpesNoRoloAtual() const;
    std::vector<double> xsRoloAtual() const; // posições (fração de L) das marcas do rolo atual
    int nMolde() const noexcept { return molde_.n; }
    juce::String info() const;

private:
    struct Marca
    {
        double x = 0.0; // fração de L
        float v = 0.0f;
        std::uint8_t vel = 1;
    };
    struct RoloUi
    {
        bool ativo = false;
        std::int64_t a0 = 0;      // amostra do primeiro golpe visto
        double x0 = 0.0;          // fração de L desse golpe (pelo Molde)
        int ultimoIndice = -1;
        std::vector<Marca> marcas;
        double ultimoTempo = 0.0; // relógio da UI (s) do último golpe
    };
    void desenharTrajetoria(juce::Graphics& g, juce::Rectangle<float> r) const;
    void desenharLinhaTempo(juce::Graphics& g, juce::Rectangle<float> r) const;
    double xDoIndice(int indice) const;

    FonteEditor& f_;
    bool q_;
    queda::Molde molde_{};
    std::vector<float> perfil_;
    std::array<RoloUi, queda::ROLOS_MAX> rolos_{};
    int roloAtual_ = -1;
    int recebidos_ = 0;
    juce::Rectangle<int> rTraj_, rTempo_;
};

// ---- LUPA (área reservada) e medidores ----
class PainelLupa : public Secao
{
public:
    explicit PainelLupa(FonteEditor& f);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar();
    Medidor& legibilidade() noexcept { return leg_; }
    Medidor& ocultacao() noexcept { return ocu_; }
    Medidor& margem() noexcept { return mar_; }

private:
    FonteEditor& f_;
    Medidor leg_{Medidor::Tipo::Legibilidade}, ocu_{Medidor::Tipo::Ocultacao}, mar_{Medidor::Tipo::Margem};
    // "medindo" depois da troca de CHAVE: até a janela publicada terminar 8 s depois da troca (pendência do 05-05).
    std::array<float, 4> chaveVista_{};
    std::int64_t marcaTroca_ = -1;
};

// ---- TINTA ----
class PainelTinta : public Secao
{
public:
    PainelTinta(FonteEditor& f);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar();
    std::function<void()> aoAvancado;
    bool inviavel() const noexcept { return inviavel_; }
    juce::TextButton& botaoCorrigir() noexcept { return corrigir_; }

private:
    FonteEditor& f_;
    BotaoLink avancado_;
    ZonaSoltar imagem_;
    Segmentado escrita_;
    Knob fLo_, colunas_, pincel_, veu_;
    juce::TextButton corrigir_, abrirAvancado_;
    bool inviavel_ = false;
    juce::String textoInviavel_, banda_, delta_, imagemTxt_;
    juce::Image mini_;
    std::vector<float> perfil_;
};

// ---- Avançado: os parâmetros fora da tela principal, por seção ----
class Avancado : public juce::Component
{
public:
    Avancado(juce::AudioProcessorValueTreeState& apvts, const juce::StringArray& ids);
    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& k) override;
    void mostrarSecao(const juce::String& prefixo); // rola até a seção ("queda.", "golpe.", "tinta.", "saida.")
    std::function<void()> aoFechar;
    int nControles() const noexcept { return static_cast<int>(linhas_.size()); }

private:
    struct Linha
    {
        juce::String id, rotulo, secao;
        std::unique_ptr<juce::Component> controle;
        int y = 0;
    };
    class Conteudo : public juce::Component
    {
    public:
        explicit Conteudo(Avancado& a) : a_(a) {}
        void paint(juce::Graphics& g) override;

    private:
        Avancado& a_;
    };
    Conteudo conteudo_{*this};
    juce::Viewport vista_;
    juce::TextButton fechar_;
    std::vector<Linha> linhas_;
    std::vector<std::pair<juce::String, int>> cabecalhos_;
};

// IDs do CIPHRA que não estão na tela principal (Avançado) e os do CIPHRA-Q.
juce::StringArray idsAvancadoCIPHRA();
juce::StringArray idsAvancadoQ();

// Texto de seção para os prefixos de PARAMS.
juce::String nomeSecao(const juce::String& id);

} // namespace ciphra::plugin::ui
