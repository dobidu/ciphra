#include "CIPHRAProcessor.h"

#include "CiphraDados.h"
#include "Estado.h"
#include "EstadoUi.h"
#include "Parametros.h"
#include "Presets.h"
#include "ui/EditorCIPHRA.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace ciphra;

namespace
{
// Lê float32 little-endian de um recurso embutido (BinaryData). Plataformas-alvo são little-endian.
std::vector<float> floatsDe(const char* dados, int bytes)
{
    std::vector<float> v(static_cast<std::size_t>(bytes) / sizeof(float));
    std::memcpy(v.data(), dados, v.size() * sizeof(float));
    return v;
}

// Média dos canais 0..nCanais−1 do buffer em `saida` (n amostras). Audio thread: sem alocação.
void mediaCanais(const juce::AudioBuffer<float>& buffer, int nCanais, int n, float* saida) noexcept
{
    std::copy_n(buffer.getReadPointer(0), n, saida);
    for (int ch = 1; ch < nCanais; ++ch)
    {
        const float* x = buffer.getReadPointer(ch);
        for (int i = 0; i < n; ++i)
            saida[i] += x[i];
    }
    if (nCanais > 1)
    {
        const float k = 1.0f / static_cast<float>(nCanais);
        for (int i = 0; i < n; ++i)
            saida[i] *= k;
    }
}
} // namespace

CIPHRAProcessor::CIPHRAProcessor()
    : juce::AudioProcessor(BusesProperties()
                               .withInput("Sidechain", juce::AudioChannelSet::stereo(), false) // ADR-024
                               .withOutput("Saida", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "CIPHRA", plugin::criarLayout()),
      moldes_(std::make_unique<comum::TriploBuffer<queda::Molde>>()),
      imagens_(std::make_unique<comum::TriploBuffer<tinta::ImageTable>>()),
      amostras_(std::make_unique<comum::TriploBuffer<golpe::Amostra>>()),
      agendador_(std::make_unique<queda::Agendador>()),
      pool_(std::make_unique<golpe::PoolVozes>()),
      escrita_(std::make_unique<tinta::Escrita>()),
      fundicao_(std::make_unique<fundicao::Fundicao>()),
      imagensMedidor_(std::make_unique<comum::TriploBuffer<tinta::ImageTable>>()),
      medidor_(std::make_unique<medidor::Medidor>()),
      imagensUi_(std::make_unique<comum::TriploBuffer<tinta::ImageTable>>())
{
    // ADR-032 (RT-21, plano 06-01): o wrapperType é fixado pelo AudioProcessor antes deste corpo.
    midiOutPermitido_ = wrapperType != wrapperType_Standalone;
    {
        auto modelo = std::make_unique<tinta::ImageTable>(); // 512 KB: fora da pilha
        imagensUi_->prepare(*modelo); // uma vez só: o leitor (LUPA) pode existir antes do prepareToPlay (RT-02)
    }
    ponte_.ligar(apvts_);
    carregarPadroes();
}

CIPHRAProcessor::~CIPHRAProcessor()
{
    medidor_->parar();
    fundicao_->parar();
}

CIPHRAProcessor::FonteImagem CIPHRAProcessor::imagemPadrao()
{
    // Padrão do plano 05-01 (D2, ADR-023): rosto64 procedural (ADR-013), 64 × 64.
    return {floatsDe(CiphraDados::rosto64_f32, CiphraDados::rosto64_f32Size), 64, 64, false, {}};
}

CIPHRAProcessor::FonteAmostra CIPHRAProcessor::amostraPadrao()
{
    // Padrão: a amostra de teste do GOLPE, 48 kHz (tests/golden/golpe_amostra_48k.f32).
    return {floatsDe(CiphraDados::golpe_amostra_48k_f32, CiphraDados::golpe_amostra_48k_f32Size), 48000.0, false, {}};
}

void CIPHRAProcessor::carregarPadroes()
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    fonteImagem_ = imagemPadrao();
    fonteAmostra_ = amostraPadrao();
}

void CIPHRAProcessor::enviarFontesParaFundicao()
{
    fundicao_->carregarImagem(fonteImagem_.lum.data(), fonteImagem_.W, fonteImagem_.H);
    fundicao_->carregarAmostra(fonteAmostra_.x.data(), static_cast<int>(fonteAmostra_.x.size()), fonteAmostra_.fs);
}

