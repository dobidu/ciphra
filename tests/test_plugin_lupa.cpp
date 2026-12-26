// Plano 05-07: LUPA ao vivo. AC-1 (revelação = STFT de referência, N, Enquadrar, Contraste, Normalizar, chip, CHAVE
// "ativo", CPUI v2), AC-2 (Legibilidade nesta lente = ρ₁ do Medidor com N = N1), AC-5 (teclado da LUPA), AC-6
// (0 alocação e saída bit a bit com a LUPA recebendo; FIFO cheia descarta e conta).
#include "rt_alloc_guard.h"

#include "CIPHRAProcessor.h"
#include "EstadoUi.h"
#include "Parametros.h"
#include "plugin_teste.h"
#include "comum/Exato.h"
#include "lupa/ArquivoLupa.h"
#include "lupa/ExportarPng.h"
#include "lupa/Revelacao.h"
#include "tinta/Chave.h"
#include "ui/EditorCIPHRA.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <cstring>
#include <map>
#include <fstream>
#include <memory>
#include <numbers>
#include <random>
#include <thread>
#include <vector>

using namespace ciphra;
using namespace ciphra::plugin::ui;
using namespace std::chrono_literals;
using Relogio = std::chrono::steady_clock;

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

std::vector<float> lerF32(const char* nome)
{
    std::ifstream f(std::string(CIPHRA_GOLDEN_DIR) + "/" + nome, std::ios::binary | std::ios::ate);
    REQUIRE(f.good());
    std::vector<float> v(static_cast<std::size_t>(f.tellg()) / sizeof(float));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(float)));
    return v;
}

std::unique_ptr<CIPHRAProcessor> novo(bool sidechain = false)
{
    teste::iniciarJuce();
    auto p = std::make_unique<CIPHRAProcessor>();
    if (sidechain)
    {
        teste::definir(*p, plugin::id::tintaPortador, static_cast<float>(CIPHRAProcessor::PORTADOR_SIDECHAIN));
        auto layout = p->getBusesLayout();
        layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        REQUIRE(p->setBusesLayout(layout));
    }
    p->setRateAndBufferSizeDetails(FS, BLOCO);
    p->prepareToPlay(FS, BLOCO);
    REQUIRE(teste::esperarFundicao(*p, 3));
    return p;
}

// Ruído + senoide em 3000 Hz (determinístico).
std::vector<float> sinalTeste(std::size_t n)
{
    std::mt19937 g(7);
    std::normal_distribution<float> d(0.0f, 0.05f);
    std::vector<float> x(n);
    for (std::size_t i = 0; i < n; ++i)
        x[i] = 0.5f * static_cast<float>(std::sin(2.0 * std::numbers::pi * 3000.0 * static_cast<double>(i) / FS)) + d(g);
    return x;
}

// |X_k|/Σw em dB por DFT direta em double (Hann periódica): a STFT de referência do AC-1.
double dbDireto(const std::vector<float>& x, std::int64_t ini, int n, int k)
{
    std::complex<double> s{};
    double somaW = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * i / n);
        somaW += w;
        const double ang = -2.0 * std::numbers::pi * static_cast<double>(k) * i / n;
        s += x[static_cast<std::size_t>(ini + i)] * w * std::complex<double>(std::cos(ang), std::sin(ang));
    }
    return 20.0 * std::log10(std::abs(s) / somaW + lupa::EPS_MAG);
}

// Toca blocos com uma nota a cada 200 (GOLPE como portador); a LUPA drena entre blocos se `lupa` não for nulo.
std::vector<float> tocar(CIPHRAProcessor& p, int blocos, std::uint64_t& alocacoes, PainelLupa* lupa = nullptr)
{
    std::vector<float> saida;
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    alocacoes = 0;
    for (int b = 0; b < blocos; ++b)
    {
        buf.clear();
        midi.clear();
        if (b % 200 == 0)
        {
            const juce::uint8 on[3] = {0x90, 36, 110};
            midi.addEvent(on, 3, 0);
        }
        {
            teste::ScopedThreadRt rt;
            const auto a0 = teste::alocacoesRt();
            p.processBlock(buf, midi);
            alocacoes += teste::alocacoesRt() - a0;
        }
        for (int c = 0; c < 2; ++c)
            saida.insert(saida.end(), buf.getReadPointer(c), buf.getReadPointer(c) + BLOCO);
        if (lupa != nullptr && b % 4 == 0)
            lupa->tique();
    }
    return saida;
}

juce::File arquivoGolden(const char* nome)
{
    return juce::File(juce::String(CIPHRA_GOLDEN_DIR)).getChildFile(nome);
}

juce::var lerJson(const char* nome)
{
    const auto v = juce::JSON::parse(arquivoGolden(nome));
    REQUIRE(v.isObject());
    return v;
}

std::vector<double> vetor(const juce::var& v)
{
    std::vector<double> r;
    for (const auto& e : *v.getArray())
        r.push_back(static_cast<double>(e));
    return r;
}

