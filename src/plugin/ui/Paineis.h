#pragma once

#include "Componentes.h"
#include "cargas/CargaAmostra.h"
#include "cargas/CargaImagem.h"
#include "cargas/TarefaFundo.h"
#include "lupa/ArquivoLupa.h"
#include "lupa/ExportarPng.h"
#include "lupa/Lente.h"
#include "lupa/Revelacao.h"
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
    // Clique no indicador da CHAVE viável: a LUPA vai a N1 com Enquadrar (plano 05-07); `chaveAtiva` diz se a LUPA
    // está assim (estado "ativo" do indicador, Componentes.dc.html).
    std::function<void()> aoChave;
    std::function<bool()> chaveAtiva;
    IndicadorChave& indicador() noexcept { return chave_; }
    // Preset de fábrica (plano 05-08): aplica e avisa o editor (os painéis se atualizam).
    void escolherPreset(int i);
    std::function<void()> aoPreset;
    juce::TextButton& botaoPreset() noexcept { return preset_; }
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
class PainelGolpe : public Secao, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    PainelGolpe(FonteEditor& f);
    ~PainelGolpe() override;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar();

    // F5 (plano 05-08, Cargas.dc.html): estados da carga de amostra.
    enum class Carga
    {
        Normal,
        Arrastando,
        Lendo,
        LongaDemais,
        Aviso, // portador fraco: Manter / Trocar amostra
        Erro
    };
    Carga estadoCarga() const noexcept { return carga_; }
    void abrirAmostra(const juce::File& f);
    void escolherAmostra(); // FileChooser assíncrono
    bool esperarCarga(int ms); // testes/capturas: espera as tarefas e recebe o resultado (sem message loop)
    void botaoCarga(int i);    // botão i da sobreposição (0 = ação principal)
    double energiaNaBanda() const noexcept { return energia_; } // fração; < 0 = ainda não medida
    bool portadorFraco() const noexcept { return energia_ >= 0.0 && energia_ < cargas::PORTADOR_FRACO; }
    juce::String textoEnergia() const;
    Sobreposicao& sobreposicao() noexcept { return sob_; }
    ZonaSoltar& zona() noexcept { return amostra_; }
    juce::TextButton& botaoEscolher() noexcept { return escolher_; }

    bool isInterestedInFileDrag(const juce::StringArray& arquivos) override;
    void fileDragEnter(const juce::StringArray& arquivos, int x, int y) override;
    void fileDragExit(const juce::StringArray& arquivos) override;
    void filesDropped(const juce::StringArray& arquivos, int x, int y) override;

private:
    void timerCallback() override;
    void receber();
    void mostrarCarga();
    void aplicarAmostra(); // amostra lida → processor (FUNDIÇÃO)
    std::pair<double, double> banda() const; // f_lo − δ/2 … f_{R−1} + δ/2 (ADR-031 (2))

    FonteEditor& f_;
    Campo ganho_, afinacao_, varAltura_, varInicio_;
    ZonaSoltar amostra_;
    BotaoLink escolher_;
    Sobreposicao sob_;
    cargas::TarefaFundo tarefa_{"CIPHRA carga de amostra"};
    cargas::TarefaFundo tarefaEsp_{"CIPHRA espectro da amostra"};
    std::uint64_t idLeitura_ = 0, idEspectro_ = 0;
    Carga carga_ = Carga::Normal;
    std::shared_ptr<cargas::AmostraLida> lida_;
    std::shared_ptr<cargas::EspectroAmostra> esp_, espLida_;
    std::uint64_t versaoEsp_ = ~std::uint64_t{0};
    double energia_ = -1.0;
    juce::String erro_, arrasteNome_, arrasteDetalhe_;
    std::unique_ptr<juce::FileChooser> chooser_;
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

// ---- LUPA (plano 05-07): revelação ao vivo e medidores ----
class PainelLupa;

// Espectro da LUPA: desenho da revelação, foco de teclado e acessibilidade (E7). Teclas: ←/→ N, E Enquadrar,
// F Normalizar por fileira, ↑/↓ Contraste ±6 dB. Roda do mouse percorre N (docs/ui/README).
class EspectroLupa : public juce::Component
{
public:
    explicit EspectroLupa(PainelLupa& p);
    void paint(juce::Graphics& g) override;
    bool keyPressed(const juce::KeyPress& k) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    PainelLupa& p_;
    float rodaAcumulada_ = 0.0f;
};