bool CIPHRAProcessor::carregarImagem(const float* lum, int W, int H)
{
    if (lum == nullptr || W < 1 || H < 1 || W > fundicao::Fundicao::IMAGEM_MAX || H > fundicao::Fundicao::IMAGEM_MAX)
        return false;
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    fonteImagem_.lum.assign(lum, lum + static_cast<std::size_t>(W) * static_cast<std::size_t>(H));
    fonteImagem_.W = W;
    fonteImagem_.H = H;
    fonteImagem_.usuario = true;
    fonteImagem_.nome.clear();
    return fundicao_->carregarImagem(lum, W, H); // a thread da FUNDIÇÃO pega no próximo ciclo (ou após iniciar)
}

bool CIPHRAProcessor::carregarAmostra(const float* x, int n, double fs)
{
    if (x == nullptr || n < 1 || n > golpe::AMOSTRA_MAX || !(fs > 0.0))
        return false;
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    fonteAmostra_.x.assign(x, x + n);
    fonteAmostra_.fs = fs;
    fonteAmostra_.usuario = true;
    fonteAmostra_.nome.clear();
    versaoAmostra_.fetch_add(1, std::memory_order_acq_rel);
    return fundicao_->carregarAmostra(x, n, fs);
}

bool CIPHRAProcessor::carregarImagemUsuario(const std::vector<float>& lum, int C, int R, const juce::String& nome)
{
    // ADR-031 (6): as fileiras do recorte definem tinta.linhas; a imagem chega em C × R e a FUNDIÇÃO não reamostra.
    if (C < 1 || R < 1 || C > tinta::C_MAX || R > tinta::R_MAX ||
        lum.size() != static_cast<std::size_t>(C) * static_cast<std::size_t>(R))
        return false;
    if (auto* p = apvts_.getParameter(plugin::id::tintaLinhas))
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(R)));
    if (!carregarImagem(lum.data(), C, R))
        return false;
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    fonteImagem_.nome = nome;
    return true;
}

bool CIPHRAProcessor::carregarAmostraUsuario(const std::vector<float>& x, double fs, const juce::String& nome)
{
    if (!carregarAmostra(x.data(), static_cast<int>(x.size()), fs))
        return false;
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    fonteAmostra_.nome = nome;
    return true;
}

juce::String CIPHRAProcessor::nomeImagem() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return fonteImagem_.nome;
}

juce::String CIPHRAProcessor::nomeAmostra() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return fonteAmostra_.nome;
}

bool CIPHRAProcessor::amostraDoUsuario() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return fonteAmostra_.usuario;
}

std::vector<float> CIPHRAProcessor::amostraAtual(double& fs) const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    fs = fonteAmostra_.fs;
    return fonteAmostra_.x;
}

int CIPHRAProcessor::getNumPrograms() { return plugin::presets::quantos(); }
int CIPHRAProcessor::numPresets() const { return plugin::presets::quantos(); }
const juce::String CIPHRAProcessor::getProgramName(int indice) { return plugin::presets::nome(indice); }
juce::String CIPHRAProcessor::nomePreset(int i) const { return plugin::presets::nome(i); }

void CIPHRAProcessor::setCurrentProgram(int indice)
{
    // Message thread (o host chama daí). Parâmetros pelo APVTS (setValueNotifyingHost; a ponte aplica no próximo
    // bloco) e cargas do usuário trocadas pelos padrões (ADR-031 (3)); nada toca o audio thread.
    if (indice < 0 || indice >= plugin::presets::quantos())
        return;
    preset_.store(indice, std::memory_order_relaxed);
    plugin::presets::aplicar(apvts_, indice);
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    if (fonteImagem_.usuario || fonteAmostra_.usuario)
    {
        fonteImagem_ = imagemPadrao();
        fonteAmostra_ = amostraPadrao();
        versaoAmostra_.fetch_add(1, std::memory_order_acq_rel);
        enviarFontesParaFundicao();
    }
}

juce::Point<int> CIPHRAProcessor::tamanhoImagem() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return {fonteImagem_.W, fonteImagem_.H};
}

juce::Image CIPHRAProcessor::miniaturaImagem(int lado) const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return plugin::miniaturaDe(fonteImagem_.lum, fonteImagem_.W, fonteImagem_.H, lado);
}

bool CIPHRAProcessor::imagemDoUsuario() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return fonteImagem_.usuario;
}

