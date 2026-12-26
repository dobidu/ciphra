// Plano 05-08 (AC-1, AC-2, AC-3, AC-5, AC-6): cargas de imagem (F4) e de amostra (F5) no editor do CIPHRA, estado com
// as cargas (AC-F2) e CPUI v3. Canvas Cargas.dc.html; ADR-031.
#include "CIPHRAProcessor.h"
#include "EstadoUi.h"
#include "Parametros.h"
#include "cargas/CargaAmostra.h"
#include "cargas/CargaImagem.h"
#include "analise/Fft.h"
#include "plugin_teste.h"
#include "rt_alloc_guard.h"
#include "ui/EditorCIPHRA.h"

#include <catch2/catch_approx.hpp>

#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

using namespace ciphra;
using ciphra::plugin::ui::EditorCIPHRA;
using ciphra::plugin::ui::PainelGolpe;
using ciphra::plugin::ui::PainelTinta;

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

std::unique_ptr<CIPHRAProcessor> novo()
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    p->setRateAndBufferSizeDetails(FS, BLOCO);
    p->prepareToPlay(FS, BLOCO);
    REQUIRE(teste::esperarFundicao(*p, 3));
    return p;
}

// Imagem sintética W × H (gradiente + xadrez), já em luminância.
std::shared_ptr<cargas::ImagemLida> imagem(int W, int H, const char* nome = "retrato.jpg")
{
    auto l = std::make_shared<cargas::ImagemLida>();
    l->ok = true;
    l->nome = nome;
    l->W = W;
    l->H = H;
    l->lum.resize(static_cast<std::size_t>(W) * static_cast<std::size_t>(H));
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            l->lum[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x)] =
                0.5f * static_cast<float>(x) / static_cast<float>(W) + (((x / 7 + y / 5) % 2) != 0 ? 0.4f : 0.0f);
    return l;
}

int indiceBotao(plugin::ui::Sobreposicao& s, const juce::String& prefixo)
{
    for (int i = 0; i < s.nBotoes(); ++i)
        if (s.botao(i).getButtonText().startsWith(prefixo))
            return i;
    FAIL("botão não encontrado: " << prefixo);
    return -1;
}

juce::File gravarWav(const std::vector<float>& x, double fs, int bits = 24, const char* ext = ".wav")
{
    auto f = juce::File::createTempFile(ext);
    std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream>(f);
    REQUIRE(static_cast<juce::FileOutputStream*>(out.get())->openedOk());
    std::unique_ptr<juce::AudioFormat> fmt;
    const juce::String e(ext);
    if (e == ".aiff")
        fmt = std::make_unique<juce::AiffAudioFormat>();
    else if (e == ".flac")
        fmt = std::make_unique<juce::FlacAudioFormat>();
    else
        fmt = std::make_unique<juce::WavAudioFormat>();
    const bool flut = bits == 32;
    const auto op = juce::AudioFormatWriterOptions{}
                        .withSampleRate(fs)
                        .withNumChannels(2)
                        .withBitsPerSample(bits)
                        .withSampleFormat(flut ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint
                                               : juce::AudioFormatWriterOptions::SampleFormat::integral);
    auto w = fmt->createWriterFor(out, op);
    REQUIRE(w != nullptr);
    // Estéreo com o mesmo sinal em L e meio sinal em R: mono = média = 0,75·x.
    std::vector<float> r(x.size());
    for (std::size_t i = 0; i < x.size(); ++i)
        r[i] = 0.5f * x[i];
    const float* ch[2] = {x.data(), r.data()};
    REQUIRE(w->writeFromFloatArrays(ch, 2, static_cast<int>(x.size())));
    return f;
}

std::vector<float> seno(double f, double fs, double segundos, float a = 0.5f)
{
    std::vector<float> x(static_cast<std::size_t>(std::lround(segundos * fs)));
    for (std::size_t i = 0; i < x.size(); ++i)
        x[i] = a * static_cast<float>(std::sin(2.0 * std::numbers::pi * f * static_cast<double>(i) / fs));
    return x;
}

