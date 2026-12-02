#include "Escrita.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>

namespace ciphra::tinta
{

void Escrita::prepare(double fs, int maxBlock, int nCanais)
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    maxBlock_ = std::max(0, maxBlock);
    nCanais_ = std::clamp(nCanais, 0, BancoBP::CANAIS_MAX);
    positivo_.prepare(fs_, maxBlock_, nCanais_);
    positivo_.ligarVeu(true); // ADR-018: o Positivo da Escrita sempre usa o VÉU
    positivo_.usarLeitorExterno(true); // ADR-026: a Escrita é o único leitor do triplo buffer
    positivo_.ligarRelogio(&rel_, &loop_);
    relInt_.fs = relExt_.fs = rel_.fs = fs_;
    rampaSalto_ = std::max(1, static_cast<int>(std::lround(0.025 * fs_))); // ADR-026: 25 ms + 25 ms
    rampaFora_ = std::max(1, static_cast<int>(std::lround(0.05 * fs_)));   // ADR-026: 50 ms
    const std::size_t m = static_cast<std::size_t>(std::max(1, maxBlock_));
    mem_ = std::make_unique<float[]>(8 * m);
    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        in_[ch] = mem_.get() + (0 + ch) * m;
        outVelho_[ch] = mem_.get() + (2 + ch) * m;
        outNovo_[ch] = mem_.get() + (4 + ch) * m;
        outAux_[ch] = mem_.get() + (6 + ch) * m;
    }
    tinta_ = std::make_unique<double[]>(m);
    fadeTotal_ = std::max(1, static_cast<int>(std::lround(0.05 * fs_))); // PARAMS tinta.modo: 50 ms
    linhasBanco_ = 0;
    reset();
}

void Escrita::reset() noexcept
{
    n_ = 0;
    positivo_.reset();
    bp_.reset();
    lp_.reset();
    env_.invalidar();
    tabelaBP_ = nullptr;
    bancoAtivo_ = false;
    oscAncorado_ = false;
    fadeRestante_ = 0;
    modo_ = pedido_;
    velho_ = pedido_;
    // Tempo da tinta (ADR-026): relógios na amostra 0, sem salto nem troca pendente; w definido no 1.º bloco.
    relInt_.ancorar(0.0, 0);
    relExt_.ancorar(0.0, 0);
    externo_ = externoPedido_;
    temPedido_ = false;
    saltoPendente_ = aguardandoChave_ = aguardandoB_ = false;
    chavePendente_ = false;
    B_ = bPedido_;
    w_ = -1.0;
}

void Escrita::ligarImagem(comum::TriploBuffer<ImageTable>* imagens) noexcept
{
    imagens_ = imagens;
    positivo_.ligarImagem(imagens);
    tabelaBP_ = nullptr;
}

bool Escrita::setColunasPorS(double c) noexcept
{
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO; // SPEC §4.2
    if (!colunasValidas(c, deltaMax))
        return false;
    c_ = c;
    return positivo_.setColunasPorS(c);
}

bool Escrita::setBanda(double B) noexcept
{
    const double deltaMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO;
    if (!(B >= 1.0) || B > 0.5 * deltaMax) // PARAMS tinta.banda_bp: 1..δ/2
        return false;
    bPedido_ = B;
    if (w_ < 0.0)
        B_ = B; // antes do primeiro bloco: vale direto (sem rampa)
    return true;
}

int Escrita::estadosSubnormais() const noexcept
{
    int s = positivo_.detector().estadosSubnormais();
    for (int ch = 0; ch < nCanais_; ++ch)
        s += bp_.estadosSubnormais(ch) + lp_.estadosSubnormais(ch);
    return s;
}

void Escrita::aplicarTabelaBP(const ImageTable& t) noexcept
{
    env_.invalidar();
    tabelaBP_ = &t;
    const double b = std::min(B_, 0.5 * t.delta); // SPEC §4.4: B ≤ δ/2
    bool mesma = t.linhas == linhasBanco_ && b == bBanco_ && t.delta == deltaBanco_;
    for (int r = 0; mesma && r < t.linhas; ++r)
        mesma = t.freq[r] == freqBanco_[r];
    if (mesma)
        return; // só amplitudes: filtros e fasores seguem contínuos
    // Linhas, B ou δ novos: coeficientes novos e estados zerados (RT-15, como nos modos isolados).
    if (!bp_.configurar(t.freq.data(), t.linhas, b, fs_) || !lp_.configurar(0.25 * t.delta, fs_))
    {
        linhasBanco_ = 0;
        return;
    }
    bp_.reset();
    lp_.reset();
    fasesSchroeder(t.linhas, faseSch_.data()); // ADR-017
    osc_.configurar(t, fs_, n_, faseSch_.data());
    oscAncorado_ = true;
    linhasBanco_ = t.linhas;
    bBanco_ = b;
    deltaBanco_ = t.delta;
    for (int r = 0; r < t.linhas; ++r)
        freqBanco_[r] = t.freq[r];
}

