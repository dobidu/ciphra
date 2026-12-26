#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <cstring>

// Estado de UI (ADR-022: fora do APVTS, salvo no estado do plugin). Vai no bloco `ui` do blob "CPHS" v1, que a
// ADR-023 deixou reservado: o esquema do CPHS não muda. Formato do bloco, little-endian:
//   v1 (plano 05-06): "CPUI" (4 B) · int32 versão = 1 · int32 tema (0 = Fósforo, 1 = Caderno)
//   v2 (plano 05-07): v1 com versão = 2, seguido da vista da LUPA: int32 N · int32 Enquadrar (0/1) ·
//                     float32 Contraste (dB) · int32 Normalizar por fileira (0/1)
// Bloco vazio, curto, de outro mágico ou de versão desconhecida → padrão (Fósforo, vista padrão; ADR-022). v1 →
// tema lido e vista padrão. Campos da vista fora da faixa → padrão daquele campo.
namespace ciphra::plugin::estadoui
{

enum class Tema : std::int32_t
{
    Fosforo = 0, // padrão (ADR-022)
    Caderno = 1
};

// Vista da LUPA (VOCABULARIO v1.2: N, Enquadrar, Contraste, Normalizar por fileira; ADR-022).
struct VistaLupa
{
    int n = 1024;               // 1024, 4096, 16384, 32768 (docs/ui/README) ou 8192 com a CHAVE em 8192
    bool enquadrar = false;
    float contrasteDb = -60.0f; // piso da vista (Revelacao.dc.html, quadro 5: −60 dB)
    bool normalizar = false;
    bool operator==(const VistaLupa&) const = default;
};
inline constexpr float CONTRASTE_MIN_DB = -120.0f; // faixa do campo Contraste [recomendação]
inline constexpr float CONTRASTE_MAX_DB = -12.0f;

struct Ui
{
    Tema tema = Tema::Fosforo;
    VistaLupa lupa{};
};

inline constexpr char MAGICO[4] = {'C', 'P', 'U', 'I'};
inline constexpr std::int32_t VERSAO = 2;

inline bool nValido(int n) noexcept { return n == 1024 || n == 4096 || n == 8192 || n == 16384 || n == 32768; }

inline juce::MemoryBlock escreverUi(const Ui& u)
{
    juce::MemoryOutputStream out;
    out.write(MAGICO, 4);
    out.writeInt(VERSAO);
    out.writeInt(static_cast<int>(u.tema));
    out.writeInt(u.lupa.n);
    out.writeInt(u.lupa.enquadrar ? 1 : 0);
    out.writeFloat(u.lupa.contrasteDb);
    out.writeInt(u.lupa.normalizar ? 1 : 0);
    return out.getMemoryBlock();
}

inline Ui lerUi(const juce::MemoryBlock& b) noexcept
{
    Ui u;
    if (b.getSize() < 12 || std::memcmp(b.getData(), MAGICO, 4) != 0)
        return u;
    juce::MemoryInputStream in(b, false);
    in.skipNextBytes(4);
    const int versao = in.readInt();
    if (versao != 1 && versao != 2)
        return u;
    u.tema = in.readInt() == static_cast<int>(Tema::Caderno) ? Tema::Caderno : Tema::Fosforo;
    if (versao == 2 && b.getSize() >= 28)
    {
        const int n = in.readInt();
        const int enq = in.readInt();
        const float c = in.readFloat();
        const int norm = in.readInt();
        u.lupa.n = nValido(n) ? n : VistaLupa{}.n;
        u.lupa.enquadrar = enq == 1;
        u.lupa.contrasteDb = c >= CONTRASTE_MIN_DB && c <= CONTRASTE_MAX_DB ? c : VistaLupa{}.contrasteDb;
        u.lupa.normalizar = norm == 1;
    }
    return u;
}

// Só o tema (CIPHRA-Q, que não tem LUPA, e o 05-06): grava v2 com a vista padrão.
inline juce::MemoryBlock escrever(Tema t) { return escreverUi(Ui{t, {}}); }
inline Tema ler(const juce::MemoryBlock& b) noexcept { return lerUi(b).tema; }

} // namespace ciphra::plugin::estadoui
