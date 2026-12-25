#include "Margem.h"

#include "Fft.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace ciphra::analise
{

using namespace margem;

namespace
{
double bark(double f) { return 7.0 * std::asinh(f / 650.0); }    // Kabal eq. 9
double barkInv(double z) { return 650.0 * std::sinh(z / 7.0); }  // Kabal eq. 10

// Percentil com interpolação linear (numpy.percentile, método padrão). v ordenado, não vazio.
double percentil(const std::vector<double>& v, double q)
{
    const double h = (static_cast<double>(v.size()) - 1.0) * q / 100.0;
    const std::size_t lo = static_cast<std::size_t>(std::floor(h));
    if (lo + 1 >= v.size())
        return v.back();
    return v[lo] + (h - static_cast<double>(lo)) * (v[lo + 1] - v[lo]);
}

// Razão por passo de banda do ramo inferior do espalhamento (Kabal eq. 21, i < l): 10^(27·(i − l)·Δz/10) =
// R_INF^(l − i). Independe do nível.
const double R_INF = std::pow(10.0, -27.0 * DZ / 10.0);
} // namespace

double ResultadoMargem::nmrDb(Variante v, int quadro, int banda) const
{
    return 10.0 * std::log10(nmr[static_cast<std::size_t>(v)][static_cast<std::size_t>(quadro) * NC + static_cast<std::size_t>(banda)]);
}

double ResultadoMargem::nmrMaxQuadroDb(Variante v, int quadro) const
{
    const auto* p = nmr[static_cast<std::size_t>(v)].data() + static_cast<std::size_t>(quadro) * NC;
    return 10.0 * std::log10(*std::max_element(p, p + NC));
}

Margem::Margem()
{
    // Bandas da versão Básica (Kabal eqs. 11–12). Centro em Bark = média das bordas: interpretação do oráculo
    // (mascaramento_ref.bandas: Kabal imprime a diferença sobre 2; os centros das Figs. 2, 5 e 12 só batem com a média).
    const double zl0 = bark(F_L), zu0 = bark(F_U);
    nBandas_ = static_cast<int>(std::ceil((zu0 - zl0) / DZ));
    if (nBandas_ != NC)
        throw std::logic_error("Margem: número de bandas ≠ 109 (Kabal §2.6)");
    for (int i = 0; i < NC; ++i)
    {
        const double zl = zl0 + i * DZ;
        const double zu = std::min(zl0 + (i + 1) * DZ, zu0);
        fl_[static_cast<std::size_t>(i)] = barkInv(zl);
        fc_[static_cast<std::size_t>(i)] = barkInv(0.5 * (zl + zu));
        fu_[static_cast<std::size_t>(i)] = barkInv(zu);
    }
    // Agrupamento U[i, k]: fração do bin k (largura Fs/NF centrada em k·Fs/NF) dentro da banda i (Kabal eq. 13).
    const double df = FS / NF;
    for (int i = 0; i < NC; ++i)
    {
        auto& f = u_[static_cast<std::size_t>(i)];
        f.peso.clear();
        f.k0 = 0;
        f.k1 = -1;
        for (int k = 0; k < NBINS; ++k)
        {
            const double lo = (k - 0.5) * df, hi = (k + 0.5) * df;
            const double u = std::max(std::min(fu_[static_cast<std::size_t>(i)], hi) - std::max(fl_[static_cast<std::size_t>(i)], lo), 0.0) / df;
            if (u > 0.0)
            {
                if (f.k1 < 0)
                    f.k0 = k;
                // Bins internos com u = 0 não ocorrem (a banda é um intervalo); guarda contígua de k0 a k.
                f.peso.resize(static_cast<std::size_t>(k - f.k0 + 1), 0.0);
                f.peso[static_cast<std::size_t>(k - f.k0)] = u;
                f.k1 = k;
            }
        }
    }
    // Orelha externa e média (Kabal eqs. 6–7); W[0] = 0.
    w_[0] = 0.0;
    for (int k = 1; k < NBINS; ++k)
    {
        const double fk = k * FS / NF / 1000.0;
        const double adb = -2.184 * std::pow(fk, -0.8) + 6.5 * std::exp(-0.6 * (fk - 3.3) * (fk - 3.3)) - 0.001 * std::pow(fk, 3.6);
        w_[static_cast<std::size_t>(k)] = std::pow(10.0, adb / 20.0);
    }
    // Janela de Hann escalada (Kabal eqs. 1, 3): √(8/3)·½·(1 − cos(2πn/(NF − 1))).
    for (int k = 0; k < NF; ++k)
        janela_[static_cast<std::size_t>(k)] = std::sqrt(8.0 / 3.0) * 0.5 * (1.0 - std::cos(2.0 * std::numbers::pi * k / (NF - 1)));

    const double fss = FS / PASSO; // Kabal eq. 29
    for (int i = 0; i < NC; ++i)
    {
        const double fc = fc_[static_cast<std::size_t>(i)];
        ein_[static_cast<std::size_t>(i)] = std::pow(10.0, 1.456 * std::pow(fc / 1000.0, -0.8) / 10.0); // Kabal eqs. 17–18
        // g_m = 10^(−m_dB/10): 3 dB até 12 Bark acima de z_L, 0,25·k·Δz depois (Kabal eqs. 112, 114).
        const double mdb = i <= 12.0 / DZ ? 3.0 : 0.25 * i * DZ;
        gm_[static_cast<std::size_t>(i)] = std::pow(10.0, -mdb / 10.0);
        supConst_[static_cast<std::size_t>(i)] = -24.0 - 230.0 / fc; // Kabal eq. 21, ramo superior sem o termo de nível
        const double tau = TAU_MIN + 100.0 / fc * (TAU_100 - TAU_MIN); // Kabal eq. 32
        alfa_[static_cast<std::size_t>(i)] = std::exp(-1.0 / (fss * tau)); // Kabal eq. 33
    }
    // BS: espalhamento normalizado de um padrão unitário (Kabal eq. 20 com E = 1). O mesmo laço de excitacaoQuadro
    // com eb + EIN = 1 e bs = 1.
    bs_.fill(1.0);
    std::array<double, NC> um{}, eb{};
    for (int i = 0; i < NC; ++i)
        eb[static_cast<std::size_t>(i)] = 1.0 - ein_[static_cast<std::size_t>(i)];
    excitacaoQuadro(eb.data(), um.data());
    bs_ = um;

    buf_.resize(NF);
    quadro_.resize(NF);
    fft_.preparar(NF);
}

double Margem::ganhoGL(double lpDb, double amax)
{
    // Kabal eq. 5: o radical cobre só 3/8, multiplicado por N_F (mascaramento_ref.ganho_gl; com A_max = 32768 dá 3,504).
    return std::pow(10.0, lpDb / 20.0) / (GAMMA_FC * amax / 4.0 * (NF - 1)) * std::sqrt(3.0 / 8.0) * NF;
}

bool Margem::bordaDados(const float* x, std::size_t n, std::size_t& ini, std::size_t& fim, double amax)
{
    // Kabal §5.1, eq. 72: média de |x| em 5 amostras acima de 200/32768·A_max/5 (como np.convolve(|x|, ones(5)/5)).
    const double lim = 200.0 / 32768.0 * amax / 5.0;
    if (x == nullptr || n < 5)
        return false;
    bool achou = false;
    for (std::size_t j = 0; j + 5 <= n; ++j)
    {
        double m = 0.0;
        for (std::size_t t = 0; t < 5; ++t)
            m += std::fabs(static_cast<double>(x[j + t])) * 0.2;
        if (m > lim)
        {
            if (!achou)
                ini = j;
            fim = j + 4;
            achou = true;
        }
    }
    return achou;
}

void Margem::dftQuadro(const double* x, std::complex<double>* X)
{
    for (int k = 0; k < NF; ++k)
        buf_[static_cast<std::size_t>(k)] = {x[k] * janela_[static_cast<std::size_t>(k)], 0.0};
    fft_.transformar(buf_.data());
    for (int k = 0; k < NBINS; ++k)
        X[k] = buf_[static_cast<std::size_t>(k)] / static_cast<double>(NF); // Kabal eq. 4: escala 1/NF
}

double Margem::somaAgrupamentoBin(int k) const
{
    double s = 0.0;
    for (const auto& f : u_)
        if (k >= f.k0 && k <= f.k1)
            s += f.peso[static_cast<std::size_t>(k - f.k0)];
    return s;
}

void Margem::excitacaoQuadro(const double* eb, double* es) const
{
    // Pitch pattern E = Eb + EIN (Kabal eq. 17). Espalhamento em frequência (Kabal eqs. 19–22): S(i, l, E_l) em dB é
    // 27·(i − l)·Δz abaixo (i ≤ l) e (−24 − 230/f_c,l + 2·log10 E_l)·(i − l)·Δz acima (i ≥ l); normalizado pela área
    // A(l) = Σ_i S; soma de potência 0,4. Como o expoente é linear em (i − l), S = razão^(|i − l|): séries geométricas
    // (mesma conta do oráculo, que monta a matriz com 10^(dB/10); difere só no arredondamento, ~1e-13 relativo).
    std::array<double, NC> acc{};
    for (int l = 0; l < NC; ++l)
    {
        const double e = eb[l] + ein_[static_cast<std::size_t>(l)];
        const double sup = supConst_[static_cast<std::size_t>(l)] + 2.0 * std::log10(e);
        const double q = std::pow(10.0, sup * DZ / 10.0); // razão do ramo superior por passo de banda
        double area = 1.0, s = 1.0;
        for (int i = l - 1; i >= 0; --i)
            area += (s *= R_INF);
        s = 1.0;
        for (int i = l + 1; i < NC; ++i)
            area += (s *= q);
        const double coef = std::pow(e / area, 0.4); // (E_l·S/A)^0,4 = (E_l/A)^0,4 · (S^0,4)
        const double rInf4 = std::pow(R_INF, 0.4), q4 = std::pow(q, 0.4);
        acc[static_cast<std::size_t>(l)] += coef;
        s = coef;
        for (int i = l - 1; i >= 0; --i)
            acc[static_cast<std::size_t>(i)] += (s *= rInf4);
        s = coef;
        for (int i = l + 1; i < NC; ++i)
            acc[static_cast<std::size_t>(i)] += (s *= q4);
    }
    for (int i = 0; i < NC; ++i)
        es[i] = std::pow(acc[static_cast<std::size_t>(i)], 1.0 / 0.4) / bs_[static_cast<std::size_t>(i)];
}

void Margem::calcular(const float* ref, const float* teste, std::size_t n, double lpDb, ResultadoMargem& saida)
{
    saida.nQuadros = 0;
    saida.tempo_s.clear();
    for (auto& v : saida.nmr)
        v.clear();
    if (ref == nullptr || teste == nullptr || n == 0)
        return;

    // Último quadro: o que ainda contém mais de meio quadro de dados (Kabal §6.8), início em 0.
    const std::size_t nQuadros = n <= static_cast<std::size_t>(NF / 2)
                                     ? 1
                                     : (n - NF / 2 + PASSO - 1) / PASSO;
    std::size_t b0 = 0, b1 = 0;
    const bool temBorda = bordaDados(ref, n, b0, b1); // Kabal §5.1: borda pela referência
    const double gl = ganhoGL(lpDb);

    std::vector<std::complex<double>> xr(NBINS), xt(NBINS);
    std::array<double, NBINS> peso2{}, pr{}, pt{}, nM{}, nCx{};
    for (int k = 0; k < NBINS; ++k)
        peso2[static_cast<std::size_t>(k)] = (gl * w_[static_cast<std::size_t>(k)]) * (gl * w_[static_cast<std::size_t>(k)]); // eq. 8
    std::array<double, NC> ebRef{}, es{}, ef{}, mascara{};
    ef.fill(0.0); // condição inicial E_f[i, −1] = 0 (Kabal §2.9)

    auto agrupar = [this](const std::array<double, NBINS>& p, int i) {
        const auto& f = u_[static_cast<std::size_t>(i)];
        double s = 0.0;
        for (int k = f.k0; k <= f.k1; ++k)
            s += p[static_cast<std::size_t>(k)] * f.peso[static_cast<std::size_t>(k - f.k0)];
        return std::max(s, E_MIN); // eqs. 14–16 (piso também no ruído: interpretação do oráculo)
    };

    for (std::size_t q = 0; q < nQuadros; ++q)
    {
        const std::size_t ini = q * PASSO;
        for (int lado = 0; lado < 2; ++lado)
        {
            const float* x = lado == 0 ? ref : teste;
            for (int k = 0; k < NF; ++k)
            {
                const std::size_t idx = ini + static_cast<std::size_t>(k);
                quadro_[static_cast<std::size_t>(k)] = idx < n ? static_cast<double>(x[idx]) : 0.0;
            }
            dftQuadro(quadro_.data(), lado == 0 ? xr.data() : xt.data());
        }
        for (int k = 0; k < NBINS; ++k)
        {
            const auto ku = static_cast<std::size_t>(k);
            pr[ku] = peso2[ku] * std::norm(xr[ku]);
            pt[ku] = peso2[ku] * std::norm(xt[ku]);
            nM[ku] = pt[ku] - 2.0 * std::sqrt(pt[ku] * pr[ku]) + pr[ku]; // eq. 115
            nCx[ku] = peso2[ku] * std::norm(xt[ku] - xr[ku]);              // variante C
        }
        for (int i = 0; i < NC; ++i)
            ebRef[static_cast<std::size_t>(i)] = agrupar(pr, i);
        excitacaoQuadro(ebRef.data(), es.data());
        // Espalhamento no tempo: 1.ª ordem com seguidor de subida (Kabal eqs. 30–33), na excitação da referência.
        for (int i = 0; i < NC; ++i)
        {
            const auto iu = static_cast<std::size_t>(i);
            ef[iu] = alfa_[iu] * ef[iu] + (1.0 - alfa_[iu]) * es[iu];
            mascara[iu] = gm_[iu] * std::max(ef[iu], es[iu]); // eq. 114
        }
        const bool sel = temBorda && (ini + NF - 1 >= b0) && (ini <= b1);
        if (!sel)
            continue;
        saida.tempo_s.push_back(static_cast<double>(ini) / FS);
        for (int i = 0; i < NC; ++i)
        {
            const auto iu = static_cast<std::size_t>(i);
            saida.nmr[0].push_back(agrupar(nM, i) / mascara[iu]); // eq. 116
            saida.nmr[1].push_back(agrupar(nCx, i) / mascara[iu]);
        }
        ++saida.nQuadros;
    }
}

Movs Margem::movs(const ResultadoMargem& r, Variante v)
{
    Movs m;
    if (r.nQuadros == 0)
        return m;
    const auto& x = r.nmr[static_cast<std::size_t>(v)];
    double soma = 0.0;
    std::vector<double> nmax(static_cast<std::size_t>(r.nQuadros));
    for (int q = 0; q < r.nQuadros; ++q)
    {
        double sq = 0.0, mx = 0.0;
        for (int i = 0; i < NC; ++i)
        {
            const double y = x[static_cast<std::size_t>(q) * NC + static_cast<std::size_t>(i)];
            sq += y;
            mx = std::max(mx, y);
        }
        soma += sq / NC;
        nmax[static_cast<std::size_t>(q)] = 10.0 * std::log10(mx);
    }
    m.valido = true;
    m.totalNmrDb = 10.0 * std::log10(soma / r.nQuadros); // eq. 117
    for (double d : nmax)
        if (d > LIMIAR_PERTURBADO_DB)
            ++m.quadrosPerturbados;
    m.relDistFrames = static_cast<double>(m.quadrosPerturbados) / r.nQuadros; // eq. 118
    std::sort(nmax.begin(), nmax.end());
    m.nmrMaxDb = nmax.back();
    m.p95Db = percentil(nmax, 95.0);
    m.medianaDb = percentil(nmax, 50.0);
    m.margemMinDb = -m.nmrMaxDb;
    return m;
}

NumerosMargem Margem::numeros(const ResultadoMargem& r)
{
    NumerosMargem out;
    if (r.nQuadros == 0)
        return out;
    std::vector<double> neg(static_cast<std::size_t>(r.nQuadros));
    for (int v = 0; v < 2; ++v)
    {
        int pert = 0;
        for (int q = 0; q < r.nQuadros; ++q)
        {
            const double d = r.nmrMaxQuadroDb(static_cast<Variante>(v), q);
            neg[static_cast<std::size_t>(q)] = -d;
            if (d > LIMIAR_PERTURBADO_DB)
                ++pert;
        }
        std::sort(neg.begin(), neg.end());
        out.p5PorVariante[static_cast<std::size_t>(v)] = percentil(neg, 5.0);
        out.fracaoPorVariante[static_cast<std::size_t>(v)] = static_cast<double>(pert) / r.nQuadros;
    }
    out.p5Db = std::min(out.p5PorVariante[0], out.p5PorVariante[1]);
    out.fracao = std::max(out.fracaoPorVariante[0], out.fracaoPorVariante[1]);
    out.nQuadros = r.nQuadros;
    out.valido = true;
    return out;
}

} // namespace ciphra::analise
