#pragma once

#include <vector>

namespace ciphra::fundicao
{

// Reamostra uma imagem de luminância W × H (row-major, linha 0 = topo, valores em [0, 1]) para C × R por
// média de área (filtro caixa separável): cada pixel de saída é a média dos pixels de entrada ponderada pela
// sobreposição dos intervalos [c·W/C, (c+1)·W/C) × [r·H/R, (r+1)·H/R). [recomendação] (plano 04-05): é o
// anti-aliasing mais simples que preserva a média; sem fonte específica. Identidade quando W = C e H = R.
// Fora do audio thread (FUNDIÇÃO). `tmp` é área de trabalho reaproveitável (H × C floats).
// Devolve false para dimensões não positivas ou ponteiros nulos.
bool reamostrarImagem(const float* src, int W, int H, float* dst, int C, int R, std::vector<float>& tmp);

} // namespace ciphra::fundicao
