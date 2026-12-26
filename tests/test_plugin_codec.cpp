// Plano 06-03 (AC-1 = AC-T6 normativo no M3): render do plugin no preset Padrão para o teste de codec.
// Grava out/t6/render.wav (float32 mono, média L/R, 48 kHz) e out/t6/render.json (CHAVE, imagem e relógio). A
// codificação MP3/AAC 128k e a Legibilidade ficam em tools/codec/t6_codec.py (ffmpeg; oráculo analise_ref).
// Tag oculta [.codec]: fora da execução padrão; o CTest ciphra.t6.codec chama este caso e depois o script.
#include "CIPHRAProcessor.h"
#include "Parametros.h"
#include "plugin_teste.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

int inteiro(CIPHRAProcessor& p, const char* id)
{
    return static_cast<int>(std::lround(p.parametros().getRawParameterValue(id)->load()));
}
float real(CIPHRAProcessor& p, const char* id) { return p.parametros().getRawParameterValue(id)->load(); }
} // namespace

TEST_CASE("06-03 AC-1 (AC-T6): render do preset Padrão para o teste de codec", "[.codec][plugin]")
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    p->setRateAndBufferSizeDetails(FS, BLOCO);
    p->prepareToPlay(FS, BLOCO);
    REQUIRE(teste::esperarFundicao(*p, 3));
    p->setCurrentProgram(0); // Padrão: tudo no padrão de PARAMS (Substituição)
    REQUIRE(inteiro(*p, plugin::id::tintaModo) == 3);
    REQUIRE(inteiro(*p, plugin::id::tintaLoop) == 0);

    // Sem host: relógio interno desde o prepare (ADR-026; PARAMS tinta.inicio), p(n) = n·c/fs a partir da 1.ª amostra
    // processada. Imagem padrão rosto64 (64 × 64) a c = 2 col/s → 32 s; +1 s de margem para a cauda.
    const double c = static_cast<double>(real(*p, plugin::id::tintaColunasPorS));
    const int colunas = 64;
    const double segundos = colunas / c + 1.0;
    const auto total = static_cast<std::int64_t>(std::lround(segundos * FS));

    std::vector<float> mono;
    mono.reserve(static_cast<std::size_t>(total));
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    midi.ensureSize(2048);
    for (std::int64_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(BLOCO, total - s0));
        buf.setSize(2, n, false, false, true);
        buf.clear();
        midi.clear();
        // Uma nota (vel 127) a cada 0,5 s, como a medida dos presets (test_plugin_presets.cpp).
        const std::int64_t prox = ((s0 + 23999) / 24000) * 24000;
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 62, 127};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        p->processBlock(buf, midi);
        for (int i = 0; i < n; ++i)
            mono.push_back(0.5f * (buf.getSample(0, i) + buf.getSample(1, i)));
    }
    for (float v : mono)
        REQUIRE(std::isfinite(v));

    const auto dir = juce::File(juce::String(CIPHRA_DOCS_DIR)).getParentDirectory().getChildFile("out/t6");
    REQUIRE(dir.createDirectory());
    const auto wav = dir.getChildFile("render.wav");
    wav.deleteFile();
    {
        juce::WavAudioFormat formato;
        auto fluxo = std::make_unique<juce::FileOutputStream>(wav);
        REQUIRE(fluxo->openedOk());
        auto opcoes = juce::AudioFormatWriterOptions{}
                          .withSampleRate(FS)
                          .withNumChannels(1)
                          .withBitsPerSample(32)
                          .withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
        std::unique_ptr<juce::OutputStream> saida = std::move(fluxo);
        auto escritor = formato.createWriterFor(saida, opcoes);
        REQUIRE(escritor != nullptr);
        const float* canais[] = {mono.data()};
        REQUIRE(escritor->writeFromFloatArrays(canais, 1, static_cast<int>(mono.size())));
    }

    static constexpr int N1S[] = {8192, 16384, 32768};
    juce::DynamicObject::Ptr j = new juce::DynamicObject();
    j->setProperty("fs", FS);
    j->setProperty("n1", N1S[std::clamp(inteiro(*p, plugin::id::tintaChaveN1), 0, 2)]);
    j->setProperty("m", inteiro(*p, plugin::id::tintaM));
    j->setProperty("f_lo", static_cast<double>(real(*p, plugin::id::tintaFLo)));
    j->setProperty("linhas", inteiro(*p, plugin::id::tintaLinhas));
    j->setProperty("colunas", colunas);
    j->setProperty("colunas_por_s", c);
    j->setProperty("loop", false);
    j->setProperty("imagem", "rosto64");
    j->setProperty("relogio", "p(n) = n*c/fs desde a 1a amostra processada (sem host, ADR-026)");
    j->setProperty("amostras", static_cast<juce::int64>(mono.size()));
    REQUIRE(dir.getChildFile("render.json").replaceWithText(juce::JSON::toString(juce::var(j.get()))));
}