void Escrita::renderBP(const ImageTable& t, float* const* in, int nc, int n, float* const* outE, float* const* outS) noexcept
{
    auto copiar = [&](float* const* out) {
        if (out == nullptr)
            return;
        for (int ch = 0; ch < nc; ++ch)
            if (in[ch] != nullptr)
                std::memcpy(out[ch], in[ch], static_cast<std::size_t>(n) * sizeof(float));
    };
    if (t.linhas == 0)
    {
        copiar(outE);
        copiar(outS);
        return;
    }
    if (!bancoAtivo_)
    {
        // Núcleo saindo do ócio: parte zerado (frio), como um modo isolado depois de reset.
        bp_.reset();
        lp_.reset();
        env_.invalidar();
        oscAncorado_ = false;
        bancoAtivo_ = true;
        ++reinicios_;
    }
    if (&t != tabelaBP_ || t.linhas != linhasBanco_ || std::min(B_, 0.5 * t.delta) != bBanco_)
        aplicarTabelaBP(t);
    if (linhasBanco_ == 0)
    {
        copiar(outE);
        copiar(outS);
        return;
    }
    if (outS != nullptr && !oscAncorado_)
    {
        osc_.reancorar(n_);
        oscAncorado_ = true;
    }

    const int R = linhasBanco_;
    const double invR = 1.0 / static_cast<double>(R);
    double* ink = tinta_.get();
    double* s = saidaBP_.data();
    int i = 0;
    while (i < n)
    {
        const std::int64_t abs = n_ + i;
        const std::int64_t g = abs - (abs % PASSO_CONTROLE); // grade absoluta (SPEC §4.6)
        env_.pontos(t, rel_, loop_, g); // posição do relógio ativo (ADR-026)
        const int k0 = static_cast<int>(abs - g);
        const int len = std::min(n - i, PASSO_CONTROLE - k0);
        const double* eA = env_.envA();
        const double* dE = env_.denv();
        if (outS != nullptr)
            osc_.gerar(eA, dE, k0, len, ink + i);
        for (int ch = 0; ch < nc; ++ch)
        {
            const float* x = in[ch];
            if (x == nullptr)
                continue;
            for (int j = 0; j < len; ++j)
            {
                const double xi = x[i + j];
                bp_.amostraPorLinha(ch, xi, s);
                double soma = 0.0, soma2 = 0.0;
                for (int r = 0; r < R; ++r)
                {
                    soma += s[r];
                    soma2 += s[r] * s[r];
                }
                // Ē sempre atualizado enquanto o núcleo roda (aquecido para a Substituição).
                const double lp = lp_.amostra(ch, soma2 * invR);
                if (outE != nullptr)
                {
                    const double k = static_cast<double>(k0 + j);
                    double acc = 0.0;
                    for (int r = 0; r < R; ++r)
                        acc += (eA[r] + k * dE[r]) * s[r]; // Σ E_r·BP_r (EscritaEntalhe)
                    outE[ch][i + j] = static_cast<float>(xi - acc);
                }
                if (outS != nullptr)
                {
                    const double eBarra = std::sqrt(std::max(lp, 0.0) + 1e-20); // EscritaSubstituicao
                    outS[ch][i + j] = static_cast<float>(xi - soma + std::numbers::sqrt2 * eBarra * ink[i + j]);
                }
            }
        }
        i += len;
    }
    if (outS != nullptr)
        osc_.renormalizar();
    else
        oscAncorado_ = false; // fasores não andaram: reancorar antes do próximo uso
    for (int ch = 0; ch < nc; ++ch)
    {
        bp_.limparEstadosPequenos(ch); // AC-RT4
        lp_.limparEstadosPequenos(ch);
    }
}