class PainelLupa : public Secao, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit PainelLupa(FonteEditor& f);
    ~PainelLupa() override;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar(); // medidores e textos (10 Hz, pelo editor)
    // Drena a FIFO da LUPA e, no ritmo de repintura (60 Hz; 10 Hz com CPU alta; 4 Hz em N = 32768, docs/ui/README),
    // atualiza a revelação. `forcar`: calcula e rasteriza já (testes, capturas).
    void tique(bool forcar = false);
    // "Nesta lente": ρ com o N atual nos 8 s que terminam em `fim` (amostra do fluxo da LUPA; −1 = a mais nova).
    // 2 Hz no timer; testes chamam direto (com o fim da janela do Medidor, AC-2).
    void calcularLente(std::int64_t fim = -1);

    Medidor& legibilidade() noexcept { return leg_; }
    Medidor& ocultacao() noexcept { return ocu_; }
    Medidor& margem() noexcept { return mar_; }

    // ---- Vista (estado de UI, ADR-022; salva no CPUI v2) ----
    const estadoui::VistaLupa& vista() const noexcept { return vista_; }
    std::vector<int> valoresN() const; // {1024, 4096, N1 ou 16384, 32768}: o N1 sempre na lista
    void definirN(int n);
    void passoN(int d);
    void definirEnquadrar(bool sim);
    void definirContraste(float db);
    void definirNormalizar(bool sim);
    void irParaChave(); // clique no indicador CHAVE: N1 + Enquadrar
    bool enquadrarPossivel() const; // N ≥ N1
    bool naChave() const;           // N = N1 com Enquadrar: o indicador da CHAVE fica "ativo"
    int n1() const;

    juce::String textoChip() const;
    juce::String textoLeitura() const;
    juce::String textoLente() const;
    juce::String avisoCorte() const { return avisoCorte_; }
    const lupa::Rho& lente() const noexcept { return lente_; }
    // A revelação mostrada: a do arquivo em modo arquivo, senão a ao vivo.
    const lupa::Revelacao& revelacao() const noexcept { return modoArquivo_ && revArq_ ? *revArq_ : rev_; }
    lupa::Revelacao& revelacao() noexcept { return modoArquivo_ && revArq_ ? *revArq_ : rev_; }
    const lupa::Revelacao& revelacaoAoVivo() const noexcept { return rev_; }

    // ---- LUPA sobre arquivo (AC-4 = AC-L2, ADR-030) ----
    // Pede a leitura na thread de trabalho; o resultado chega no timer (tique). Recusas viram aviso (avisoArquivo).
    void abrirArquivo(const juce::File& f);
    void voltarAoVivo(); // "◂ ao vivo"
    bool modoArquivo() const noexcept { return modoArquivo_; }
    bool lendoArquivo() const noexcept { return leitor_ != nullptr && leitor_->ocupado(); }
    const lupa::Arquivo* arquivo() const noexcept { return arquivo_.get(); }
    juce::String avisoArquivo() const { return avisoArquivo_; }
    const lupa::Rho& rho1Arquivo() const noexcept { return rho1Arq_; }
    const lupa::Rho& rho2Arquivo() const noexcept { return rho2Arq_; }
    // Testes: chama tique até a leitura pendente chegar (ou o prazo). Devolve true se chegou.
    bool esperarArquivo(int prazoMs);
    void escolherArquivo(); // FileChooser assíncrono (menu)
    bool isInterestedInFileDrag(const juce::StringArray& arquivos) override;
    void filesDropped(const juce::StringArray& arquivos, int x, int y) override;

    // ---- Exportar revelação (AC-3 = AC-L1) ----
    // PNG 8 bits cinza, um pixel por (bin, quadro) da vista, fileira 0 = frequência mais alta, com os tEXt. Message
    // thread. `erro` recebe o motivo quando devolve false.
    bool exportarPng(const juce::File& destino, juce::String* erro = nullptr);
    std::vector<lupa::TextoPng> metadadosPng();
    // Pixels do PNG (largura = quadros, altura = bins), na mesma conta do exportarPng.
    std::vector<std::uint8_t> pixelsPng(int& largura, int& altura);
    void escolherExportar(); // FileChooser assíncrono (menu)
    // Matriz da vista em dB depois da normalização (se ligada): valor(b, q), b = 0 o mais grave.
    double valorDb(int bin, int quadro) const;
    // Topo da escala: o máximo de valorDb na vista (VOCABULARIO "Contraste = piso em dB da vista": o desenho e o PNG
    // vão de topo + Contraste, escuro, a topo, cheio). Atualizado em rasterizar() e pixelsPng().
    double topoDb() const noexcept { return topo_; }
    const juce::Image& imagemEspectro() const noexcept { return raster_; }
    juce::Rectangle<int> areaEspectro() const noexcept { return espectro_.getBounds(); }
    std::uint64_t pedacosRecebidos() const noexcept { return recebidos_; }