// Fração da energia em [lo, hi] por DFT direta (soma O(n·nfft), sem FFT) de `nfft` pontos: o arquivo inteiro com
// zeros até nfft (o "cálculo direto" do AC-2). nfft = n dá a DFT sem zeros (só informativo, ver o teste).
double energiaDireta(const std::vector<float>& x, double fs, double lo, double hi, std::size_t nfft = 0)
{
    const std::size_t n = nfft == 0 ? x.size() : nfft;
    double banda = 0.0, total = 0.0;
    for (std::size_t k = 0; k <= n / 2; ++k)
    {
        std::complex<double> s = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            const double ang = -2.0 * std::numbers::pi * static_cast<double>(k * i % n) / static_cast<double>(n);
            s += static_cast<double>(x[i]) * std::complex<double>(std::cos(ang), std::sin(ang));
        }
        const double m = (k == 0 || 2 * k == n) ? std::norm(s) : 2.0 * std::norm(s);
        total += m;
        const double f = static_cast<double>(k) * fs / static_cast<double>(n);
        if (f >= lo && f <= hi)
            banda += m;
    }
    return banda / total;
}

struct Saida
{
    std::vector<float> l, r;
};

Saida tocar(CIPHRAProcessor& p, double segundos, std::uint64_t* alocacoes = nullptr)
{
    const auto total = static_cast<std::int64_t>(std::lround(segundos * FS));
    Saida s;
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    if (alocacoes != nullptr)
        *alocacoes = 0;
    for (std::int64_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        const int n = static_cast<int>(std::min<std::int64_t>(BLOCO, total - s0));
        buf.setSize(2, n, false, false, true);
        buf.clear();
        midi.clear();
        midi.ensureSize(2048);
        const std::int64_t prox = ((s0 + 23999) / 24000) * 24000; // uma nota a cada 0,5 s
        if (prox < s0 + n)
        {
            const juce::uint8 on[3] = {0x90, 62, 100};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            if (alocacoes != nullptr)
                *alocacoes += teste::alocacoesRt() - a0;
        }
        s.l.insert(s.l.end(), buf.getReadPointer(0), buf.getReadPointer(0) + n);
        s.r.insert(s.r.end(), buf.getReadPointer(1), buf.getReadPointer(1) + n);
    }
    return s;
}
} // namespace

// ---------------- F4: imagem ----------------

TEST_CASE("05-08 AC-1: luminância BT.709, propor() nos casos do canvas, redução por área", "[plugin][cargas]")
{
    using cargas::luminancia;
    CHECK(luminancia(juce::Colours::white) == Catch::Approx(1.0f).margin(1e-6));
    CHECK(luminancia(juce::Colours::black) == Catch::Approx(0.0f).margin(1e-6));
    CHECK(luminancia(juce::Colour(255, 0, 0)) == Catch::Approx(0.2126f).margin(1e-6));
    CHECK(luminancia(juce::Colour(0, 255, 0)) == Catch::Approx(0.7152f).margin(1e-6));
    CHECK(luminancia(juce::Colour(0, 0, 255)) == Catch::Approx(0.0722f).margin(1e-6));
    CHECK(luminancia(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.5f)) == Catch::Approx(0.5f).margin(2e-3)); // alfa sobre preto

    // Cargas.dc.html: 640 × 480 → recorte 64 × 85; 4000 × 3000 → grande demais, 128 × 171; 8000 × 400 → colunas demais,
    // 1280 colunas com 64 fileiras, "Usar 51 fileiras".
    const auto a = cargas::propor(640, 480, 64);
    CHECK(a.erro == cargas::Erro::Nenhum);
    CHECK(a.C == 85);
    const auto b = cargas::propor(4000, 3000, 64);
    CHECK(b.erro == cargas::Erro::GrandeDemais);
    CHECK(b.rReduzir == 128);
    CHECK(cargas::colunasPara(4000, 3000, b.rReduzir) == 171);
    const auto c = cargas::propor(8000, 400, 64);
    CHECK(c.erro == cargas::Erro::ColunasDemais);
    CHECK(c.C == 1280);
    CHECK(c.rCaber == 51);
    CHECK(cargas::colunasPara(8000, 400, 51) <= 1024);
    CHECK(cargas::propor(200000, 100, 64).rCaber == 0); // nem 16 fileiras cabem: só recortar

    // Redução 4 × 4 → 2 × 2 = média dos blocos 2 × 2 (cálculo direto).
    const std::vector<float> l = {0.0f, 0.2f, 0.4f, 0.6f, 0.1f, 0.3f, 0.5f, 0.7f, 1.0f, 0.8f, 0.0f, 0.0f, 0.6f, 0.2f, 0.4f, 0.4f};
    const auto r = cargas::reduzir(l, 4, 4, 2, 2);
    REQUIRE(r.size() == 4);
    CHECK(r[0] == Catch::Approx(0.15f).margin(1e-6));
    CHECK(r[1] == Catch::Approx(0.55f).margin(1e-6));
    CHECK(r[2] == Catch::Approx(0.65f).margin(1e-6));
    CHECK(r[3] == Catch::Approx(0.2f).margin(1e-6));
    CHECK(cargas::reduzir(l, 4, 4, 4, 4) == l); // identidade
    // Recortar em 1024 colunas: as primeiras round(1024·H/R) colunas.
    const auto lc = imagem(8000, 400);
    const auto rc = cargas::recortarColunas(lc->lum, 8000, 400, 64);
    CHECK(rc.size() == 1024u * 64u);
}

