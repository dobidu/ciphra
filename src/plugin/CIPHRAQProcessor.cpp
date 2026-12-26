#include "CIPHRAQProcessor.h"

#include "CiphraDados.h"
#include "Estado.h"
#include "EstadoUi.h"
#include "Parametros.h"
#include "ui/EditorQ.h"

#include <algorithm>
#include <cstring>

using namespace ciphra;

CIPHRAQProcessor::CIPHRAQProcessor()
    : juce::AudioProcessor(BusesProperties()), // MIDI FX: sem barramentos de áudio (ADR-003)
      apvts_(*this, nullptr, "CIPHRA", plugin::criarLayoutQ()),
      moldes_(std::make_unique<comum::TriploBuffer<queda::Molde>>()),
      imagens_(std::make_unique<comum::TriploBuffer<tinta::ImageTable>>()),
      agendador_(std::make_unique<queda::Agendador>()),
      fundicao_(std::make_unique<fundicao::Fundicao>())
{
    ponte_.ligar(apvts_); // parâmetros ausentes no Q ficam no padrão de PARAMS
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    imagemPadrao();
}

CIPHRAQProcessor::~CIPHRAQProcessor()
{
    fundicao_->parar();
}

void CIPHRAQProcessor::imagemPadrao()
{
    // MESA padrão: rosto64 procedural (ADR-013, ADR-027) até a carga de imagem (05-07).
    imagem_.resize(static_cast<std::size_t>(CiphraDados::rosto64_f32Size) / sizeof(float));
    std::memcpy(imagem_.data(), CiphraDados::rosto64_f32, imagem_.size() * sizeof(float));
    imgW_ = imgH_ = 64;
    imagemDoUsuario_ = false;
}

bool CIPHRAQProcessor::carregarImagem(const float* lum, int W, int H)
{
    if (lum == nullptr || W < 1 || H < 1 || W > fundicao::Fundicao::IMAGEM_MAX || H > fundicao::Fundicao::IMAGEM_MAX)
        return false;
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    imagem_.assign(lum, lum + static_cast<std::size_t>(W) * static_cast<std::size_t>(H));
    imgW_ = W;
    imgH_ = H;
    imagemDoUsuario_ = true;
    return fundicao_->carregarImagem(lum, W, H);
}

juce::Point<int> CIPHRAQProcessor::tamanhoImagem() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return {imgW_, imgH_};
}

juce::Image CIPHRAQProcessor::miniaturaImagem(int lado) const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return plugin::miniaturaDe(imagem_, imgW_, imgH_, lado);
}

bool CIPHRAQProcessor::imagemDoUsuario() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return imagemDoUsuario_;
}

std::vector<float> CIPHRAQProcessor::perfilImagem(int colunas) const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return plugin::perfilColunas(imagem_, imgW_, imgH_, colunas);
}

void CIPHRAQProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    preparado_.store(false, std::memory_order_release);
    fundicao_->parar();
    const int maxBlock = std::max(1, maximumExpectedSamplesPerBlock);
    moldes_->prepare(queda::Molde{});
    {
        auto modeloImagem = std::make_unique<tinta::ImageTable>();
        imagens_->prepare(*modeloImagem);
    }
    agendador_->prepare(sampleRate, maxBlock, ORCAMENTO_GOLPES);
    agendador_->ligarMoldes(moldes_.get()); // RT-06
    saidaMidi_.reset();
    alimentoUi_.prepare(sampleRate);
    amostrasTotal_ = 0;
    fundicao_->ligarMoldesUi(&alimentoUi_.moldes()); // trajetória do ROLO (plano 05-06)
    // RT-26 (plano 06-01): sem amostras. O Q não toca o GOLPE; a FUNDIÇÃO não constrói Amostra com ponteiro nulo,
    // e os ~8,7 MB do triplo buffer de Amostra (3 slots de golpe::Amostra) deixam de ser alocados.
    fundicao_->iniciar(moldes_.get(), imagens_.get(), nullptr);
    {
        const std::lock_guard<std::mutex> trava(mutexFontes_);
        fundicao_->carregarImagem(imagem_.data(), imgW_, imgH_); // MESA no Caos
    }
    ponte_.reiniciar();
    ponte_.aplicar(alvos(), plugin::BPM_SEM_HOST); // produtor único das FIFO ainda parado (RT-17, RT-22)
    preparado_.store(true, std::memory_order_release);
}

void CIPHRAQProcessor::releaseResources()
{
    preparado_.store(false, std::memory_order_release);
    fundicao_->parar();
}

bool CIPHRAQProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannels() == 0 && layouts.getMainOutputChannels() == 0;
}

void CIPHRAQProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals semDenormais;
    const int n = buffer.getNumSamples();
    buffer.clear(); // MIDI FX: se o host mandar canais, saem em silêncio
    if (n <= 0 || !preparado_.load(std::memory_order_acquire))
        return; // MIDI in segue intacto

    const std::int64_t t0Ui = alimentoUi_.inicioBloco(); // 0 sem editor (plano 05-06)
    // Transporte (SPEC §3.5): PositionInfo uma vez por bloco.
    queda::Transporte t;
    double bpm = plugin::BPM_SEM_HOST;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            t.disponivel = true;
            if (const auto v = pos->getTimeInSamples())
                t.timeInSamples = *v;
            if (const auto v = pos->getPpqPosition())
                t.ppq = *v;
            if (const auto v = pos->getBpm())
            {
                t.bpm = *v;
                if (*v > 0.0)
                    bpm = *v;
            }
            if (const auto v = pos->getPpqPositionOfLastBarStart())
                t.ppqUltimoCompasso = *v;
            if (const auto v = pos->getTimeSignature())
            {
                t.compassoNum = v->numerator;
                t.compassoDen = v->denominator;
            }
            if (const auto v = pos->getLoopPoints())
                t.loop = queda::Transporte::Loop{v->ppqStart, v->ppqEnd};
            t.tocando = pos->getIsPlaying();
            t.emLoop = pos->getIsLooping();
        }
    ponte_.aplicar(alvos(), bpm, t);
    const auto& s = ponte_.saida();
    if (s.bypass)
    {
        processBlockBypassed(buffer, midi);
        return;
    }

    int nNotas = 0;
    for (const auto meta : midi)
    {
        if (meta.numBytes < 3 || (meta.data[0] & 0xF0) != 0x90 || meta.data[2] == 0)
            continue;
        if (nNotas == NOTAS_MAX)
        {
            notasDescartadas_.fetch_add(1, std::memory_order_relaxed);
            continue;
        }
        notas_[static_cast<std::size_t>(nNotas++)] = {std::clamp(meta.samplePosition, 0, n - 1), meta.data[1], meta.data[2]};
    }
    queda::SaidaEventos saidaEventos{eventos_.data(), ORCAMENTO_GOLPES, 0};
    agendador_->process(t, nNotas > 0 ? notas_.data() : nullptr, nNotas, n, &saidaEventos);
    alimentoUi_.golpes(eventos_.data(), saidaEventos.n, amostrasTotal_);
    saidaMidi_.escrever(midi, eventos_.data(), saidaEventos.n, n, s.midiOut);
    alimentoUi_.fimBloco(t0Ui, n, agendador_->rolosAtivos(), ponte_.ultimoLs(), t.disponivel, t.tocando);
    amostrasTotal_ += n;
}

void CIPHRAQProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();
    saidaMidi_.liberarPendentes(midi); // RT-20
    if (preparado_.load(std::memory_order_acquire))
        amostrasTotal_ += buffer.getNumSamples();
}

juce::AudioProcessorParameter* CIPHRAQProcessor::getBypassParameter() const
{
    return apvts_.getParameter(plugin::id::saidaBypass);
}

juce::AudioProcessorEditor* CIPHRAQProcessor::createEditor()
{
    return new ciphra::plugin::ui::EditorQ(*this, *this);
}

void CIPHRAQProcessor::getStateInformation(juce::MemoryBlock& destino)
{
    namespace e = plugin::estado;
    e::Conteudo c;
    c.parametros = apvts_.copyState();
    c.ui = plugin::estadoui::escrever(tema());
    {
        const std::lock_guard<std::mutex> trava(mutexFontes_);
        if (imagemDoUsuario_)
            c.imagem = e::Imagem{imagem_, imgW_, imgH_};
    }
    e::escrever(c, destino); // mesmo formato "CPHS" do CIPHRA (ADR-023); amostra sempre padrão
}

void CIPHRAQProcessor::setStateInformation(const void* dados, int tamanho)
{
    namespace e = plugin::estado;
    auto c = e::ler(dados, tamanho, ultimoErroEstado_);
    if (!c)
        return;
    ultimoErroEstado_.clear();
    apvts_.replaceState(c->parametros); // parâmetros que o Q não tem são ignorados
    plugin::alinharAoEstado(apvts_); // pluginval: bool/choice com normalizado bruto (plano 06-01)
    definirTema(plugin::estadoui::ler(c->ui));
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    if (c->imagem)
    {
        imagem_ = std::move(c->imagem->lum);
        imgW_ = c->imagem->W;
        imgH_ = c->imagem->H;
        imagemDoUsuario_ = true;
    }
    else
        imagemPadrao();
    fundicao_->carregarImagem(imagem_.data(), imgW_, imgH_);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CIPHRAQProcessor();
}
