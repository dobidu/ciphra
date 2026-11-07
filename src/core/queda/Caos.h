#pragma once

#include "Molde.h"

#include <array>
#include <cstdint>

namespace ciphra::queda
{

// MESA — a imagem como superfície (SPEC §3.4; queda_ref.piso_de_imagem). Plano 04-04.
//   p(x) = média por coluna da luminância (0..1), suavizada por gaussiana (σ = 1,5 px, raio int(3σ) + 1,
//          bordas replicadas como np.pad(mode="edge")) e interpolada linearmente em xs = linspace(0, 1, C)
//          (mesma conta de np.interp);
//   h(x) = A·p(x); h′(x) = diferença finita da própria h com ε = 1e-5 limitada a [0, 1];
//   e_loc(x) = e_base·(1 − β + β·p(x)) (no moldeCaos).
// Construído fora do audio thread (FUNDIÇÃO), sem alocação: até PERFIL_MAX colunas.
class PerfilMesa
{
public:
    static constexpr int PERFIL_MAX = 1024; // colunas (SPEC §5: C ≤ 1024)

    // img: linhas × colunas row-major, valores em [0, 1]. Recusa img nula, dimensões fora de [1, PERFIL_MAX]
    // (colunas) ou ≥ 1 (linhas), amp < 0 ou sigma < 0.
    bool construir(const float* img, int linhas, int colunas, double amp, double sigmaPx = 1.5) noexcept;

    [[nodiscard]] double h(double x) const noexcept { return amp_ * lum(x); }
    [[nodiscard]] double dh(double x) const noexcept;
    [[nodiscard]] double lum(double x) const noexcept; // p(x)
    [[nodiscard]] double pMin() const noexcept { return pMin_; }
    [[nodiscard]] double amp() const noexcept { return amp_; }
    [[nodiscard]] int colunas() const noexcept { return n_; }

private:
    int n_ = 0;
    double amp_ = 0.0;
    double pMin_ = 0.0;
    std::array<double, PERFIL_MAX> xs_{};
    std::array<double, PERFIL_MAX> p_{};
};

// Parâmetros do Caos (SPEC §3.2; PARAMS queda.restituicao, mesa_beta, deriva, zonas). As constantes de
// parada e de busca são as de queda_ref.molde_caos (ADR-011: 32 amostras + 20 bissecções).
struct ParamsCaos
{
    double eBase = 0.8;  // queda.restituicao, 0,05..0,98
    double beta = 0.2;   // queda.mesa_beta, 0..1
    double deriva = 0.35; // queda.deriva, 0..1
    int zonas = 4;       // queda.zonas, 1..8
    double vStop = 0.02;
    int nAmostras = 32;
    int nBissec = 20;
};

enum class ParadaCaos : std::uint8_t
{
    VStop,     // |v·n|/v_ref < v_stop
    KMax,      // K_MAX golpes
    Rolando,   // contato persistente
    Abaixo,    // numericamente abaixo do piso
    Eventos,   // 4·K_MAX eventos (paredes) sem fim
    Recusado   // parâmetros inválidos
};

// Diagnóstico (testes, AC-Q6): componente normal da velocidade de saída de cada golpe e motivo de parada.
struct DiagCaos
{
    std::array<double, K_MAX> vnSaida{};
    ParadaCaos parada = ParadaCaos::Eventos;
    int eventos = 0;
};

// Molde Caos (SPEC §3.2) igual a queda_ref.molde_caos: caixa 2D com g = 1, x ∈ [0, 1], queda de y₀ = 1,
// v_x inicial = deriva, guiada por eventos. x0 vem de x0DeSemente (produção) ou do golden (testes).
// Fora do audio thread (FUNDIÇÃO); noexcept e sem alocação. Devolve false (molde vazio) se recusar.
bool moldeCaos(const ParamsCaos& p, const PerfilMesa& mesa, double x0, Molde& saida, DiagCaos* diag = nullptr) noexcept;

// x0 ∈ [0,2; 0,8) de queda.semente por comum::Prng (SplitMix64). NÃO é o PCG64 do numpy: a mesma semente não
// dá o x0 de queda_ref (plano 04-04; os testes de fidelidade injetam o x0 do golden).
double x0DeSemente(std::uint64_t semente) noexcept;

} // namespace ciphra::queda
