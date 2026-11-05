#pragma once

#include <algorithm>
#include <cmath>

namespace ciphra::queda
{

// Energia do golpe → velocity MIDI (SPEC §3.5, item 8):
//   u = max(0, 1 + 20·log10(v·Peso)/D)^γ,   velocity = 1 + 126·u
// Detalhes que a SPEC não fixa, tomados de queda_ref.vel_midi (o oráculo):
//  - v·Peso limitado por baixo a 1e-6 (log de zero);
//  - arredondamento "metade para par", como round() do Python 3 → std::nearbyint no modo padrão;
//  - clamp em [1, 127] (exigido por AC-Q8; com Peso > 1, u > 1 satura em 127: Peso = energia, ADR-004).
// noexcept, sem estado, sem alocação: pode rodar no audio thread (log10/pow não alocam).
inline int velocidadeMidi(double v, double peso = 1.0, double gama = 1.0, double faixaDb = 36.0) noexcept
{
    const double db = 20.0 * std::log10(std::max(v * peso, 1.0e-6));
    const double u = std::pow(std::max(0.0, 1.0 + db / faixaDb), gama);
    const double vel = std::nearbyint(1.0 + 126.0 * u);
    return static_cast<int>(std::clamp(vel, 1.0, 127.0));
}

} // namespace ciphra::queda