TEST_CASE("05-08 AC-1: lerImagem decodifica PNG e JPG e recusa formato e lixo", "[plugin][cargas]")
{
    teste::iniciarJuce();
    juce::Image img(juce::Image::ARGB, 30, 20, true);
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 30; ++x)
            img.setPixelAt(x, y, juce::Colour(static_cast<juce::uint8>(x * 8), static_cast<juce::uint8>(y * 12),
                                              static_cast<juce::uint8>((x + y) * 4)));
    juce::MemoryOutputStream png;
    REQUIRE(juce::PNGImageFormat().writeImageToStream(img, png));
    const auto l = cargas::lerImagem(std::make_unique<juce::MemoryInputStream>(png.getMemoryBlock(), true), "x.png");
    REQUIRE(l.ok);
    CHECK(l.W == 30);
    CHECK(l.H == 20);
    float pior = 0.0f;
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 30; ++x)
            pior = std::max(pior, std::abs(l.lum[static_cast<std::size_t>(y * 30 + x)] - cargas::luminancia(img.getPixelAt(x, y))));
    CHECK(pior <= 1e-6f);

    juce::MemoryOutputStream jpg;
    juce::JPEGImageFormat j;
    j.setQuality(0.9f);
    REQUIRE(j.writeImageToStream(img, jpg));
    const auto lj = cargas::lerImagem(std::make_unique<juce::MemoryInputStream>(jpg.getMemoryBlock(), true), "x.JPG");
    REQUIRE(lj.ok);
    CHECK(lj.W == 30);
    CHECK(lj.H == 20);

    const auto gif = cargas::lerImagem(std::make_unique<juce::MemoryInputStream>(png.getMemoryBlock(), true), "x.gif");
    CHECK_FALSE(gif.ok);
    CHECK(gif.motivo == juce::String::fromUTF8("só PNG ou JPG"));
    const char lixo[] = "isto não é uma imagem";
    const auto ruim = cargas::lerImagem(std::make_unique<juce::MemoryInputStream>(lixo, sizeof(lixo), false), "ruim.png");
    CHECK_FALSE(ruim.ok);
    CHECK(ruim.motivo.isNotEmpty());
}

