#pragma once

// Apoio dos testes da TINTA (plano 02-01). Só testes: aloca à vontade.

#include "golden_leitor.h"

#include "comum/TriploBuffer.h"
#include "tinta/Chave.h"
#include "tinta/EscritaPositivo.h"
#include "tinta/ImageTable.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <stdexcept>
#include <vector>

namespace ciphra::teste
{

// Cenário do AC-T2/AC-T3 (gen_golden.py: FS, N1, M, F_LO, COLS_POR_S, SEMENTE_FASE).
inline constexpr double kFs = 48000.0;
inline constexpr double kColunasPorS = 2.0;
inline constexpr int kLado = 64;

inline tinta::Chave chavePadrao()
{
    tinta::Chave k;
    k.n1 = 16384;
    k.m = 4;
    k.fLo = 3000.0;
    k.linhas = kLado;
    return k;
}

inline std::vector<float> rosto64() { return lerF32("rosto64.f32"); }

// Tabela do rosto com as fases do oráculo (tinta_linhas_rosto64.json).
inline std::unique_ptr<tinta::ImageTable> tabelaRosto(tinta::Brilho brilho = tinta::Brilho::Linear)
{
    const auto img = rosto64();
    const auto fases = lerArrayJson("tinta_linhas_rosto64.json", "fases");
    if (img.size() != kLado * kLado || fases.size() != kLado)
        throw std::runtime_error("golden do rosto com tamanho inesperado");
    auto t = std::make_unique<tinta::ImageTable>();
    if (!tinta::construir(img.data(), kLado, kLado, brilho, chavePadrao(), fases.data(), *t))
        throw std::runtime_error("construir falhou");
    return t;
}

// Triplo buffer no heap (1,5 MB) com a tabela publicada.
inline std::unique_ptr<comum::TriploBuffer<tinta::ImageTable>> publicar(const tinta::ImageTable& t)
{
    auto tb = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    auto vazio = std::make_unique<tinta::ImageTable>();
    tb->prepare(*vazio);
    tb->escrita() = t;
    tb->publicar();
    return tb;
}

// Renderiza `total` amostras mono a partir de silêncio; `bloco(i)` dá o tamanho do i-ésimo bloco.
inline std::vector<float> renderizar(tinta::EscritaPositivo& e, std::int64_t total,
                                     const std::function<int(int)>& bloco)
{
    std::vector<float> y(static_cast<std::size_t>(total), 0.0f);
    std::int64_t pos = 0;
    for (int i = 0; pos < total; ++i)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(bloco(i), total - pos));
        float* canal = y.data() + pos;
        e.process(&canal, 1, n);
        pos += n;
    }
    return y;
}

// Erro RMS de `y` contra `ref`, em dB relativos ao RMS de `ref` (mesma regra de gen_golden.py).
inline double erroRmsDb(const std::vector<float>& y, const std::vector<float>& ref)
{
    double e2 = 0.0, r2 = 0.0;
    for (std::size_t i = 0; i < ref.size(); ++i)
    {
        const double d = static_cast<double>(y[i]) - ref[i];
        e2 += d * d;
        r2 += static_cast<double>(ref[i]) * ref[i];
    }
    if (e2 == 0.0)
        return -400.0;
    return 10.0 * std::log10(e2 / r2);
}

} // namespace ciphra::teste