// Regrava x (mono) num formato do JUCE; devolve o arquivo temporário.
juce::File regravar(juce::AudioFormat& fmt, const std::vector<float>& x, double fs, int bits, bool flutuante, const char* ext)
{
    auto f = juce::File::createTempFile(ext);
    std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream>(f);
    REQUIRE(static_cast<juce::FileOutputStream*>(out.get())->openedOk());
    const auto op = juce::AudioFormatWriterOptions{}
                        .withSampleRate(fs)
                        .withNumChannels(1)
                        .withBitsPerSample(bits)
                        .withSampleFormat(flutuante ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint
                                                    : juce::AudioFormatWriterOptions::SampleFormat::integral);
    auto w = fmt.createWriterFor(out, op);
    REQUIRE(w != nullptr);
    if (flutuante)
    {
        const float* ch[1] = {x.data()};
        REQUIRE(w->writeFromFloatArrays(ch, 1, static_cast<int>(x.size())));
    }
    else
    {
        // Inteiros de 32 bits alinhados à esquerda (AudioFormatWriter::write, juce_AudioFormatWriter.h): x = q/32768
        // vira q·2¹⁶, exato em 16 e 24 bits. writeFromFloatArrays escalaria por 2^(b−1) − 1 e não seria sem perda.
        std::vector<int> v(x.size());
        for (std::size_t i = 0; i < x.size(); ++i)
            v[i] = static_cast<int>(std::lround(static_cast<double>(x[i]) * 32768.0)) * 65536;
        const int* ch[2] = {v.data(), nullptr};
        REQUIRE(w->write(ch, static_cast<int>(v.size())));
    }
    w.reset();
    return f;
}

// Chunks de um PNG: (tipo, dados); confere o CRC de cada um com a conta própria.
struct ChunkPng
{
    std::string tipo;
    std::vector<std::uint8_t> dados;
    bool crcOk = false;
};
std::vector<ChunkPng> chunksPng(const juce::MemoryBlock& b)
{
    std::vector<ChunkPng> r;
    const auto* d = static_cast<const std::uint8_t*>(b.getData());
    const std::size_t n = b.getSize();
    static constexpr std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    REQUIRE(n >= 8);
    REQUIRE(std::memcmp(d, sig, 8) == 0);
    auto be = [&](std::size_t i) {
        return (std::uint32_t{d[i]} << 24) | (std::uint32_t{d[i + 1]} << 16) | (std::uint32_t{d[i + 2]} << 8) | d[i + 3];
    };
    for (std::size_t i = 8; i + 12 <= n;)
    {
        const auto len = be(i);
        REQUIRE(i + 12 + len <= n);
        ChunkPng c;
        c.tipo.assign(reinterpret_cast<const char*>(d + i + 4), 4);
        c.dados.assign(d + i + 8, d + i + 8 + len);
        c.crcOk = lupa::crc32(d + i + 4, 4 + len) == be(i + 8 + len);
        r.push_back(std::move(c));
        i += 12 + len;
    }
    return r;
}
} // namespace

TEST_CASE("05-07 AC-1: matriz da Revelacao = STFT de referência (DFT direta), hop N/4, só a faixa da vista", "[plugin][lupa]")
{
    const auto x = sinalTeste(48000);
    for (int n : {1024, 4096})
    {
        lupa::Revelacao r;
        r.preparar(FS, 96000);
        lupa::Vista v;
        v.n = n;
        v.fMin = 2500.0;
        v.fMax = 3500.0;
        v.duracaoS = 0.5;
        r.definirVista(v, false);
        // Empurra em pedaços irregulares (como a FIFO): o resultado não depende do corte.
        std::size_t i = 0;
        for (std::size_t passo : {100u, 256u, 7u, 4096u})
            for (int k = 0; k < 3 && i < x.size(); ++k)
            {
                const auto m = std::min(passo, x.size() - i);
                r.empurrar(x.data() + i, m, 0.0, 0.0);
                i += m;
            }
        r.empurrar(x.data() + i, x.size() - i, 0.0, 0.0);
        REQUIRE(r.atualizar());
        CHECK(r.hop() == n / 4);
        CHECK(r.kMin() == static_cast<int>(std::floor(2500.0 * n / FS)));
        CHECK(r.bins() == static_cast<int>(std::ceil(3500.0 * n / FS)) - r.kMin() + 1);
        const int Q = r.quadros();
        CHECK(Q == static_cast<int>(std::floor(0.5 * FS / (n / 4))));
        // O quadro mais novo é o último completo.
        CHECK(r.inicioQuadro(Q - 1) == ((48000 - n) / (n / 4)) * (n / 4));
        double pior = 0.0;
        for (int q : {0, Q / 2, Q - 1})
            for (int b = 0; b < r.bins(); b += std::max(1, r.bins() / 7))
            {
                const double ref = dbDireto(x, r.inicioQuadro(q), n, r.kMin() + b);
                if (ref > -120.0)
                    pior = std::max(pior, std::abs(r.db(b, q) - ref));
            }
        WARN("[medido] N " << n << ": |Δ| máx. contra a DFT direta " << pior << " dB");
        CHECK(pior <= 1e-9); // AC-1
    }
}