TEST_CASE("05-08 AC-1: recorte → Escrever põe tinta.linhas e publica a ImageTable R × C; Cancelar não muda nada",
          "[plugin][cargas]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& t = dynamic_cast<EditorCIPHRA&>(*ed).tinta();
    CHECK(t.estadoCarga() == PainelTinta::Carga::Normal);
    CHECK(t.zona().nome() == "rosto64 (padrão)");

    // Cancelar: parâmetros, fonte e nome iguais.
    const auto antes = p->parametros().copyState().toXmlString();
    t.abrirImagem(imagem(640, 480));
    REQUIRE(t.estadoCarga() == PainelTinta::Carga::Recorte);
    CHECK(t.fileirasEscolhidas() == 64);
    CHECK(t.sobreposicao().conteudo().titulo == juce::String::fromUTF8("Recorte · 64 × 85"));
    CHECK(t.sobreposicao().conteudo().pares[0].second == "85");
    CHECK(t.sobreposicao().conteudo().pares[2].second == juce::String::fromUTF8("85 ÷ 2 col/s = 42,5 s"));
    t.escolherFileiras(96);
    CHECK(t.sobreposicao().conteudo().titulo == juce::String::fromUTF8("Recorte · 96 × 128"));
    t.botaoCarga(indiceBotao(t.sobreposicao(), "Cancelar"));
    CHECK(t.estadoCarga() == PainelTinta::Carga::Normal);
    CHECK(p->parametros().copyState().toXmlString() == antes);
    CHECK_FALSE(p->imagemDoUsuario());
    CHECK(p->tamanhoImagem() == juce::Point<int>(64, 64));

    // Escrever com 96 fileiras.
    const auto l = imagem(640, 480);
    t.abrirImagem(l);
    t.escolherFileiras(96);
    t.botaoCarga(indiceBotao(t.sobreposicao(), "Escrever"));
    REQUIRE(t.esperarCarga(5000));
    CHECK(t.estadoCarga() == PainelTinta::Carga::Normal);
    CHECK(static_cast<int>(std::lround(p->parametros().getRawParameterValue(plugin::id::tintaLinhas)->load())) == 96);
    CHECK(p->imagemDoUsuario());
    CHECK(p->nomeImagem() == "retrato.jpg");
    CHECK(p->tamanhoImagem() == juce::Point<int>(128, 96));
    CHECK(t.zona().nome() == "retrato.jpg");
    (void)tocar(*p, 0.2); // tinta.linhas chega à FUNDIÇÃO pela ponte (pedirImagem no audio thread, RT-17)
    REQUIRE(teste::esperarFundicao(*p, 4));
    // A FUNDIÇÃO não reamostra (W = C, H = R): amp(c, R−1−y) = luminância reduzida (Linear).
    const auto esperado = cargas::reduzir(l->lum, 640, 480, 128, 96);
    auto* tb = p->imagensUi();
    REQUIRE(tb != nullptr);
    tb->atualizar();
    const auto& tab = tb->leitura();
    REQUIRE(tab.linhas == 96);
    REQUIRE(tab.colunas == 128);
    float pior = 0.0f;
    for (int y = 0; y < 96; ++y)
        for (int c = 0; c < 128; ++c)
            pior = std::max(pior, std::abs(tab.amp(c, 95 - y) - esperado[static_cast<std::size_t>(y * 128 + c)]));
    CHECK(pior <= 1e-6f);
}

