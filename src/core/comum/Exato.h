#pragma once

// Igualdade exata de ponto flutuante, quando ela é a intenção (ADR-027, plano 05-04): detectar se um parâmetro mudou,
// chave de cache, conferência bit a bit em teste. Não é tolerância numérica: para comparar resultados de conta,
// use tolerância explícita. O aviso -Wfloat-equal fica desligado só aqui dentro, não no projeto.
namespace ciphra::comum
{

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
#endif

template <class T>
[[nodiscard]] constexpr bool igualExato(T a, T b) noexcept
{
    return a == b;
}

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

} // namespace ciphra::comum
