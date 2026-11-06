#pragma once

#include "comum/Prng.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ciphra::golpe
{

// Parâmetros do GOLPE (docs/PARAMS.md, seção GOLPE; queda.peso e queda.semente).
struct ParamsGolpe
{
    bool ligado = true;        // golpe.ligado
    double afinacaoSt = 0.0;   // golpe.afinacao, −24..24 st
    double varCents = 30.0;    // golpe.var_cents, 0..100
    double varInicioMs = 2.0;  // golpe.var_inicio_ms, 0..10
    double lpBase = 12000.0;   // golpe.lp_base, 200..20 000 Hz
    double lpVel = 0.5;        // golpe.lp_vel, 0..1
    double ganhoDb = 0.0;      // golpe.ganho, −60..+6 dB
    double peso = 1.0;         // queda.peso, 0,25..4 (ADR-004)
    std::uint32_t semente = 1; // queda.semente, 0..65535
};

// Variação de um golpe já resolvida (ADR-016).
struct VariacaoGolpe
{
    double cents = 0.0;     // afinação total
    double atrasoMs = 0.0;  // atraso causal
    double corteHz = 0.0;
    double ganho = 0.0;     // linear
};

// Corte do 1 polo pela curva da velocity (ADR-016 item 1; SPEC §3.5 item 8, D = 36 dB, γ = 1):
//   u = max(0, 1 + 20·log10(v·Peso)/36);  fc = lp_base·2^(lp_vel·4·(u − 1)),
//   limitado a [200 Hz, min(20 kHz, 0,45·fs)] (0,45·fs: margem abaixo de fs/2, onde o TPT desliga;
//   [recomendação]). u > 1 (Peso > 1) abre acima de lp_base, até o limite.
inline double corteDoGolpe(double vPeso, double lpBase, double lpVel, double fs) noexcept
{
    const double db = 20.0 * std::log10(std::max(vPeso, 1.0e-6));
    const double u = std::max(0.0, 1.0 + db / 36.0);
    const double fc = lpBase * std::exp2(lpVel * 4.0 * (u - 1.0));
    return std::clamp(fc, 200.0, std::min(20000.0, 0.45 * fs));
}

// Semente do golpe k: mistura (queda.semente, k) por SplitMix64, de modo que a variação dependa só
// dos dois (AC-2 do 03-03), não da ordem de blocos nem de outros golpes.
inline VariacaoGolpe variar(const ParamsGolpe& p, std::uint64_t indice, double v, double fs) noexcept
{
    comum::Prng prng((static_cast<std::uint64_t>(p.semente) << 40) ^ (indice * 0x9e3779b97f4a7c15ULL));
    prng.proximo(); // descarta a primeira saída (estado inicial próximo para índices vizinhos)
    VariacaoGolpe g;
    const double a = prng.uniforme01();
    const double b = prng.uniforme01();
    g.cents = 100.0 * p.afinacaoSt + p.varCents * (2.0 * a - 1.0); // ±var_cents (SPEC §3.6)
    g.atrasoMs = p.varInicioMs * b;                                // ADR-016 item 3: U[0, var]
    const double vPeso = std::max(0.0, v) * p.peso;
    g.corteHz = corteDoGolpe(vPeso, p.lpBase, p.lpVel, fs);
    g.ganho = vPeso * std::pow(10.0, p.ganhoDb / 20.0); // ADR-016 item 2: linear em v·Peso
    return g;
}

} // namespace ciphra::golpe