TEST_CASE("05-07 AC-1: arquivo (vista fixa no início), lacuna e Normalizar por fileira (mediana temporal)", "[plugin][lupa]")
{
    const auto x = sinalTeste(48000);
    lupa::Revelacao r;
    r.preparar(FS, x.size(), false);
    lupa::Vista v;
    v.n = 1024;
    v.duracaoS = 0.25;
    r.definirVista(v, true);
    r.empurrar(x.data(), x.size(), 0.0, 2.0 / FS);
    r.atualizar();
    REQUIRE(r.quadros() == static_cast<int>(std::floor(0.25 * FS / 256)));
    CHECK(r.inicioQuadro(0) == 0);
    std::vector<float> xs;
    std::vector<double> pos;
    r.trecho(1000, 10, xs, pos);
    CHECK(comum::igualExato(xs[3], x[1003]));
    CHECK(std::abs(pos[3] - 1003 * 2.0 / FS) < 1e-12);

    // Mediana como numpy.median (Q par: média dos dois do meio).
    std::vector<float> med;
    r.medianas(med);
    REQUIRE(static_cast<int>(med.size()) == r.bins());
    for (int b : {0, 64, 128, r.bins() - 1})
    {
        std::vector<double> col;
        for (int q = 0; q < r.quadros(); ++q)
            col.push_back(r.db(b, q));
        std::sort(col.begin(), col.end());
        const std::size_t Q = col.size();
        const double m = Q % 2 ? col[Q / 2] : 0.5 * (col[Q / 2 - 1] + col[Q / 2]);
        CHECK(std::abs(med[static_cast<std::size_t>(b)] - m) < 1e-4);
    }

    // Lacuna (limpar): a vista recomeça; ao vivo só os quadros novos.
    lupa::Revelacao vivo;
    vivo.preparar(FS, 64 * 48000);
    vivo.definirVista(v, false);
    vivo.empurrar(x.data(), 24000, 0.0, 0.0);
    vivo.atualizar();
    CHECK(vivo.quadros() > 0);
    vivo.limpar();
    vivo.atualizar();
    CHECK(vivo.quadros() == 0);
    vivo.empurrar(x.data(), 2048, 0.0, 0.0);
    vivo.atualizar();
    CHECK(vivo.quadros() == (2048 - 1024) / 256 + 1);
    CHECK(vivo.inicioQuadro(0) == 0);
}

TEST_CASE("05-07 AC-1/AC-5: N, Enquadrar, chip, CHAVE ativo, Contraste e teclado da LUPA", "[plugin][lupa]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    auto& l = e.lupa();
    CHECK(l.vista() == plugin::estadoui::VistaLupa{}); // padrão: 1024, sem Enquadrar, −60 dB, sem normalizar
    CHECK(l.valoresN() == std::vector<int>{1024, 4096, 16384, 32768});
    CHECK(l.textoChip() == "FORA DE FOCO");
    CHECK(l.textoLeitura().startsWith(juce::String::fromUTF8("Δt 21,3 ms · Δf 46,9 Hz")));
    CHECK_FALSE(l.enquadrarPossivel());
    l.definirEnquadrar(true);
    CHECK_FALSE(l.vista().enquadrar); // Enquadrar só com N ≥ N1
    l.passoN(+1);
    CHECK(l.vista().n == 4096);
    CHECK(l.textoChip() == "AINDA FORA DE FOCO");
    l.passoN(+1);
    CHECK(l.vista().n == 16384);
    CHECK(l.textoChip() == juce::String::fromUTF8("CHAVE · ENQUADRE ↕"));
    CHECK(l.textoLeitura().startsWith(juce::String::fromUTF8("Δt 341 ms · Δf 2,93 Hz")));
    l.definirEnquadrar(true);
    CHECK(l.textoChip() == "EM FOCO");
    CHECK(l.naChave());
    // Enquadrar: f_lo − δ … f_hi + δ (VOCABULARIO) × a duração da imagem C/c (rosto64 a 2 col/s = 32 s).
    {
        const auto& v = l.revelacao().vista();
        const tinta::Chave c{};
        CHECK(std::abs(v.fMin - (c.frequencia(0) - c.delta())) < 1e-9);
        CHECK(std::abs(v.fMax - (c.frequencia(c.linhas - 1) + c.delta())) < 1e-9);
        CHECK(std::abs(v.duracaoS - 32.0) < 1e-9);
        CHECK(l.avisoCorte().isEmpty());
    }
    e.tique();
    CHECK(e.cabecalho().indicador().estado() == IndicadorChave::Estado::Ativo);
    l.passoN(-2); // N < N1 desliga o Enquadrar
    CHECK_FALSE(l.vista().enquadrar);
    e.tique();
    CHECK(e.cabecalho().indicador().estado() == IndicadorChave::Estado::Viavel);
    // Clique no indicador da CHAVE: N1 + Enquadrar.
    e.cabecalho().indicador().onClick();
    CHECK(l.vista().n == 16384);
    CHECK(l.vista().enquadrar);
    // Imagem mais longa que o anel: Enquadrar corta em 64 s, com aviso.
    teste::definir(*p, plugin::id::tintaColunasPorS, 0.5f); // 64 colunas a 0,5 col/s = 128 s
    l.definirEnquadrar(true);
    CHECK(std::abs(l.revelacao().vista().duracaoS - 64.0) < 1e-9);
    CHECK(l.avisoCorte().contains("64 s"));
    teste::definir(*p, plugin::id::tintaColunasPorS, 2.0f);

    // Teclado no espectro (AC-5): ←/→ N, E, F, ↑/↓ Contraste ±6 dB.
    auto* esp = dynamic_cast<EspectroLupa*>(l.getComponentAt(l.areaEspectro().getCentre()));
    REQUIRE(esp != nullptr);
    CHECK(esp->getWantsKeyboardFocus());
    esp->keyPressed(juce::KeyPress(juce::KeyPress::rightKey));
    CHECK(l.vista().n == 32768);
    CHECK(l.textoChip() == "EM FOCO");
    esp->keyPressed(juce::KeyPress('e'));
    CHECK_FALSE(l.vista().enquadrar);
    CHECK(l.textoChip() == juce::String::fromUTF8("ENQUADRE ↕"));
    esp->keyPressed(juce::KeyPress('f'));
    CHECK(l.vista().normalizar);
    CHECK(l.textoLeitura().endsWith("por fileira"));
    esp->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
    CHECK(std::abs(l.vista().contrasteDb + 66.0f) < 1e-6f);
    for (int i = 0; i < 30; ++i)
        esp->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
    CHECK(std::abs(l.vista().contrasteDb - plugin::estadoui::CONTRASTE_MIN_DB) < 1e-6f); // preso na faixa
    // A vista vai ao processor (estado de UI) a cada mudança.
    CHECK(p->vistaLupa() == l.vista());
    // Leitor de tela: valor com leitura, chip e nesta lente.
    auto* h = esp->getAccessibilityHandler();
    if (h != nullptr && h->getValueInterface() != nullptr) // o handler só nasce com o componente na tela
        CHECK(h->getValueInterface()->getCurrentValueAsString().contains("nesta lente"));
    CHECK(l.textoLente().contains("nesta lente"));
    l.calcularLente(); // sem áudio: "—" com o motivo
    CHECK_FALSE(l.lente().valido);
    CHECK(l.textoLente() == juce::String::fromUTF8("nesta lente — medindo"));

    // CHAVE em 8192: o N1 entra na lista no lugar do 16384.
    teste::definir(*p, plugin::id::tintaChaveN1, 0.0f);
    e.tique();
    CHECK(l.valoresN() == std::vector<int>{1024, 4096, 8192, 32768});
}

