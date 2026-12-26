#include "Revelacao.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ciphra::lupa
{

void Revelacao::preparar(double fs, std::size_t capacidade, bool comPosicao)
{
    fs_ = fs > 0.0 ? fs : 48000.0;
    cap_ = std::max<std::size_t>(capacidade, 1);
    comPos_ = comPosicao;
    x_.assign(cap_, 0.0f);
    pos_.assign(comPos_ ? cap_ : 0, 0.0f);
    limpar();
    definirVista(vista_, fixa_);
}

void Revelacao::limpar() noexcept
{
    total_ = 0;
    prox_ = 0;
    primeiro_ = 0;
}

void Revelacao::empurrar(const float* x, std::size_t n, double p0, double dp)
{
    if (x == nullptr || n == 0 || cap_ == 0)
        return;
    if (total_ == 0)
    {
        p0Global_ = p0;
        dpGlobal_ = dp;
    }
    std::size_t ini = 0;
    if (n > cap_) // só as últimas cap_ amostras ficam
    {
        ini = n - cap_;
        total_ += static_cast<std::int64_t>(ini);
    }
    for (std::size_t i = ini; i < n; ++i)
    {
        const auto s = static_cast<std::size_t>(total_ % static_cast<std::int64_t>(cap_));
        x_[s] = x[i];
        if (comPos_)
            pos_[s] = static_cast<float>(p0 + static_cast<double>(i) * dp);
        ++total_;
    }
}

void Revelacao::definirVista(const Vista& v, bool fixaNoInicio)
{
    vista_ = v;
    fixa_ = fixaNoInicio;
    int n = v.n;
    if (n < 2 || (n & (n - 1)) != 0)
        n = N_LUPA[0];
    const bool novoN = n != n_;
    n_ = n;
    hop_ = n / HOP_FRAC;
    const int meio = n / 2;
    kMin_ = std::clamp(static_cast<int>(std::floor(v.fMin * n / fs_)), 0, meio);
    const int kMax = std::clamp(static_cast<int>(std::ceil(v.fMax * n / fs_)), kMin_, meio);
    nb_ = kMax - kMin_ + 1;
    const double dur = std::min(v.duracaoS, static_cast<double>(cap_) / fs_);
    capQ_ = std::max(1, static_cast<int>(std::floor(dur * fs_ / hop_)));
    if (novoN || static_cast<int>(w_.size()) != n)
    {
        // Hann periódica, como Legibilidade.cpp (scipy get_window com fftbins=True).
        w_.resize(static_cast<std::size_t>(n));
        somaW_ = 0.0;
        for (int k = 0; k < n; ++k)
        {
            w_[static_cast<std::size_t>(k)] = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * k / n);
            somaW_ += w_[static_cast<std::size_t>(k)];
        }
        fft_.preparar(static_cast<std::size_t>(n));
        buf_.assign(static_cast<std::size_t>(n), {});
    }
    m_.assign(static_cast<std::size_t>(capQ_) * static_cast<std::size_t>(nb_), 20.0 * std::log10(EPS_MAG));
    prox_ = 0;
    primeiro_ = 0;
}

std::size_t Revelacao::guardadas() const noexcept
{
    return static_cast<std::size_t>(std::min<std::int64_t>(total_, static_cast<std::int64_t>(cap_)));
}

std::int64_t Revelacao::fimCompleto() const noexcept
{
    return total_ >= n_ ? (total_ - n_) / hop_ + 1 : 0;
}

std::int64_t Revelacao::primeiroDisponivel() const noexcept
{
    const std::int64_t a = total_ - static_cast<std::int64_t>(guardadas());
    return (a + hop_ - 1) / hop_;
}

