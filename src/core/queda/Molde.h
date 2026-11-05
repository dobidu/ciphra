#pragma once

#include "Golpe.h"

#include <array>
#include <cstdint>
#include <type_traits>

namespace ciphra::queda
{

// K_MAX golpes por molde, pré-alocados (SPEC §3.4; queda_ref.K_MAX = 256).
inline constexpr std::uint16_t K_MAX = 256;

// Lista normalizada de golpes produzida fora do audio thread (VOCABULARIO "Molde"; ADR-010).
// Sem heap: array fixo + contagem (revisão RT da fase 00, RT-03), para viajar por
// comum::TriploBuffer<Molde> e ser copiado no gatilho sem alocar.
struct Molde
{
    std::array<Golpe, K_MAX> g{};
    std::uint16_t n = 0;
};

static_assert(std::is_trivially_copyable_v<Molde>, "Molde é copiado no audio thread (SPEC §3.5)");

} // namespace ciphra::queda