TEST_CASE("05-07 AC-1: vista da LUPA no CPUI v2 (ida e volta; v1 → vista padrão; campos inválidos → padrão)", "[plugin][lupa]")
{
    using namespace plugin::estadoui;
    using Tema = plugin::estadoui::Tema;
    Ui u;
    u.tema = Tema::Caderno;
    u.lupa = {16384, true, -48.0f, true};
    CHECK(lerUi(escreverUi(u)).lupa == u.lupa);
    CHECK(lerUi(escreverUi(u)).tema == Tema::Caderno);
    // Bloco v1 (05-06): tema lido, vista padrão.
    juce::MemoryOutputStream v1;
    v1.write(MAGICO, 4);
    v1.writeInt(1);
    v1.writeInt(1);
    const auto lido = lerUi(v1.getMemoryBlock());
    CHECK(lido.tema == Tema::Caderno);
    CHECK(lido.lupa == VistaLupa{});
    // Campos fora da faixa.
    u.lupa = {777, true, 50.0f, false};
    const auto ruim = lerUi(escreverUi(u));
    CHECK(ruim.lupa.n == 1024);
    CHECK(std::abs(ruim.lupa.contrasteDb + 60.0f) < 1e-6f);
    CHECK(ruim.lupa.enquadrar);

    // Pelo processor: salvar → recarregar volta a mesma vista.
    auto p = novo();
    p->definirVistaLupa({4096, false, -72.0f, true});
    juce::MemoryBlock blob;
    p->getStateInformation(blob);
    auto q = novo();
    q->setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    CHECK(q->vistaLupa() == VistaLupa{4096, false, -72.0f, true});
}

TEST_CASE("05-07 AC-6: com a LUPA recebendo, 0 alocação e saída bit a bit; a revelação enche", "[plugin][lupa]")
{
    constexpr int BLOCOS = 600;
    auto ref = novo();
    std::uint64_t alocRef = 0;
    const auto sRef = tocar(*ref, BLOCOS, alocRef);
    CHECK(alocRef == 0);

    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    std::uint64_t aloc = 0;
    const auto s = tocar(*p, BLOCOS, aloc, &e.lupa());
    CHECK(aloc == 0);
    REQUIRE(s.size() == sRef.size());
    CHECK(std::memcmp(s.data(), sRef.data(), s.size() * sizeof(float)) == 0);
    e.lupa().tique(true);
    CHECK(p->alimento().descartadosLupa() == 0);
    CHECK(e.lupa().pedacosRecebidos() == static_cast<std::uint64_t>(BLOCOS * BLOCO / plugin::PedacoLupa::N));
    CHECK(e.lupa().revelacao().total() == static_cast<std::int64_t>(BLOCOS) * BLOCO);
    // 600 blocos = 6,4 s < 8 s da vista: todos os quadros completos.
    CHECK(e.lupa().revelacao().quadros() == (BLOCOS * BLOCO - 1024) / 256 + 1);
    CHECK(e.lupa().imagemEspectro().isValid());
    // A revelação é da saída final: o quadro mais novo bate com a DFT direta da média dos canais gravada.
    {
        std::vector<float> mono(static_cast<std::size_t>(BLOCOS) * BLOCO);
        for (int b = 0; b < BLOCOS; ++b)
            for (int i = 0; i < BLOCO; ++i)
            {
                const auto base = static_cast<std::size_t>(b) * 2 * BLOCO;
                mono[static_cast<std::size_t>(b) * BLOCO + static_cast<std::size_t>(i)] =
                    0.5f * (s[base + static_cast<std::size_t>(i)] + s[base + BLOCO + static_cast<std::size_t>(i)]);
            }
        const auto& r = e.lupa().revelacao();
        int conferidos = 0;
        for (int q = 0; q < r.quadros(); q += 97)
        for (int b = 1; b < r.bins(); b += 37)
        {
            const double esperado = dbDireto(mono, r.inicioQuadro(q), 1024, r.kMin() + b);
            if (esperado > -120.0)
            {
                CHECK(std::abs(r.db(b, q) - esperado) < 1e-9);
                ++conferidos;
            }
        }
        CHECK(conferidos > 3);
    }
    // Lacuna (bypass): a revelação recomeça no próximo pedaço.
    {
        juce::AudioBuffer<float> buf(2, BLOCO);
        juce::MidiBuffer midi;
        p->processBlockBypassed(buf, midi);
        std::uint64_t a = 0;
        tocar(*p, 4, a, nullptr);
        e.lupa().tique(true);
        CHECK(e.lupa().revelacao().total() == 4 * BLOCO);
    }
}