bool Revelacao::atualizar()
{
    if (n_ == 0 || cap_ == 0)
        return false;
    std::int64_t fim = fimCompleto();
    if (fixa_)
        fim = std::min<std::int64_t>(fim, capQ_);
    std::int64_t ini = std::max(prox_, primeiroDisponivel());
    if (!fixa_)
        ini = std::max<std::int64_t>(ini, fim - capQ_);
    if (ini > prox_) // quadros que saíram do anel ou da vista: a matriz recomeça dali
    {
        primeiro_ = ini;
        prox_ = ini;
    }
    bool mudou = false;
    for (; prox_ < fim; ++prox_)
    {
        calcularQuadro(prox_);
        mudou = true;
    }
    return mudou;
}

void Revelacao::calcularQuadro(std::int64_t j)
{
    const std::int64_t a = j * hop_;
    for (int k = 0; k < n_; ++k)
    {
        const auto s = static_cast<std::size_t>((a + k) % static_cast<std::int64_t>(cap_));
        buf_[static_cast<std::size_t>(k)] = {static_cast<double>(x_[s]) * w_[static_cast<std::size_t>(k)], 0.0};
    }
    fft_.transformar(buf_.data());
    double* linha = m_.data() + static_cast<std::size_t>(j % capQ_) * static_cast<std::size_t>(nb_);
    for (int b = 0; b < nb_; ++b)
        linha[b] = 20.0 * std::log10(std::abs(buf_[static_cast<std::size_t>(kMin_ + b)]) / somaW_ + EPS_MAG);
}

int Revelacao::quadros() const noexcept
{
    const std::int64_t ini = fixa_ ? primeiro_ : std::max<std::int64_t>(primeiro_, prox_ - capQ_);
    return static_cast<int>(std::max<std::int64_t>(0, prox_ - ini));
}

std::int64_t Revelacao::inicioQuadro(int quadro) const noexcept
{
    const std::int64_t ini = fixa_ ? primeiro_ : std::max<std::int64_t>(primeiro_, prox_ - capQ_);
    return (ini + quadro) * hop_;
}

double Revelacao::db(int bin, int quadro) const noexcept
{
    const std::int64_t j = inicioQuadro(quadro) / hop_;
    return m_[static_cast<std::size_t>(j % capQ_) * static_cast<std::size_t>(nb_) + static_cast<std::size_t>(bin)];
}

void Revelacao::medianas(std::vector<float>& saida) const
{
    const int Q = quadros();
    saida.assign(static_cast<std::size_t>(nb_), 0.0f);
    if (Q == 0)
        return;
    std::vector<float> col(static_cast<std::size_t>(Q));
    for (int b = 0; b < nb_; ++b)
    {
        for (int q = 0; q < Q; ++q)
            col[static_cast<std::size_t>(q)] = static_cast<float>(db(b, q));
        // Mediana como numpy.median: média dos dois do meio com Q par.
        const auto meio = col.begin() + Q / 2;
        std::nth_element(col.begin(), meio, col.end());
        float med = *meio;
        if (Q % 2 == 0)
            med = 0.5f * (med + *std::max_element(col.begin(), meio));
        saida[static_cast<std::size_t>(b)] = med;
    }
}

void Revelacao::ultimas(std::size_t len, std::vector<float>& x, std::vector<double>& pos) const
{
    len = std::min(len, guardadas());
    trecho(total_ - static_cast<std::int64_t>(len), len, x, pos);
}

void Revelacao::trecho(std::int64_t ini, std::size_t len, std::vector<float>& x, std::vector<double>& pos) const
{
    x.resize(len);
    pos.resize(len);
    for (std::size_t i = 0; i < len; ++i)
    {
        const auto s = static_cast<std::size_t>((ini + static_cast<std::int64_t>(i)) % static_cast<std::int64_t>(cap_));
        x[i] = x_[s];
        pos[i] = comPos_ ? static_cast<double>(pos_[s])
                         : p0Global_ + static_cast<double>(ini + static_cast<std::int64_t>(i)) * dpGlobal_;
    }
}

} // namespace ciphra::lupa