private:
    friend class EspectroLupa;
    void timerCallback() override;
    void aplicarVista(bool salvar = true); // revelação + botões + processor
    void rasterizar();
    void atualizarMedidores();
    bool lerTabela(); // pega a ImageTable nova da FUNDIÇÃO (leitor único: esta thread)
    void pedirArquivo(const juce::File& f, std::shared_ptr<const lupa::Arquivo> dados);
    void receberArquivo(std::unique_ptr<lupa::LeitorArquivo::Resultado> r);

    FonteEditor& f_;
    Medidor leg_{Medidor::Tipo::Legibilidade}, ocu_{Medidor::Tipo::Ocultacao}, mar_{Medidor::Tipo::Margem};
    // "medindo" depois da troca de CHAVE: até a janela publicada terminar 8 s depois da troca (pendência do 05-05).
    std::array<float, 4> chaveVista_{};
    std::int64_t marcaTroca_ = -1;

    juce::TextButton enquadrar_;
    std::array<std::unique_ptr<juce::TextButton>, 4> botoesN_;
    EspectroLupa espectro_{*this};
    juce::Slider contraste_;
    juce::ToggleButton normalizar_;

    lupa::Revelacao rev_;
    estadoui::VistaLupa vista_{};
    double fsPreparado_ = 0.0;
    std::int64_t esperado_ = -1;
    bool loop_ = false;
    std::uint64_t recebidos_ = 0;
    int tiques_ = 0;
    bool sujo_ = true;
    juce::Image raster_;
    std::vector<float> medianas_;
    std::vector<float> pool_; // máximos por pixel (rasterizar)
    double topo_ = 0.0;
    juce::String avisoCorte_;
    // "Nesta lente" (ρ com o N atual)
    lupa::Rho lente_{};
    juce::String motivoLente_; // por que a lente não tem número ("—" com o motivo, AC-2)
    analise::Legibilidade legCalc_;
    std::vector<double> I_;
    bool temTabela_ = false;
    // Modo arquivo
    juce::TextButton aoVivo_;
    std::unique_ptr<lupa::LeitorArquivo> leitor_; // criado no primeiro arquivo
    std::shared_ptr<const lupa::Arquivo> arquivo_;
    std::unique_ptr<lupa::Revelacao> revArq_;
    bool modoArquivo_ = false;
    juce::String avisoArquivo_;
    lupa::Rho rho1Arq_{}, rho2Arq_{};
    std::unique_ptr<juce::FileChooser> chooser_;
};

// ---- TINTA ----
class PainelTinta : public Secao, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    PainelTinta(FonteEditor& f);
    ~PainelTinta() override;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void atualizar();
    std::function<void()> aoAvancado;
    bool inviavel() const noexcept { return inviavel_; }
    juce::TextButton& botaoCorrigir() noexcept { return corrigir_; }

    // F4 (plano 05-08, Cargas.dc.html): estados da carga de imagem.
    enum class Carga
    {
        Normal,
        Arrastando,
        Lendo,
        Recorte,
        GrandeDemais,
        ColunasDemais,
        Escrevendo,
        Erro
    };
    Carga estadoCarga() const noexcept { return carga_; }
    void abrirImagem(const juce::File& f);
    void abrirImagem(std::shared_ptr<cargas::ImagemLida> lida); // já decodificada (testes)
    void escolherImagem(); // FileChooser assíncrono
    bool esperarCarga(int ms);
    void escolherFileiras(int R);
    void botaoCarga(int i); // botão i da sobreposição (0 = ação principal; o último = Cancelar)
    int fileirasEscolhidas() const noexcept { return rEscolhido_; }
    Sobreposicao& sobreposicao() noexcept { return sob_; }
    ZonaSoltar& zona() noexcept { return imagem_; }
    juce::TextButton& botaoEscolher() noexcept { return escolher_; }

    bool isInterestedInFileDrag(const juce::StringArray& arquivos) override;
    void fileDragEnter(const juce::StringArray& arquivos, int x, int y) override;
    void fileDragExit(const juce::StringArray& arquivos) override;
    void filesDropped(const juce::StringArray& arquivos, int x, int y) override;

private:
    void timerCallback() override;
    void receber();
    void mostrarCarga();
    void escrever(int R, bool recortar); // reduz na tarefa e manda para o processor

    FonteEditor& f_;
    BotaoLink avancado_;
    ZonaSoltar imagem_;
    BotaoLink escolher_;
    Sobreposicao sob_;
    cargas::TarefaFundo tarefa_{"CIPHRA carga de imagem"};
    std::uint64_t idLeitura_ = 0, idEscrita_ = 0;
    Carga carga_ = Carga::Normal;
    std::shared_ptr<cargas::ImagemLida> lida_;
    int rEscolhido_ = 64;
    juce::String erro_, arrasteNome_, arrasteDetalhe_;
    std::unique_ptr<juce::FileChooser> chooser_;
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