TEST_CASE("05-07 AC-6: FIFO da LUPA cheia descarta e conta, sem alocar (base 20 C5)", "[plugin][lupa]")
{
    auto p = novo();
    p->alimento().ligar(true); // como o editor, mas sem ninguém drenando
    std::uint64_t aloc = 0;
    tocar(*p, 400, aloc); // 400 blocos de 512 = 800 pedaços > 512
    CHECK(aloc == 0);
    CHECK(p->alimento().descartadosLupa() == 400 * 2 - plugin::AlimentoUi::FIFO_LUPA_N);
    p->alimento().ligar(false);
    // Desligado: nada é copiado.
    const auto antes = p->alimento().descartadosLupa();
    tocar(*p, 50, aloc);
    CHECK(p->alimento().descartadosLupa() == antes);
}

TEST_CASE("05-07 AC-2: Legibilidade nesta lente com N = N1 bate com o ρ₁ do Medidor (±0,02)", "[plugin][lupa]")
{
    auto p = novo(true);
    const auto x = lerF32("tinta_portador_0a32s.f32");
    const std::size_t total = 20 * 48000;
    REQUIRE(x.size() >= total);
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    auto& l = e.lupa();
    l.definirN(16384);
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    for (std::size_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        const int n = static_cast<int>(std::min<std::size_t>(BLOCO, total - s0));
        buf.setSize(2, n, false, false, true);
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(x.data() + s0, n, buf.getWritePointer(ch));
        midi.clear();
        p->processBlock(buf, midi);
        l.tique();
        while (p->medidor().pendentes() > medidor::Medidor::FIFO_N / 2)
            std::this_thread::sleep_for(1ms);
    }
    l.tique(true);
    // Espera o Medidor publicar a última janela.
    const auto prazo = Relogio::now() + 60000ms;
    auto ultimo = p->medidor().calculos();
    auto desde = Relogio::now();
    while (Relogio::now() < prazo)
    {
        std::this_thread::sleep_for(10ms);
        const auto c = p->medidor().calculos();
        if (c != ultimo || p->medidor().pendentes() > 0)
        {
            ultimo = c;
            desde = Relogio::now();
        }
        else if (c > 0 && Relogio::now() - desde >= 1500ms)
            break;
    }
    const auto num = p->numerosMedidor();
    REQUIRE(num.rhoValido);
    // A mesma janela do Medidor: o editor abriu antes do 1.º bloco, então o fluxo da LUPA conta desde a amostra 0, como
    // o do Medidor (fimJanela).
    REQUIRE(l.revelacao().total() == static_cast<std::int64_t>(total));
    l.calcularLente(num.fimJanela);
    REQUIRE(l.lente().valido);
    WARN("[medido] nesta lente (N = 16384, janela do Medidor) ρ " << l.lente().rho << "; Medidor ρ₁ " << num.rho1
                                                             << " (janela até " << num.fimJanela << ")");
    CHECK(std::abs(l.lente().rho - num.rho1) <= 0.02);
    // N comum: a lente lê pouco (o canvas mostra 0,03 em 1024).
    l.definirN(1024);
    l.calcularLente();
    REQUIRE(l.lente().valido);
    CHECK(l.lente().rho < num.rho1 - 0.2);
    WARN("[medido] nesta lente em N = 1024: ρ " << l.lente().rho);
    l.atualizar();
    CHECK(l.legibilidade().getDescription().contains("nesta lente"));
}

TEST_CASE("05-07 AC-3: CRC-32 da PNG spec (valor de verificação) e pixel do Contraste", "[plugin][lupa][png]")
{
    const std::string v = "123456789";
    CHECK(lupa::crc32(reinterpret_cast<const std::uint8_t*>(v.data()), v.size()) == 0xCBF43926u); // check value do CRC-32
    const std::uint8_t iend[4] = {'I', 'E', 'N', 'D'};
    CHECK(lupa::crc32(iend, 4) == 0xAE426082u);
    CHECK(lupa::crc32(reinterpret_cast<const std::uint8_t*>(v.data()) + 4, 5, lupa::crc32(reinterpret_cast<const std::uint8_t*>(v.data()), 4)) ==
          0xCBF43926u);
    CHECK(lupa::pixelDb(0.0, -60.0) == 255);
    CHECK(lupa::pixelDb(-60.0, -60.0) == 0);
    CHECK(lupa::pixelDb(-90.0, -60.0) == 0);
    CHECK(lupa::pixelDb(-30.0, -60.0) == 128); // 127,5 → 128
    CHECK(lupa::pngCinza({1, 2, 3}, 2, 2, {}).isEmpty()); // dimensões erradas
    CHECK(lupa::pngCinza({1, 2, 3, 4}, 2, 2, {{"", "x"}}).isEmpty()); // keyword vazia (§11.3.4.3)
}