std::vector<float> CIPHRAProcessor::perfilImagem(int colunas) const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return plugin::perfilColunas(fonteImagem_.lum, fonteImagem_.W, fonteImagem_.H, colunas);
}

double CIPHRAProcessor::duracaoAmostra() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return fonteAmostra_.fs > 0.0 ? static_cast<double>(fonteAmostra_.x.size()) / fonteAmostra_.fs : 0.0;
}

double CIPHRAProcessor::fsAmostra() const
{
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    return fonteAmostra_.fs;
}

fundicao::Contadores CIPHRAProcessor::contadoresFundicao() const noexcept
{
    return fundicao_->contadores();
}

plugin::Alvos CIPHRAProcessor::alvos() noexcept
{
    return {agendador_.get(), pool_.get(), escrita_.get(), fundicao_.get()};
}

void CIPHRAProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    preparado_.store(false, std::memory_order_release); // RT-18
    // Processamento parado (contrato do host): aqui pode alocar. A FUNDIÇÃO para antes de mexer nos triplos
    // buffers (é o único escritor deles) e reinicia depois (RT-02: prepare antes de qualquer leitura).
    fundicao_->parar();
    medidor_->parar(); // leitor único do triplo buffer do Medidor: parado antes do prepare (RT-02)
    const int maxBlock = std::max(1, maximumExpectedSamplesPerBlock);

    moldes_->prepare(queda::Molde{});
    {
        auto modeloImagem = std::make_unique<tinta::ImageTable>();
        imagens_->prepare(*modeloImagem);
        imagensMedidor_->prepare(*modeloImagem);
        auto modeloAmostra = std::make_unique<golpe::Amostra>();
        amostras_->prepare(*modeloAmostra);
    }

    agendador_->prepare(sampleRate, maxBlock, ORCAMENTO_GOLPES);
    agendador_->ligarMoldes(moldes_.get()); // RT-06: só aqui, com o processamento parado
    pool_->prepare(sampleRate, maxBlock);
    pool_->ligarAmostras(amostras_.get());
    escrita_->prepare(sampleRate, maxBlock, 2);
    escrita_->ligarImagem(imagens_.get());
    mono_.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    for (auto& c : sidechain_)
        c.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    portadorMono_.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    saidaMono_.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    lupaMono_.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    saidaMidi_.reset();

    medidor_->prepare(sampleRate, maxBlock);
    medidor_->iniciar(imagensMedidor_.get());
    alimentoUi_.prepare(sampleRate);
    amostrasTotal_ = 0;
    fundicao_->ligarMoldesUi(&alimentoUi_.moldes()); // o mesmo Molde para a trajetória do ROLO (plano 05-06)
    fundicao_->ligarImagensUi(imagensUi_.get());     // a mesma ImageTable para a LUPA (plano 05-07)
    fundicao_->iniciar(moldes_.get(), imagens_.get(), amostras_.get(), imagensMedidor_.get());
    {
        const std::lock_guard<std::mutex> trava(mutexFontes_);
        enviarFontesParaFundicao();
    }
    // Pedidos iniciais e setters: o único produtor (o audio thread) ainda não roda (RT-17).
    ponte_.reiniciar();
    ponte_.aplicar(alvos(), plugin::BPM_SEM_HOST);
    // A ponte acabou de pedir o modo de tinta salvo; reset() o adota sem o crossfade de 50 ms a partir do
    // modo padrão da Escrita (senão toda sessão começaria com 50 ms de troca de modo). Achado no 05-02.
    escrita_->reset();
    ganhoAnterior_ = ponte_.saida().ganhoSaida;
    preparado_.store(true, std::memory_order_release);
}

void CIPHRAProcessor::releaseResources()
{
    preparado_.store(false, std::memory_order_release);
    fundicao_->parar();
    medidor_->parar();
}

bool CIPHRAProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& saida = layouts.getMainOutputChannelSet();
    if (saida != juce::AudioChannelSet::stereo() && saida != juce::AudioChannelSet::mono())
        return false;
    // Sidechain (ADR-024): desligado, mono ou estéreo.
    if (layouts.inputBuses.size() > 1)
        return false;
    if (layouts.inputBuses.size() == 1)
    {
        const auto& sc = layouts.inputBuses.getReference(0);
        return sc.isDisabled() || sc == juce::AudioChannelSet::mono() || sc == juce::AudioChannelSet::stereo();
    }
    return true;
}