TEST_CASE("05-08 AC-1: grande demais, colunas demais e arquivo inválido sempre com saída", "[plugin][cargas]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& t = dynamic_cast<EditorCIPHRA&>(*ed).tinta();

    // Grande demais (lado > 2048): "Reduzir para 128 × C".
    t.abrirImagem(imagem(2400, 1800, "foto.png"));
    REQUIRE(t.estadoCarga() == PainelTinta::Carga::GrandeDemais);
    CHECK(t.sobreposicao().conteudo().alerta);
    CHECK(t.sobreposicao().botao(0).getButtonText() == juce::String::fromUTF8("Reduzir para 128 × 171"));
    t.botaoCarga(0);
    REQUIRE(t.esperarCarga(10000));
    CHECK(p->tamanhoImagem() == juce::Point<int>(171, 128));
    CHECK(static_cast<int>(std::lround(p->parametros().getRawParameterValue(plugin::id::tintaLinhas)->load())) == 128);

    // Colunas demais: "Usar 51 fileiras" e "Recortar em 1024 colunas".
    t.abrirImagem(imagem(8000, 400, "panorama.png"));
    REQUIRE(t.estadoCarga() == PainelTinta::Carga::ColunasDemais);
    CHECK(t.sobreposicao().conteudo().texto ==
          juce::String::fromUTF8("Com 64 fileiras, a proporção 20 : 1 pede 1280 colunas (máximo 1024, ou 640 s a 2 col/s)."));
    t.botaoCarga(indiceBotao(t.sobreposicao(), "Usar 51"));
    REQUIRE(t.esperarCarga(10000));
    CHECK(p->tamanhoImagem() == juce::Point<int>(1020, 51));
    t.abrirImagem(imagem(8000, 400, "panorama.png"));
    t.botaoCarga(indiceBotao(t.sobreposicao(), "Recortar"));
    REQUIRE(t.esperarCarga(10000));
    CHECK(p->tamanhoImagem() == juce::Point<int>(1024, 64));
    // Esc cancela (o botão Cancelar).
    t.abrirImagem(imagem(8000, 400, "panorama.png"));
    CHECK(t.sobreposicao().keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)));
    CHECK(t.estadoCarga() == PainelTinta::Carga::Normal);

    // Arquivo inválido: motivo na zona, nada muda.
    const auto tam = p->tamanhoImagem();
    auto f = juce::File::createTempFile(".png");
    REQUIRE(f.replaceWithText("lixo"));
    t.abrirImagem(f);
    REQUIRE(t.esperarCarga(5000));
    CHECK(t.estadoCarga() == PainelTinta::Carga::Erro);
    CHECK(t.zona().nome().startsWith(juce::String::fromUTF8("⚠")));
    CHECK(p->tamanhoImagem() == tam);
    f.deleteFile();
}

// ---------------- F5: amostra ----------------

TEST_CASE("05-08 AC-2: lerAmostra WAV/AIFF/FLAC (16/24/float), mono = média, corte em 2^17", "[plugin][cargas]")
{
    teste::iniciarJuce();
    const auto x = seno(1000.0, 44100.0, 0.25);
    for (const auto& [bits, ext] : std::vector<std::pair<int, const char*>>{{16, ".wav"}, {24, ".wav"}, {32, ".wav"},
                                                                             {16, ".aiff"}, {24, ".aiff"}, {16, ".flac"}, {24, ".flac"}})
    {
        INFO(ext << " " << bits);
        const auto f = gravarWav(x, 44100.0, bits, ext);
        const auto a = cargas::lerAmostra(f);
        REQUIRE(a.ok);
        CHECK(a.fs == Catch::Approx(44100.0));
        CHECK(a.canais == 2);
        REQUIRE(a.x.size() == x.size());
        float pior = 0.0f;
        for (std::size_t i = 0; i < x.size(); ++i)
            pior = std::max(pior, std::abs(a.x[i] - 0.75f * x[i]));
        CHECK(pior <= (bits == 16 ? 1e-4f : 1e-6f));
        f.deleteFile();
    }
    const auto longo = gravarWav(seno(200.0, 48000.0, 3.0), 48000.0);
    const auto a = cargas::lerAmostra(longo);
    REQUIRE(a.ok);
    CHECK(a.longaDemais);
    CHECK(a.x.size() == static_cast<std::size_t>(cargas::AMOSTRA_MAX_N));
    CHECK(a.duracaoArquivo() == Catch::Approx(3.0));
    longo.deleteFile();
    const char lixo[] = "RIFF....lixo";
    CHECK_FALSE(cargas::lerAmostra(std::make_unique<juce::MemoryInputStream>(lixo, sizeof(lixo), false), "x.wav").ok);
    CHECK(cargas::lerAmostra(std::make_unique<juce::MemoryInputStream>(lixo, sizeof(lixo), false), "x.mp3").motivo ==
          juce::String::fromUTF8("só WAV, AIFF ou FLAC"));
}