TEST_CASE("05-07 AC-3: PNG da revelação — 8 bits cinza, pixel ≤ 1 LSB da matriz, tEXt e CRC", "[plugin][lupa][png]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& e = dynamic_cast<EditorCIPHRA&>(*ed);
    auto& l = e.lupa();
    l.definirN(4096);
    l.definirNormalizar(true);
    l.definirContraste(-48.0f);
    std::uint64_t aloc = 0;
    tocar(*p, 400, aloc, &l);
    l.tique(true);
    REQUIRE(l.revelacao().quadros() > 10);

    const char* envSaida = std::getenv("CIPHRA_PNG_SAIDA");
    const auto destino = envSaida != nullptr ? juce::File(juce::String(envSaida)) : juce::File::createTempFile(".png");
    juce::String erro;
    REQUIRE(l.exportarPng(destino, &erro));
    juce::MemoryBlock b;
    REQUIRE(destino.loadFileAsData(b));
    const auto ch = chunksPng(b);
    REQUIRE(ch.size() >= 4);
    CHECK(ch.front().tipo == "IHDR");
    CHECK(ch.back().tipo == "IEND");
    std::map<std::string, std::string> txt;
    for (const auto& c : ch)
    {
        CHECK(c.crcOk);
        if (c.tipo == "tEXt")
        {
            const auto z = std::find(c.dados.begin(), c.dados.end(), std::uint8_t{0});
            REQUIRE(z != c.dados.end());
            txt[std::string(c.dados.begin(), z)] = std::string(z + 1, c.dados.end());
        }
    }
    const auto& r = l.revelacao();
    const int W = r.quadros(), H = r.bins();
    {
        const auto& h = ch.front().dados;
        REQUIRE(h.size() == 13);
        CHECK(((h[0] << 24) | (h[1] << 16) | (h[2] << 8) | h[3]) == W);
        CHECK(((h[4] << 24) | (h[5] << 16) | (h[6] << 8) | h[7]) == H);
        CHECK(h[8] == 8);  // profundidade
        CHECK(h[9] == 0);  // cinza
    }
    CHECK(txt["CIPHRA:N"] == "4096");
    CHECK(txt["CIPHRA:fs"] == "48000");
    CHECK(txt["CIPHRA:contraste_db"] == "-48");
    CHECK(txt["CIPHRA:normalizar"] == "1");
    CHECK(txt["CIPHRA:chave"].rfind("N1=16384 m=4 f_lo=3000", 0) == 0);
    CHECK(txt["CIPHRA:modo"] == "ao vivo");
    CHECK(txt["Software"].rfind("CIPHRA", 0) == 0);
    WARN("[medido] PNG " << W << " × " << H << ", " << b.getSize() << " bytes; tEXt: " << txt.size());

    // Leitor independente do nosso escritor: o PNGImageFormat do JUCE (libpng). Pixel = conta do AC-3 sobre a matriz.
    const auto img = juce::ImageFileFormat::loadFrom(destino);
    REQUIRE(img.isValid());
    REQUIRE(img.getWidth() == W);
    REQUIRE(img.getHeight() == H);
    std::vector<float> med;
    r.medianas(med);
    double topo = -1e300; // Contraste = piso abaixo do topo da vista (VOCABULARIO; desvio D11 do APPLY-LOG)
    for (int b0 = 0; b0 < H; ++b0)
        for (int q = 0; q < W; ++q)
            topo = std::max(topo, r.db(b0, q) - med[static_cast<std::size_t>(b0)]);
    CHECK(std::abs(std::stod(txt["CIPHRA:topo_db"]) - topo) < 1e-5);
    int pior = 0;
    std::vector<std::uint8_t> esperado(static_cast<std::size_t>(W) * static_cast<std::size_t>(H));
    for (int y = 0; y < H; ++y)
        for (int q = 0; q < W; ++q)
        {
            const int b0 = H - 1 - y; // fileira 0 = frequência mais alta
            const double db = r.db(b0, q) - med[static_cast<std::size_t>(b0)] - topo;
            const double a = std::clamp((db + 48.0) / 48.0, 0.0, 1.0);
            const int ref = static_cast<int>(std::lround(255.0 * a));
            esperado[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(q)] =
                static_cast<std::uint8_t>(ref);
            pior = std::max(pior, std::abs(static_cast<int>(img.getPixelAt(q, y).getRed()) - ref));
        }
    CHECK(pior <= 1);
    if (envSaida != nullptr) // para tests/png_check.py (zlib, leitor independente)
        juce::File(juce::String(envSaida) + ".esperado").replaceWithData(esperado.data(), esperado.size());
    else
        destino.deleteFile();
}

