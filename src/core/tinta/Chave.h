#pragma once

#include <cmath>
#include <cstdint>

namespace ciphra::tinta
{

// CHAVE e linhas da TINTA (SPEC §4.1, §4.2). Plano 02-01, AC-1 (= AC-T1).
// Tudo em double; fs_ref é fixo: as linhas são definidas em Hz, não em bins do fs do host.

inline constexpr double FS_REF = 48000.0;  // SPEC §4.1
inline constexpr int N2_REF = 1024;        // resolução "comum" de referência (SPEC §4.2; VOCABULARIO "Comum")
inline constexpr double KAPPA_RES = 2.5;   // reference/viabilidade.py: meia-largura do lóbulo da Hann + 25 %
inline constexpr int LINHAS_POR_LOBULO = 8; // reference/viabilidade.py

// Faixas de PARAMS.md (tinta.chave_n1, tinta.m, tinta.f_lo, tinta.linhas).
inline constexpr int M_MIN = 3, M_MAX = 16;
inline constexpr double F_LO_MIN = 500.0, F_LO_MAX = 12000.0;
inline constexpr int R_MIN = 16, R_MAX = 128;

enum class ErroChave : std::uint8_t
{
    Ok = 0,
    N1Invalido,       // N1 ∉ {8192, 16384, 32768}
    MForaDaFaixa,     // m ∉ [3, 16]
    DeltaInviavel,    // δ fora da janela da SPEC §4.2
    FLoForaDaFaixa,   // f_lo ∉ [500, 12000] Hz
    RForaDaFaixa,     // R ∉ [16, 128]
    AcimaDeNyquist    // linha mais aguda + δ/2 ≥ fs/2 do host
};

struct Chave
{
    int n1 = 16384; // tinta.chave_n1 (ADR-008)
    int m = 4;      // tinta.m
    double fLo = 3000.0;
    int linhas = 64; // R

    // Largura de bin da CHAVE em Hz.
    constexpr double df() const noexcept { return FS_REF / n1; }
    // δ = m·fs_ref/N1 (SPEC §4.1).
    constexpr double delta() const noexcept { return m * df(); }
    // k₀ = round(f_lo/df), half-even como int(round(...)) do Python 3 (tinta_ref.tinta);
    // mesma escolha do 01-01 (Velocity.h).
    int k0() const noexcept { return static_cast<int>(std::nearbyint(fLo / df())); }
    // f_r = (k₀ + m·r)·fs_ref/N1, r = 0 é a fileira mais grave (SPEC §4.1).
    double frequencia(int r) const noexcept { return (k0() + static_cast<double>(m) * r) * df(); }
};

constexpr bool n1Valido(int n1) noexcept { return n1 == 8192 || n1 == 16384 || n1 == 32768; }

// Janela de δ (SPEC §4.2; igual a viabilidade.janela(48000, n1, 1024)):
//   resolver na CHAVE: δ ≥ KAPPA_RES·fs_ref/N1
//   fundir no comum:   (4·fs_ref/N2)/δ ≥ LINHAS_POR_LOBULO  ⇔  δ ≤ 4·fs_ref/N2/8
constexpr bool deltaViavel(int m, int n1) noexcept
{
    if (!n1Valido(n1))
        return false;
    const double d = m * FS_REF / n1;
    const double dMin = KAPPA_RES * FS_REF / n1;
    const double dMax = 4.0 * FS_REF / N2_REF / LINHAS_POR_LOBULO;
    return d >= dMin && d <= dMax;
}

// Validação completa, para a UI (fase 05) recusar combinações inválidas.
// Nyquist: o envelope de coluna tem banda < δ/2 (SPEC §4.3), então a componente mais aguda
// fica abaixo de f_{R−1} + δ/2; ela precisa ficar abaixo de fs/2 do host (base 10, amostragem).
inline ErroChave validar(const Chave& c, double fsHost) noexcept
{
    if (!n1Valido(c.n1))
        return ErroChave::N1Invalido;
    if (c.m < M_MIN || c.m > M_MAX)
        return ErroChave::MForaDaFaixa;
    if (!deltaViavel(c.m, c.n1))
        return ErroChave::DeltaInviavel;
    if (!(c.fLo >= F_LO_MIN && c.fLo <= F_LO_MAX))
        return ErroChave::FLoForaDaFaixa;
    if (c.linhas < R_MIN || c.linhas > R_MAX)
        return ErroChave::RForaDaFaixa;
    if (!(c.frequencia(c.linhas - 1) + 0.5 * c.delta() < 0.5 * fsHost))
        return ErroChave::AcimaDeNyquist;
    return ErroChave::Ok;
}

} // namespace ciphra::tinta
