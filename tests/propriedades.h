#pragma once

// Template das propriedades de DSP da base 17 §3, aplicável a qualquer módulo do núcleo
// com a API prepare/reset/process (CLAUDE.md, "DSP puro em src/core/").
//
// Como a assinatura de process() de cada módulo ainda não está fixada (fases 01–04), o
// template recebe um adaptador:
//     struct Adaptador {
//         using Modulo = ...;
//         static void prepare(Modulo&, double fs, int maxBloco, int canais);
//         static void reset(Modulo&);
//         // in-place: canais[c][0..n)
//         static void process(Modulo&, float* const* canais, int numCanais, int n);
//     };
// Propriedades:
//   1 sem NaN/Inf · 2 silêncio → silêncio · 3 linearidade (opcional) · 4 determinismo com reset()
//   5 independência do tamanho de bloco {1, 7, 64, 512, 4096} (base 20 B6)
//   6 in-place (o adaptador é in-place; out-of-place fica para módulos que o suportem)
//   7 n = 0 e buffers nulos (base 20 B3)

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "comum/Prng.h"

namespace ciphra::teste
{

struct ConfigPropriedades
{
    double fs = 48000.0;
    int canais = 2;
    int amostras = 8192;
    std::uint64_t semente = 1;
    float toleranciaBloco = 1.0e-6f; // absoluta; base 17 §2
    float limiarSilencio = 1.0e-6f;  // ≈ −120 dBFS (base 17 §3, item 2)
    bool linear = false;             // liga a propriedade 3
};

namespace detalhe
{
inline std::vector<std::vector<float>> ruido(const ConfigPropriedades& cfg, float escala)
{
    comum::Prng prng(cfg.semente);
    std::vector<std::vector<float>> x(static_cast<std::size_t>(cfg.canais),
                                      std::vector<float>(static_cast<std::size_t>(cfg.amostras)));
    for (auto& c : x)
        for (auto& v : c)
            v = escala * static_cast<float>(2.0 * prng.uniforme01() - 1.0);
    return x;
}

template <typename A>
std::vector<std::vector<float>> rodar(typename A::Modulo& m, std::vector<std::vector<float>> x, int bloco)
{
    const int total = static_cast<int>(x.front().size());
    std::vector<float*> ptr(x.size());
    for (int ini = 0; ini < total; ini += bloco)
    {
        const int n = std::min(bloco, total - ini);
        for (std::size_t c = 0; c < x.size(); ++c)
            ptr[c] = x[c].data() + ini;
        A::process(m, ptr.data(), static_cast<int>(x.size()), n);
    }
    return x;
}

inline float maxDif(const std::vector<std::vector<float>>& a, const std::vector<std::vector<float>>& b)
{
    float d = 0.0f;
    for (std::size_t c = 0; c < a.size(); ++c)
        for (std::size_t i = 0; i < a[c].size(); ++i)
            d = std::max(d, std::abs(a[c][i] - b[c][i]));
    return d;
}
} // namespace detalhe

template <typename A>
void verificarPropriedades(typename A::Modulo& m, const ConfigPropriedades& cfg = {})
{
    using detalhe::rodar;
    const int maxBloco = 4096;
    A::prepare(m, cfg.fs, maxBloco, cfg.canais);

    // 1. sem NaN/Inf (inclui extremos ±1e30 e denormais)
    {
        A::reset(m);
        auto x = detalhe::ruido(cfg, 1.0f);
        x[0][0] = 1.0e30f;
        x[0][1] = -1.0e30f;
        x[0][2] = 1.0e-40f;
        const auto y = rodar<A>(m, x, 512);
        for (const auto& c : y)
            for (float v : c)
                REQUIRE(std::isfinite(v));
    }

    // 2. silêncio → silêncio
    {
        A::reset(m);
        std::vector<std::vector<float>> zero(static_cast<std::size_t>(cfg.canais),
                                             std::vector<float>(static_cast<std::size_t>(cfg.amostras), 0.0f));
        const auto y = rodar<A>(m, zero, 512);
        for (const auto& c : y)
            for (float v : c)
                REQUIRE(std::abs(v) <= cfg.limiarSilencio);
    }

    // 3. homogeneidade (opcional, módulos lineares)
    if (cfg.linear)
    {
        A::reset(m);
        const auto x = detalhe::ruido(cfg, 0.25f);
        auto x2 = x;
        for (auto& c : x2)
            for (auto& v : c)
                v *= 2.0f;
        const auto y = rodar<A>(m, x, 512);
        A::reset(m);
        const auto y2 = rodar<A>(m, x2, 512);
        auto y_2 = y;
        for (auto& c : y_2)
            for (auto& v : c)
                v *= 2.0f;
        REQUIRE(detalhe::maxDif(y_2, y2) <= 2.0f * cfg.toleranciaBloco);
    }

    // 4. determinismo com reset()
    const auto x = detalhe::ruido(cfg, 0.5f);
    A::reset(m);
    const auto ref = rodar<A>(m, x, 512);
    A::reset(m);
    REQUIRE(detalhe::maxDif(ref, rodar<A>(m, x, 512)) == 0.0f);

    // 5 e 6. independência do tamanho de bloco, in-place
    for (int bloco : {1, 7, 64, 512, 4096})
    {
        A::reset(m);
        const auto y = rodar<A>(m, x, bloco);
        INFO("bloco = " << bloco);
        REQUIRE(detalhe::maxDif(ref, y) <= cfg.toleranciaBloco);
    }

    // 7. n = 0 e buffers nulos
    {
        A::reset(m);
        std::vector<float*> nulos(static_cast<std::size_t>(cfg.canais), nullptr);
        A::process(m, nulos.data(), cfg.canais, 0);
        A::process(m, nullptr, 0, 0);
        SUCCEED("n = 0 sem falha");
    }
}

} // namespace ciphra::teste
