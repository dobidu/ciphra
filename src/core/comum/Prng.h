#pragma once

#include <cstdint>

namespace ciphra::comum
{

// SplitMix64: incremento fixo + função de saída bijetiva.
// Constantes conferidas em S. Vigna, splitmix64.c (domínio público), prng.di.unimi.it,
// verificado em 2026-11-05 (docs/FONTES.md F15); algoritmo de Steele, Lea e Flood,
// OOPSLA 2014, DOI 10.1145/2714064.2660195.
// Implementado do zero (plano 00-01). Sem estado global: toda semente é explícita (CLAUDE.md, Determinismo).
class Prng
{
public:
    constexpr explicit Prng(std::uint64_t semente = 0) noexcept : estado(semente) {}

    constexpr void semear(std::uint64_t semente) noexcept { estado = semente; }

    constexpr std::uint64_t proximo() noexcept
    {
        std::uint64_t z = (estado += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    // Uniforme em [0, 1) com 53 bits: (x >> 11) * 2^-53 (prng.di.unimi.it, "Generating uniform doubles", F15).
    constexpr double uniforme01() noexcept
    {
        return static_cast<double>(proximo() >> 11) * 0x1.0p-53;
    }

    constexpr std::uint64_t estadoAtual() const noexcept { return estado; }

private:
    std::uint64_t estado;
};

} // namespace ciphra::comum