void CIPHRAProcessor::preencherTransporte(queda::Transporte& t, double& bpm) noexcept
{
    // SPEC §3.5: PositionInfo uma vez por bloco; todo campo Optional pode faltar.
    bpm = plugin::BPM_SEM_HOST;
    auto* ph = getPlayHead();
    if (ph == nullptr)
        return;
    const auto pos = ph->getPosition();
    if (!pos.hasValue())
        return;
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

void CIPHRAProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals semDenormais; // CLAUDE.md, FTZ/DAZ no adaptador (RT-10)
    const int n = buffer.getNumSamples();
    const int nCanais = std::min(getTotalNumOutputChannels(), buffer.getNumChannels());
    if (n <= 0 || nCanais <= 0)
        return; // base 20 B3/B4: 0 amostras ou sem canais → nada a fazer; MIDI segue intacto
    if (!preparado_.load(std::memory_order_acquire) || n > static_cast<int>(mono_.size()))
    {
        buffer.clear(); // RT-19: fora do contrato (sem prepare ou bloco > maxBlock, base 20 B5): silêncio, nunca lixo
        return;
    }

    const std::int64_t t0Ui = alimentoUi_.inicioBloco(); // 0 sem editor: nada medido (plano 05-06)
    queda::Transporte t;
    double bpm = plugin::BPM_SEM_HOST;
    preencherTransporte(t, bpm);
    ponte_.aplicar(alvos(), bpm, t);
    const auto& s = ponte_.saida();

    if (s.bypass)
    {
        processBlockBypassed(buffer, midi);
        return;
    }

    // ---- MIDI in: note-ons → EventoNota (RT-05: excesso contado) ----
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

    // ---- Sidechain (ADR-024): copiado ANTES de escrever a saída (o host pode entregar entrada e saída nos mesmos
    // canais do buffer). Leitura por índice de canal, sem construir AudioBuffer no audio thread. ----
    const int nSc = getBus(true, 0) != nullptr && getBus(true, 0)->isEnabled()
                        ? std::min(getChannelCountOfBus(true, 0), 2)
                        : 0;
    for (int ch = 0; ch < nSc; ++ch)
    {
        const int idx = getChannelIndexInProcessBlockBuffer(true, 0, ch);
        if (idx < buffer.getNumChannels())
            std::copy_n(buffer.getReadPointer(idx), n, sidechain_[static_cast<std::size_t>(ch)].data());
    }

    // ---- QUEDA → GOLPE ----
    queda::SaidaEventos saidaEventos{eventos_.data(), ORCAMENTO_GOLPES, 0};
    agendador_->process(t, nNotas > 0 ? notas_.data() : nullptr, nNotas, n, &saidaEventos);
    alimentoUi_.golpes(eventos_.data(), saidaEventos.n, amostrasTotal_); // sem editor: retorna sem copiar
    float* mono = mono_.data();
    std::fill_n(mono, n, 0.0f);
    // Voz desligada: o pool segue sem golpes novos (caudas e troca de Amostra continuam), e a saída é zerada.
    pool_->process(eventos_.data(), s.golpeLigado ? saidaEventos.n : 0, mono, n);
    const bool comVoz = s.golpeLigado && s.portador != PORTADOR_SIDECHAIN; // Sidechain: voz muda, MIDI segue
    const bool comSc = s.portador != PORTADOR_GOLPE;
    if (comSc && nSc == 0)
        portadorAusente_.fetch_add(1, std::memory_order_relaxed);

    // ---- Portador nos canais: voz (mono → canais) + sidechain (mono → canais; estéreo → saída mono por média) ----
    for (int ch = 0; ch < nCanais; ++ch)
    {
        float* y = buffer.getWritePointer(ch);
        if (comVoz)
            std::copy_n(mono, n, y);
        else
            std::fill_n(y, n, 0.0f);
        if (comSc && nSc > 0)
        {
            if (nCanais == 1 && nSc == 2)
            {
                const float* a = sidechain_[0].data();
                const float* b = sidechain_[1].data();
                for (int i = 0; i < n; ++i)
                    y[i] += 0.5f * (a[i] + b[i]);
            }
            else
            {
                const float* a = sidechain_[static_cast<std::size_t>(std::min(ch, nSc - 1))].data();
                for (int i = 0; i < n; ++i)
                    y[i] += a[i];
            }
        }
    }
    for (int ch = nCanais; ch < buffer.getNumChannels(); ++ch)
        buffer.clear(ch, 0, n);

    // ---- Medidor (ADR-028): portador antes da TINTA, média dos canais. Só copia com o Medidor ligado. ----
    const bool comMedidor = medidor_->ligado();
    if (comMedidor)
        mediaCanais(buffer, nCanais, n, portadorMono_.data());

    // ---- TINTA ----
    std::array<float*, 2> io{buffer.getWritePointer(0), nCanais > 1 ? buffer.getWritePointer(1) : nullptr};
    escrita_->process(io.data(), std::min(nCanais, 2), n);
    // Saída da TINTA para o Medidor, antes do ganho de saída (a Margem compara com o portador sem ganho), e a
    // posição da imagem no início do bloco (relógio ativo do bloco, ADR-026).
    double p0 = 0.0, dp = 0.0;
    if (comMedidor)
    {
        mediaCanais(buffer, nCanais, n, saidaMono_.data());
        const auto& rel = escrita_->relogio();
        p0 = rel.posicao(escrita_->amostras() - n);
        dp = rel.c / rel.fs;
    }

    // ---- Saída: rampa linear de ganho por bloco [recomendação] (base 16 §3) ----
    for (int ch = 0; ch < nCanais; ++ch)
        buffer.applyGainRamp(ch, 0, n, ganhoAnterior_, s.ganhoSaida);
    ganhoAnterior_ = s.ganhoSaida;

    // ---- Guarda de segurança (ADR-025): saída não finita ou acima de +18 dBFS → bloco em silêncio e TINTA
    // reiniciada (zera BP, LP e fasores). Protege laços de realimentação externos com ganho ≥ −1,5 dB, em que a
    // Substituição diverge (05-02: |1 − Σ H_r| chega a +2,71 dB na borda da banda). Em uso normal nunca dispara. ----
    {
        bool estourou = false;
        for (int ch = 0; ch < nCanais && !estourou; ++ch)
        {
            const float* y = buffer.getReadPointer(ch);
            for (int i = 0; i < n; ++i)
                if (!(std::abs(y[i]) <= LIMIAR_GUARDA)) // pega NaN também
                {
                    estourou = true;
                    break;
                }
        }
        if (estourou)
        {
            for (int ch = 0; ch < nCanais; ++ch)
                buffer.clear(ch, 0, n);
            escrita_->reset();
            guardaAtivada_.fetch_add(1, std::memory_order_relaxed);
            if (comMedidor)
                std::fill_n(saidaMono_.data(), n, 0.0f); // o Medidor vê o silêncio que saiu
        }
    }
    // Desligado: só conta as amostras (ponteiros nulos), sem copiar nada.
    medidor_->empurrar(comMedidor ? portadorMono_.data() : nullptr, comMedidor ? saidaMono_.data() : nullptr, n, p0, dp,
                       s.loop, s.chaveN1);

    // ---- LUPA (plano 05-07): saída final, média dos canais, com o relógio da imagem. Só com editor aberto. ----
    if (alimentoUi_.ligado())
    {
        mediaCanais(buffer, nCanais, n, lupaMono_.data());
        const auto& rel = escrita_->relogio();
        alimentoUi_.lupa(lupaMono_.data(), n, rel.posicao(escrita_->amostras() - n), rel.c / rel.fs, s.loop,
                         amostrasTotal_);
    }

    // ---- MIDI out (R3a, note-off pendente): SaidaMidi, comum ao CIPHRA-Q (plano 05-04) ----
    // ADR-032 (RT-21): no Standalone o MidiBuffer é do AudioProcessorPlayer, que não o reserva (incomingMidi
    // privado, juce_AudioProcessorPlayer.h:146, sem ensureSize): escrever golpes ali pode crescer o buffer no
    // audio thread. Lá o MIDI out fica desligado; VST3 e AU reservam 2048 B (FONTES S2).
    saidaMidi_.escrever(midi, eventos_.data(), saidaEventos.n, n, s.midiOut && midiOutPermitido_);

    alimentoUi_.fimBloco(t0Ui, n, agendador_->rolosAtivos(), ponte_.ultimoLs(), t.disponivel, t.tocando);
    amostrasTotal_ += n;
}

void CIPHRAProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Bypass: silêncio (o plugin é instrumento: não há entrada a repassar); MIDI in segue intacto, e os note-offs
    // pendentes saem (RT-20: nenhuma nota presa).
    buffer.clear();
    saidaMidi_.liberarPendentes(midi);
    // Medidor: o trecho em bypass não entra na janela (só conta as amostras: a lacuna reinicia a janela).
    if (preparado_.load(std::memory_order_acquire))
    {
        medidor_->empurrar(nullptr, nullptr, buffer.getNumSamples(), 0.0, 0.0, false, 16384);
        amostrasTotal_ += buffer.getNumSamples();
    }
}

juce::AudioProcessorParameter* CIPHRAProcessor::getBypassParameter() const
{
    return apvts_.getParameter(plugin::id::saidaBypass);
}

void CIPHRAProcessor::ligarMedidor(bool sim) noexcept
{
    const int antes = leitoresMedidor_.fetch_add(sim ? 1 : -1, std::memory_order_acq_rel);
    medidor_->ligar(antes + (sim ? 1 : -1) > 0);
}

juce::AudioProcessorEditor* CIPHRAProcessor::createEditor()
{
    // O editor liga o Medidor e a alimentação da UI no construtor e desliga no destrutor (ADR-028; plano 05-06):
    // AudioProcessor::editorBeingDeleted não é virtual no JUCE 9.0.5 (juce_AudioProcessor.h:1333, 2026-12-25).
    return new ciphra::plugin::ui::EditorCIPHRA(*this, *this);
}

