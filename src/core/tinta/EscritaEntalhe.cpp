#include "EscritaEntalhe.h"

#include "Chave.h"

#include <algorithm>

namespace ciphra::tinta
{

void EscritaEntalhe::prepare(double fs, int maxBlock, int nCanais) noexcept
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    maxBlock_ = std::max(0, maxBlock);
    nCanais_ = std::clamp(nCanais, 0, BancoBP::CANAIS_MAX);
    linhasBanco_ = 0; // força reconfigurar com o fs novo
    reset();
}

void EscritaEntalhe::reset() noexcept
{
    n_ = 0;
    env_.invalidar();
    bp_.reset();
}

bool EscritaEntalhe::setColunasPorS(double c) noexcept
{
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO; // SPEC §4.2
    if (!colunasValidas(c, deltaMax))
        return false;
    c_ = c;
    return true;
}

bool EscritaEntalhe::setBanda(double B) noexcept
{
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO;
    if (!(B >= 1.0) || B > 0.5 * deltaMax) // PARAMS tinta.banda_bp: 1..δ/2
        return false;
    B_ = B;
    return true;
}

void EscritaEntalhe::aplicarTabela(const ImageTable& t) noexcept
{
    env_.invalidar();
    const double b = std::min(B_, 0.5 * t.delta); // SPEC §4.4: B ≤ δ/2
    bool mesma = t.linhas == linhasBanco_ && b == bBanco_;
    for (int r = 0; mesma && r < t.linhas; ++r)
        mesma = t.freq[r] == freqBanco_[r];
    if (mesma)
        return; // só amplitudes: filtros seguem contínuos
    // Linhas novas: coeficientes novos e estado zerado (descontinuidade, como RT-08; fade na fase 05).
    if (!bp_.configurar(t.freq.data(), t.linhas, b, fs_))
    {
        linhasBanco_ = 0;
        return;
    }
    bp_.reset();
    linhasBanco_ = t.linhas;
    bBanco_ = b;
    for (int r = 0; r < t.linhas; ++r)
        freqBanco_[r] = t.freq[r];
}

void EscritaEntalhe::process(float* const* io, int nCanais, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);
    if (imagens_ != nullptr && imagens_->atualizar())
        aplicarTabela(imagens_->leitura());
    const ImageTable* t = imagens_ != nullptr ? &imagens_->leitura() : nullptr;
    if (t != nullptr && t->linhas > 0 && (t->linhas != linhasBanco_ || std::min(B_, 0.5 * t->delta) != bBanco_))
        aplicarTabela(*t); // primeira tabela depois de prepare, ou B mudou
    if (t == nullptr || t->linhas == 0 || linhasBanco_ == 0 || n == 0 || io == nullptr)
    {
        n_ += n;
        return;
    }

    const double c = std::min(c_, 0.5 * t->delta); // SPEC §4.3
    const int nc = std::min(nCanais, nCanais_);
    const int R = linhasBanco_;
    int i = 0;
    while (i < n)
    {
        const std::int64_t abs = n_ + i;
        const std::int64_t g = abs - (abs % PASSO_CONTROLE); // grade absoluta (SPEC §4.6)
        env_.pontos(*t, c, fs_, g);
        const int k0 = static_cast<int>(abs - g);
        const int len = std::min(n - i, PASSO_CONTROLE - k0);
        const double* eA = env_.envA();
        const double* dE = env_.denv();
        for (int j = 0; j < len; ++j)
        {
            const double k = static_cast<double>(k0 + j);
            for (int r = 0; r < R; ++r)
                peso_[r] = eA[r] + k * dE[r];
            for (int ch = 0; ch < nc; ++ch)
            {
                float* x = io[ch];
                if (x == nullptr)
                    continue;
                const double xi = x[i + j];
                x[i + j] = static_cast<float>(xi - bp_.amostraPonderada(ch, xi, peso_.data()));
            }
        }
        i += len;
    }
    for (int ch = 0; ch < nc; ++ch)
        bp_.limparEstadosPequenos(ch); // AC-RT4: sem denormais mesmo sem FTZ (BancoBP.h)
    n_ += n;
}

} // namespace ciphra::tinta
