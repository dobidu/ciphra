#pragma once

#include "Molde.h"

namespace ciphra::queda
{

// Superfície Plana em forma fechada (SPEC §3.1):
//   Δt₀ = L(1 − e),  t_k = L(1 − e^k),  v_k = e^k,  k = 0, 1, …
// O molde guarda t normalizado (t_k / L = 1 − e^k) e v_k.
// Truncamento idêntico a queda_ref.molde_plano: o golpe k entra e a série para quando
// Δt_k = L(1 − e)e^k < Δt_min (ou em K_MAX). Número de golpes = k_max + 1 (ADR-015).
//
// Roda fora do audio thread (FUNDIÇÃO, ADR-010), mas não aloca nem lança.
// Pré-condições (PARAMS: e ∈ [0,05; 0,98], L > 0, Δt_min > 0); fora delas devolve molde vazio.
void moldePlano(double e, double L_s, double dtMin_s, Molde& saida) noexcept;

} // namespace ciphra::queda
