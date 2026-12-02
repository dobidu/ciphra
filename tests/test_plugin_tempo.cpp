// AC-5 do plano 05-03: o plugin segue o compasso do host (ADR-024 item 3, ADR-026).
// A contribuição da tinta é isolada comparando com o mesmo processor em tinta.modo = Desligada (mesma voz).
#include "rt_alloc_guard.h"

#include "Parametros.h"
#include "CIPHRAProcessor.h"
#include "comum/Exato.h"
#include "plugin_teste.h"

#include <cmath>
#include <functional>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;
constexpr double BPM = 120.0;
constexpr int BLOCO = 512;

struct PlayheadAvancando final : juce::AudioPlayHead
{
    double ppq = 0.0;
    bool tocando = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo pi;
        pi.setIsPlaying(tocando);
        pi.setBpm(BPM);
        pi.setPpqPosition(ppq);
        pi.setTimeSignature(juce::AudioPlayHead::TimeSignature{4, 4});
        return pi;
    }
};

struct Saida
{
    std::vector<float> l;
    std::uint64_t alocacoes = 0;
};

// ppqDe(s0) dá o PPQ no início de cada bloco (permite saltos); tocandoDe(s0) para o transporte.
Saida tocar(float modoTinta, double segundos, const std::function<double(std::int64_t)>& ppqDe,
            const std::function<bool(std::int64_t)>& tocandoDe = [](std::int64_t) { return true; })
{
    teste::iniciarJuce();
    CIPHRAProcessor p;
    teste::definir(p, plugin::id::tintaModo, modoTinta);
    teste::definir(p, plugin::id::tintaInicio, 3.0f);      // coluna 0 no compasso 3 = PPQ 8 = 4 s a 120 BPM
    teste::definir(p, plugin::id::tintaColunasPorS, 5.0f); // 64 colunas em 12,8 s
    p.setRateAndBufferSizeDetails(FS, BLOCO);
    p.prepareToPlay(FS, BLOCO);
    REQUIRE(teste::esperarFundicao(p, 3));
    PlayheadAvancando ph;
    p.setPlayHead(&ph);
    Saida s;
    const auto total = static_cast<std::int64_t>(segundos * FS);
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    for (std::int64_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        ph.ppq = ppqDe(s0);
        ph.tocando = tocandoDe(s0);
        buf.clear();
        midi.clear();
        midi.ensureSize(2048);
        if (s0 % 24000 < BLOCO) // uma nota a cada 0,5 s (voz igual nos dois modos)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, static_cast<int>((24000 - s0 % 24000) % 24000) % BLOCO);
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            s.alocacoes += teste::alocacoesRt() - a0;
        }
        s.l.insert(s.l.end(), buf.getReadPointer(0), buf.getReadPointer(0) + BLOCO);
    }
    p.setPlayHead(nullptr);
    p.releaseResources();
    return s;
}

double ppqContinuo(std::int64_t s0) { return static_cast<double>(s0) / FS * BPM / 60.0; }

// Maior variação da contribuição da tinta d = A − B entre amostras consecutivas, na janela [de, ate).
double maxDelta(const Saida& a, const Saida& b, std::int64_t de, std::int64_t ate)
{
    double m = 0.0;
    for (std::int64_t n = std::max<std::int64_t>(de, 1); n < ate; ++n)
    {
        const auto k = static_cast<std::size_t>(n);
        const double d1 = static_cast<double>(a.l[k]) - b.l[k], d0 = static_cast<double>(a.l[k - 1]) - b.l[k - 1];
        m = std::max(m, std::abs(d1 - d0));
    }
    return m;
}

constexpr float SUBST = 3.0f, DESLIGADA = 0.0f;
constexpr std::int64_t INICIO = 4 * 48000; // compasso 3 a 120 BPM em 4/4
} // namespace

TEST_CASE("AC-5: sem tinta antes do compasso tinta.inicio; começa nele; render repetido idêntico", "[plugin][tempo]")
{
    const auto a = tocar(SUBST, 7.0, ppqContinuo);
    const auto b = tocar(DESLIGADA, 7.0, ppqContinuo);
    REQUIRE(a.l.size() == b.l.size());
    for (std::int64_t n = 0; n < INICIO; ++n)
        REQUIRE(ciphra::comum::igualExato(a.l[static_cast<std::size_t>(n)], b.l[static_cast<std::size_t>(n)])); // antes do compasso 3: sem tinta
    std::int64_t primeiro = -1;
    for (std::size_t n = 0; n < a.l.size() && primeiro < 0; ++n)
        if (!ciphra::comum::igualExato(a.l[n], b.l[n]))
            primeiro = static_cast<std::int64_t>(n);
    INFO("primeira amostra com tinta: " << primeiro);
    CHECK(primeiro >= INICIO);
    CHECK(primeiro <= INICIO + BLOCO);
    const auto a2 = tocar(SUBST, 7.0, ppqContinuo);
    CHECK(a2.l == a.l); // a mesma timeline dá a mesma saída
    CHECK(a.alocacoes == 0);
}

TEST_CASE("AC-5: loop do host para trás passa pela rampa; transporte parado → relógio interno", "[plugin][tempo]")
{
    // Aos 6 s o host volta 1 compasso (PPQ −4): salto de 2 s × 5 col/s = 10 colunas.
    const std::int64_t salto = 6 * 48000;
    auto ppqComSalto = [salto](std::int64_t s0) { return ppqContinuo(s0) - (s0 >= salto ? 4.0 : 0.0); };
    const auto a = tocar(SUBST, 7.5, ppqComSalto);
    const auto b = tocar(DESLIGADA, 7.5, ppqComSalto);
    const auto a0 = tocar(SUBST, 7.5, ppqContinuo);
    const auto b0 = tocar(DESLIGADA, 7.5, ppqContinuo);
    const double mSalto = maxDelta(a, b, salto - 4800, salto + 14400);
    const double mSem = maxDelta(a0, b0, salto - 4800, salto + 14400);
    WARN("[medido] max |Δ tinta| na janela do salto: " << mSalto << " (sem salto " << mSem << ")");
    CHECK(mSalto <= 2.0 * mSem);

    // Transporte para aos 6 s: o relógio interno assume (p = n·c/fs = 30 colunas, dentro da imagem): tinta segue.
    auto paraEm = [salto](std::int64_t s0) { return s0 < salto; };
    const auto c = tocar(SUBST, 7.5, ppqContinuo, paraEm);
    const auto d = tocar(DESLIGADA, 7.5, ppqContinuo, paraEm);
    bool comTinta = false, finito = true;
    for (std::size_t n = static_cast<std::size_t>(salto + 4800); n < c.l.size(); ++n)
    {
        comTinta = comTinta || !ciphra::comum::igualExato(c.l[n], d.l[n]);
        finito = finito && std::isfinite(c.l[n]);
    }
    CHECK(comTinta);
    CHECK(finito);
    CHECK(c.alocacoes == 0);
}