TEST_CASE("05-08 AC-2: energia na banda da TINTA = DFT direta (±0,1 ponto percentual)", "[plugin][cargas]")
{
    // Banda padrão: f_lo − δ/2 … f_63 + δ/2 com δ = 4·48000/16384.
    const double d = 4.0 * 48000.0 / 16384.0;
    const double lo = 3000.0 - d / 2, hi = 3000.0 + 63.0 * d + d / 2;
    juce::Random rng(5);
    std::vector<float> ruido(2205);
    for (auto& v : ruido)
        v = rng.nextFloat() * 2.0f - 1.0f;
    const auto dentro = seno(3300.0, 48000.0, 0.05);
    const auto fora = seno(1000.0, 48000.0, 0.05);
    for (const std::vector<float>* x : std::vector<const std::vector<float>*>{&ruido, &dentro, &fora})
    {
        const auto e = cargas::espectro(x->data(), x->size(), 48000.0);
        const double rapido = cargas::energiaNaBanda(e, lo, hi);
        const double direto = energiaDireta(*x, 48000.0, lo, hi, e.nfft);
        CHECK(std::abs(rapido - direto) <= 1e-3);
        // [medido] contra a DFT de n pontos sem zeros a diferença é de vazamento nas bordas da banda (0,18 pp no ruído,
        // 0,57 pp no seno curto de 0,05 s); fica no relatório, não no critério.
    }
    CHECK(cargas::energiaNaBanda(cargas::espectro(dentro.data(), dentro.size(), 48000.0), lo, hi) > 0.9);
    CHECK(cargas::energiaNaBanda(cargas::espectro(fora.data(), fora.size(), 48000.0), lo, hi) < 0.01);
}

TEST_CASE("05-08 AC-2/AC-3: carga de amostra no GOLPE, portador fraco, longa demais e estado com cargas",
          "[plugin][cargas]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    auto& g = e.golpe();
    g.atualizar();
    REQUIRE(g.esperarCarga(5000));
    CHECK(g.zona().nome() == juce::String::fromUTF8("amostra de teste (padrão)"));
    CHECK(g.energiaNaBanda() >= 0.0);

    // 1 kHz: quase nada na banda → aviso, "Manter".
    const auto fraco = gravarWav(seno(1000.0, 48000.0, 0.9), 48000.0);
    g.abrirAmostra(fraco);
    REQUIRE(g.esperarCarga(5000));
    REQUIRE(g.estadoCarga() == PainelGolpe::Carga::Aviso);
    CHECK(g.portadorFraco());
    CHECK(g.sobreposicao().conteudo().texto.contains(juce::String::fromUTF8("a imagem vai sair fraca")));
    g.botaoCarga(0); // Manter
    CHECK(g.estadoCarga() == PainelGolpe::Carga::Normal);
    CHECK(p->amostraDoUsuario());
    CHECK(p->nomeAmostra() == fraco.getFileName());
    CHECK(g.textoEnergia().startsWith(juce::String::fromUTF8("⚠"))); // o aviso fica até trocar

    // Ruído: energia ≈ largura relativa da banda, sem aviso.
    juce::Random rng(9);
    std::vector<float> ruido(48000);
    for (auto& v : ruido)
        v = 0.5f * (rng.nextFloat() * 2.0f - 1.0f);
    const auto bom = gravarWav(ruido, 48000.0);
    g.abrirAmostra(bom);
    REQUIRE(g.esperarCarga(5000));
    CHECK(g.estadoCarga() == PainelGolpe::Carga::Normal);
    CHECK_FALSE(g.portadorFraco());
    CHECK(g.textoEnergia().endsWith(juce::String::fromUTF8("✓")));

    // Longa demais: "Usar os 2,73 s iniciais".
    const auto longo = gravarWav(seno(3300.0, 48000.0, 3.5), 48000.0);
    g.abrirAmostra(longo);
    REQUIRE(g.esperarCarga(5000));
    REQUIRE(g.estadoCarga() == PainelGolpe::Carga::LongaDemais);
    CHECK(g.sobreposicao().botao(0).getButtonText() == juce::String::fromUTF8("Usar os 2,73 s iniciais"));
    g.botaoCarga(0);
    CHECK(g.estadoCarga() == PainelGolpe::Carga::Normal);
    CHECK(p->duracaoAmostra() == Catch::Approx(131072.0 / 48000.0));

    // Imagem também, e estado: salvar → recarregar → nomes e saída iguais (AC-3, AC-F2).
    auto& t = e.tinta();
    t.abrirImagem(imagem(300, 200, "rosto_meu.png"));
    t.botaoCarga(indiceBotao(t.sobreposicao(), "Escrever"));
    REQUIRE(t.esperarCarga(5000));
    REQUIRE(teste::esperarFundicao(*p, 4));
    ed.reset();
    juce::MemoryBlock blob;
    p->getStateInformation(blob);
    auto q = novo();
    q->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    REQUIRE(teste::esperarFundicao(*q, 4));
    CHECK(q->nomeImagem() == "rosto_meu.png");
    CHECK(q->nomeAmostra() == longo.getFileName());
    CHECK(q->tamanhoImagem() == p->tamanhoImagem());
    // Processor p de novo do zero com o mesmo blob, para os dois começarem iguais.
    auto r = novo();
    r->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    REQUIRE(teste::esperarFundicao(*r, 4));
    const auto sq = tocar(*q, 10.0), sr = tocar(*r, 10.0);
    CHECK(sq.l == sr.l);
    CHECK(sq.r == sr.r);
    float pico = 0.0f;
    for (float v : sq.l)
        pico = std::max(pico, std::abs(v));
    CHECK(pico > 1e-4f); // tocou de fato
    // O editor novo mostra nome e energia sem reabrir o arquivo.
    std::unique_ptr<juce::AudioProcessorEditor> ed2(q->createEditor());
    auto& g2 = dynamic_cast<EditorCIPHRA&>(*ed2).golpe();
    g2.atualizar();
    REQUIRE(g2.esperarCarga(5000));
    CHECK(g2.zona().nome() == longo.getFileName());
    CHECK(g2.energiaNaBanda() > 0.5);
    CHECK(dynamic_cast<EditorCIPHRA&>(*ed2).tinta().zona().nome() == "rosto_meu.png");
    for (const auto& f : {fraco, bom, longo})
        f.deleteFile();
}

