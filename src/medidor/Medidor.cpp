#include "Medidor.h"

#include <algorithm>
#include <cmath>

namespace ciphra::medidor
{

namespace
{
// Potência de 2 mais próxima de x (≥ 2). A CHAVE N1 é definida em fs_ref = 48 kHz (PARAMS tinta.chave_n1); noutra fs
// o Medidor lê com a janela de mesma duração arredondada à potência de 2 [recomendação] (a FFT é radix-2).
int potencia2Proxima(double x)
{
    const int e = static_cast<int>(std::lround(std::log2(std::max(x, 2.0))));
    return 1 << std::clamp(e, 1, 20);
}
} // namespace

void Medidor::prepare(double fs, int maxBlock)
{
    (void)maxBlock; // a FIFO é por pedaços de tamanho fixo: qualquer n até maxBlock vira ⌈n/PEDACO⌉ pedaços
    parar();
    fs_ = fs > 0.0 ? fs : 48000.0;
    if (!fifo_)
        fifo_ = std::make_unique<Fifo>(); // 1024 pedaços ≈ 2,1 MB, uma vez por instância
    else
    {
        Pedaco lixo;
        while (fifo_->consumir(lixo)) // thread parada: esta é a única consumidora
        {
        }
    }
    janela_ = static_cast<std::size_t>(std::lround(JANELA_S * fs_));
    passo_ = static_cast<std::size_t>(std::lround(PERIODO_S * fs_));
    anelP_.assign(janela_, 0.0f);
    anelS_.assign(janela_, 0.0f);
    anelPos_.assign(janela_, 0.0);
    linP_.assign(janela_, 0.0f);
    linS_.assign(janela_, 0.0f);
    linPos_.assign(janela_, 0.0);
    // A Margem só é definida a 48 kHz (Kabal §2.1). Noutra fs fica inválida [pendente: reamostrar para 48 kHz].
    if (std::fabs(fs_ - analise::margem::FS) < 1e-9)
    {
        if (!margem_)
            margem_ = std::make_unique<analise::Margem>();
    }
    else
        margem_.reset();
    escrita_ = cheio_ = desdeCalculo_ = 0;
    esperado_ = -1;
    estavaLigado_ = false;
    nProd_.store(0, std::memory_order_release);
    publicar(Numeros{});
}

void Medidor::iniciar(comum::TriploBuffer<tinta::ImageTable>* imagens, std::chrono::milliseconds periodo)
{
    parar();
    imagens_ = imagens;
    periodo_ = std::max(periodo, std::chrono::milliseconds{1});
    rodando_.store(true, std::memory_order_release);
    thread_ = std::thread([this] { laco(); });
}

void Medidor::parar()
{
    rodando_.store(false, std::memory_order_release);
    if (thread_.joinable())
        thread_.join();
}

void Medidor::empurrar(const float* portador, const float* saida, int n, double p0, double dp, bool loop, int n1) noexcept
{
    if (n <= 0)
        return;
    const std::int64_t base = nProd_.load(std::memory_order_relaxed); // só este thread escreve
    nProd_.store(base + n, std::memory_order_release);
    if (!ligado_.load(std::memory_order_relaxed) || !fifo_ || portador == nullptr || saida == nullptr)
        return;
    for (int ini = 0; ini < n; ini += PEDACO)
    {
        Pedaco p;
        p.n = std::min(PEDACO, n - ini);
        std::copy_n(portador + ini, p.n, p.portador.data());
        std::copy_n(saida + ini, p.n, p.saida.data());
        p.n0 = base + ini;
        p.p0 = p0 + static_cast<double>(ini) * dp;
        p.dp = dp;
        p.n1 = n1;
        p.loop = loop;
        fifo_->enviar(p); // cheia: descarta o novo e conta (base 20 C5); a lacuna reinicia a janela na thread
    }
}

void Medidor::laco()
{
    while (rodando_.load(std::memory_order_acquire))
    {
        drenar();
        if (ligado_.load(std::memory_order_acquire) && cheio_ >= janela_ && desdeCalculo_ >= passo_ && janela_ > 0)
            calcular();
        std::this_thread::sleep_for(periodo_);
    }
}

void Medidor::drenar()
{
    if (!fifo_)
        return;
    const bool lig = ligado_.load(std::memory_order_acquire);
    if (lig && !estavaLigado_)
    {
        esperado_ = -1; // ligou: janela nova
        publicar(Numeros{});
    }
    estavaLigado_ = lig;
    Pedaco p;
    // Limitado: no máximo FIFO_N itens por passada (o produtor pode seguir enchendo; base 20 A3).
    for (std::size_t k = 0; k < FIFO_N && fifo_->consumir(p); ++k)
    {
        if (!lig)
            continue; // desligado: descarta sem calcular
        if (esperado_ < 0 || p.n0 != esperado_)
        {
            // Lacuna (descarte na FIFO, ou janela nova): recomeça a encher.
            escrita_ = cheio_ = desdeCalculo_ = 0;
        }
        for (int i = 0; i < p.n; ++i)
        {
            anelP_[escrita_] = p.portador[static_cast<std::size_t>(i)];
            anelS_[escrita_] = p.saida[static_cast<std::size_t>(i)];
            anelPos_[escrita_] = p.p0 + static_cast<double>(i) * p.dp;
            escrita_ = escrita_ + 1 == janela_ ? 0 : escrita_ + 1;
        }
        cheio_ = std::min(cheio_ + static_cast<std::size_t>(p.n), janela_);
        desdeCalculo_ += static_cast<std::size_t>(p.n);
        esperado_ = p.n0 + p.n;
        n1_ = p.n1;
        loop_ = p.loop;
    }
}

void Medidor::calcularJanela(const float* portador, const float* saida, const double* pos, std::size_t len, double fs,
                             int n1, bool loop, const tinta::ImageTable* t, analise::Legibilidade& leg,
                             analise::Margem* margem, Numeros& out)
{
    out.valido = true;
    out.rhoValido = false;
    out.margemValida = false;
    if (t != nullptr && t->linhas > 0 && t->colunas > 0)
    {
        const int R = t->linhas, C = t->colunas;
        std::vector<double> I(static_cast<std::size_t>(R) * static_cast<std::size_t>(C));
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c)
                I[static_cast<std::size_t>(r) * static_cast<std::size_t>(C) + static_cast<std::size_t>(c)] = t->amp(c, r);
        analise::Leitura l;
        const int nLeg = potencia2Proxima(n1 * fs / 48000.0);
        const int nOc = potencia2Proxima(N2 * fs / 48000.0);
        // ρ₁ com a CHAVE (hop N1/8) e ρ₂ na janela comum (hop N2/4), como o AC-T4 (test_tinta_substituicao.cpp).
        if (leg.ler(saida, len, fs, nLeg, 8, t->freq.data(), R, pos, loop, C, l))
        {
            int presentes = 0;
            for (int k : l.conta)
                presentes += k > 0 ? 1 : 0;
            out.rho1 = analise::Legibilidade::rho(l, I.data());
            if (presentes > 0 && leg.ler(saida, len, fs, nOc, 4, t->freq.data(), R, pos, loop, C, l))
            {
                out.rho2 = analise::Legibilidade::rho(l, I.data());
                out.rhoValido = true;
            }
        }
    }
    if (margem != nullptr)
    {
        // Referência = portador antes da tinta, como no AC-E1a (ADR-028); calibração padrão de 92 dB SPL.
        analise::ResultadoMargem r;
        margem->calcular(portador, saida, len, analise::margem::LP_PADRAO, r);
        const auto num = analise::Margem::numeros(r);
        if (num.valido)
        {
            out.margemP5Db = num.p5Db;
            out.fracaoPerturbada = num.fracao;
            out.margemValida = true;
        }
    }
}