// ---- CIPHRAProcessor: estado (message thread; nunca o audio thread, SPEC §5) ----

void CIPHRAProcessor::getStateInformation(juce::MemoryBlock& destino)
{
    namespace e = ciphra::plugin::estado;
    e::Conteudo c;
    c.parametros = apvts_.copyState();
    {
        const std::lock_guard<std::mutex> trava(mutexFontes_);
        // Bloco reservado pela ADR-023 (ADR-022: estado de UI); CPUI v3 com os nomes das cargas e o preset (05-08).
        c.ui = plugin::estadoui::escreverUi({tema(), vistaLupa(), fonteImagem_.usuario ? fonteImagem_.nome : juce::String(),
                                             fonteAmostra_.usuario ? fonteAmostra_.nome : juce::String(),
                                             preset_.load(std::memory_order_relaxed)});
        if (fonteImagem_.usuario)
            c.imagem = e::Imagem{fonteImagem_.lum, fonteImagem_.W, fonteImagem_.H};
        if (fonteAmostra_.usuario)
            c.amostra = e::Amostra{fonteAmostra_.x, fonteAmostra_.fs};
    }
    e::escrever(c, destino);
}

void CIPHRAProcessor::setStateInformation(const void* dados, int tamanho)
{
    namespace e = ciphra::plugin::estado;
    juce::String motivo;
    auto c = e::ler(dados, tamanho, motivo);
    if (!c)
    {
        ultimoErroEstado_ = motivo; // nada é aplicado; o estado atual (ou o padrão) fica
        return;
    }
    ultimoErroEstado_.clear();
    // Parâmetros: o APVTS publica nos atômicos; a ponte aplica no próximo bloco (RT-06/07/13/14/16).
    apvts_.replaceState(c->parametros);
    plugin::alinharAoEstado(apvts_); // pluginval: bool/choice com normalizado bruto (plano 06-01)
    const auto ui = plugin::estadoui::lerUi(c->ui); // bloco vazio (estado antigo) → padrão; o editor acompanha
    definirTema(ui.tema);
    definirVistaLupa(ui.lupa);
    preset_.store(ui.preset >= 0 && ui.preset < plugin::presets::quantos() ? ui.preset : 0, std::memory_order_relaxed);
    // Imagem e amostra: do usuário ou o padrão (D2); vão para a FUNDIÇÃO (não RT), que publica por triplo buffer.
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    if (c->imagem)
        fonteImagem_ = {std::move(c->imagem->lum), c->imagem->W, c->imagem->H, true, ui.nomeImagem};
    else
        fonteImagem_ = imagemPadrao();
    if (c->amostra)
        fonteAmostra_ = {std::move(c->amostra->x), c->amostra->fs, true, ui.nomeAmostra};
    else
        fonteAmostra_ = amostraPadrao();
    versaoAmostra_.fetch_add(1, std::memory_order_acq_rel);
    enviarFontesParaFundicao();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CIPHRAProcessor();
}