void Escrita::atualizarTempo(const ImageTable* t) noexcept
{
    const bool primeiro = w_ < 0.0;
    // c efetivo (SPEC §4.3: c ≤ δ/2 da tabela atual); o relógio interno integra c (mudar c não salta, ADR-026).
    double c = c_;
    if (t != nullptr && t->linhas > 0)
        c = std::min(c_, 0.5 * t->delta);
    relInt_.mudarC(c, n_);
    relExt_.mudarC(c, n_);

    // Relógio externo: posição do bloco; diferença > meia coluna, ou troca interno ↔ externo, é salto.
    if (externoPedido_ != externo_)
    {
        if (primeiro)
            externo_ = externoPedido_;
        else
            saltoPendente_ = true;
    }
    if (temPedido_ && externoPedido_)
    {
        const double esperado = relExt_.posicao(n_);
        if (primeiro || !externo_)
        {
            if (primeiro)
                relExt_.ancorar(pPedido_, n_);
        }
        else if (std::abs(pPedido_ - esperado) > 0.5)
            saltoPendente_ = true;
        else if (pPedido_ != esperado && !saltoPendente_)
            relExt_.ancorar(pPedido_, n_); // deriva pequena (BPM, arredondamento): segue o host
    }

    // ImageTable: CHAVE nova só com w = 0; mesma CHAVE, direto (a Escrita é o único leitor do triplo buffer).
    if (imagens_ != nullptr && !aguardandoChave_ && imagens_->temNovo())
    {
        if (chavePendente_ && !primeiro)
            aguardandoChave_ = true;
        else if (imagens_->atualizar())
        {
            positivo_.tabelaNova();
            chavePendente_ = false;
        }
    }
    // B novo (zera o banco BP, RT-15): com o núcleo BP parado vale direto; rodando, só com w = 0.
    if (bPedido_ != B_)
    {
        if (primeiro || !bancoAtivo_)
            B_ = bPedido_;
        else
            aguardandoB_ = true;
    }

    // Trocas adiadas: aplicadas no início do bloco em que w já chegou a 0.
    if (!primeiro && w_ <= 0.0 && (saltoPendente_ || aguardandoChave_ || aguardandoB_))
    {
        if (saltoPendente_)
        {
            externo_ = externoPedido_;
            if (externo_ && temPedido_)
                relExt_.ancorar(pPedido_, n_);
            saltoPendente_ = false;
        }
        if (aguardandoChave_)
        {
            if (imagens_->atualizar())
                positivo_.tabelaNova();
            aguardandoChave_ = false;
            chavePendente_ = false;
        }
        if (aguardandoB_)
        {
            B_ = bPedido_;
            aguardandoB_ = false;
        }
    }
    temPedido_ = false;

    // Relógio ativo (cópia); a versão distingue os dois relógios pela paridade (invalida os pontos de controle).
    const RelogioImagem& a = externo_ ? relExt_ : relInt_;
    rel_ = a;
    rel_.versao = a.versao * 2u + (externo_ ? 1u : 0u);
}

void Escrita::aplicarRampa(const ImageTable* t, const std::array<float*, 2>& seco, float* const* io, int nc, int n) noexcept
{
    // y = x + w·(molhado − x), w com rampa linear (ADR-026): 25 ms para trocas pendentes, 50 ms para entrar e sair
    // da imagem. w = 1 deixa o molhado intocado (bit a bit): o padrão não muda.
    const bool temImagem = t != nullptr && t->linhas > 0 && t->colunas > 0;
    const double C = temImagem ? static_cast<double>(t->colunas) : 0.0;
    const bool pendente = saltoPendente_ || aguardandoChave_ || aguardandoB_;
    auto dentro = [&](std::int64_t amostra) {
        if (!temImagem)
            return true;
        const double p = rel_.posicao(amostra);
        return p >= 0.0 && (loop_ || p < C);
    };
    if (w_ < 0.0)
        w_ = (!pendente && dentro(n_)) ? 1.0 : 0.0;
    const double passo = 1.0 / static_cast<double>(pendente ? rampaSalto_ : rampaFora_);
    for (int k = 0; k < n; ++k)
    {
        const double alvo = (!pendente && dentro(n_ + k)) ? 1.0 : 0.0;
        if (w_ < alvo)
            w_ = std::min(alvo, w_ + passo);
        else if (w_ > alvo)
            w_ = std::max(alvo, w_ - passo);
        if (w_ >= 1.0)
            continue;
        for (int ch = 0; ch < nc; ++ch)
        {
            float* y = io[ch];
            const float* x = seco[static_cast<std::size_t>(ch)];
            if (y == nullptr || x == nullptr)
                continue;
            y[k] = static_cast<float>(static_cast<double>(x[k]) + w_ * (static_cast<double>(y[k]) - x[k]));
        }
    }
}

