#include "Agendador.h"

#include "Velocity.h"

#include <algorithm>
#include <cmath>

namespace ciphra::queda
{

// ---------------------------------------------------------------------------------------------
// agendar (SPEC §3.5 itens 4 e 6; equivalente a reference/queda_ref.py `agendar`)
// ---------------------------------------------------------------------------------------------
void agendarMolde(const Molde& m, double L, double q, double grade, bool inverter, double dtMin,
                  Agenda& s) noexcept
{
    const int n = std::min<int>(m.n, K_MAX);
    int c = 0;
    for (int j = 0; j < n; ++j)
    {
        // Invertido: percorre o molde de trás para a frente, para a lista já sair quase ordenada.
        const Golpe& g = m.g[static_cast<std::size_t>(inverter ? n - 1 - j : j)];
        // SPEC §3.5 item 4: t′ = L − t_norm·L (queda_ref: (1 − tn)·L).
        double tf = inverter ? (1.0 - g.t) * L : g.t * L;
        if (grade > 0.0)
        {
            // SPEC §3.5 item 6: t_f = (1−q)·t + q·round(t/G)·G. round() do Python 3 é
            // "metade para par" → std::nearbyint (modo padrão FE_TONEAREST), como em Velocity.h.
            const double tg = std::nearbyint(tf / grade) * grade;
            tf = (1.0 - q) * tf + q * tg;
        }
        // Inserção estável (equivale a list.sort estável do oráculo). Entrada monotônica
        // (round é monotônico e a combinação convexa preserva a ordem) → O(n) na prática.
        int k = c;
        while (k > 0 && s.t[static_cast<std::size_t>(k - 1)] > tf)
        {
            const auto d = static_cast<std::size_t>(k);
            s.t[d] = s.t[d - 1];
            s.v[d] = s.v[d - 1];
            s.x[d] = s.x[d - 1];
            s.zona[d] = s.zona[d - 1];
            --k;
        }
        const auto d = static_cast<std::size_t>(k);
        s.t[d] = tf;
        s.v[d] = g.v;
        s.x[d] = g.x;
        s.zona[d] = g.zona;
        ++c;
    }

    // Fusão: golpe a menos de dtMin do último mantido é absorvido; fica o de maior v
    // (queda_ref.agendar: `if r[1] > out[-1][1]: out[-1] = r`).
    int o = 0;
    for (int i = 0; i < c; ++i)
    {
        const auto si = static_cast<std::size_t>(i);
        if (o > 0 && s.t[si] - s.t[static_cast<std::size_t>(o - 1)] < dtMin)
        {
            if (s.v[si] > s.v[static_cast<std::size_t>(o - 1)])
            {
                const auto d = static_cast<std::size_t>(o - 1);
                s.t[d] = s.t[si];
                s.v[d] = s.v[si];
                s.x[d] = s.x[si];
                s.zona[d] = s.zona[si];
            }
            continue;
        }
        const auto d = static_cast<std::size_t>(o);
        s.t[d] = s.t[si];
        s.v[d] = s.v[si];
        s.x[d] = s.x[si];
        s.zona[d] = s.zona[si];
        ++o;
    }
    s.n = static_cast<std::uint16_t>(o);
}

// ---------------------------------------------------------------------------------------------
// Agendador
// ---------------------------------------------------------------------------------------------
void Agendador::prepare(double fs, int maxBlock, int orcamentoEventos) noexcept
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    maxBlock_ = std::max(0, maxBlock);
    orcamento_ = std::max(0, orcamentoEventos);
    reset();
}

void Agendador::reset() noexcept
{
    for (auto& r : rolos_)
        r.ativo = false;
    nDisparos_ = 0;
    amostra_ = 0;
    tempoValido_ = false;
    tisValido_ = false;
    nAnt_ = 0;
    ultimoAlvo_ = -1.0e300;
    bpmConhecido_ = 120.0;
    sppq_ = 60.0 * fs_ / bpmConhecido_;
    descartados_.store(0, std::memory_order_relaxed);
    atrasados_.store(0, std::memory_order_relaxed);
}

void Agendador::setParametros(const Parametros& p) noexcept
{
    par_ = p;
    // Faixas de PARAMS.md (QUEDA).
    par_.quant = std::clamp(par_.quant, 0.0, 1.0);
    par_.dtMinMs = std::clamp(par_.dtMinMs, 1.0, 20.0);
    par_.duracaoMs = std::clamp(par_.duracaoMs, 20.0, 4000.0);
    par_.duracaoPpq = std::clamp(par_.duracaoPpq, 0.25, 16.0); // 1/16 … 4 compassos de 4/4
    if (!(par_.gradePpq > 0.0))
        par_.gradePpq = 0.0;
}

