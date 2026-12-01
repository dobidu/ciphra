// Estado versionado do CIPHRA (plano 05-01, Task 3; ADR-023). Formato em Estado.h.
// APIs conferidas em JUCE 9.0.5 (2026-12-01): juce_core/zip/juce_GZIP{Compressor,Decompressor}*Stream.h,
// juce_data_structures/values/juce_ValueTree.h (writeToStream/readFromData),
// juce_audio_processors_headless/processors/juce_AudioProcessor.h (copyXmlToBinary/getXmlFromBinary).
#include "Estado.h"

#include "CIPHRAProcessor.h"

#include <cstring>

namespace ciphra::plugin::estado
{

namespace
{
void escreverGz(juce::OutputStream& out, const float* x, std::size_t n)
{
    juce::MemoryOutputStream gz;
    {
        juce::GZIPCompressorOutputStream z(gz, 9);
        z.write(x, n * sizeof(float)); // float32 nativo (plataformas-alvo little-endian)
        z.flush();
    }
    out.writeInt(static_cast<int>(gz.getDataSize()));
    out.write(gz.getData(), gz.getDataSize());
}

bool lerGz(juce::MemoryInputStream& in, std::size_t n, std::vector<float>& x, juce::String& motivo)
{
    if (in.getNumBytesRemaining() < 4)
        return (motivo = "truncado (tamanho do gzip)"), false;
    const int bytes = in.readInt();
    if (bytes <= 0 || bytes > BLOCO_MAX_BYTES || in.getNumBytesRemaining() < bytes)
        return (motivo = "truncado (gzip)"), false;
    juce::MemoryBlock comp;
    in.readIntoMemoryBlock(comp, bytes);
    juce::MemoryInputStream ci(comp, false);
    juce::GZIPDecompressorInputStream z(ci);
    x.assign(n, 0.0f);
    const auto esperado = static_cast<int>(n * sizeof(float));
    if (z.read(x.data(), esperado) != esperado)
        return (motivo = "gzip com tamanho diferente do declarado"), false;
    return true;
}

std::optional<Conteudo> migrarV0(const void* dados, int tamanho, juce::String& motivo)
{
    // v0: blob de AudioProcessor::copyXmlToBinary com o XML do APVTS (tag "CIPHRA").
    auto xml = juce::AudioProcessor::getXmlFromBinary(dados, tamanho);
    if (xml == nullptr || !xml->hasTagName("CIPHRA"))
    {
        motivo = "cabeçalho desconhecido (nem CPHS nem XML v0)";
        return std::nullopt;
    }
    Conteudo c;
    c.parametros = juce::ValueTree::fromXml(*xml);
    if (!c.parametros.isValid())
    {
        motivo = "XML v0 inválido";
        return std::nullopt;
    }
    return c;
}
} // namespace

void escrever(const Conteudo& c, juce::MemoryBlock& destino)
{
    juce::MemoryOutputStream out(destino, false);
    out.write(MAGICO, 4);
    out.writeInt(ESQUEMA);
    {
        juce::MemoryOutputStream arvore;
        c.parametros.writeToStream(arvore);
        out.writeInt(static_cast<int>(arvore.getDataSize()));
        out.write(arvore.getData(), arvore.getDataSize());
    }
    out.writeByte(c.imagem ? 1 : 0);
    if (c.imagem)
    {
        out.writeInt(c.imagem->W);
        out.writeInt(c.imagem->H);
        escreverGz(out, c.imagem->lum.data(), c.imagem->lum.size());
    }
    out.writeByte(c.amostra ? 1 : 0);
    if (c.amostra)
    {
        out.writeDouble(c.amostra->fs);
        out.writeInt(static_cast<int>(c.amostra->x.size()));
        escreverGz(out, c.amostra->x.data(), c.amostra->x.size());
    }
    out.writeInt(static_cast<int>(c.ui.getSize()));
    out.write(c.ui.getData(), c.ui.getSize());
    out.flush();
}

std::optional<Conteudo> ler(const void* dados, int tamanho, juce::String& motivo)
{
    if (dados == nullptr || tamanho <= 0)
    {
        motivo = "vazio";
        return std::nullopt;
    }
    if (tamanho < 8 || std::memcmp(dados, MAGICO, 4) != 0)
        return migrarV0(dados, tamanho, motivo);

    juce::MemoryInputStream in(dados, static_cast<std::size_t>(tamanho), false);
    in.skipNextBytes(4);
    const int esquema = in.readInt();
    if (esquema != ESQUEMA)
    {
        motivo = "esquema " + juce::String(esquema) + " desconhecido (este build lê até " + juce::String(ESQUEMA) + ")";
        return std::nullopt;
    }
    Conteudo c;
    if (in.getNumBytesRemaining() < 4)
        return (motivo = "truncado (parâmetros)"), std::nullopt;
    const int nArvore = in.readInt();
    if (nArvore <= 0 || nArvore > BLOCO_MAX_BYTES || in.getNumBytesRemaining() < nArvore)
        return (motivo = "truncado (parâmetros)"), std::nullopt;
    {
        juce::MemoryBlock arv;
        in.readIntoMemoryBlock(arv, nArvore);
        c.parametros = juce::ValueTree::readFromData(arv.getData(), arv.getSize());
        if (!c.parametros.isValid() || !c.parametros.hasType("CIPHRA"))
            return (motivo = "árvore de parâmetros inválida"), std::nullopt;
    }
    if (in.getNumBytesRemaining() < 1)
        return (motivo = "truncado (imagem)"), std::nullopt;
    if (in.readByte() != 0)
    {
        if (in.getNumBytesRemaining() < 8)
            return (motivo = "truncado (imagem)"), std::nullopt;
        Imagem im;
        im.W = in.readInt();
        im.H = in.readInt();
        if (im.W < 1 || im.H < 1 || im.W > IMAGEM_MAX_LADO || im.H > IMAGEM_MAX_LADO)
            return (motivo = "dimensões de imagem inválidas"), std::nullopt;
        if (!lerGz(in, static_cast<std::size_t>(im.W) * static_cast<std::size_t>(im.H), im.lum, motivo))
            return std::nullopt;
        c.imagem = std::move(im);
    }
    if (in.getNumBytesRemaining() < 1)
        return (motivo = "truncado (amostra)"), std::nullopt;
    if (in.readByte() != 0)
    {
        if (in.getNumBytesRemaining() < 12)
            return (motivo = "truncado (amostra)"), std::nullopt;
        Amostra am;
        am.fs = in.readDouble();
        const int n = in.readInt();
        if (!(am.fs > 0.0) || n < 1 || n > AMOSTRA_MAX_N)
            return (motivo = "amostra inválida"), std::nullopt;
        if (!lerGz(in, static_cast<std::size_t>(n), am.x, motivo))
            return std::nullopt;
        c.amostra = std::move(am);
    }
    if (in.getNumBytesRemaining() < 4)
        return (motivo = "truncado (UI)"), std::nullopt;
    const int nUi = in.readInt();
    if (nUi < 0 || nUi > BLOCO_MAX_BYTES || in.getNumBytesRemaining() < nUi)
        return (motivo = "truncado (UI)"), std::nullopt;
    if (nUi > 0)
        in.readIntoMemoryBlock(c.ui, nUi);
    return c;
}

} // namespace ciphra::plugin::estado

