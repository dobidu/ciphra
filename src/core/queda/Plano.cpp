#include "Plano.h"

namespace ciphra::queda
{

void moldePlano(double e, double L_s, double dtMin_s, Molde& saida) noexcept
{
    saida.n = 0;
    if (!(e > 0.0 && e < 1.0) || !(L_s > 0.0) || !(dtMin_s > 0.0))
        return;

    const double dt0 = L_s * (1.0 - e); // SPEC §3.1: Δt₀ = L(1 − e)
    double ek = 1.0;                    // e^k por recorrência (erro vs std::pow < 1e-12 em 256 passos; teste)

    for (std::uint16_t k = 0; k < K_MAX; ++k)
    {
        Golpe& g = saida.g[k];
        g.t = 1.0 - ek;                 // t_k / L = 1 − e^k
        g.v = static_cast<float>(ek);   // v_k = e^k
        g.x = 0.5f;                     // Plana: posição central (queda_ref.molde_plano)
        g.zona = 0;
        saida.n = static_cast<std::uint16_t>(k + 1);

        if (dt0 * ek < dtMin_s)         // Δt_k < Δt_min: este é o último golpe (SPEC §3.1, ADR-015)
            break;
        ek *= e;
    }
}

} // namespace ciphra::queda
