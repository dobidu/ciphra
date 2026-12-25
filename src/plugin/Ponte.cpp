#include "Ponte.h"

#include "Parametros.h"
#include "comum/Exato.h"

#include <algorithm>
#include <cmath>

namespace ciphra::plugin
{

namespace
{
// Ordem = enum Ponte::P.
constexpr const char* IDS[] = {
    id::quedaModo, id::quedaDuracao, id::quedaSync, id::quedaRestituicao, id::quedaPeso, id::quedaDeriva,
    id::quedaMesaAmp, id::quedaMesaBeta, id::quedaQuant, id::quedaGrade, id::quedaCurva, id::quedaFaixaDb,
    id::quedaInverter, id::quedaGatilho, id::quedaPadrao, id::quedaDtMin, id::quedaSemente, id::quedaZonas,
    id::golpeLigado, id::golpeAfinacao, id::golpeVarCents, id::golpeVarInicioMs, id::golpeLpBase, id::golpeLpVel,
    id::golpeGanho,
    id::tintaModo, id::tintaChaveN1, id::tintaM, id::tintaFLo, id::tintaLinhas, id::tintaColunasPorS, id::tintaBrilho,
    id::tintaVeu, id::tintaPincel, id::tintaBandaBp, id::tintaInicio, id::tintaLoop, id::tintaSementeFase,
    id::tintaPortador,
    id::saidaGanho, id::saidaMidi, id::saidaBypass};

constexpr int N1S[] = {8192, 16384, 32768}; // tinta.chave_n1 (PARAMS)

int inteiro(float v) noexcept { return static_cast<int>(std::lround(v)); }
bool ligado(float v) noexcept { return v >= 0.5f; }

bool igual(const fundicao::PedidoMolde& a, const fundicao::PedidoMolde& b) noexcept
{
    using comum::igualExato; // detectar mudança de pedido: igualdade exata intencional (ADR-027)
    return a.modo == b.modo && igualExato(a.e, b.e) && igualExato(a.L_s, b.L_s) && igualExato(a.dtMin_s, b.dtMin_s) &&
           igualExato(a.deriva, b.deriva) && igualExato(a.amp, b.amp) && igualExato(a.beta, b.beta) &&
           a.zonas == b.zonas && a.semente == b.semente;
}

bool igual(const fundicao::PedidoImagem& a, const fundicao::PedidoImagem& b) noexcept
{
    return a.chave.n1 == b.chave.n1 && a.chave.m == b.chave.m && comum::igualExato(a.chave.fLo, b.chave.fLo) &&
           a.chave.linhas == b.chave.linhas && a.brilho == b.brilho && a.sementeFase == b.sementeFase;
}
} // namespace

static_assert(sizeof(IDS) / sizeof(IDS[0]) == 42, "um ID por parâmetro de PARAMS");

void Ponte::ligar(juce::AudioProcessorValueTreeState& apvts)
{
    // Padrões de PARAMS tirados da mesma lista dos layouts: parâmetro ausente (CIPHRA-Q, ADR-027) fica no padrão.
    const auto todos = criarParametros();
    for (int i = 0; i < N_PARAMS; ++i)
    {
        const auto k = static_cast<std::size_t>(i);
        p_[k] = apvts.getRawParameterValue(IDS[i]);
        for (const auto& par : todos)
            if (par->getParameterID() == IDS[i])
                padrao_[k] = par->convertFrom0to1(par->getDefaultValue());
        v_[k] = padrao_[k];
    }
}

void Ponte::aplicar(const Alvos& a, double bpm, const queda::Transporte& t) noexcept
{
    for (int i = 0; i < N_PARAMS; ++i)
    {
        const auto k = static_cast<std::size_t>(i);
        v_[k] = p_[k] != nullptr ? p_[k]->load(std::memory_order_relaxed) : padrao_[k];
    }
    const auto v = [this](P k) noexcept { return v_[static_cast<std::size_t>(k)]; };
    if (!(bpm > 0.0))
        bpm = BPM_SEM_HOST;

    // ---- QUEDA: parâmetros G e SB (cópia trivial a cada bloco; RT-06) ----
    queda::Parametros qp;
    qp.sync = ligado(v(QSync));
    // [pendente] fórmula de compasso: 1 compasso = 4 PPQ (4/4), como no núcleo (README-Queda).
    qp.duracaoPpq = 4.0 * duracaoCompassos(v(QDuracao));
    qp.duracaoMs = duracaoMs(v(QDuracao));
    qp.quant = v(QQuant);
    qp.gradePpq = gradePpq(inteiro(v(QGrade)));
    qp.inverter = ligado(v(QInverter));
    qp.gatilho = inteiro(v(QGatilho)) == 1 ? queda::Gatilho::Transporte : queda::Gatilho::Nota;
    qp.padrao = static_cast<std::uint16_t>(std::clamp(inteiro(v(QPadrao)), 0, 0xFFFF));
    qp.dtMinMs = v(QDtMin);
    qp.peso = v(QPeso);
    qp.curva = v(QCurva);
    qp.faixaDb = v(QFaixaDb);
    if (a.agendador != nullptr)
        a.agendador->setParametros(qp);

    // ---- GOLPE (RT-13) ----
    golpe::ParamsGolpe pg;
    pg.ligado = ligado(v(GLigado));
    pg.afinacaoSt = v(GAfinacao);
    pg.varCents = v(GVarCents);
    pg.varInicioMs = v(GVarInicio);
    pg.lpBase = v(GLpBase);
    pg.lpVel = v(GLpVel);
    pg.ganhoDb = v(GGanho);
    pg.peso = v(QPeso);
    pg.semente = static_cast<std::uint32_t>(std::clamp(inteiro(v(QSemente)), 0, 65535));
    if (a.pool != nullptr)
        a.pool->setParametros(pg);

    // ---- Molde (F): pedido só quando muda (RT-17) ----
    fundicao::PedidoMolde pm;
    pm.modo = inteiro(v(QModo)) == 1 ? fundicao::PedidoMolde::Modo::Caos : fundicao::PedidoMolde::Modo::Plana;
    pm.e = v(QRestituicao);
    pm.L_s = qp.sync ? qp.duracaoPpq * 60.0 / bpm : qp.duracaoMs / 1000.0;
    pm.dtMin_s = qp.dtMinMs / 1000.0;
    pm.deriva = v(QDeriva);
    pm.amp = v(QMesaAmp);
    pm.beta = v(QMesaBeta);
    pm.zonas = std::clamp(inteiro(v(QZonas)), 1, 8);
    pm.semente = static_cast<std::uint64_t>(pg.semente);
    if (a.fundicao != nullptr && (primeira_ || !igual(pm, ultMolde_)))
    {
        a.fundicao->pedirMolde(pm); // FIFO coalescer: se cheia, fica pendente e bombear() empurra
        ultMolde_ = pm;
    }

    // ---- ImageTable (F) ----
    fundicao::PedidoImagem pi;
    pi.chave.n1 = N1S[std::clamp(inteiro(v(TChaveN1)), 0, 2)];
    pi.chave.m = std::clamp(inteiro(v(TM)), 3, 16);
    pi.chave.fLo = v(TFLo);
    pi.chave.linhas = std::clamp(inteiro(v(TLinhas)), tinta::R_MIN, tinta::R_MAX);
    pi.brilho = static_cast<tinta::Brilho>(std::clamp(inteiro(v(TBrilho)), 0, 2));
    pi.sementeFase = static_cast<std::uint64_t>(std::clamp(inteiro(v(TSementeFase)), 0, 65535));
    if (a.fundicao != nullptr && (primeira_ || !igual(pi, ultImagem_)))
    {
        // CHAVE (linhas, f_r, δ) ou fases novas: a Escrita só adota a tabela com o ganho de tinta em 0 (ADR-026,
        // RT-08/RT-15). Só o brilho mudou: mesma CHAVE, adoção direta.
        const bool chaveNova = !primeira_ && (pi.chave.n1 != ultImagem_.chave.n1 || pi.chave.m != ultImagem_.chave.m ||
                                              !comum::igualExato(pi.chave.fLo, ultImagem_.chave.fLo) ||
                                              pi.chave.linhas != ultImagem_.chave.linhas ||
                                              pi.sementeFase != ultImagem_.sementeFase);
        if (chaveNova && a.escrita != nullptr)
            a.escrita->avisarChaveNova();
        a.fundicao->pedirImagem(pi);
        ultImagem_ = pi;
    }

    // ---- Escrita (RT-07, RT-14, RT-16): setters só quando mudam ----
    if (a.escrita != nullptr)
    {
        const int modo = std::clamp(inteiro(v(TModo)), 0, 3);
        if (modo != ultModoTinta_)
        {
            a.escrita->setModo(static_cast<tinta::ModoEscrita>(modo)); // crossfade de 50 ms (04-03)
            ultModoTinta_ = modo;
        }
        // PARAMS: c ≤ δ/2 e B ≤ δ/2 com o δ da CHAVE pedida; a Escrita só confere o teto da janela viável.
        const double meioDelta = 0.5 * pi.chave.delta();
        double c = v(TColunas), B = v(TBanda);
        if (c > meioDelta)
        {
            c = meioDelta;
            limitacoes_.fetch_add(1, std::memory_order_relaxed);
        }
        if (B > meioDelta)
        {
            B = meioDelta;
            limitacoes_.fetch_add(1, std::memory_order_relaxed);
        }
        cTinta_ = c; // c efetivo (≤ δ/2) para a posição do relógio externo
        // Setters só quando o valor muda: igualdade exata intencional (ADR-027).
        const bool cMudou = !comum::igualExato(c, ultC_), bMudou = !comum::igualExato(B, ultB_);
        if (cMudou || cPendente_)
        {
            cPendente_ = !a.escrita->setColunasPorS(c);
            if (cPendente_ && cMudou)
                recusas_.fetch_add(1, std::memory_order_relaxed);
            ultC_ = c;
        }
        if (bMudou || bPendente_)
        {
            bPendente_ = !a.escrita->setBanda(B);
            if (bPendente_ && bMudou)
                recusas_.fetch_add(1, std::memory_order_relaxed);
            ultB_ = B;
        }
        const double veu = v(TVeu), pincel = v(TPincel);
        if (!comum::igualExato(veu, ultVeu))
        {
            if (!a.escrita->setVeu(veu))
                recusas_.fetch_add(1, std::memory_order_relaxed);
            ultVeu = veu;
        }
        if (!comum::igualExato(pincel, ultPincel))
        {
            if (!a.escrita->setPincel(pincel))
                recusas_.fetch_add(1, std::memory_order_relaxed);
            ultPincel = pincel;
        }
    }

    // ---- Tempo da tinta (ADR-024 item 3, ADR-026): com o transporte tocando, posição presa à timeline ----
    if (a.escrita != nullptr)
    {
        a.escrita->setLoop(ligado(v(TLoop)));
        const bool externo = t.disponivel && t.tocando && t.ppq.has_value() && t.bpm.has_value() && *t.bpm > 0.0;
        a.escrita->setRelogioExterno(externo);
        if (externo)
        {
            // Compasso em PPQ pela fórmula do host (4/4 se ausente); tinta.inicio é 1-based.
            // [pendente] BPM variável dentro do trecho: usa o BPM do bloco (exato com BPM constante).
            const int num = t.compassoNum.value_or(4), den = t.compassoDen.value_or(4);
            const double compassoPpq = den > 0 ? 4.0 * num / den : 4.0;
            const double ppqInicio = (std::max(1, inteiro(v(TInicio))) - 1) * compassoPpq;
            const double segundos = (*t.ppq - ppqInicio) * 60.0 / *t.bpm;
            a.escrita->setPosicaoImagem(segundos * cTinta_);
        }
    }

    if (a.fundicao != nullptr)
        a.fundicao->bombear(); // RT-17: uma vez por bloco

    // ---- Saída ----
    saida_.ganhoSaida = static_cast<float>(std::pow(10.0, static_cast<double>(v(SGanho)) / 20.0));
    saida_.midiOut = ligado(v(SMidi));
    saida_.bypass = ligado(v(SBypass));
    saida_.golpeLigado = pg.ligado;
    saida_.portador = std::clamp(inteiro(v(TPortador)), 0, 2);
    saida_.chaveN1 = pi.chave.n1;
    saida_.loop = ligado(v(TLoop));
    primeira_ = false;
}

} // namespace ciphra::plugin
