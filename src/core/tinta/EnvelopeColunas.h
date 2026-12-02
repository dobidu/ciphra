#pragma once

#include "Colunas.h"
#include "comum/Exato.h"
#include "ImageTable.h"

#include <array>
#include <cstdint>

namespace ciphra::tinta
{

// Pontos de controle do envelope de coluna na grade absoluta de PASSO_CONTROLE amostras (SPEC §4.6):
// envA = env(g), denv = (env(g + 32) − envA)/32; env(g + k) ≈ envA + k·denv. Extraído do
// EscritaPositivo (plano 02-01) no plano 04-01 para os modos Entalhe e Substituição; a conta é a mesma.
class EnvelopeColunas
{
public:
    // Força recalcular no próximo `pontos` (troca de tabela, reset).
    void invalidar() noexcept
    {
        gAtual_ = -1;
        modoPosicao_ = false;
    }

    // Garante os pontos do segmento que começa na grade g (g múltiplo de PASSO_CONTROLE, ≥ 0).
    void pontos(const ImageTable& t, double c, double fs, std::int64_t g) noexcept
    {
        if (g == gAtual_ && comum::igualExato(c, cAtual_) && !modoPosicao_)
            return;
        // Reaproveita env(g) do segmento anterior quando a grade avança um passo.
        if (gAtual_ >= 0 && g == gAtual_ + PASSO_CONTROLE && comum::igualExato(c, cAtual_) && !modoPosicao_)
            envA_ = envB_;
        else
            envelopeExato(t, c, fs, g, envA_.data());
        envelopeExato(t, c, fs, g + PASSO_CONTROLE, envB_.data());
        for (std::size_t r = 0; r < static_cast<std::size_t>(t.linhas); ++r)
            denv_[r] = (envB_[r] - envA_[r]) * (1.0 / PASSO_CONTROLE);
        gAtual_ = g;
        cAtual_ = c;
        modoPosicao_ = false;
    }

    // Pontos pela posição do relógio (ADR-026, plano 05-03). Cache por (g, versão do relógio, c, loop).
    void pontos(const ImageTable& t, const RelogioImagem& rel, bool loop, std::int64_t g) noexcept
    {
        if (g == gAtual_ && rel.versao == versaoAtual_ && comum::igualExato(rel.c, cAtual_) && loop == loopAtual_ &&
            modoPosicao_)
            return;
        if (modoPosicao_ && gAtual_ >= 0 && g == gAtual_ + PASSO_CONTROLE && rel.versao == versaoAtual_ &&
            comum::igualExato(rel.c, cAtual_) && loop == loopAtual_)
        {
            envA_ = envB_;
            dentroA_ = dentroB_;
        }
        else
            dentroA_ = envelopePosicao(t, rel.posicao(g), loop, envA_.data());
        dentroB_ = envelopePosicao(t, rel.posicao(g + PASSO_CONTROLE), loop, envB_.data());
        for (std::size_t r = 0; r < static_cast<std::size_t>(t.linhas); ++r)
            denv_[r] = (envB_[r] - envA_[r]) * (1.0 / PASSO_CONTROLE);
        gAtual_ = g;
        cAtual_ = rel.c;
        versaoAtual_ = rel.versao;
        loopAtual_ = loop;
        modoPosicao_ = true;
    }

    [[nodiscard]] const double* envA() const noexcept { return envA_.data(); }
    [[nodiscard]] const double* denv() const noexcept { return denv_.data(); }

private:
    std::int64_t gAtual_ = -1;
    std::uint32_t versaoAtual_ = 0;
    bool loopAtual_ = false;
    bool modoPosicao_ = false; // pontos calculados pela posição (true) ou pela amostra (false)
    bool dentroA_ = true, dentroB_ = true;
    double cAtual_ = 0.0;
    std::array<double, R_MAX> envA_{};
    std::array<double, R_MAX> envB_{};
    std::array<double, R_MAX> denv_{};
};

} // namespace ciphra::tinta