void Escrita::process(float* const* io, int nCanais, int n) noexcept
{
    n = std::clamp(n, 0, maxBlock_);
    const int nc = std::min(nCanais, nCanais_);
    atualizarTempo(imagens_ != nullptr ? &imagens_->leitura() : nullptr);

    if (fadeRestante_ == 0 && pedido_ != modo_)
    {
        velho_ = modo_;
        modo_ = pedido_;
        fadeRestante_ = fadeTotal_;
    }
    const bool fade = fadeRestante_ > 0;
    const bool precisaP = modo_ == ModoEscrita::Positivo || (fade && velho_ == ModoEscrita::Positivo);
    const bool precisaBP = ehBP(modo_) || (fade && ehBP(velho_));

    if (io == nullptr || n == 0 || mem_ == nullptr)
    {
        positivo_.process(nullptr, nc, n); // tempo
        if (n > 0 && w_ < 0.0)
            w_ = 1.0;
        n_ += n;
        if (n > 0)
            oscAncorado_ = false;
        fadeRestante_ = std::max(0, fadeRestante_ - n);
        return;
    }

    // Entrada copiada: os modos escrevem em buffers próprios e a mistura volta para io.
    std::array<float*, 2> in{nullptr, nullptr};
    for (int ch = 0; ch < nc; ++ch)
        if (io[ch] != nullptr)
        {
            in[static_cast<std::size_t>(ch)] = in_[static_cast<std::size_t>(ch)];
            std::memcpy(in_[static_cast<std::size_t>(ch)], io[ch], static_cast<std::size_t>(n) * sizeof(float));
        }

    // Positivo (a troca de ImageTable já foi feita em atualizarTempo).
    std::array<float*, 2> aux{nullptr, nullptr};
    if (precisaP)
    {
        for (int ch = 0; ch < nc; ++ch)
            if (in[static_cast<std::size_t>(ch)] != nullptr)
            {
                aux[static_cast<std::size_t>(ch)] = outAux_[static_cast<std::size_t>(ch)];
                std::memcpy(aux[static_cast<std::size_t>(ch)], in[static_cast<std::size_t>(ch)],
                            static_cast<std::size_t>(n) * sizeof(float));
            }
        positivo_.process(aux.data(), nc, n);
    }
    else
    {
        positivo_.process(nullptr, nc, n);
        positivo_.observar(in.data(), nc, n); // VÉU aquecido
    }

    std::array<float*, 2> novo{nullptr, nullptr}, velho{nullptr, nullptr};
    for (int ch = 0; ch < nc; ++ch)
        if (in[static_cast<std::size_t>(ch)] != nullptr)
        {
            novo[static_cast<std::size_t>(ch)] = outNovo_[static_cast<std::size_t>(ch)];
            velho[static_cast<std::size_t>(ch)] = outVelho_[static_cast<std::size_t>(ch)];
        }

    const ImageTable* t = imagens_ != nullptr ? &imagens_->leitura() : nullptr;
    if (precisaBP)
    {
        float* const* oE = nullptr;
        float* const* oS = nullptr;
        if (modo_ == ModoEscrita::Entalhe)
            oE = novo.data();
        else if (modo_ == ModoEscrita::Substituicao)
            oS = novo.data();
        if (fade && velho_ == ModoEscrita::Entalhe)
            oE = velho.data();
        else if (fade && velho_ == ModoEscrita::Substituicao)
            oS = velho.data();
        if (t != nullptr)
            renderBP(*t, in.data(), nc, n, oE, oS);
        else
            for (float* const* o : {oE, oS})
                if (o != nullptr)
                    for (int ch = 0; ch < nc; ++ch)
                        if (in[static_cast<std::size_t>(ch)] != nullptr)
                            std::memcpy(o[ch], in[static_cast<std::size_t>(ch)], static_cast<std::size_t>(n) * sizeof(float));
    }
    else
    {
        bancoAtivo_ = false; // ocioso: na próxima vez parte frio
        oscAncorado_ = false;
    }
    // Modos sem núcleo BP: Desligada = entrada; Positivo = saída do EscritaPositivo.
    auto preencher = [&](ModoEscrita m, std::array<float*, 2>& out) {
        if (ehBP(m))
            return;
        const std::array<float*, 2>& src = m == ModoEscrita::Positivo ? aux : in;
        for (int ch = 0; ch < nc; ++ch)
            if (out[static_cast<std::size_t>(ch)] != nullptr)
                std::memcpy(out[static_cast<std::size_t>(ch)], src[static_cast<std::size_t>(ch)],
                            static_cast<std::size_t>(n) * sizeof(float));
    };
    preencher(modo_, novo);
    if (fade)
        preencher(velho_, velho);

    // Saída: modo atual, ou crossfade de ganho igual em cosseno elevado durante a troca.
    const int pos0 = fadeTotal_ - fadeRestante_;
    for (int ch = 0; ch < nc; ++ch)
    {
        float* y = io[ch];
        if (y == nullptr)
            continue;
        const float* a = velho[static_cast<std::size_t>(ch)];
        const float* b = novo[static_cast<std::size_t>(ch)];
        for (int k = 0; k < n; ++k)
        {
            const int pos = pos0 + k;
            if (fade && pos < fadeTotal_)
            {
                const double gn = 0.5 - 0.5 * std::cos(std::numbers::pi * pos / fadeTotal_);
                y[k] = static_cast<float>((1.0 - gn) * a[k] + gn * b[k]);
            }
            else
                y[k] = b[k];
        }
    }
    aplicarRampa(t, in, io, nc, n); // ganho de tinta w (ADR-026)
    fadeRestante_ = std::max(0, fadeRestante_ - n);
    n_ += n;
}

} // namespace ciphra::tinta