TEST_CASE("05-08 AC-2: amostra a 44,1 e 96 kHz toca na altura original (±1 cent)", "[plugin][cargas]")
{
    for (double fsA : {44100.0, 96000.0})
    {
        INFO("fs da amostra " << fsA);
        auto p = novo();
        teste::definir(*p, plugin::id::tintaModo, 0.0f); // sem tinta
        teste::definir(*p, plugin::id::golpeVarCents, 0.0f);
        teste::definir(*p, plugin::id::golpeLpBase, 20000.0f);
        const auto x = seno(1000.0, fsA, 1.2);
        REQUIRE(p->carregarAmostraUsuario(x, fsA, "seno.wav"));
        REQUIRE(teste::esperarFundicao(*p, 4));
        const auto s = tocar(*p, 3.0);
        // Pico da FFT de 65536 pontos (Hann) a partir de 0,5 s, com interpolação parabólica no log da magnitude.
        constexpr std::size_t N = 65536;
        std::vector<std::complex<double>> a(N);
        for (std::size_t i = 0; i < N; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(i) / N);
            a[i] = w * static_cast<double>(s.l[24000 + i]);
        }
        analise::FftTabelada fft;
        fft.preparar(N);
        fft.transformar(a.data());
        std::size_t k = 1;
        for (std::size_t i = 2; i < N / 2; ++i)
            if (std::abs(a[i]) > std::abs(a[k]))
                k = i;
        const double ym = std::log(std::abs(a[k - 1])), y0 = std::log(std::abs(a[k])), yp = std::log(std::abs(a[k + 1]));
        const double frac = 0.5 * (ym - yp) / (ym - 2.0 * y0 + yp);
        const double f = (static_cast<double>(k) + frac) * FS / N;
        CHECK(std::abs(1200.0 * std::log2(f / 1000.0)) <= 1.0);
    }
}

// ---------------- Estado de UI, teclado, tempo real ----------------

