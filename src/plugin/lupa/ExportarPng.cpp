#include "ExportarPng.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ciphra::lupa
{

namespace
{
// Tabela da PNG spec, anexo D (código de referência do CRC), gerada uma vez.
const std::array<std::uint32_t, 256>& tabelaCrc() noexcept
{
    static const auto t = [] {
        std::array<std::uint32_t, 256> a{};
        for (std::uint32_t n = 0; n < 256; ++n)
        {
            std::uint32_t c = n;
            for (int k = 0; k < 8; ++k)
                c = (c & 1u) != 0u ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            a[n] = c;
        }
        return a;
    }();
    return t;
}

void be32(juce::MemoryOutputStream& o, std::uint32_t v)
{
    const std::uint8_t b[4] = {static_cast<std::uint8_t>(v >> 24), static_cast<std::uint8_t>(v >> 16),
                               static_cast<std::uint8_t>(v >> 8), static_cast<std::uint8_t>(v)};
    o.write(b, 4);
}

// Chunk §5.3: comprimento (big-endian, só os dados), tipo, dados, CRC de tipo + dados.
void chunk(juce::MemoryOutputStream& o, const char tipo[4], const void* dados, std::size_t n)
{
    be32(o, static_cast<std::uint32_t>(n));
    o.write(tipo, 4);
    if (n > 0)
        o.write(dados, n);
    auto crc = crc32(reinterpret_cast<const std::uint8_t*>(tipo), 4);
    crc = crc32(static_cast<const std::uint8_t*>(dados), n, crc);
    be32(o, crc);
}

bool chaveValida(const std::string& k) noexcept
{
    // §11.3.4.3: 1–79 bytes, Latin-1 imprimível (32–126, 161–255), sem espaço no início/fim nem espaços seguidos.
    if (k.empty() || k.size() > 79 || k.front() == ' ' || k.back() == ' ')
        return false;
    for (std::size_t i = 0; i < k.size(); ++i)
    {
        const auto c = static_cast<unsigned char>(k[i]);
        if (c < 32 || c > 126)
            return false;
        if (c == ' ' && i > 0 && k[i - 1] == ' ')
            return false;
    }
    return true;
}
} // namespace

std::uint32_t crc32(const std::uint8_t* dados, std::size_t n, std::uint32_t anterior) noexcept
{
    const auto& t = tabelaCrc();
    std::uint32_t c = anterior ^ 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i)
        c = t[(c ^ dados[i]) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

std::uint8_t pixelDb(double db, double piso) noexcept
{
    const double a = std::clamp((db - piso) / -piso, 0.0, 1.0);
    return static_cast<std::uint8_t>(std::lround(255.0 * a));
}

juce::MemoryBlock pngCinza(const std::vector<std::uint8_t>& pixels, int largura, int altura,
                           const std::vector<TextoPng>& textos)
{
    if (largura < 1 || altura < 1 ||
        pixels.size() != static_cast<std::size_t>(largura) * static_cast<std::size_t>(altura))
        return {};
    for (const auto& t : textos)
    {
        if (!chaveValida(t.chave))
            return {};
        for (char ch : t.texto)
            if (static_cast<unsigned char>(ch) > 126 || (static_cast<unsigned char>(ch) < 32 && ch != '\n'))
                return {};
    }
    juce::MemoryOutputStream o;
    static constexpr std::uint8_t assinatura[8] = {137, 80, 78, 71, 13, 10, 26, 10}; // §5.2
    o.write(assinatura, 8);
    {
        // IHDR §11.2.2: largura, altura, profundidade 8, tipo de cor 0 (cinza), compressão 0, filtro 0, sem entrelaçar.
        juce::MemoryOutputStream h;
        be32(h, static_cast<std::uint32_t>(largura));
        be32(h, static_cast<std::uint32_t>(altura));
        const std::uint8_t resto[5] = {8, 0, 0, 0, 0};
        h.write(resto, 5);
        chunk(o, "IHDR", h.getData(), h.getDataSize());
    }
    for (const auto& t : textos)
    {
        // tEXt §11.3.4.3: keyword, NUL, texto (sem NUL final).
        std::string d = t.chave;
        d.push_back('\0');
        d += t.texto;
        chunk(o, "tEXt", d.data(), d.size());
    }
    {
        // IDAT: zlib (windowBits 0 → MAX_WBITS, cabeçalho zlib; juce_GZIPCompressorOutputStream.cpp) de cada linha
        // precedida do byte de filtro 0 (§9.2, None).
        juce::MemoryOutputStream z;
        {
            juce::GZIPCompressorOutputStream gz(z, 9);
            std::vector<std::uint8_t> linha(static_cast<std::size_t>(largura) + 1);
            for (int y = 0; y < altura; ++y)
            {
                linha[0] = 0;
                std::copy_n(pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(largura),
                            static_cast<std::size_t>(largura), linha.data() + 1);
                gz.write(linha.data(), linha.size());
            }
            gz.flush();
        }
        chunk(o, "IDAT", z.getData(), z.getDataSize());
    }
    chunk(o, "IEND", nullptr, 0);
    return o.getMemoryBlock();
}

} // namespace ciphra::lupa
