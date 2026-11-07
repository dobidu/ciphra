#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace ciphra::render
{

// Grava WAV mono IEEE float32 (fmt 3, "WAVE_FORMAT_IEEE_FLOAT"), little-endian. Ferramenta offline (plano 04-06).
inline bool gravarWavFloat(const std::string& caminho, const std::vector<float>& x, int fs)
{
    std::FILE* f = std::fopen(caminho.c_str(), "wb");
    if (f == nullptr)
        return false;
    auto u32 = [&](std::uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](std::uint16_t v) { std::fwrite(&v, 2, 1, f); };
    const std::uint32_t dados = static_cast<std::uint32_t>(x.size() * sizeof(float));
    std::fwrite("RIFF", 1, 4, f);
    u32(4 + (8 + 18) + (8 + 4) + (8 + dados)); // WAVE + fmt (18 B) + fact + data
    std::fwrite("WAVE", 1, 4, f);
    std::fwrite("fmt ", 1, 4, f);
    u32(18);
    u16(3); // IEEE float
    u16(1); // mono
    u32(static_cast<std::uint32_t>(fs));
    u32(static_cast<std::uint32_t>(fs) * 4u);
    u16(4);
    u16(32);
    u16(0); // cbSize
    std::fwrite("fact", 1, 4, f);
    u32(4);
    u32(static_cast<std::uint32_t>(x.size()));
    std::fwrite("data", 1, 4, f);
    u32(dados);
    std::fwrite(x.data(), sizeof(float), x.size(), f);
    return std::fclose(f) == 0;
}

} // namespace ciphra::render
