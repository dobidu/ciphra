#include "PoolVozes.h"

#include <algorithm>
#include <cmath>

namespace ciphra::golpe
{

void PoolVozes::prepare(double fs, int maxBlock) noexcept
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    maxBlock_ = std::max(0, maxBlock);
    for (auto& v : vozes_)
        v.prepare(fs_);
    reset();
}

void PoolVozes::reset() noexcept
{
    for (auto& v : vozes_)
        v.reset();
    ordem_.fill(0);
    indice_ = 0;
    trocaPendente_ = false;
    roubos_.store(0, std::memory_order_relaxed);
    descartados_.store(0, std::memory_order_relaxed);
}

int PoolVozes::ativas() const noexcept
{
    int c = 0;
    for (const auto& v : vozes_)
        c += v.ativa() ? 1 : 0;
    return c;
}

void PoolVozes::disparar(const queda::EventoGolpe& e) noexcept
{
    const std::uint64_t k = indice_++; // índice conta todos os golpes, inclusive descartados (AC-2)
    if (!par_.ligado || amostras_ == nullptr)
        return;
    if (trocaPendente_)
    {
        // ADR-016 item 4 (emenda RT-12): durante a troca, golpes novos são descartados e contados,
        // para o pool esvaziar em ≤ 1 ms e a troca acontecer no bloco seguinte.
        descartados_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    const Amostra& a = amostras_->leitura();
    if (a.comprimento < 1)
        return; // nada publicado ainda

    // Vozes audíveis = ativas e não soltando. Se já há 32, rouba a mais antiga (SPEC §3.6).
    int audiveis = 0, maisAntiga = -1;
    for (int i = 0; i < SLOTS; ++i)
    {
        const auto& v = vozes_[static_cast<std::size_t>(i)];
        if (v.ativa() && !v.soltando())
        {
            ++audiveis;
            if (maisAntiga < 0 || ordem_[static_cast<std::size_t>(i)] < ordem_[static_cast<std::size_t>(maisAntiga)])
                maisAntiga = i;
        }
    }
    if (audiveis >= VOZES && maisAntiga >= 0)
    {
        vozes_[static_cast<std::size_t>(maisAntiga)].soltar();
        roubos_.fetch_add(1, std::memory_order_relaxed);
    }
    int livre = -1;
    for (int i = 0; i < SLOTS && livre < 0; ++i)
        if (!vozes_[static_cast<std::size_t>(i)].ativa())
            livre = i;
    if (livre < 0)
    {
        descartados_.fetch_add(1, std::memory_order_relaxed); // base 20 C5: descartar e contar
        return;
    }

    const VariacaoGolpe g = variar(par_, k, e.v, fs_);
    ParamsVoz p;
    p.razao = std::exp2(g.cents / 1200.0) * a.fs / fs_; // r relativo à amostra original (Voz.h)
    p.atraso = g.atrasoMs * 0.001 * fs_;
    p.corteHz = g.corteHz;
    p.ganho = g.ganho;
    auto& v = vozes_[static_cast<std::size_t>(livre)];
    v.disparar(&a, p);
    ordem_[static_cast<std::size_t>(livre)] = k;
}

void PoolVozes::tocar(float* saida, int n) noexcept
{
    if (n <= 0)
        return;
    for (auto& v : vozes_)
        if (v.ativa())
            v.process(saida, n);
}

void PoolVozes::process(const queda::EventoGolpe* eventos, int nEventos, float* saida, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);

    // Troca de Amostra só no início do bloco (SPEC §5; ADR-016 item 4).
    if (amostras_ != nullptr)
    {
        if (!trocaPendente_ && amostras_->temNovo())
        {
            trocaPendente_ = true;
            for (auto& v : vozes_)
                v.soltar();
        }
        if (trocaPendente_ && ativas() == 0)
        {
            amostras_->atualizar();
            trocaPendente_ = false;
        }
    }

    int pos = 0;
    if (eventos != nullptr)
        for (int j = 0; j < nEventos; ++j)
        {
            const int off = std::clamp(static_cast<int>(eventos[j].offset), pos, n > 0 ? n - 1 : 0);
            tocar(saida != nullptr ? saida + pos : nullptr, off - pos);
            pos = off;
            disparar(eventos[j]);
        }
    tocar(saida != nullptr ? saida + pos : nullptr, n - pos);
}

} // namespace ciphra::golpe