TEST_CASE("05-07 AC-3: ρ₁ e ρ₂ da vista nos tEXt quando há imagem e trecho ≥ N1", "[plugin][lupa][png]")
{
    auto p = novo(true);
    const auto x = lerF32("tinta_portador_0a32s.f32");
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& l = dynamic_cast<EditorCIPHRA&>(*ed).lupa();
    l.irParaChave(); // N1 + Enquadrar: vista de 32 s
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    for (std::size_t s0 = 0; s0 + BLOCO <= 12 * 48000; s0 += BLOCO)
    {
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(x.data() + s0, BLOCO, buf.getWritePointer(ch));
        midi.clear();
        p->processBlock(buf, midi);
        l.tique();
    }
    l.tique(true);
    std::map<std::string, std::string> txt;
    for (const auto& t : l.metadadosPng())
        txt[t.chave] = t.texto;
    REQUIRE(txt.count("CIPHRA:rho1") == 1);
    REQUIRE(txt.count("CIPHRA:rho2") == 1);
    const double r1 = std::stod(txt["CIPHRA:rho1"]), r2 = std::stod(txt["CIPHRA:rho2"]);
    WARN("[medido] tEXt da vista (12 s, Substituição padrão): ρ₁ " << r1 << ", ρ₂ " << r2);
    CHECK(r1 > 0.7);
    CHECK(r2 < 0.5);
}

TEST_CASE("05-07 AC-4: arquivo do golden — leitura = tinta_ref.legivel (≤ 1e-6 rel.) e ρ₁ ± 0,001", "[plugin][lupa][arquivo]")
{
    teste::iniciarJuce();
    const auto j = lerJson("lupa_arquivo.json");
    const auto a = lupa::lerArquivo(arquivoGolden("lupa_arquivo.wav"));
    REQUIRE(a.ok);
    CHECK(a.bits == 16);
    CHECK_FALSE(a.flutuante);
    CHECK(a.canais == 1);
    REQUIRE(static_cast<int>(a.x.size()) == static_cast<int>(j["amostras"]));
    const int R = j["R"], C = j["C"];
    const double c = j["c"];
    const auto freqs = vetor(j["freqs"]);
    const auto Lref = vetor(j["L"]);
    const auto I = vetor(j["I"]);
    // As frequências do golden são as da CHAVE (Chave::frequencia), como a FUNDIÇÃO monta.
    {
        tinta::Chave ch;
        ch.linhas = R;
        for (int r = 0; r < R; ++r)
            CHECK(std::abs(ch.frequencia(r) - freqs[static_cast<std::size_t>(r)]) < 1e-9);
    }
    analise::Legibilidade leg;
    analise::Leitura L;
    REQUIRE(lupa::lerLinhas(a.x.data(), a.x.size(), 48000.0, 16384, 8, freqs.data(), R, C, c, false, L, leg));
    REQUIRE(L.L.size() == Lref.size());
    double maxRef = 0.0, pior = 0.0;
    for (double v : Lref)
        maxRef = std::max(maxRef, std::abs(v));
    for (std::size_t i = 0; i < Lref.size(); ++i)
        pior = std::max(pior, std::abs(L.L[i] - Lref[i]));
    const double rho = analise::Legibilidade::rho(L, I.data());
    WARN("[medido] arquivo do golden: |ΔL|/max|L| = " << pior / maxRef << "; ρ₁ " << rho << " (golden "
                                                       << static_cast<double>(j["rho1"]) << ")");
    CHECK(pior / maxRef <= 1e-6);
    CHECK(std::abs(rho - static_cast<double>(j["rho1"])) <= 0.001);

    // Regravado em WAV 24, WAV float32, FLAC 16 e FLAC 24: as mesmas amostras e a mesma leitura (sem perda).
    juce::WavAudioFormat wav;
    juce::FlacAudioFormat flac;
    struct Caso
    {
        juce::AudioFormat* fmt;
        int bits;
        bool flut;
        const char* ext;
    };
    for (const auto& k : {Caso{&wav, 24, false, ".wav"}, Caso{&wav, 32, true, ".wav"}, Caso{&flac, 16, false, ".flac"},
                          Caso{&flac, 24, false, ".flac"}})
    {
        const auto f = regravar(*k.fmt, a.x, 48000.0, k.bits, k.flut, k.ext);
        const auto b = lupa::lerArquivo(f);
        f.deleteFile();
        INFO(k.ext << " " << k.bits);
        REQUIRE(b.ok);
        CHECK(b.bits == k.bits);
        CHECK(b.flutuante == k.flut);
        REQUIRE(b.x.size() == a.x.size());
        CHECK(std::memcmp(b.x.data(), a.x.data(), a.x.size() * sizeof(float)) == 0);
        analise::Leitura Lb;
        REQUIRE(lupa::lerLinhas(b.x.data(), b.x.size(), 48000.0, 16384, 8, freqs.data(), R, C, c, false, Lb, leg));
        double d = 0.0;
        for (std::size_t i = 0; i < Lref.size(); ++i)
            d = std::max(d, std::abs(Lb.L[i] - Lref[i]));
        CHECK(d / maxRef <= 1e-6);
    }
}

