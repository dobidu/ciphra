#pragma once

#include "Amostra.h"

#include <cstdint>

namespace ciphra::golpe
{

// Parâmetros de um golpe já resolvidos (o mapeamento a partir de v·Peso, cents e semente é do
// plano 03-03).
struct ParamsVoz
{
    double razao = 1.0;   // r = 2^(cents/1200)·fs_a/fs (> 0), relativa à amostra original
    double atraso = 0.0;  // amostras a fs antes do início da leitura (≥ 0)
    double corteHz = 0.0; // passa-baixa de 1 polo; ≤ 0 ou ≥ fs/2 → sem filtro
    double ganho = 1.0;
};

// Uma voz do GOLPE (SPEC §3.6), igual a reference/golpe_ref.voz. Plano 03-01.
//   p[k] = (k − atraso)·r, k = amostras desde o disparo; leitura Hermite de 4 pontos;
//   1 polo TPT (base 10 §4); saída += ganho·fade·y; fim quando p ≥ L + 1 ou no fim do fade.
// Equações e tabela equação → linha: README-Golpe.md.
class Voz
{
public:
    // Fora do audio thread (aqui só calcula o comprimento do fade; não aloca).
    void prepare(double fs) noexcept;
    void reset() noexcept;

    // Audio thread. A Amostra precisa continuar válida enquanto a voz estiver ativa (política de
    // troca de Amostra: plano 03-03). Parâmetros inválidos (amostra nula ou vazia, razão ≤ 0 ou
    // não finita) não disparam. O primeiro `process` depois do disparo é a amostra k = 0.
    void disparar(const Amostra* amostra, const ParamsVoz& p) noexcept;
    // Inicia o fade linear de 1 ms (SPEC §3.6) na próxima amostra processada.
    void soltar() noexcept;

    // Soma n amostras em `saida` (nula ou n ≤ 0: só avança o tempo).
    void process(float* saida, int n) noexcept;

    [[nodiscard]] bool ativa() const noexcept { return ativa_; }
    [[nodiscard]] bool soltando() const noexcept { return fadeRestante_ > 0; }
    [[nodiscard]] std::int64_t amostrasDesdeDisparo() const noexcept { return k_; }
    [[nodiscard]] int nivel() const noexcept { return nivel_; }

private:
    double fs_ = 48000.0;
    int fadeAmostras_ = 48; // round(0,001·fs)

    const Amostra* amostra_ = nullptr;
    const float* base_ = nullptr; // x[0] do nível escolhido no disparo (plano 03-02)
    int nivel_ = 0;
    double passo_ = 1.0;          // r·fs_L/fs_a (potência de 2 exata vezes r)
    ParamsVoz p_{};
    double G_ = 0.0;        // g/(1+g), g = tan(π·fc/fs)
    bool filtro_ = false;
    double s_ = 0.0;        // estado do integrador TPT (double: CLAUDE.md, filtros em double)
    double limite_ = 0.0;   // comprimento do nível + 1
    std::int64_t k_ = 0;
    int fadeRestante_ = 0;
    bool ativa_ = false;
};

} // namespace ciphra::golpe
