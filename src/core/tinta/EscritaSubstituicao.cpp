#include "EscritaSubstituicao.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ciphra::tinta
{

void EscritaSubstituicao::prepare(double fs, int maxBlock, int nCanais)
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    maxBlock_ = std::max(0, maxBlock);
    nCanais_ = std::clamp(nCanais, 0, BancoBP::CANAIS_MAX);
    tinta_ = std::make_unique<double[]>(static_cast<std::size_t>(std::max(1, maxBlock_)));
    linhasBanco_ = 0; // força reconfigurar com o fs novo
    reset();
}

void EscritaSubstituicao::reset() noexcept
{
    n_ = 0;
    env_.invalidar();
    bp_.reset();
    lp_.reset();
    if (linhasBanco_ > 0)
        osc_.reancorar(0);
}

bool EscritaSubstituicao::setColunasPorS(double c) noexcept
{
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO; // SPEC §4.2
    if (!colunasValidas(c, deltaMax))
        return false;
    c_ = c;
    return true;
}

bool EscritaSubstituicao::setBanda(double B) noexcept
{
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO;
    if (!(B >= 1.0) || B > 0.5 * deltaMax) // PARAMS tinta.banda_bp: 1..δ/2
        return false;
    B_ = B;
    return true;
}

void EscritaSubstituicao::aplicarTabela(const ImageTable& t) noexcept
{
    env_.invalidar();
    const double b = std::min(B_, 0.5 * t.delta); // SPEC §4.4: B ≤ δ/2
    bool mesma = t.linhas == linhasBanco_ && b == bBanco_ && t.delta == deltaBanco_;
    for (int r = 0; mesma && r < t.linhas; ++r)
        mesma = t.freq[r] == freqBanco_[r]; // fases de Schroeder dependem só de R (ADR-017)
    if (mesma)
        return; // só amplitudes: filtros e fasores seguem contínuos
    // Linhas, fases, B ou δ novos: coeficientes novos e estados zerados (descontinuidade, RT-15;
    // fade de 50 ms na troca de modo/CHAVE no 04-03/fase 05).
    if (!bp_.configurar(t.freq.data(), t.linhas, b, fs_) || !lp_.configurar(0.25 * t.delta, fs_))
    {
        linhasBanco_ = 0;
        return;
    }
    bp_.reset();
    lp_.reset();
    fasesSchroeder(t.linhas, faseBanco_.data()); // ADR-017: a Substituição ignora t.fase
    osc_.configurar(t, fs_, n_, faseBanco_.data());
    linhasBanco_ = t.linhas;
    bBanco_ = b;
    deltaBanco_ = t.delta;
    for (int r = 0; r < t.linhas; ++r)
        freqBanco_[r] = t.freq[r];
}

void EscritaSubstituicao::process(float* const* io, int nCanais, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);
    if (imagens_ != nullptr && imagens_->atualizar())
        aplicarTabela(imagens_->leitura());
    const ImageTable* t = imagens_ != nullptr ? &imagens_->leitura() : nullptr;
    if (t != nullptr && t->linhas > 0 && (t->linhas != linhasBanco_ || std::min(B_, 0.5 * t->delta) != bBanco_))
        aplicarTabela(*t); // primeira tabela depois de prepare, ou B mudou
    if (t == nullptr || t->linhas == 0 || linhasBanco_ == 0 || n == 0 || io == nullptr || tinta_ == nullptr)
    {
        n_ += n;
        if (linhasBanco_ > 0 && n > 0)
            osc_.reancorar(n_); // tempo andou sem gerar: fasores vão para a amostra nova
        return;
    }

    // Tinta Σ_r E_r·sin(·) do bloco, igual para todos os canais (BancoOsc, envelope na grade absoluta).
    const double c = std::min(c_, 0.5 * t->delta); // SPEC §4.3
    double* ink = tinta_.get();
    int i = 0;
    while (i < n)
    {
        const std::int64_t abs = n_ + i;
        const std::int64_t g = abs - (abs % PASSO_CONTROLE); // grade absoluta (SPEC §4.6)
        env_.pontos(*t, c, fs_, g);
        const int k0 = static_cast<int>(abs - g);
        const int len = std::min(n - i, PASSO_CONTROLE - k0);
        osc_.gerar(env_.envA(), env_.denv(), k0, len, ink + i);
        i += len;
    }
    osc_.renormalizar();

    const int nc = std::min(nCanais, nCanais_);
    const int R = linhasBanco_;
    const double invR = 1.0 / static_cast<double>(R);
    double* s = saidaBP_.data();
    for (int ch = 0; ch < nc; ++ch)
    {
        float* x = io[ch];
        if (x == nullptr)
            continue;
        for (int k = 0; k < n; ++k)
        {
            const double xi = x[k];
            bp_.amostraPorLinha(ch, xi, s);
            double soma = 0.0, soma2 = 0.0;
            for (int r = 0; r < R; ++r)
            {
                soma += s[r];
                soma2 += s[r] * s[r];
            }
            const double lp = lp_.amostra(ch, soma2 * invR);
            const double eBarra = std::sqrt(std::max(lp, 0.0) + 1e-20); // bancobp_ref.substituicao
            x[k] = static_cast<float>(xi - soma + std::numbers::sqrt2 * eBarra * ink[k]);
        }
    }
    for (int ch = 0; ch < nc; ++ch)
    {
        bp_.limparEstadosPequenos(ch); // AC-RT4 (BancoBP.h)
        lp_.limparEstadosPequenos(ch);
    }
    n_ += n;
}

} // namespace ciphra::tinta