TEST_CASE("05-07 AC-4: recusas — 44,1 kHz com a mensagem da ADR-030, lixo, truncado e extensão", "[plugin][lupa][arquivo]")
{
    teste::iniciarJuce();
    juce::WavAudioFormat wav;
    const std::vector<float> x(4410, 0.1f);
    const auto f441 = regravar(wav, x, 44100.0, 16, false, ".wav");
    const auto a = lupa::lerArquivo(f441);
    CHECK_FALSE(a.ok);
    CHECK(a.motivo == juce::String::fromUTF8(lupa::MSG_FS_48K));
    CHECK(a.x.empty());
    {
        std::vector<char> lixo(4096, 'x');
        const auto b = lupa::lerArquivo(std::make_unique<juce::MemoryInputStream>(lixo.data(), lixo.size(), true), "lixo.wav");
        CHECK_FALSE(b.ok);
        CHECK(b.motivo.isNotEmpty());
    }
    {
        juce::MemoryBlock g;
        REQUIRE(arquivoGolden("lupa_arquivo.wav").loadFileAsData(g));
        const auto b = lupa::lerArquivo(std::make_unique<juce::MemoryInputStream>(g.getData(), 30, true), "cortado.wav");
        CHECK_FALSE(b.ok); // cabeçalho incompleto
        CHECK(b.motivo.isNotEmpty());
    }
    {
        const auto b = lupa::lerArquivo(arquivoGolden("lupa_arquivo.json"));
        CHECK_FALSE(b.ok);
        CHECK(b.motivo == juce::String::fromUTF8("só WAV ou FLAC"));
    }

    // Pelo painel: a recusa vira aviso e a LUPA continua ao vivo.
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& l = dynamic_cast<EditorCIPHRA&>(*ed).lupa();
    l.abrirArquivo(f441);
    REQUIRE(l.esperarArquivo(10000));
    CHECK_FALSE(l.modoArquivo());
    CHECK(l.avisoArquivo().contains(juce::String::fromUTF8(lupa::MSG_FS_48K)));
    f441.deleteFile();
}

TEST_CASE("05-07 AC-4: modo arquivo na LUPA — thread de leitura, arquivo inteiro na vista, troca de N e ◂ ao vivo", "[plugin][lupa][arquivo]")
{
    auto p = novo();
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    auto& l = dynamic_cast<EditorCIPHRA&>(*ed).lupa();
    const auto t0 = Relogio::now();
    l.abrirArquivo(arquivoGolden("lupa_arquivo.wav"));
    const auto dtAbrir = std::chrono::duration<double, std::milli>(Relogio::now() - t0).count();
    CHECK_FALSE(l.modoArquivo()); // a UI não espera: o resultado chega depois, no tique
    CHECK(l.avisoArquivo().startsWith("lendo"));
    REQUIRE(l.esperarArquivo(20000));
    const auto dtTotal = std::chrono::duration<double, std::milli>(Relogio::now() - t0).count();
    WARN("[medido] abrirArquivo voltou em " << dtAbrir << " ms; resultado em " << dtTotal << " ms");
    REQUIRE(l.modoArquivo());
    CHECK(l.avisoArquivo().isEmpty());
    REQUIRE(l.arquivo() != nullptr);
    CHECK(l.revelacao().total() == 192000);
    CHECK(l.revelacao().quadros() == (192000 - 1024) / 256 + 1);
    CHECK(l.revelacao().inicioQuadro(0) == 0);
    CHECK(l.revelacaoAoVivo().vista().duracaoS > 0.0);
    CHECK(l.rho1Arquivo().valido);
    CHECK(l.textoLeitura().contains("arquivo 4,0 s"));
    // A revelação do arquivo = a STFT de referência (DFT direta) das amostras lidas.
    {
        const auto& r = l.revelacao();
        const auto& x = l.arquivo()->x;
        const int q = r.quadros() / 2;
        for (int b = 3; b < r.bins(); b += 101)
        {
            const double ref = dbDireto(x, r.inicioQuadro(q), 1024, r.kMin() + b);
            if (ref > -120.0)
                CHECK(std::abs(r.db(b, q) - ref) < 1e-9);
        }
    }
    // Troca de N em modo arquivo: nova STFT na thread de leitura, mesmas amostras.
    l.definirN(16384);
    REQUIRE(l.esperarArquivo(20000));
    CHECK(l.revelacao().vista().n == 16384);
    CHECK(l.revelacao().quadros() == (192000 - 16384) / 4096 + 1);
    // Exportar em modo arquivo.
    std::map<std::string, std::string> txt;
    for (const auto& t : l.metadadosPng())
        txt[t.chave] = t.texto;
    CHECK(txt["CIPHRA:modo"] == "arquivo");
    CHECK(txt.count("CIPHRA:rho1") == 1);
    // ◂ ao vivo
    l.voltarAoVivo();
    CHECK_FALSE(l.modoArquivo());
    CHECK(l.arquivo() == nullptr);
    CHECK(&l.revelacao() == &l.revelacaoAoVivo());
    // Soltar arquivo: só WAV/FLAC interessam.
    CHECK(l.isInterestedInFileDrag(juce::StringArray("a.flac")));
    CHECK_FALSE(l.isInterestedInFileDrag(juce::StringArray("a.mp3")));
    // Fechar o editor com uma leitura pendente não trava (a thread é cancelada entre blocos).
    l.abrirArquivo(arquivoGolden("lupa_arquivo.wav"));
    ed.reset();
}
