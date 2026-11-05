#include "EscritaPositivo.h"

#include <algorithm>
#include <cmath>

namespace ciphra::tinta
{

void EscritaPositivo::prepare(double fs, int maxBlock, int nCanais)
{
    fs_ = fs;
    maxBlock_ = std::max(0, maxBlock);
    nCanais_ = std::max(0, nCanais);
    trabalho_ = std::make_unique<double[]>(static_cast<std::size_t>(std::max(1, maxBlock_)));
    linhasBanco_ = 0; // força reconfigurar o banco com o fs novo
    reset();
}

void EscritaPositivo::reset() noexcept
{
    n_ = 0;
    gAtual_ = -1;
    if (linhasBanco_ > 0)
        banco_.reancorar(0);
}

bool EscritaPositivo::setColunasPorS(double c) noexcept
{
    // δ máximo de qualquer CHAVE válida = 4·fs_ref/N2/8 (SPEC §4.2) → c ≤ δ_max/2.
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO;
    if (!colunasValidas(c, deltaMax))
        return false;
    c_ = c;
    return true;
}

void EscritaPositivo::aplicarTabela(const ImageTable& t) noexcept
{
    gAtual_ = -1; // amplitudes podem ter mudado: recalcula os pontos de controle
    bool mesma = t.linhas == linhasBanco_;
    for (int r = 0; mesma && r < t.linhas; ++r)
        mesma = t.freq[r] == freqBanco_[r] && t.fase[r] == faseBanco_[r];
    if (mesma)
        return; // só amplitudes: fasores seguem contínuos
    banco_.configurar(t, fs_, n_);
    linhasBanco_ = t.linhas;
    for (int r = 0; r < t.linhas; ++r)
    {
        freqBanco_[r] = t.freq[r];
        faseBanco_[r] = t.fase[r];
    }
}

void EscritaPositivo::pontosDeControle(const ImageTable& t, double c, std::int64_t g) noexcept
{
    // Reaproveita env(g) do segmento anterior quando a grade avança um passo.
    if (gAtual_ >= 0 && g == gAtual_ + PASSO_CONTROLE && c == cAtual_)
        envA_ = envB_;
    else
        envelopeExato(t, c, fs_, g, envA_.data());
    envelopeExato(t, c, fs_, g + PASSO_CONTROLE, envB_.data());
    for (int r = 0; r < t.linhas; ++r)
        denv_[r] = (envB_[r] - envA_[r]) * (1.0 / PASSO_CONTROLE);
    gAtual_ = g;
    cAtual_ = c;
}

void EscritaPositivo::process(float* const* io, int nCanais, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);

    // Troca de tabela só no início do bloco (SPEC §5; base 20 C3).
    if (imagens_ != nullptr && imagens_->atualizar())
        aplicarTabela(imagens_->leitura());

    const ImageTable* t = imagens_ != nullptr ? &imagens_->leitura() : nullptr;
    if (t == nullptr || t->linhas == 0 || n == 0 || io == nullptr || trabalho_ == nullptr)
    {
        n_ += n;
        if (linhasBanco_ > 0 && n > 0)
            banco_.reancorar(n_); // tempo andou sem gerar: fasores vão para a amostra nova
        return;
    }
    if (t->linhas != linhasBanco_)
        aplicarTabela(*t); // primeira tabela depois de prepare

    const double c = std::min(c_, 0.5 * t->delta); // SPEC §4.3: c ≤ δ/2
    double* buf = trabalho_.get();
    int i = 0;
    while (i < n)
    {
        const std::int64_t abs = n_ + i;
        const std::int64_t g = abs - (abs % PASSO_CONTROLE); // grade absoluta (n ≥ 0)
        if (g != gAtual_ || c != cAtual_)
            pontosDeControle(*t, c, g);
        const int k0 = static_cast<int>(abs - g);
        const int len = std::min(n - i, PASSO_CONTROLE - k0);
        banco_.gerar(envA_.data(), denv_.data(), k0, len, buf + i);
        i += len;
    }
    banco_.renormalizar();

    const double escala = ganho_ / std::sqrt(static_cast<double>(t->linhas)); // 1/√R, tinta_ref
    const int nc = std::min(nCanais, nCanais_);
    for (int ch = 0; ch < nc; ++ch)
    {
        float* x = io[ch];
        if (x == nullptr)
            continue;
        for (int k = 0; k < n; ++k)
            x[k] += static_cast<float>(escala * buf[k]);
    }
    n_ += n;
}

} // namespace ciphra::tinta
