#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "AlimentoUi.h"
#include "EstadoUi.h"
#include "Medidor.h"
#include "comum/TriploBuffer.h"
#include "tinta/ImageTable.h"

#include <cstdint>
#include <vector>

// O que os editores próprios (plano 05-06) pedem ao processor; implementado pelo CIPHRA e pelo CIPHRA-Q.
// Tudo é chamado da message thread. Nada aqui toca o audio thread: atômicos, FIFO e triplo buffer (AlimentoUi),
// o seqlock do Medidor (nunca no audio thread, RT-28) e as fontes sob o mutex do processor.
namespace ciphra::plugin
{

class FonteEditor
{
public:
    virtual ~FonteEditor() = default;

    virtual juce::AudioProcessorValueTreeState& apvts() noexcept = 0;
    virtual AlimentoUi& alimento() noexcept = 0;
    virtual estadoui::Tema tema() const noexcept = 0;
    virtual void definirTema(estadoui::Tema t) noexcept = 0;

    // Imagem atual (fonte do usuário ou padrão): tamanho e perfil de luminância média por coluna, reamostrado
    // para `colunas` pontos em [0, 1] (Caos: o chão do ROLO, "a imagem é a mesa").
    virtual juce::Point<int> tamanhoImagem() const = 0;
    virtual std::vector<float> perfilImagem(int colunas) const = 0;
    // Miniatura em tons de cinza da imagem atual (luminância 0 → preto), lado × lado px, para a TINTA.
    virtual juce::Image miniaturaImagem(int lado) const = 0;
    virtual bool imagemDoUsuario() const = 0;
    virtual double taxaAmostragem() const noexcept = 0;

    // Medidor (só o CIPHRA). O CIPHRA-Q devolve false e não mostra medidores.
    virtual bool temMedidor() const noexcept { return false; }
    virtual void ligarMedidor(bool) noexcept {}
    virtual medidor::Numeros numerosMedidor() const noexcept { return {}; }
    virtual std::int64_t amostrasMedidor() const noexcept { return 0; }

    // Amostra (só o CIPHRA): duração em segundos e fs, para o painel GOLPE.
    virtual bool temAmostra() const noexcept { return false; }
    virtual double duracaoAmostra() const { return 0.0; }
    virtual double fsAmostra() const { return 48000.0; }

    // LUPA (só o CIPHRA, plano 05-07). Vista salva no bloco ui (CPUI v2); ImageTable publicada pela FUNDIÇÃO para a
    // LUPA (leitor único = message thread, RT-24), a mesma que a TINTA e o Medidor usam.
    virtual estadoui::VistaLupa vistaLupa() const noexcept { return {}; }
    virtual void definirVistaLupa(const estadoui::VistaLupa&) noexcept {}
    virtual comum::TriploBuffer<tinta::ImageTable>* imagensUi() noexcept { return nullptr; }

    // Cargas (só o CIPHRA, plano 05-08, ADR-031). Imagem já reduzida a C × R (linha 0 = topo, [0, 1]): põe
    // tinta.linhas = R pelo APVTS e manda para a FUNDIÇÃO. Amostra mono em qualquer fs. Nomes vão no bloco ui (CPUI v3).
    virtual bool aceitaCargas() const noexcept { return false; }
    virtual bool carregarImagemUsuario(const std::vector<float>&, int, int, const juce::String&) { return false; }
    virtual bool carregarAmostraUsuario(const std::vector<float>&, double, const juce::String&) { return false; }
    virtual juce::String nomeImagem() const { return {}; }
    virtual juce::String nomeAmostra() const { return {}; }
    virtual bool amostraDoUsuario() const { return false; }
    // Muda a cada troca da amostra (carga, estado, preset): o GOLPE recalcula o espectro.
    virtual std::uint64_t versaoAmostra() const noexcept { return 0; }
    virtual std::vector<float> amostraAtual(double& fs) const
    {
        fs = 48000.0;
        return {};
    }

    // Presets de fábrica (só o CIPHRA; ADR-031 (3)): programas do AudioProcessor.
    virtual int numPresets() const { return 0; }
    virtual juce::String nomePreset(int) const { return {}; }
    virtual int presetAtual() const noexcept { return 0; }
    virtual void escolherPreset(int) {}
};

// Miniatura lado × lado (vizinho mais próximo) de uma luminância W × H em [0, 1].
inline juce::Image miniaturaDe(const std::vector<float>& lum, int W, int H, int lado)
{
    juce::Image img(juce::Image::RGB, std::max(lado, 1), std::max(lado, 1), true);
    if (W < 1 || H < 1 || lum.size() < static_cast<std::size_t>(W) * static_cast<std::size_t>(H))
        return img;
    for (int y = 0; y < img.getHeight(); ++y)
        for (int x = 0; x < img.getWidth(); ++x)
        {
            const int sx = std::min(W - 1, x * W / img.getWidth()), sy = std::min(H - 1, y * H / img.getHeight());
            const float v = juce::jlimit(0.0f, 1.0f, lum[static_cast<std::size_t>(sy) * static_cast<std::size_t>(W) +
                                                         static_cast<std::size_t>(sx)]);
            img.setPixelAt(x, y, juce::Colour::greyLevel(v));
        }
    return img;
}

// Perfil médio por coluna de uma luminância W × H (row-major), reamostrado para `colunas` pontos e normalizado
// para [0, 1] (mín → 0, máx → 1; constante → 0). Desenho do chão no ROLO (Main.dc.html, renderVals `prof`/`pn`).
inline std::vector<float> perfilColunas(const std::vector<float>& lum, int W, int H, int colunas)
{
    std::vector<float> p(static_cast<std::size_t>(std::max(colunas, 1)), 0.0f);
    if (W < 1 || H < 1 || lum.size() < static_cast<std::size_t>(W) * static_cast<std::size_t>(H))
        return p;
    std::vector<float> porColuna(static_cast<std::size_t>(W), 0.0f);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            porColuna[static_cast<std::size_t>(x)] += lum[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) +
                                                          static_cast<std::size_t>(x)];
    for (int i = 0; i < static_cast<int>(p.size()); ++i)
    {
        const int x = std::min(W - 1, static_cast<int>((i + 0.5) * W / static_cast<double>(p.size())));
        p[static_cast<std::size_t>(i)] = porColuna[static_cast<std::size_t>(x)] / static_cast<float>(H);
    }
    const auto [mn, mx] = std::minmax_element(p.begin(), p.end());
    const float lo = *mn, hi = *mx;
    for (auto& v : p)
        v = hi > lo ? (v - lo) / (hi - lo) : 0.0f;
    return p;
}

} // namespace ciphra::plugin
