#pragma once

#include <juce_core/juce_core.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Exportar revelação (AC-L1, ADR-030; plano 05-07): PNG de 8 bits em tons de cinza (tipo de cor 0) com os metadados
// em chunks tEXt. Escritor próprio: o PNGImageFormat do JUCE 9.0.5 só escreve RGB/RGBA (juce_PNGLoader.cpp,
// png_set_IHDR) e não escreve tEXt. Estrutura e CRC conforme a especificação PNG (W3C PNG, 2.ª ed. = ISO/IEC 15948:
// §5.2 assinatura, §5.3 chunk, §5.5 CRC-32, §11.2.2 IHDR, §11.3.4.3 tEXt); IDAT = fluxo zlib (RFC 1950) com filtro 0
// por linha. Message thread (ou thread de trabalho), nunca no audio thread.
namespace ciphra::lupa
{

// CRC-32 da especificação PNG §5.5 (polinômio refletido 0xEDB88320, registro iniciado em 0xFFFFFFFF e invertido no
// fim): o mesmo valor de zlib.crc32. `anterior` permite encadear (crc32(b, crc32(a)) = crc32(a ‖ b)).
std::uint32_t crc32(const std::uint8_t* dados, std::size_t n, std::uint32_t anterior = 0) noexcept;

struct TextoPng
{
    std::string chave; // keyword: 1–79 bytes Latin-1 imprimíveis (aqui, só ASCII)
    std::string texto; // só ASCII (Latin-1 sem conversão)
};

// PNG cinza 8 bits: `pixels` largura × altura, linha 0 = topo. Devolve um bloco vazio se as dimensões forem
// inválidas ou alguma chave violar §11.3.4.3.
juce::MemoryBlock pngCinza(const std::vector<std::uint8_t>& pixels, int largura, int altura,
                           const std::vector<TextoPng>& textos);

// Pixel do AC-3: round(255·clamp((dB − piso)/(−piso), 0, 1)), piso = Contraste (< 0).
std::uint8_t pixelDb(double db, double piso) noexcept;

} // namespace ciphra::lupa