int Agendador::rolosAtivos() const noexcept
{
    int c = 0;
    for (const auto& r : rolos_)
        c += r.ativo ? 1 : 0;
    return c;
}

std::int64_t Agendador::amostraDe(const Rolo& r, int i) noexcept
{
    // Âncora absoluta, arredondada uma vez por golpe (plano 01-02, revisão: sem somar offsets
    // relativos por bloco, para não acumular erro).
    return r.amostraBase +
           std::llround((r.ag.t[static_cast<std::size_t>(i)] - r.posBase) * r.spu);
}

std::int64_t Agendador::amostraDoPpq(double ppq) const noexcept
{
    return amostraRef_ + std::llround((ppq - ppqRef_) * sppq_);
}

void Agendador::cancelarTransporte() noexcept
{
    for (auto& r : rolos_)
        if (r.ativo && r.origem == Gatilho::Transporte)
            r.ativo = false;
}

void Agendador::disparar(const Disparo& d, std::int64_t pularAntesDe) noexcept
{
    if (moldes_ == nullptr)
        return;
    const Molde& m = moldes_->leitura();

    // Slot: o primeiro livre; senão rouba o mais antigo (menor `inicio`, depois menor índice).
    int slot = -1;
    for (int i = 0; i < ROLOS_MAX; ++i)
        if (!rolos_[static_cast<std::size_t>(i)].ativo)
        {
            slot = i;
            break;
        }
    if (slot < 0)
    {
        slot = 0;
        for (int i = 1; i < ROLOS_MAX; ++i)
            if (rolos_[static_cast<std::size_t>(i)].inicio < rolos_[static_cast<std::size_t>(slot)].inicio)
                slot = i;
    }
    Rolo& r = rolos_[static_cast<std::size_t>(slot)];

    const double bpm = tempoValido_ ? bpmAnt_ : bpmConhecido_;
    const double dtMinS = par_.dtMinMs * 1.0e-3;
    double L, grade, dtMin;
    if (par_.sync)
    {
        // Unidade PPQ: golpes guardados em PPQ (SPEC §3.5 item 2).
        L = par_.duracaoPpq;
        grade = par_.gradePpq;
        dtMin = dtMinS * bpm / 60.0;
        r.spu = 60.0 * fs_ / bpm;
    }
    else
    {
        // Unidade segundo; a grade (em PPQ) vira segundos pelo BPM atual.
        L = par_.duracaoMs * 1.0e-3;
        grade = par_.gradePpq * 60.0 / bpm;
        dtMin = dtMinS;
        r.spu = fs_;
    }
    agendarMolde(m, L, par_.quant, grade, par_.inverter, dtMin, r.ag);

    r.ativo = r.ag.n > 0;
    r.origem = d.origem;
    r.nota = d.nota;
    r.sync = par_.sync;
    r.inicio = d.amostra;
    r.amostraBase = d.amostra;
    r.posBase = 0.0;
    r.idx = 0;
    // Reconstrução após descontinuidade: golpes antes do bloco não saem (SPEC §3.5 item 3).
    while (r.idx < r.ag.n && amostraDe(r, r.idx) < pularAntesDe)
        ++r.idx;
    if (r.idx >= r.ag.n)
        r.ativo = false;
}

void Agendador::emitir(std::int64_t de, std::int64_t ate, int capacidade, SaidaEventos* saida) noexcept
{
    // Intercalação dos rolos ativos em ordem de amostra (empate: menor índice de rolo).
    std::uint64_t atrasados = 0, descartados = 0;
    for (;;)
    {
        int melhor = -1;
        std::int64_t sMelhor = 0;
        for (int i = 0; i < ROLOS_MAX; ++i)
        {
            Rolo& r = rolos_[static_cast<std::size_t>(i)];
            if (!r.ativo)
                continue;
            std::int64_t s = amostraDe(r, r.idx);
            while (s < de) // caiu antes do trecho: pula, nunca dispara atrasado (SPEC §3.5 item 3)
            {
                ++atrasados;
                if (++r.idx >= r.ag.n)
                {
                    r.ativo = false;
                    break;
                }
                s = amostraDe(r, r.idx);
            }
            if (!r.ativo || s >= ate)
                continue;
            if (melhor < 0 || s < sMelhor)
            {
                melhor = i;
                sMelhor = s;
            }
        }
        if (melhor < 0)
            break;

        Rolo& r = rolos_[static_cast<std::size_t>(melhor)];
        const auto k = static_cast<std::size_t>(r.idx);
        if (emitidos_ < capacidade)
        {
            EventoGolpe& e = saida->dados[saida->n++];
            e.offset = static_cast<std::int32_t>(sMelhor - amostra_);
            e.nota = r.nota;
            e.velocity = static_cast<std::uint8_t>(
                velocidadeMidi(r.ag.v[k], par_.peso, par_.curva, par_.faixaDb));
            e.zona = r.ag.zona[k];
            e.v = r.ag.v[k];
            e.x = r.ag.x[k];
            e.indice = static_cast<std::uint8_t>(k); // k < K_MAX = 256
            e.rolo = static_cast<std::uint8_t>(melhor);
            ++emitidos_;
        }
        else
        {
            // R3a: orçamento esgotado → descarta os mais novos do bloco e conta (base 20 C5).
            ++descartados;
        }
        if (++r.idx >= r.ag.n)
            r.ativo = false;
    }
    if (atrasados)
        atrasados_.fetch_add(atrasados, std::memory_order_relaxed);
    if (descartados)
        descartados_.fetch_add(descartados, std::memory_order_relaxed);
}

