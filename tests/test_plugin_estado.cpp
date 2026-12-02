// AC-4 do plano 05-01 (AC-F2): salvar → recarregar → saída bit-exata, com imagem e amostra do usuário;
// blobs vazio, truncado, de esquema futuro ou lixo não quebram; migrador v0 → v1.
#include "Estado.h"
#include "Parametros.h"
#include "CIPHRAProcessor.h"
#include "plugin_teste.h"

#include <catch2/catch_approx.hpp>

#include <cstring>
#include <cmath>
#include <tuple>
#include <vector>

using namespace ciphra;

namespace
{
constexpr double FS = 48000.0;
using EventoMidi = std::tuple<std::int64_t, int, int, int>;

struct Saida
{
    std::vector<float> l, r;
    std::vector<EventoMidi> midi;
};

// Imagem do usuário 100 × 80 (gradiente com ruído determinístico) e amostra de 0,05 s a 44,1 kHz.
std::vector<float> imagemUsuario()
{
    std::vector<float> v(100 * 80);
    juce::Random rng(77);
    for (int y = 0; y < 80; ++y)
        for (int x = 0; x < 100; ++x)
            v[static_cast<std::size_t>(y * 100 + x)] = 0.5f * static_cast<float>(x) / 99.0f + 0.5f * rng.nextFloat();
    return v;
}

std::vector<float> amostraUsuario()
{
    std::vector<float> v(2205);
    juce::Random rng(78);
    for (std::size_t i = 0; i < v.size(); ++i)
        v[i] = (rng.nextFloat() * 2.0f - 1.0f) * std::exp(-static_cast<float>(i) / 400.0f);
    return v;
}

void alterarParametros(CIPHRAProcessor& p)
{
    teste::definir(p, plugin::id::quedaRestituicao, 0.7f);        // F
    teste::definir(p, plugin::id::quedaQuant, 0.3f);              // G
    teste::definir(p, plugin::id::quedaSync, 0.0f);
    teste::definir(p, plugin::id::golpeAfinacao, 3.0f);           // G
    teste::definir(p, plugin::id::tintaLinhas, 48.0f);            // F (ImageTable)
    teste::definir(p, plugin::id::tintaModo, 1.0f);               // Positivo
    teste::definir(p, plugin::id::tintaVeu, -6.0f);               // SB
    teste::definir(p, plugin::id::saidaGanho, -3.0f);             // SB
}

Saida tocar(CIPHRAProcessor& p, double segundos)
{
    const auto total = static_cast<std::int64_t>(std::lround(segundos * FS));
    Saida s;
    juce::AudioBuffer<float> buf(2, 512);
    juce::MidiBuffer midi;
    for (std::int64_t s0 = 0; s0 < total; s0 += 512)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(512, total - s0));
        buf.setSize(2, n, false, false, true);
        midi.clear();
        midi.ensureSize(2048);
        const std::int64_t prox = ((s0 + 23999) / 24000) * 24000; // uma nota a cada 0,5 s
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 62, 90};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        p.processBlock(buf, midi);
        for (const auto meta : midi)
            s.midi.emplace_back(s0 + meta.samplePosition, meta.data[0], meta.data[1], meta.data[2]);
        s.l.insert(s.l.end(), buf.getReadPointer(0), buf.getReadPointer(0) + n);
        s.r.insert(s.r.end(), buf.getReadPointer(1), buf.getReadPointer(1) + n);
    }
    return s;
}

void preparar(CIPHRAProcessor& p)
{
    p.setPlayConfigDetails(0, 2, FS, 512);
    p.prepareToPlay(FS, 512);
    REQUIRE(teste::esperarFundicao(p, 3));
}

juce::MemoryBlock estadoDe(CIPHRAProcessor& p)
{
    juce::MemoryBlock m;
    p.getStateInformation(m);
    return m;
}
} // namespace

