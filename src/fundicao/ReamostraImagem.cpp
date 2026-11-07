#include "ReamostraImagem.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace ciphra::fundicao
{

namespace
{
// 1D: n amostras → m amostras por média de área; passo de leitura `ps`, de escrita `pd`.
void reamostrar1d(const float* src, int n, std::ptrdiff_t ps, float* dst, int m, std::ptrdiff_t pd)
{
    if (n == m)
    {
        for (int i = 0; i < m; ++i)
            dst[i * pd] = src[i * ps];
        return;
    }
    const double escala = static_cast<double>(n) / m; // largura de um pixel de saída em pixels de entrada
    for (int j = 0; j < m; ++j)
    {
        const double a = j * escala, b = (j + 1) * escala;
        const int i0 = static_cast<int>(std::floor(a));
        const int i1 = std::min(n - 1, static_cast<int>(std::ceil(b)) - 1);
        double acc = 0.0;
        for (int i = i0; i <= i1; ++i)
        {
            const double sob = std::min(b, static_cast<double>(i + 1)) - std::max(a, static_cast<double>(i));
            if (sob > 0.0)
                acc += sob * static_cast<double>(src[i * ps]);
        }
        dst[j * pd] = static_cast<float>(acc / escala);
    }
}
} // namespace

bool reamostrarImagem(const float* src, int W, int H, float* dst, int C, int R, std::vector<float>& tmp)
{
    if (src == nullptr || dst == nullptr || W < 1 || H < 1 || C < 1 || R < 1)
        return false;
    tmp.resize(static_cast<std::size_t>(H) * static_cast<std::size_t>(C));
    for (int y = 0; y < H; ++y) // linhas: W → C
        reamostrar1d(src + static_cast<std::ptrdiff_t>(y) * W, W, 1, tmp.data() + static_cast<std::ptrdiff_t>(y) * C, C, 1);
    for (int x = 0; x < C; ++x) // colunas: H → R
        reamostrar1d(tmp.data() + x, H, C, dst + x, R, C);
    return true;
}

} // namespace ciphra::fundicao
