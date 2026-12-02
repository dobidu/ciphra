#include "EscritaPositivo.h"

#include <algorithm>
#include <cmath>

namespace ciphra::tinta
{

void EscritaPositivo::prepare(double fs, int maxBlock, int nCanais)
{
    fs_ = fs;
    relogio_.fs = fs;
    maxBlock_ = std::max(0, maxBlock);
    nCanais_ = std::max(0, nCanais);
    trabalho_ = std::make_unique<double[]>(static_cast<std::size_t>(std::max(1, maxBlock_)));
    linhasBanco_ = 0; // força reconfigurar o banco com o fs novo
    detLo_ = detHi_ = detDelta_ = 0.0;
    reset();
}

void EscritaPositivo::reset() noexcept
{
    n_ = 0;
    relogio_.ancorar(0.0, 0); // p = n·c/fs desde o reset
    env_.invalidar();
    det_.reset();
    if (linhasBanco_ > 0)
        banco_.reancorar(0);
    reancorarPendente_ = false;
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

bool EscritaPositivo::setVeu(double smrDb) noexcept
{
    if (!(smrDb >= -36.0) || smrDb > 6.0) // PARAMS tinta.veu
        return false;
    smrLin_ = std::pow(10.0, smrDb / 20.0);
    return true;
}

bool EscritaPositivo::setPincel(double p) noexcept
{
    if (!(p >= 0.0) || p > 1.0) // PARAMS tinta.pincel
        return false;
    pincel_ = p;
    return true;
}

void EscritaPositivo::aplicarTabela(const ImageTable& t) noexcept
{
    env_.invalidar(); // amplitudes podem ter mudado: recalcula os pontos de controle
    // Detector do VÉU na banda da imagem (só muda se a banda mudar; projeto sem alocação).
    if (t.linhas > 0 && (t.freq[0] != detLo_ || t.freq[t.linhas - 1] != detHi_ || t.delta != detDelta_))
    {
        if (det_.configurar(t.freq[0], t.freq[t.linhas - 1], t.delta, fs_))
        {
            detLo_ = t.freq[0];
            detHi_ = t.freq[t.linhas - 1];
            detDelta_ = t.delta;
        }
        else
            detLo_ = detHi_ = detDelta_ = 0.0;
    }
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

void EscritaPositivo::process(float* const* io, int nCanais, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);

    // Troca de tabela só no início do bloco (SPEC §5; base 20 C3). Com leitor externo, a Escrita faz isso.
    if (!leitorExterno_ && imagens_ != nullptr && imagens_->atualizar())
        aplicarTabela(imagens_->leitura());

    const ImageTable* t = imagens_ != nullptr ? &imagens_->leitura() : nullptr;
    if (t == nullptr || t->linhas == 0 || n == 0 || io == nullptr || trabalho_ == nullptr)
    {
        n_ += n;
        if (linhasBanco_ > 0 && n > 0)
            reancorarPendente_ = true; // RT-09: reancora só quando voltar a gerar (custo R sin/cos uma vez)
        return;
    }
    if (t->linhas != linhasBanco_)
        aplicarTabela(*t); // primeira tabela depois de prepare
    if (reancorarPendente_)
    {
        banco_.reancorar(n_); // tempo andou sem gerar: fasores vão para a amostra nova
        reancorarPendente_ = false;
    }

    const double c = std::min(c_, 0.5 * t->delta); // SPEC §4.3: c ≤ δ/2
    relogio_.mudarC(c, n_); // relógio próprio: mudar c reancora sem salto (ADR-026)
    const RelogioImagem& rel = relogioExt_ != nullptr ? *relogioExt_ : relogio_;
    const bool loop = loopExt_ != nullptr && *loopExt_;
    double* buf = trabalho_.get();
    int i = 0;
    while (i < n)
    {
        const std::int64_t abs = n_ + i;
        const std::int64_t g = abs - (abs % PASSO_CONTROLE); // grade absoluta (n ≥ 0)
        env_.pontos(*t, rel, loop, g);
        const int k0 = static_cast<int>(abs - g);
        const int len = std::min(n - i, PASSO_CONTROLE - k0);
        banco_.gerar(env_.envA(), env_.denv(), k0, len, buf + i);
        i += len;
    }
    banco_.renormalizar();

    const double invRaizR = 1.0 / std::sqrt(static_cast<double>(t->linhas)); // 1/√R, tinta_ref
    const int nc = std::min(nCanais, nCanais_);
    if (veu_)
    {
        // VÉU (ADR-018): G[n] do detector sobre a média dos canais de entrada, antes de somar a tinta.
        int ativos = 0;
        for (int ch = 0; ch < nc; ++ch)
            ativos += io[ch] != nullptr ? 1 : 0;
        const bool pronto = det_.configurado() && t->rmsTinta > 0.0 && ativos > 0;
        const double k = pronto ? smrLin_ / t->rmsTinta * invRaizR : 0.0;
        const double invAtivos = ativos > 0 ? 1.0 / ativos : 0.0;
        for (int i2 = 0; i2 < n; ++i2)
        {
            double xm = 0.0;
            for (int ch = 0; ch < nc; ++ch)
                if (io[ch] != nullptr)
                    xm += io[ch][i2];
            double g = 0.0;
            if (pronto)
            {
                det_.amostra(xm * invAtivos);
                g = ((1.0 - pincel_) * det_.eLento() + pincel_ * det_.eRapido()) * k;
            }
            buf[i2] *= g;
        }
        if (pronto)
            det_.limparEstadosPequenos();
        for (int ch = 0; ch < nc; ++ch)
        {
            float* x = io[ch];
            if (x == nullptr)
                continue;
            for (int kk = 0; kk < n; ++kk)
                x[kk] = static_cast<float>(static_cast<double>(x[kk]) + buf[kk]);
        }
    }
    else
    {
        const double escala = ganho_ * invRaizR;
        for (int ch = 0; ch < nc; ++ch)
        {
            float* x = io[ch];
            if (x == nullptr)
                continue;
            for (int k = 0; k < n; ++k)
                x[k] += static_cast<float>(escala * buf[k]);
        }
    }
    n_ += n;
}

void EscritaPositivo::observar(const float* const* io, int nCanais, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);
    if (!veu_ || !det_.configurado() || io == nullptr || n == 0)
        return;
    const int nc = std::min(nCanais, nCanais_);
    int ativos = 0;
    for (int ch = 0; ch < nc; ++ch)
        ativos += io[ch] != nullptr ? 1 : 0;
    if (ativos == 0)
        return;
    const double invAtivos = 1.0 / ativos;
    for (int k = 0; k < n; ++k)
    {
        double xm = 0.0;
        for (int ch = 0; ch < nc; ++ch)
            if (io[ch] != nullptr)
                xm += io[ch][k];
        det_.amostra(xm * invAtivos);
    }
    det_.limparEstadosPequenos();
}

} // namespace ciphra::tinta