TEST_CASE("AC-4: salvar → recarregar → saída bit-exata, com imagem e amostra do usuário", "[plugin][estado]")
{
    teste::iniciarJuce();
    const auto img = imagemUsuario();
    const auto am = amostraUsuario();

    CIPHRAProcessor a;
    alterarParametros(a);
    REQUIRE(a.carregarImagem(img.data(), 100, 80));
    REQUIRE(a.carregarAmostra(am.data(), static_cast<int>(am.size()), 44100.0));
    preparar(a);
    const auto blob = estadoDe(a);
    const auto saidaA = tocar(a, 10.0);
    a.releaseResources();

    // O blob começa pelo mágico e pelo esquema v1.
    REQUIRE(blob.getSize() > 8);
    CHECK(std::memcmp(blob.getData(), plugin::estado::MAGICO, 4) == 0);
    CHECK(static_cast<const std::int32_t*>(blob.getData())[1] == plugin::estado::ESQUEMA);

    CIPHRAProcessor b;
    b.setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    CHECK(b.ultimoErroEstado().isEmpty());
    preparar(b);
    const auto saidaB = tocar(b, 10.0);
    b.releaseResources();

    REQUIRE(saidaA.l.size() == saidaB.l.size());
    CHECK(saidaA.l == saidaB.l); // bit-exato (mesma plataforma)
    CHECK(saidaA.r == saidaB.r);
    CHECK(saidaA.midi == saidaB.midi);
    // A tinta e a voz de fato tocaram (não é igualdade de silêncio).
    float pico = 0.0f;
    for (float v : saidaA.l)
        pico = std::max(pico, std::abs(v));
    CHECK(pico > 1e-3f);
    CHECK(saidaA.midi.size() > 20);
    // Ida e volta do blob é estável.
    CHECK(estadoDe(b) == blob);
}

TEST_CASE("AC-4: blob vazio, truncado, de esquema futuro ou lixo não quebra e deixa o padrão", "[plugin][estado]")
{
    teste::iniciarJuce();
    CIPHRAProcessor ref;
    const auto padrao = estadoDe(ref);

    CIPHRAProcessor fonte;
    alterarParametros(fonte);
    const auto img = imagemUsuario();
    REQUIRE(fonte.carregarImagem(img.data(), 100, 80));
    const auto bom = estadoDe(fonte);

    auto confere = [&](const void* d, int n, const char* caso) {
        INFO(caso);
        CIPHRAProcessor p;
        p.setStateInformation(d, n);
        CHECK(p.ultimoErroEstado().isNotEmpty());
        CHECK(estadoDe(p) == padrao);
    };
    confere(nullptr, 0, "vazio");
    for (int corte : {3, 8, 12, static_cast<int>(bom.getSize()) / 2, static_cast<int>(bom.getSize()) - 1})
        confere(bom.getData(), corte, "truncado");
    {
        juce::MemoryBlock futuro(bom);
        static_cast<std::int32_t*>(futuro.getData())[1] = plugin::estado::ESQUEMA + 1;
        confere(futuro.getData(), static_cast<int>(futuro.getSize()), "esquema futuro");
    }
    {
        juce::MemoryBlock lixo(512);
        juce::Random rng(5);
        for (std::size_t i = 0; i < lixo.getSize(); ++i)
            static_cast<char*>(lixo.getData())[i] = static_cast<char>(rng.nextInt(256));
        confere(lixo.getData(), static_cast<int>(lixo.getSize()), "lixo");
    }
}

TEST_CASE("AC-4: migrador v0 (XML do APVTS por copyXmlToBinary) → v1", "[plugin][estado]")
{
    teste::iniciarJuce();
    CIPHRAProcessor antigo;
    teste::definir(antigo, plugin::id::quedaRestituicao, 0.55f);
    teste::definir(antigo, plugin::id::tintaModo, 2.0f); // Entalhe
    juce::MemoryBlock v0;
    juce::AudioProcessor::copyXmlToBinary(*antigo.parametros().copyState().createXml(), v0);

    CIPHRAProcessor novo;
    novo.setStateInformation(v0.getData(), static_cast<int>(v0.getSize()));
    CHECK(novo.ultimoErroEstado().isEmpty());
    auto* e = novo.parametros().getRawParameterValue(plugin::id::quedaRestituicao);
    auto* m = novo.parametros().getRawParameterValue(plugin::id::tintaModo);
    CHECK(e->load() == Catch::Approx(0.55f));
    CHECK(static_cast<int>(m->load()) == 2);
    // Depois de migrar, salva em v1.
    const auto v1 = estadoDe(novo);
    CHECK(std::memcmp(v1.getData(), plugin::estado::MAGICO, 4) == 0);
}
