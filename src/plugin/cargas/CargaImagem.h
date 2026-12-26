#pragma once

#include <juce_graphics/juce_graphics.h>

#include <memory>
#include <vector>

// Carga de imagem na TINTA (F4, canvas Cargas.dc.html; plano 05-08, ADR-031). Sem estado de UI: decodificar,
// converter para luminância, propor o recorte e reduzir. Fora do audio thread (TarefaFundo).
namespace ciphra::cargas
{

inline constexpr int FILEIRAS_MIN = 16;   // PARAMS tinta.linhas
inline constexpr int FILEIRAS_MAX = 128;  // PARAMS tinta.linhas; Cargas.dc.html "até 128 fileiras"
inline constexpr int COLUNAS_MAX = 1024;  // SPEC §5 (tinta::C_MAX); Cargas.dc.html "× 1024 colunas"
inline constexpr int FILEIRAS_RECORTE[3] = {64, 96, 128}; // Cargas.dc.html, quadro 3
// Lado acima do qual a imagem é "grande demais" e a saída proposta é reduzir para 128 fileiras (ADR-031 (7)):
// [recomendação], sem fonte. O canvas mostra 4000 × 3000 como grande demais e 640 × 480 indo ao recorte.
inline constexpr int LADO_GRANDE = 2048;

struct ImagemLida
{
    bool ok = false;
    juce::String motivo; // vazio se ok
    juce::String nome;
    int W = 0, H = 0;
    std::vector<float> lum; // W × H, row-major, linha 0 = topo, [0, 1]
};

// Luminância BT.709 sobre os valores sRGB, sem linearizar (Rec. ITU-R BT.709-6, item 3.2; ADR-031 (5)), com o alfa
// composto sobre preto. [recomendação]
float luminancia(juce::Colour c) noexcept;

// Só .png, .jpg e .jpeg (ADR-031). Qualquer thread que não a de áudio.
bool extensaoImagem(const juce::String& nome);
ImagemLida lerImagem(const juce::File& f);
ImagemLida lerImagem(std::unique_ptr<juce::InputStream> in, const juce::String& nome);
ImagemLida deImagem(const juce::Image& img, const juce::String& nome);

// Colunas pela proporção: C = round(W·R/H), pelo menos 1.
int colunasPara(int W, int H, int R) noexcept;

enum class Erro
{
    Nenhum,       // recorte
    GrandeDemais, // lado > LADO_GRANDE: "Reduzir para 128 × C"
    ColunasDemais // C > 1024 com R fileiras: "Recortar em 1024 colunas" ou "Usar R' fileiras"
};

struct Proposta
{
    Erro erro = Erro::Nenhum;
    int R = 64, C = 1;            // pedido (C pela proporção)
    int rReduzir = 128, cReduzir = 1; // grande demais
    int rCaber = 0;               // colunas demais: ⌊1024·H/W⌋ (0 se < FILEIRAS_MIN)
};
Proposta propor(int W, int H, int R) noexcept;

// Redução para C × R por média de área (fundicao::reamostrarImagem, a mesma da FUNDIÇÃO). Vazio se inválido.
std::vector<float> reduzir(const std::vector<float>& lum, int W, int H, int C, int R);
// "Recortar em 1024 colunas": as primeiras round(1024·H/R) colunas (o começo da imagem, que a TINTA lê primeiro
// [recomendação]), reduzidas para 1024 × R.
std::vector<float> recortarColunas(const std::vector<float>& lum, int W, int H, int R);

} // namespace ciphra::cargas