void Agendador::enumerarTransporte(double p0, int n, bool descontinuidade) noexcept
{
    // Passos da máscara de 16 (PARAMS queda.padrao) numa grade de compasso/16 a partir do
    // último início de compasso (SPEC §3.5 item 5). Com Inverter, o rolo começa em alvo − L.
    const double Lppq = par_.sync ? par_.duracaoPpq : par_.duracaoMs * 1.0e-3 * bpmAnt_ / 60.0;
    const double antecipa = par_.inverter ? Lppq : 0.0;
    const double p1 = p0 + static_cast<double>(n) / sppq_;
    const double tLo = p0 + antecipa - (descontinuidade ? Lppq : 0.0) - passoPpq_;
    const double tHi = p1 + antecipa + passoPpq_;
    const std::int64_t s0 = amostra_;
    const std::int64_t s1 = amostra_ + n;

    auto j = static_cast<std::int64_t>(std::ceil((tLo - origemGrade_) / passoPpq_));
    double maiorReconstruido = -1.0e300;
    for (int iter = 0; iter < 1024; ++iter, ++j)
    {
        const double alvo = origemGrade_ + static_cast<double>(j) * passoPpq_;
        if (alvo > tHi)
            break;
        const int bit = static_cast<int>(((j % 16) + 16) % 16);
        if (((par_.padrao >> bit) & 1u) == 0)
            continue;
        const std::int64_t sIni = amostraDoPpq(alvo - antecipa);
        if (sIni < s0)
        {
            if (descontinuidade)
            {
                // Reconstrói o rolo que já devia estar tocando, a partir do PPQ atual.
                disparar({sIni, Gatilho::Transporte, NOTA_TRANSPORTE}, s0);
                maiorReconstruido = std::max(maiorReconstruido, alvo);
            }
            continue;
        }
        if (sIni >= s1)
            continue;
        if (alvo <= ultimoAlvo_ + 1.0e-9) // já disparado (reancoragem por mudança de BPM)
            continue;
        if (nDisparos_ < DISPAROS_MAX)
            disparos_[static_cast<std::size_t>(nDisparos_++)] = {sIni, Gatilho::Transporte, NOTA_TRANSPORTE};
        ultimoAlvo_ = alvo;
    }
    if (descontinuidade && maiorReconstruido > ultimoAlvo_)
        ultimoAlvo_ = maiorReconstruido;
}

