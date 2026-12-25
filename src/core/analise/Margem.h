#pragma once

#include "Fft.h"

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

namespace ciphra::analise
{

// Margem de mascaramento (VOCABULARIO v1.1, ADR-020/028): NMR do modelo FFT do PEAQ básico, por banda e quadro.
// Porta de reference/mascaramento_ref.py (plano 04-07), que é o oráculo; fonte: Kabal, "An Examination and
// Interpretation of ITU-R BS.1387: PEAQ", 2003 (FONTES, "Mascaramento"), §2, §5.1, §5.5. As equações são citadas
// pelo número e resumidas; nada transcrito. Plano 05-05. Fora do audio thread (Medidor, LUPA): aloca à vontade.
//
// Variantes de ruído (PLAN do 04-07): M = diferença de magnitudes ponderadas (Kabal eq. 115);
// C = espectro ponderado de (teste − referência) no mesmo quadro.
namespace margem
{
inline constexpr double FS = 48000.0;       // Kabal §2.1: o modelo exige 48 kHz
inline constexpr int NF = 2048;             // Kabal §2.1: quadros de 2048, avanço de 1024
inline constexpr int PASSO = NF / 2;
inline constexpr int NBINS = NF / 2 + 1;
inline constexpr double LP_PADRAO = 92.0;   // Kabal §2.4: SPL de um seno em escala cheia
inline constexpr double GAMMA_FC = 0.8497;  // Kabal §2.4
inline constexpr double F_L = 80.0, F_U = 18000.0, DZ = 0.25; // Kabal §2.6, versão Básica
inline constexpr double E_MIN = 1e-12;      // Kabal eq. 16
inline constexpr double TAU_100 = 0.030, TAU_MIN = 0.008; // Kabal §2.9.1, eq. 32
inline constexpr double LIMIAR_PERTURBADO_DB = 1.5; // Kabal eq. 118 (RelDistFrames_B)
inline constexpr int NC = 109;              // bandas da versão Básica (Kabal §2.6; conferido no construtor)
} // namespace margem

enum class Variante : int
{
    M = 0,
    C = 1
};

// NMR (linear) dos quadros dentro da borda dos dados da referência (Kabal §5.1), como mascaramento_ref.nmr.
struct ResultadoMargem
{
    int nQuadros = 0;                       // quadros selecionados
    std::vector<double> tempo_s;            // início de cada quadro selecionado
    std::array<std::vector<double>, 2> nmr; // [variante][quadro·NC + banda], linear
    [[nodiscard]] double nmrDb(Variante v, int quadro, int banda) const;
    [[nodiscard]] double nmrMaxQuadroDb(Variante v, int quadro) const;
};

// MOVs de uma variante (mascaramento_ref.movs).
struct Movs
{
    bool valido = false;          // false se não há quadro selecionado
    double totalNmrDb = 0.0;      // Kabal eq. 117
    int quadrosPerturbados = 0;   // NMR máx. do quadro > 1,5 dB
    double relDistFrames = 0.0;   // Kabal eq. 118
    double nmrMaxDb = 0.0, p95Db = 0.0, medianaDb = 0.0;
    double margemMinDb = 0.0;     // −max
};

// Números do medidor (ADR-028, analise_ref.margem_medidor): por variante, p5 de −NMR máx. por quadro (dB, positivo
// = abaixo do limiar) e a fração de quadros perturbados; a pior das variantes (menor p5, maior fração).
struct NumerosMargem
{
    bool valido = false;
    double p5Db = 0.0;
    double fracao = 0.0;
    std::array<double, 2> p5PorVariante{};
    std::array<double, 2> fracaoPorVariante{};
    int nQuadros = 0;
};

class Margem
{
public:
    Margem(); // tabelas: bandas, agrupamento U, orelha W, janela, ruído interno, g_m, BS, α

    // ref e teste com n amostras cada, a 48 kHz (o modelo é definido só em 48 kHz; Kabal §2.1).
    void calcular(const float* ref, const float* teste, std::size_t n, double lpDb, ResultadoMargem& saida);

    [[nodiscard]] static Movs movs(const ResultadoMargem& r, Variante v);
    [[nodiscard]] static NumerosMargem numeros(const ResultadoMargem& r);

    // Utilidades expostas para os testes (autoteste do oráculo).
    [[nodiscard]] static double ganhoGL(double lpDb, double amax = 1.0); // Kabal eq. 5
    // Borda dos dados (Kabal §5.1, eq. 72): primeira e última amostra; false se não houver dados.
    static bool bordaDados(const float* x, std::size_t n, std::size_t& ini, std::size_t& fim, double amax = 1.0);
    // X[k] (k = 0..NF/2) de um quadro com a janela de Kabal e a escala 1/NF (Kabal eq. 4); x com NF amostras.
    void dftQuadro(const double* x, std::complex<double>* X);
    [[nodiscard]] const std::array<double, margem::NC>& fc() const noexcept { return fc_; }
    [[nodiscard]] double somaAgrupamentoBin(int k) const; // Σ_i U[i, k]
    [[nodiscard]] int numBandas() const noexcept { return nBandas_; }

private:
    void excitacaoQuadro(const double* eb, double* es) const; // pitch pattern + espalhamento em frequência

    int nBandas_ = 0;
    std::array<double, margem::NC> fl_{}, fc_{}, fu_{};
    struct FaixaU
    {
        int k0 = 0, k1 = -1;           // bins com U > 0
        std::vector<double> peso;     // U[i, k0..k1]
    };
    std::array<FaixaU, margem::NC> u_{};
    std::array<double, margem::NBINS> w_{};   // orelha (Kabal eqs. 6–7)
    std::array<double, margem::NF> janela_{}; // Kabal eqs. 1, 3
    std::array<double, margem::NC> ein_{}, gm_{}, bs_{}, alfa_{}, supConst_{};

    // Trabalho (reutilizado entre chamadas).
    std::vector<std::complex<double>> buf_;
    std::vector<double> quadro_;
    FftTabelada fft_;
};

} // namespace ciphra::analise
