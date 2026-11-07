#include "Caos.h"

#include "comum/Prng.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ciphra::queda
{

bool PerfilMesa::construir(const float* img, int linhas, int colunas, double amp, double sigmaPx) noexcept
{
    n_ = 0;
    if (img == nullptr || linhas < 1 || colunas < 1 || colunas > PERFIL_MAX || !(amp >= 0.0) || !(sigmaPx >= 0.0))
        return false;
    // Média por coluna (img.mean(axis=0)).
    std::array<double, PERFIL_MAX> media{};
    for (int c = 0; c < colunas; ++c)
    {
        double s = 0.0;
        for (int l = 0; l < linhas; ++l)
            s += static_cast<double>(img[static_cast<std::size_t>(l) * static_cast<std::size_t>(colunas) + static_cast<std::size_t>(c)]);
        media[static_cast<std::size_t>(c)] = s / linhas;
    }
    // Suavização gaussiana com bordas replicadas (np.pad(mode="edge") + np.convolve(mode="valid")).
    if (sigmaPx > 0.0)
    {
        const int r = static_cast<int>(3.0 * sigmaPx) + 1;
        std::array<double, 2 * 64 + 1> k{};
        const int rr = std::min(r, 64);
        double soma = 0.0;
        for (int i = -rr; i <= rr; ++i)
        {
            const double u = i / sigmaPx;
            k[static_cast<std::size_t>(i + rr)] = std::exp(-0.5 * u * u);
            soma += k[static_cast<std::size_t>(i + rr)];
        }
        for (int i = 0; i <= 2 * rr; ++i)
            k[static_cast<std::size_t>(i)] /= soma;
        for (int c = 0; c < colunas; ++c)
        {
            double acc = 0.0;
            for (int i = -rr; i <= rr; ++i)
            {
                const int j = std::clamp(c + i, 0, colunas - 1);
                acc += media[static_cast<std::size_t>(j)] * k[static_cast<std::size_t>(i + rr)];
            }
            p_[static_cast<std::size_t>(c)] = acc;
        }
    }
    else
        for (int c = 0; c < colunas; ++c)
            p_[static_cast<std::size_t>(c)] = media[static_cast<std::size_t>(c)];

    // xs = np.linspace(0, 1, C): i·step com o último ponto exatamente 1.
    const double passo = colunas > 1 ? 1.0 / (colunas - 1) : 0.0;
    for (int c = 0; c < colunas; ++c)
        xs_[static_cast<std::size_t>(c)] = c * passo;
    xs_[static_cast<std::size_t>(colunas - 1)] = colunas > 1 ? 1.0 : 0.0;
    pMin_ = *std::min_element(p_.begin(), p_.begin() + colunas);
    amp_ = amp;
    n_ = colunas;
    return true;
}

double PerfilMesa::lum(double x) const noexcept
{
    // np.interp: fora da faixa devolve as pontas; x == xs[último] → p[último]; senão slope·(x − xs[j]) + p[j].
    const int n = n_;
    if (n <= 0)
        return 0.0;
    if (n == 1 || x <= xs_[0])
        return p_[0];
    if (x >= xs_[static_cast<std::size_t>(n - 1)])
        return p_[static_cast<std::size_t>(n - 1)];
    const auto it = std::upper_bound(xs_.begin(), xs_.begin() + n, x); // primeiro xs > x
    const auto j = static_cast<std::size_t>(it - xs_.begin() - 1);
    const double slope = (p_[j + 1] - p_[j]) / (xs_[j + 1] - xs_[j]);
    return slope * (x - xs_[j]) + p_[j];
}

double PerfilMesa::dh(double x) const noexcept
{
    constexpr double eps = 1e-5; // queda_ref.piso_de_imagem
    const double a = std::min(x + eps, 1.0), b = std::max(x - eps, 0.0);
    return (h(a) - h(b)) / (a - b);
}

double x0DeSemente(std::uint64_t semente) noexcept
{
    comum::Prng prng(semente);
    return 0.2 + 0.6 * prng.uniforme01(); // [0,2; 0,8), como uniform(0,2, 0,8)
}

bool moldeCaos(const ParamsCaos& p, const PerfilMesa& mesa, double x0, Molde& saida, DiagCaos* diag) noexcept
{
    saida.n = 0;
    if (diag != nullptr)
        diag->parada = ParadaCaos::Recusado;
    // PARAMS: queda.restituicao 0,05..0,98; mesa_beta 0..1; deriva 0..1; zonas 1..8.
    if (mesa.colunas() < 1 || !(p.eBase >= 0.05 && p.eBase <= 0.98) || !(p.beta >= 0.0 && p.beta <= 1.0) ||
        !(p.deriva >= 0.0 && p.deriva <= 1.0) || p.zonas < 1 || p.zonas > 8 || !(x0 >= 0.0 && x0 <= 1.0) ||
        p.nAmostras < 1 || p.nBissec < 0 || !(p.vStop >= 0.0))
        return false;

    const double hMin = mesa.amp() * mesa.pMin();
    double x = x0, y = 1.0;
    double vx = p.deriva, vy = 0.0;
    double t = 0.0;
    double vRef = -1.0;
    // Golpes em tempo absoluto (normalizados no fim).
    std::array<double, K_MAX> tg{}, vg{}, xg{};
    std::array<std::uint8_t, K_MAX> zg{};
    int n = 0;
    ParadaCaos parada = ParadaCaos::Eventos;
    int eventos = 0;
    const double inf = std::numeric_limits<double>::infinity();

    auto f = [&](double s) {
        return (y + vy * s - 0.5 * s * s) - mesa.h(std::min(std::max(x + vx * s, 0.0), 1.0));
    };

    for (int it = 0; it < 4 * K_MAX; ++it) // inclui eventos de parede, que não geram golpe
    {
        ++eventos;
        double tw = inf;
        if (vx > 1e-12)
            tw = (1.0 - x) / vx;
        else if (vx < -1e-12)
            tw = -x / vx;
        if (y < mesa.h(x) - 1e-9)
        {
            parada = ParadaCaos::Abaixo;
            break;
        }
        const double disc = std::max(vy * vy + 2.0 * (y - (hMin - 0.01)), 0.0);
        const double tfall = vy + std::sqrt(disc);
        const double tmax = std::min(tw, tfall);
        // Bracketing por amostragem fixa + bissecção (custo fixo; ADR-011, base 20 D3).
        double sPrev = 1e-9;
        const double fPrev = f(1e-9);
        bool achou = false;
        double raiz = 0.0;
        if (fPrev <= 0.0)
        {
            parada = ParadaCaos::Rolando; // contato persistente
            break;
        }
        for (int i = 1; i <= p.nAmostras; ++i)
        {
            const double s = tmax * i / p.nAmostras;
            const double fs = f(s);
            if (fs <= 0.0)
            {
                double a = sPrev, b = s;
                for (int k = 0; k < p.nBissec; ++k)
                {
                    const double mid = 0.5 * (a + b);
                    if (f(mid) > 0.0)
                        a = mid;
                    else
                        b = mid;
                }
                raiz = 0.5 * (a + b);
                achou = true;
                break;
            }
            sPrev = s;
        }
        if (!achou)
        {
            // Parede primeiro (SPEC §3.2: restituição de parede 0,9, sem golpe).
            x += vx * tw;
            y += vy * tw - 0.5 * tw * tw;
            vy -= tw;
            t += tw;
            vx = -vx * 0.9;
            x = std::min(std::max(x, 0.0), 1.0);
            continue;
        }
        const double s = raiz;
        x = std::min(std::max(x + vx * s, 0.0), 1.0);
        vy -= s;
        y = mesa.h(x);
        t += s;
        // Reflexão pela normal do piso n = (−h′, 1)/‖·‖; só reflete se aproximando (v·n < 0).
        double n0 = -mesa.dh(x), n1 = 1.0;
        const double nn = std::sqrt(n0 * n0 + n1 * n1);
        n0 /= nn;
        n1 /= nn;
        const double vn = vx * n0 + vy * n1;
        const double eLoc = p.eBase * (1.0 - p.beta + p.beta * mesa.lum(x)); // MESA (SPEC §3.4)
        if (vn < 0.0)
        {
            const double c = (1.0 + eLoc) * vn;
            vx = vx - c * n0;
            vy = vy - c * n1;
        }
        const double imp = std::fabs(vn);
        if (vRef < 0.0)
            vRef = imp;
        tg[static_cast<std::size_t>(n)] = t;
        vg[static_cast<std::size_t>(n)] = imp / vRef;
        xg[static_cast<std::size_t>(n)] = x;
        zg[static_cast<std::size_t>(n)] = static_cast<std::uint8_t>(std::min(static_cast<int>(x * p.zonas), p.zonas - 1));
        if (diag != nullptr)
            diag->vnSaida[static_cast<std::size_t>(n)] = vx * n0 + vy * n1;
        ++n;
        if (imp / vRef < p.vStop || n >= K_MAX)
        {
            parada = imp / vRef < p.vStop ? ParadaCaos::VStop : ParadaCaos::KMax;
            break;
        }
    }

    // Normalização: t_norm = (t − t₀)/(t_último − t₀), v ≤ 1.
    const double tLast = n > 0 ? tg[static_cast<std::size_t>(n - 1)] : 1.0;
    const double t0 = n > 0 ? tg[0] : 0.0;
    const double span = std::max(tLast - t0, 1e-12);
    for (int i = 0; i < n; ++i)
    {
        Golpe& g = saida.g[static_cast<std::size_t>(i)];
        g.t = (tg[static_cast<std::size_t>(i)] - t0) / span;
        g.v = static_cast<float>(std::min(vg[static_cast<std::size_t>(i)], 1.0));
        g.x = static_cast<float>(xg[static_cast<std::size_t>(i)]);
        g.zona = zg[static_cast<std::size_t>(i)];
    }
    saida.n = static_cast<std::uint16_t>(n);
    if (diag != nullptr)
    {
        diag->parada = parada;
        diag->eventos = eventos;
    }
    return true;
}

} // namespace ciphra::queda