void Medidor::calcular()
{
    const auto t0 = std::chrono::steady_clock::now();
    // Janela linearizada: a amostra mais antiga está em escrita_ (anel cheio).
    const std::size_t a = janela_ - escrita_;
    std::copy_n(anelP_.data() + escrita_, a, linP_.data());
    std::copy_n(anelP_.data(), escrita_, linP_.data() + a);
    std::copy_n(anelS_.data() + escrita_, a, linS_.data());
    std::copy_n(anelS_.data(), escrita_, linS_.data() + a);
    std::copy_n(anelPos_.data() + escrita_, a, linPos_.data());
    std::copy_n(anelPos_.data(), escrita_, linPos_.data() + a);

    const tinta::ImageTable* t = nullptr;
    if (imagens_ != nullptr)
    {
        imagens_->atualizar();
        t = &imagens_->leitura();
    }
    Numeros n;
    calcularJanela(linP_.data(), linS_.data(), linPos_.data(), janela_, fs_, n1_, loop_, t, leg_, margem_.get(), n);
    n.fimJanela = esperado_;
    n.calculo = calculos_.load(std::memory_order_relaxed) + 1;
    desdeCalculo_ = 0;
    publicar(n);
    calculos_.store(n.calculo, std::memory_order_release);
    custoMs_.store(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(),
                   std::memory_order_relaxed);
}

void Medidor::publicar(const Numeros& n) noexcept
{
    // Seqlock (escritor único): ímpar durante a escrita.
    const std::uint32_t s = seq_.load(std::memory_order_relaxed);
    seq_.store(s + 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);
    pValido_.store(n.valido, std::memory_order_relaxed);
    pRhoValido_.store(n.rhoValido, std::memory_order_relaxed);
    pMargemValida_.store(n.margemValida, std::memory_order_relaxed);
    pRho1_.store(n.rho1, std::memory_order_relaxed);
    pRho2_.store(n.rho2, std::memory_order_relaxed);
    pP5_.store(n.margemP5Db, std::memory_order_relaxed);
    pFracao_.store(n.fracaoPerturbada, std::memory_order_relaxed);
    pFim_.store(n.fimJanela, std::memory_order_relaxed);
    pCalculo_.store(n.calculo, std::memory_order_relaxed);
    seq_.store(s + 2, std::memory_order_release);
}

Numeros Medidor::numeros() const noexcept
{
    Numeros n;
    for (;;) // leitor não RT; o escritor só segura o seqlock por algumas stores
    {
        const std::uint32_t s1 = seq_.load(std::memory_order_acquire);
        if (s1 & 1u)
        {
            std::this_thread::yield();
            continue;
        }
        n.valido = pValido_.load(std::memory_order_relaxed);
        n.rhoValido = pRhoValido_.load(std::memory_order_relaxed);
        n.margemValida = pMargemValida_.load(std::memory_order_relaxed);
        n.rho1 = pRho1_.load(std::memory_order_relaxed);
        n.rho2 = pRho2_.load(std::memory_order_relaxed);
        n.margemP5Db = pP5_.load(std::memory_order_relaxed);
        n.fracaoPerturbada = pFracao_.load(std::memory_order_relaxed);
        n.fimJanela = pFim_.load(std::memory_order_relaxed);
        n.calculo = pCalculo_.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (seq_.load(std::memory_order_relaxed) == s1)
            return n;
    }
}

} // namespace ciphra::medidor
