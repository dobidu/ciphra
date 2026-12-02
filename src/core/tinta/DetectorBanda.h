#pragma once

#include "PassaBaixaTPT.h"

#include <array>
#include <cmath>

namespace ciphra::tinta
{

// Detector de energia do portador na banda da imagem, para o VÉU e o PINCEL do Positivo (ADR-018; SPEC
// §4.3, §4.4). Plano 04-03.
//   BP  = Butterworth passa-banda de ordem 4 sobre [fLo, fHi], projetado como scipy.signal.butter(4, banda):
//         protótipo buttap, lp2bp nas frequências pré-distorcidas, bilinear_zpk (veu_ref.sos_detector).
//         Realização: 4 biquads em forma direta II transposta em double, cada um com zeros em z = ±1 e um par
//         de polos conjugados; ganho único na entrada. Coeficientes fixos (não modulados): DF2T serve (a regra de
//         TPT da CLAUDE.md é para filtros modulados).
//   E_rápido = √max(LP_{δ/4}{BP²}, 0), E_lento = √max(LP_{0,1 Hz}{BP²}, 0) (PassaBaixaTPT, Butterworth 2.ª ordem).
// Um canal (a Escrita alimenta com a média dos canais).
class DetectorBanda
{
public:
    static constexpr int SECOES = 4;
    static constexpr double FC_LENTO = 0.1; // Hz, ADR-018 [recomendação]
    static constexpr double LIMIAR_ESTADO = 1e-30;

    // Projeto (sem alocação; 8 raízes complexas). Recusa fLo ≤ 0, fHi ≤ fLo, fHi ≥ 0,49·fs, δ/4 ≥ 0,49·fs.
    bool configurar(double fLo, double fHi, double delta, double fs) noexcept;
    void reset() noexcept;
    [[nodiscard]] bool configurado() const noexcept { return ok_; }

    // Uma amostra: devolve a saída do passa-banda e atualiza os dois envelopes.
    double amostra(double x) noexcept
    {
        double y = ganho_ * x;
        for (std::size_t s = 0; s < static_cast<std::size_t>(SECOES); ++s)
        {
            // b = [1, 0, −1], a = [1, a1, a2] (DF2T)
            const double o = y + z1_[s];
            z1_[s] = -a1_[s] * o + z2_[s];
            z2_[s] = -y - a2_[s] * o;
            y = o;
        }
        const double p = y * y;
        lpRapido_ = lpR_.amostra(0, p);
        lpLento_ = lpL_.amostra(0, p);
        return y;
    }

    [[nodiscard]] double eRapido() const noexcept { return lpRapido_ > 0.0 ? std::sqrt(lpRapido_) : 0.0; }
    [[nodiscard]] double eLento() const noexcept { return lpLento_ > 0.0 ? std::sqrt(lpLento_) : 0.0; }

    void limparEstadosPequenos() noexcept;
    [[nodiscard]] int estadosSubnormais() const noexcept;

private:
    bool ok_ = false;
    double ganho_ = 0.0;
    std::array<double, SECOES> a1_{}, a2_{}, z1_{}, z2_{};
    PassaBaixaTPT lpR_; // LP rápida (δ/4), canal 0
    PassaBaixaTPT lpL_; // LP lenta (0,1 Hz), canal 0
    double lpRapido_ = 0.0, lpLento_ = 0.0;
};

} // namespace ciphra::tinta
