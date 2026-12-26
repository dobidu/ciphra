#include "CargaImagem.h"

#include "ReamostraImagem.h"

#include <algorithm>
#include <cmath>

namespace ciphra::cargas
{

float luminancia(juce::Colour c) noexcept
{
    // BT.709-6 item 3.2: E'Y = 0,2126 E'R + 0,7152 E'G + 0,0722 E'B (sobre os sinais com gama, sem linearizar).
    const float y = 0.2126f * c.getFloatRed() + 0.7152f * c.getFloatGreen() + 0.0722f * c.getFloatBlue();
    return juce::jlimit(0.0f, 1.0f, y * c.getFloatAlpha());
}

bool extensaoImagem(const juce::String& nome)
{
    const auto e = juce::File::createFileWithoutCheckingPath(nome).getFileExtension().toLowerCase();
    return e == ".png" || e == ".jpg" || e == ".jpeg";
}

ImagemLida deImagem(const juce::Image& img, const juce::String& nome)
{
    ImagemLida r;
    r.nome = nome;
    if (!img.isValid() || img.getWidth() < 1 || img.getHeight() < 1)
    {
        r.motivo = juce::String::fromUTF8("arquivo ilegível (PNG/JPG)");
        return r;
    }
    r.W = img.getWidth();
    r.H = img.getHeight();
    r.lum.resize(static_cast<std::size_t>(r.W) * static_cast<std::size_t>(r.H));
    const juce::Image::BitmapData bd(img, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < r.H; ++y)
        for (int x = 0; x < r.W; ++x)
            r.lum[static_cast<std::size_t>(y) * static_cast<std::size_t>(r.W) + static_cast<std::size_t>(x)] =
                luminancia(bd.getPixelColour(x, y));
    r.ok = true;
    return r;
}

ImagemLida lerImagem(std::unique_ptr<juce::InputStream> in, const juce::String& nome)
{
    ImagemLida r;
    r.nome = nome;
    if (!extensaoImagem(nome))
    {
        r.motivo = juce::String::fromUTF8("só PNG ou JPG");
        return r;
    }
    if (in == nullptr)
    {
        r.motivo = juce::String::fromUTF8("não deu para abrir o arquivo");
        return r;
    }
    // ImageFileFormat::loadFrom(InputStream&): formato pelo conteúdo (findImageFormatForStream), juce_ImageFileFormat.h:129.
    return deImagem(juce::ImageFileFormat::loadFrom(*in), nome);
}

ImagemLida lerImagem(const juce::File& f)
{
    if (!f.existsAsFile())
    {
        ImagemLida r;
        r.nome = f.getFileName();
        r.motivo = juce::String::fromUTF8("arquivo não encontrado");
        return r;
    }
    return lerImagem(f.createInputStream(), f.getFileName());
}

int colunasPara(int W, int H, int R) noexcept
{
    if (W < 1 || H < 1 || R < 1)
        return 1;
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(W) * R / H)));
}

Proposta propor(int W, int H, int R) noexcept
{
    Proposta p;
    p.R = R;
    p.C = colunasPara(W, H, R);
    p.cReduzir = colunasPara(W, H, p.rReduzir);
    const int rc = H > 0 && W > 0 ? static_cast<int>(std::floor(static_cast<double>(COLUNAS_MAX) * H / W)) : 0;
    p.rCaber = rc >= FILEIRAS_MIN ? std::min(rc, FILEIRAS_MAX) : 0;
    if (p.C > COLUNAS_MAX)
        p.erro = Erro::ColunasDemais; // a proporção é o problema (Cargas.dc.html, quadro 5)
    else if (std::max(W, H) > LADO_GRANDE)
        p.erro = Erro::GrandeDemais;
    return p;
}

std::vector<float> reduzir(const std::vector<float>& lum, int W, int H, int C, int R)
{
    if (W < 1 || H < 1 || C < 1 || R < 1 || lum.size() < static_cast<std::size_t>(W) * static_cast<std::size_t>(H))
        return {};
    std::vector<float> out(static_cast<std::size_t>(C) * static_cast<std::size_t>(R));
    std::vector<float> tmp;
    if (!fundicao::reamostrarImagem(lum.data(), W, H, out.data(), C, R, tmp))
        return {};
    return out;
}

std::vector<float> recortarColunas(const std::vector<float>& lum, int W, int H, int R)
{
    if (W < 1 || H < 1 || R < 1 || lum.size() < static_cast<std::size_t>(W) * static_cast<std::size_t>(H))
        return {};
    const int wc = std::clamp(static_cast<int>(std::lround(static_cast<double>(COLUNAS_MAX) * H / R)), 1, W);
    std::vector<float> cortada(static_cast<std::size_t>(wc) * static_cast<std::size_t>(H));
    for (int y = 0; y < H; ++y)
        std::copy_n(lum.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(W), wc,
                    cortada.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(wc));
    return reduzir(cortada, wc, H, std::min(COLUNAS_MAX, colunasPara(wc, H, R)), R);
}

} // namespace ciphra::cargas