// ---- CIPHRAProcessor: estado (message thread; nunca o audio thread, SPEC §5) ----

void CIPHRAProcessor::getStateInformation(juce::MemoryBlock& destino)
{
    namespace e = ciphra::plugin::estado;
    e::Conteudo c;
    c.parametros = apvts_.copyState();
    {
        const std::lock_guard<std::mutex> trava(mutexFontes_);
        if (fonteImagem_.usuario)
            c.imagem = e::Imagem{fonteImagem_.lum, fonteImagem_.W, fonteImagem_.H};
        if (fonteAmostra_.usuario)
            c.amostra = e::Amostra{fonteAmostra_.x, fonteAmostra_.fs};
    }
    e::escrever(c, destino);
}

void CIPHRAProcessor::setStateInformation(const void* dados, int tamanho)
{
    namespace e = ciphra::plugin::estado;
    juce::String motivo;
    auto c = e::ler(dados, tamanho, motivo);
    if (!c)
    {
        ultimoErroEstado_ = motivo; // nada é aplicado; o estado atual (ou o padrão) fica
        return;
    }
    ultimoErroEstado_.clear();
    // Parâmetros: o APVTS publica nos atômicos; a ponte aplica no próximo bloco (RT-06/07/13/14/16).
    apvts_.replaceState(c->parametros);
    // Imagem e amostra: do usuário ou o padrão (D2); vão para a FUNDIÇÃO (não RT), que publica por triplo buffer.
    const std::lock_guard<std::mutex> trava(mutexFontes_);
    if (c->imagem)
        fonteImagem_ = {std::move(c->imagem->lum), c->imagem->W, c->imagem->H, true};
    else
        fonteImagem_ = imagemPadrao();
    if (c->amostra)
        fonteAmostra_ = {std::move(c->amostra->x), c->amostra->fs, true};
    else
        fonteAmostra_ = amostraPadrao();
    enviarFontesParaFundicao();
}
