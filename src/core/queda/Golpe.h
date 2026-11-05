#pragma once

#include <cstdint>

namespace ciphra::queda
{

// Um impacto do corpo (VOCABULARIO: "Golpe" — instante, energia, posição, zona).
// Num Molde os campos são normalizados (SPEC §3: t ∈ [0,1], v ∈ (0,1], x ∈ [0,1]).
struct Golpe
{
    double t = 0.0;        // instante normalizado (double: SPEC §3.1 escala por L·fs)
    float v = 0.0f;        // energia normalizada pelo primeiro golpe
    float x = 0.5f;        // posição horizontal (Plana: 0,5, como em queda_ref.molde_plano)
    std::uint8_t zona = 0; // zona ⌊x·Z⌋ (Caos, SPEC §3.2); Plana: 0
};

} // namespace ciphra::queda
