#include "Fundicao.h"

#include "ReamostraImagem.h"
#include "golpe/Niveis.h"
#include "queda/Caos.h"
#include "queda/Plano.h"

#include <algorithm>
#include <array>

namespace ciphra::fundicao
{

void Fundicao::iniciar(comum::TriploBuffer<queda::Molde>* moldes, comum::TriploBuffer<tinta::ImageTable>* imagens,
                       comum::TriploBuffer<golpe::Amostra>* amostras,
                       comum::TriploBuffer<tinta::ImageTable>* imagensMedidor, std::chrono::milliseconds periodoPolling)
{
    parar();
    moldes_ = moldes;
    imagens_ = imagens;
    imagensMedidor_ = imagensMedidor;
    amostras_ = amostras;
    periodo_ = std::max(periodoPolling, std::chrono::milliseconds{1});
    // Áreas de trabalho da thread: alocadas aqui (a FUNDIÇÃO pode alocar, mas evita no laço).
    imgRC_.reserve(static_cast<std::size_t>(tinta::R_MAX) * tinta::C_MAX);
    rodando_.store(true, std::memory_order_release);
    thread_ = std::thread([this] { laco(); });
}

void Fundicao::parar()
{
    rodando_.store(false, std::memory_order_release);
    if (thread_.joinable())
        thread_.join();
}

bool Fundicao::carregarImagem(const float* lum, int W, int H)
{
    if (lum == nullptr || W < 1 || H < 1 || W > IMAGEM_MAX || H > IMAGEM_MAX)
        return false;
    const std::lock_guard<std::mutex> trava(mutexPreparo_);
    imgFonte_.assign(lum, lum + static_cast<std::size_t>(W) * static_cast<std::size_t>(H));
    imgW_ = W;
    imgH_ = H;
    ++versaoImagem_;
    return true;
}

bool Fundicao::carregarAmostra(const float* x, int n, double fs)
{
    if (x == nullptr || n < 1 || n > golpe::AMOSTRA_MAX || !(fs > 0.0))
        return false;
    const std::lock_guard<std::mutex> trava(mutexPreparo_);
    amostraFonte_.assign(x, x + n);
    amostraFs_ = fs;
    ++versaoAmostra_;
    return true;
}

Contadores Fundicao::contadores() const noexcept
{
    Contadores c;
    c.pedidos = nPedidos_.load(std::memory_order_relaxed);
    c.coalescidos = nCoalescidos_.load(std::memory_order_relaxed);
    c.construidos = nConstruidos_.load(std::memory_order_relaxed);
    c.recusados = nRecusados_.load(std::memory_order_relaxed);
    c.descartadosFifo = fifoMolde_.descartes() + fifoImagem_.descartes();
    return c;
}

void Fundicao::laco()
{
    auto marcar = [this](Pendente& p, Relogio::time_point agora) {
        nPedidos_.fetch_add(1, std::memory_order_relaxed);
        if (p.ativo)
            nCoalescidos_.fetch_add(1, std::memory_order_relaxed); // o anterior não chega a ser construído
        else
            p.primeiro = agora;
        p.ativo = true;
        p.ultimo = agora;
    };
    while (rodando_.load(std::memory_order_acquire))
    {
        const auto agora = Relogio::now();
        // 1. Drenar pedidos: só o último de cada tipo vale (SPEC §5, coalescer).
        PedidoMolde pm;
        while (fifoMolde_.consumir(pm))
        {
            ultMolde_ = pm;
            marcar(pendMolde_, agora);
        }
        PedidoImagem pi;
        while (fifoImagem_.consumir(pi))
        {
            ultImagem_ = pi;
            temPedidoImagem_ = true;
            marcar(pendImagem_, agora);
        }
        // 2. Cargas da UI: copiar sob o mutex (só threads não RT disputam).
        {
            const std::lock_guard<std::mutex> trava(mutexPreparo_);
            if (versaoImagem_ != versaoImagemVista_)
            {
                versaoImagemVista_ = versaoImagem_;
                imgLocal_ = imgFonte_;
                imgLocalW_ = imgW_;
                imgLocalH_ = imgH_;
                rcR_ = rcC_ = 0; // invalida a reamostragem
                marcar(pendImagem_, agora);
                if (ultMolde_.modo == PedidoMolde::Modo::Caos)
                    marcar(pendMolde_, agora); // MESA depende da imagem
            }
            if (versaoAmostra_ != versaoAmostraVista_)
            {
                versaoAmostraVista_ = versaoAmostra_;
                amostraLocal_ = amostraFonte_;
                amostraLocalFs_ = amostraFs_;
                marcar(pendAmostra_, agora);
            }
        }
        // 3. Construir o que ficou DEBOUNCE sem pedido novo (ou esperou ESPERA_MAX) (ImageTable antes do Molde: a MESA usa a mesma
        //    imagem reamostrada).
        auto vence = [agora](const Pendente& p) {
            return p.ativo && (agora - p.ultimo >= DEBOUNCE || agora - p.primeiro >= ESPERA_MAX);
        };
        if (vence(pendImagem_))
        {
            pendImagem_.ativo = false;
            construirImagem();
        }
        if (vence(pendMolde_))
        {
            pendMolde_.ativo = false;
            construirMolde();
        }
        if (vence(pendAmostra_))
        {
            pendAmostra_.ativo = false;
            construirAmostra();
        }
        std::this_thread::sleep_for(periodo_);
    }
}

bool Fundicao::imagemReamostrada(int R)
{
    if (imgLocal_.empty() || R < 1)
        return false;
    const int C = std::min(imgLocalW_, tinta::C_MAX); // SPEC §5: C ≤ 1024; só reamostra colunas acima disso
    if (rcR_ == R && rcC_ == C)
        return true;
    imgRC_.resize(static_cast<std::size_t>(R) * static_cast<std::size_t>(C));
    if (!reamostrarImagem(imgLocal_.data(), imgLocalW_, imgLocalH_, imgRC_.data(), C, R, tmp_))
        return false;
    rcR_ = R;
    rcC_ = C;
    return true;
}

void Fundicao::construirImagem()
{
    if (imagens_ == nullptr)
        return;
    const int R = ultImagem_.chave.linhas;
    if (R < tinta::R_MIN || R > tinta::R_MAX || !imagemReamostrada(R))
    {
        nRecusados_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    std::array<double, tinta::R_MAX> fases{};
    tinta::fasesDeSemente(ultImagem_.sementeFase, R, fases.data()); // ADR-014 (Positivo)
    // construir não toca na saída se recusar (ImageTable.h): o slot de escrita fica como estava.
    if (!tinta::construir(imgRC_.data(), R, rcC_, ultImagem_.brilho, ultImagem_.chave, fases.data(), imagens_->escrita()))
    {
        nRecusados_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    if (imagensMedidor_ != nullptr)
    {
        imagensMedidor_->escrita() = imagens_->escrita(); // cópia de 512 KB nesta thread, antes de publicar (05-05)
        imagensMedidor_->publicar();
    }
    if (imagensUi_ != nullptr)
    {
        imagensUi_->escrita() = imagens_->escrita(); // idem, para a LUPA (plano 05-07)
        imagensUi_->publicar();
    }
    imagens_->publicar();
    nConstruidos_.fetch_add(1, std::memory_order_relaxed);
}

void Fundicao::construirMolde()
{
    if (moldes_ == nullptr)
        return;
    queda::Molde& m = moldes_->escrita();
    const PedidoMolde& p = ultMolde_;
    if (p.modo == PedidoMolde::Modo::Plana)
    {
        queda::moldePlano(p.e, p.L_s, p.dtMin_s, m); // SPEC §3.1
        if (m.n == 0)
        {
            nRecusados_.fetch_add(1, std::memory_order_relaxed);
            return;
        }
    }
    else
    {
        // MESA (SPEC §3.4): perfil da imagem reamostrada com as fileiras da ImageTable (ou 64, se ainda não
        // houve pedido de imagem). Sem imagem, o Caos é recusado e o molde anterior continua valendo.
        const int R = temPedidoImagem_ ? ultImagem_.chave.linhas : 64;
        queda::PerfilMesa mesa;
        if (!imagemReamostrada(R) || !mesa.construir(imgRC_.data(), rcR_, rcC_, p.amp))
        {
            nRecusados_.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        queda::ParamsCaos pc;
        pc.eBase = p.e;
        pc.beta = p.beta;
        pc.deriva = p.deriva;
        pc.zonas = p.zonas;
        if (!queda::moldeCaos(pc, mesa, queda::x0DeSemente(p.semente), m) || m.n == 0)
        {
            nRecusados_.fetch_add(1, std::memory_order_relaxed);
            return;
        }
    }
    if (moldesUi_ != nullptr)
    {
        moldesUi_->escrita() = m; // cópia trivial nesta thread, antes de publicar (plano 05-06)
        moldesUi_->publicar();
    }
    moldes_->publicar();
    nConstruidos_.fetch_add(1, std::memory_order_relaxed);
}

void Fundicao::construirAmostra()
{
    if (amostras_ == nullptr || amostraLocal_.empty())
        return;
    if (!golpe::construirNiveis(amostraLocal_.data(), static_cast<int>(amostraLocal_.size()), amostraLocalFs_,
                                amostras_->escrita()))
    {
        nRecusados_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    amostras_->publicar();
    nConstruidos_.fetch_add(1, std::memory_order_relaxed);
}

} // namespace ciphra::fundicao