void Agendador::process(const Transporte& t, const EventoNota* notas, int nNotas, int n,
                        SaidaEventos* saida) noexcept
{
    n = std::max(0, n);
    if (maxBlock_ > 0)
        n = std::min(n, maxBlock_); // contrato: n ∈ [0, maxBlock] (base 20 B3)
    if (saida != nullptr)
        saida->n = 0;
    const int capacidade = (saida != nullptr && saida->dados != nullptr)
                               ? std::min(std::max(0, saida->capacidade), orcamento_)
                               : 0;
    emitidos_ = 0;
    nDisparos_ = 0;

    if (moldes_ != nullptr)
        moldes_->atualizar(); // início do bloco: troca para o Molde mais novo, se houver

    const std::int64_t s0 = amostra_;

    // ---- 1. Tempo do host (SPEC §3.5 itens 1–3) ----
    const bool parado = t.disponivel && !t.tocando;
    // PPQ não finito ou |PPQ| ≥ 1e9 (≈ 15 anos a 120 BPM) e BPM fora de [1, 1000] contam como
    // campo ausente: evita NaN/inf na âncora e conversões double → int64 fora de faixa
    // (revisão RT da fase 01, RT-04).
    const bool completo = t.disponivel && t.tocando && t.ppq && t.bpm && std::isfinite(*t.ppq) &&
                          std::abs(*t.ppq) < 1.0e9 && *t.bpm >= 1.0 && *t.bpm <= 1000.0;
    bool descont = false, bpmMudou = false, valido = false;
    double p0 = 0.0, bpm = bpmAnt_;

    if (completo)
    {
        valido = true;
        p0 = *t.ppq;
        bpm = *t.bpm;
        if (!tempoValido_)
            descont = true; // início do transporte
        else
        {
            const double pEsp = ppqAnt_ + static_cast<double>(nAnt_) * bpmAnt_ / (60.0 * fs_);
            if (std::abs(p0 - pEsp) * 60.0 * fs_ / bpm > 1.0) // > 1 amostra (SPEC §3.5 item 3)
                descont = true;
            if (t.timeInSamples && tisValido_ && std::llabs(*t.timeInSamples - (tisAnt_ + nAnt_)) > 1)
                descont = true;
            if (bpm != bpmAnt_)
                bpmMudou = true;
        }
        if (t.ppqUltimoCompasso && std::isfinite(*t.ppqUltimoCompasso) &&
            std::abs(*t.ppqUltimoCompasso) < 1.0e9)
        {
            const int num = t.compassoNum.value_or(4);
            const int den = t.compassoDen.value_or(4);
            const double compasso = (num > 0 && den > 0) ? 4.0 * num / den : 4.0;
            passoPpq_ = compasso / 16.0;
            origemGrade_ = *t.ppqUltimoCompasso;
        }
    }
    else if (!parado && tempoValido_)
    {
        // Campo ausente: extrapola pelo contador interno (SPEC §3.5 item 1).
        valido = true;
        p0 = ppqAnt_ + static_cast<double>(nAnt_) * bpmAnt_ / (60.0 * fs_);
        bpm = bpmAnt_;
    }

    if (parado && tempoValido_)
        cancelarTransporte(); // transporte parou: rolos de linha do tempo não ficam presos

    if (valido)
    {
        if (descont || bpmMudou)
        {
            const double novoSppq = 60.0 * fs_ / bpm;
            if (bpmMudou)
            {
                // SPEC §3.5 item 2: BPM do início do bloco. Reancora os rolos sync no ponto atual.
                for (auto& r : rolos_)
                    if (r.ativo && r.sync)
                    {
                        r.posBase += static_cast<double>(s0 - r.amostraBase) / r.spu;
                        r.amostraBase = s0;
                        r.spu = novoSppq;
                    }
            }
            ppqRef_ = p0;
            amostraRef_ = s0;
            sppq_ = novoSppq;
        }
        bpmConhecido_ = bpm;

        // Estado "anterior" atualizado antes do disparo (disparar usa bpmAnt_).
        tempoValido_ = true;
        ppqAnt_ = p0;
        bpmAnt_ = bpm;

        if (descont)
        {
            cancelarTransporte();
            ultimoAlvo_ = -1.0e300;
        }
        if (par_.gatilho == Gatilho::Transporte)
            enumerarTransporte(p0, n, descont);
    }
    else
    {
        tempoValido_ = false;
    }

    if (t.disponivel && t.timeInSamples)
    {
        tisAnt_ = *t.timeInSamples;
        tisValido_ = valido;
    }
    else if (tisValido_)
        tisAnt_ += nAnt_;
    if (!valido)
        tisValido_ = false;
    nAnt_ = n;

    // ---- 2. Gatilhos de nota (SPEC §3.5 item 5) ----
    if (par_.gatilho == Gatilho::Nota && notas != nullptr)
    {
        for (int i = 0; i < nNotas; ++i)
        {
            const EventoNota& e = notas[i];
            if (e.velocidade == 0 || e.offset < 0 || e.offset >= n)
                continue;
            if (nDisparos_ >= DISPAROS_MAX)
                break;
            // Inserção estável por offset (a entrada já costuma vir ordenada).
            int k = nDisparos_++;
            const std::int64_t s = s0 + e.offset;
            while (k > 0 && disparos_[static_cast<std::size_t>(k - 1)].amostra > s)
            {
                disparos_[static_cast<std::size_t>(k)] = disparos_[static_cast<std::size_t>(k - 1)];
                --k;
            }
            disparos_[static_cast<std::size_t>(k)] = {s, Gatilho::Nota, e.nota};
        }
    }

    // ---- 3. Emissão em trechos separados pelos gatilhos (sample-accurate, AC-Q2) ----
    std::int64_t de = s0;
    for (int i = 0; i < nDisparos_; ++i)
    {
        const Disparo& d = disparos_[static_cast<std::size_t>(i)];
        emitir(de, d.amostra, capacidade, saida);
        disparar(d, d.amostra);
        de = d.amostra;
    }
    emitir(de, s0 + n, capacidade, saida);

    amostra_ = s0 + n;
}

} // namespace ciphra::queda