TEST_CASE("05-08 AC-3: CPUI v3 (nomes e preset) e leitura de v2", "[plugin][cargas]")
{
    namespace eu = plugin::estadoui;
    eu::Ui u;
    u.tema = eu::Tema::Caderno;
    u.lupa.n = 4096;
    u.nomeImagem = juce::String::fromUTF8("ação.png");
    u.nomeAmostra = "kick.wav";
    u.preset = 5;
    const auto lida = eu::lerUi(eu::escreverUi(u));
    CHECK(lida.tema == eu::Tema::Caderno);
    CHECK(lida.lupa.n == 4096);
    CHECK(lida.nomeImagem == u.nomeImagem);
    CHECK(lida.nomeAmostra == "kick.wav");
    CHECK(lida.preset == 5);
    // v2 (05-07): sem nomes nem preset.
    juce::MemoryOutputStream v2;
    v2.write(eu::MAGICO, 4);
    v2.writeInt(2);
    v2.writeInt(1);
    v2.writeInt(16384);
    v2.writeInt(1);
    v2.writeFloat(-48.0f);
    v2.writeInt(0);
    const auto l2 = eu::lerUi(v2.getMemoryBlock());
    CHECK(l2.tema == eu::Tema::Caderno);
    CHECK(l2.lupa.n == 16384);
    CHECK(l2.nomeImagem.isEmpty());
    CHECK(l2.preset == 0);
}

TEST_CASE("05-08 AC-5: Escolher arquivo, botões do recorte e seletor de preset têm foco e nome", "[plugin][cargas]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    ed->setVisible(true);
    for (juce::Component* c : {static_cast<juce::Component*>(&e.tinta().botaoEscolher()),
                               static_cast<juce::Component*>(&e.golpe().botaoEscolher()),
                               static_cast<juce::Component*>(&e.cabecalho().botaoPreset())})
    {
        CHECK(c->isVisible());
        CHECK(c->getWantsKeyboardFocus());
        CHECK(c->getTitle().isNotEmpty());
        CHECK(c->isEnabled());
    }
    auto& t = e.tinta();
    t.abrirImagem(imagem(640, 480));
    auto& s = t.sobreposicao();
    REQUIRE(s.isVisible());
    for (int i = 0; i < s.nBotoes(); ++i)
    {
        CHECK(s.botao(i).getWantsKeyboardFocus());
        CHECK(s.botao(i).getTitle().isNotEmpty());
    }
    for (int i = 0; i < 3; ++i)
        CHECK(s.fileira(i).getTitle().endsWith("fileiras"));
    // Enter/Espaço num TextButton com foco chamam triggerClick (Button::keyPressed, juce_Button.cpp), que é assíncrono
    // (mensagem); sem message loop no teste, chama-se o mesmo onClick.
    s.botao(indiceBotao(s, "Escrever")).onClick();
    REQUIRE(t.esperarCarga(5000));
    CHECK(t.estadoCarga() == PainelTinta::Carga::Normal);
    CHECK(p->imagemDoUsuario());
}

TEST_CASE("05-08 AC-6: trocas de imagem e amostra sem alocação no processBlock", "[plugin][cargas]")
{
    auto p = novo();
    std::uint64_t aloc = 0;
    (void)tocar(*p, 1.0, &aloc);
    CHECK(aloc == 0);
    auto l = imagem(300, 200);
    const auto red = cargas::reduzir(l->lum, 300, 200, 96, 64);
    REQUIRE(p->carregarImagemUsuario(red, 96, 64, "a.png"));
    REQUIRE(p->carregarAmostraUsuario(seno(3300.0, 44100.0, 0.5), 44100.0, "b.wav"));
    // Toca durante a construção na FUNDIÇÃO e depois da troca.
    (void)tocar(*p, 2.0, &aloc);
    CHECK(aloc == 0);
    REQUIRE(teste::esperarFundicao(*p, 5));
    (void)tocar(*p, 1.0, &aloc);
    CHECK(aloc == 0);
    CHECK(p->contadoresFundicao().construidos >= 5);
}
