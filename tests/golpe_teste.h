#pragma once

// Apoio dos testes do GOLPE (plano 03-01). Só testes: aloca à vontade.

#include "golden_leitor.h"

#include "golpe/Amostra.h"
#include "golpe/Voz.h"

#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace ciphra::teste
{

// Amostra de teste do golden (golpe_ref.amostra_teste), no heap (1 MB).
inline std::unique_ptr<golpe::Amostra> amostraGolden(int fsAmostra)
{
    const auto v = lerF32(fsAmostra == 44100 ? "golpe_amostra_44k.f32" : "golpe_amostra_48k.f32");
    auto a = std::make_unique<golpe::Amostra>();
    if (!golpe::carregar(v.data(), static_cast<int>(v.size()), fsAmostra, *a))
        throw std::runtime_error("carregar falhou");
    return a;
}

// Casos de golpe_ref.CASOS (plano 03-01, AC-2), na mesma ordem dos arquivos golpe_voz_c<i>.f32.
struct CasoVoz
{
    double fs;
    int fsAmostra;
    double cents, atraso, corte, ganho;
    std::optional<int> fadeEm;
};

inline const std::vector<CasoVoz>& casosVoz()
{
    static const std::vector<CasoVoz> c = {
        {48000, 48000, 0.0, 0.0, 0.0, 1.0, {}},
        {48000, 48000, -30.0, 37.5, 12000.0, 1.0, {}},
        {48000, 48000, 30.0, 0.0, 200.0, 1.0, {}},
        {48000, 48000, -1200.0, 0.0, 12000.0, 1.0, {}},
        {48000, 48000, 1200.0, 10.0, 0.0, 0.5, {}},
        {48000, 48000, 2400.0, 0.0, 12000.0, 1.0, {}},
        {44100, 48000, 30.0, 0.0, 12000.0, 1.0, {}},
        {96000, 44100, -30.0, 37.5, 200.0, 1.0, {}},
        {48000, 44100, 0.0, 0.0, 12000.0, 1.0, 2000},
    };
    return c;
}
inline constexpr double kDurCasoS = 0.3; // golpe_ref.DUR_S

inline golpe::ParamsVoz paramsDe(const CasoVoz& c)
{
    golpe::ParamsVoz p;
    p.razao = std::pow(2.0, c.cents / 1200.0) * c.fsAmostra / c.fs; // golpe_ref.razao
    p.atraso = c.atraso;
    p.corteHz = c.corte;
    p.ganho = c.ganho;
    return p;
}

// Renderiza o caso com blocos dados por `bloco(i)`; soltar() na amostra fadeEm, se houver.
inline std::vector<float> renderCaso(const CasoVoz& c, const golpe::Amostra& a, const std::function<int(int)>& bloco)
{
    const int total = static_cast<int>(kDurCasoS * c.fs);
    std::vector<float> y(static_cast<std::size_t>(total), 0.0f);
    golpe::Voz v;
    v.prepare(c.fs);
    v.disparar(&a, paramsDe(c));
    int pos = 0;
    for (int i = 0; pos < total; ++i)
    {
        int n = std::min(bloco(i), total - pos);
        if (c.fadeEm && pos < *c.fadeEm && pos + n > *c.fadeEm)
            n = *c.fadeEm - pos; // corta o bloco no ponto do soltar()
        if (c.fadeEm && pos == *c.fadeEm)
            v.soltar();
        v.process(y.data() + pos, n);
        pos += n;
    }
    return y;
}

inline double erroRmsDbGolpe(const std::vector<float>& y, const std::vector<float>& ref)
{
    double e2 = 0.0, r2 = 0.0;
    for (std::size_t i = 0; i < ref.size(); ++i)
    {
        const double d = static_cast<double>(y[i]) - ref[i];
        e2 += d * d;
        r2 += static_cast<double>(ref[i]) * ref[i];
    }
    return e2 == 0.0 ? -400.0 : 10.0 * std::log10(e2 / r2);
}

} // namespace ciphra::teste
