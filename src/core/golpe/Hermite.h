#pragma once

namespace ciphra::golpe
{

// Interpolação Hermite cúbica de 4 pontos e 3.ª ordem (forma Catmull-Rom), η ∈ [0, 1) entre x0 e x1.
// Base 10 §7 (Hermite de 4 pontos para leitura modulada); Niemitalo 2001, §6.4 pp. 42–43 (x-form)
// e §2.3 p. 11 (Catmull-Rom); docs/FONTES.md. Mesma expressão de reference/golpe_ref.hermite4.
// Passa pelos pontos, C¹, exata até polinômios de grau 2.
// Em η = 0 devolve x0 exatamente (os outros termos multiplicam 0).
[[nodiscard]] constexpr double hermite4(double xm1, double x0, double x1, double x2, double eta) noexcept
{
    const double c0 = x0;
    const double c1 = 0.5 * (x1 - xm1);
    const double c2 = xm1 - 2.5 * x0 + 2.0 * x1 - 0.5 * x2;
    const double c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
    return ((c3 * eta + c2) * eta + c1) * eta + c0;
}

} // namespace ciphra::golpe
