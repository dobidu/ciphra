// capturas — imagens da documentação geradas pelo próprio plugin (pedido do Carlos, 2026-12-01).
// Uso (Linux sem monitor): xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs
// Grava: editor_*.png (editor E1 do CIPHRA, plano 05-06: Fósforo e Caderno tocando, Caos, transporte parado,
// CHAVE inviável), revelacao_lupa_{1..5}_fosforo.png e revelacao_lupa_5_caderno.png (plano 05-07: a sequência E2
// da LUPA ao vivo, 1024 → 4096 → 16384 → Enquadrar (−24 dB) → Normalizar (−18 dB)), revelacao_32s.f32 (32 s, Substituição padrão, uma nota por segundo, sem host)
// e tempo_26s.f32 (host a 120 BPM em 4/4, tinta.inicio = 3, tinta.loop, c = 5). Os .f32 são mono (canal L), 48 kHz;
// tools/docs/figuras.py faz os espectrogramas.
#include "CIPHRAProcessor.h"
#include "Parametros.h"
#include "ui/EditorCIPHRA.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

void definir(CIPHRAProcessor& p, const char* id, float v)
{
    auto* par = p.parametros().getParameter(id);
    par->setValueNotifyingHost(par->convertTo0to1(v));
}

bool esperarFundicao(const CIPHRAProcessor& p, std::uint64_t minimo = 3)
{
    auto ult = p.contadoresFundicao().construidos;
    auto desde = std::chrono::steady_clock::now();
    const auto fim = desde + std::chrono::seconds(10);
    while (std::chrono::steady_clock::now() < fim)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const auto c = p.contadoresFundicao().construidos;
        if (c != ult)
        {
            ult = c;
            desde = std::chrono::steady_clock::now();
        }
        else if (c >= minimo && std::chrono::steady_clock::now() - desde > std::chrono::milliseconds(400))
            return true;
    }
    return false;
}

struct Playhead final : juce::AudioPlayHead
{
    double ppq = 0.0;
    bool tocando = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo pi;
        pi.setIsPlaying(tocando);
        pi.setBpm(120.0);
        pi.setPpqPosition(ppq);
        pi.setTimeSignature(juce::AudioPlayHead::TimeSignature{4, 4});
        return pi;
    }
};

bool render(CIPHRAProcessor& p, double segundos, Playhead* ph, const std::string& arquivo)
{
    p.setRateAndBufferSizeDetails(FS, BLOCO);
    p.prepareToPlay(FS, BLOCO);
    if (!esperarFundicao(p))
        return false;
    p.setPlayHead(ph);
    const auto total = static_cast<std::int64_t>(segundos * FS);
    std::vector<float> y;
    y.reserve(static_cast<std::size_t>(total));
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    for (std::int64_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        if (ph != nullptr)
            ph->ppq = static_cast<double>(s0) / FS * 2.0; // 120 BPM: 2 PPQ por segundo
        buf.clear();
        midi.clear();
        midi.ensureSize(2048);
        const std::int64_t prox = ((s0 + 47999) / 48000) * 48000; // uma nota por segundo
        if (prox < s0 + BLOCO)
        {
            const juce::uint8 on[3] = {0x90, 60, 100};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        p.processBlock(buf, midi);
        y.insert(y.end(), buf.getReadPointer(0), buf.getReadPointer(0) + BLOCO);
    }
    p.setPlayHead(nullptr);
    p.releaseResources();
    std::ofstream f(arquivo, std::ios::binary);
    f.write(reinterpret_cast<const char*>(y.data()), static_cast<std::streamsize>(y.size() * sizeof(float)));
    return f.good();
}
bool gravarPng(const juce::Image& img, const juce::File& arq)
{
    arq.deleteFile();
    juce::FileOutputStream out(arq);
    if (!out.openedOk() || !juce::PNGImageFormat().writeImageToStream(img, out))
        return false;
    std::printf("%s %d×%d\n", arq.getFileName().toRawUTF8(), img.getWidth(), img.getHeight());
    return true;
}

// Toca `segundos` com o editor aberto (UI e Medidor ao vivo), no ritmo da FIFO do Medidor (o Medidor só existe
// para tempo real), uma nota a cada 2 s; depois espera o Medidor publicar.
void tocarComEditor(CIPHRAProcessor& p, ciphra::plugin::ui::EditorCIPHRA& e, double segundos, Playhead* ph,
                    bool ateOFim = false)
{
    p.setPlayHead(ph);
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    const auto total = static_cast<std::int64_t>(segundos * FS);
    for (std::int64_t s0 = 0; s0 < total; s0 += BLOCO)
    {
        if (ph != nullptr)
            ph->ppq = static_cast<double>(s0) / FS * 2.0;
        buf.clear();
        midi.clear();
        midi.ensureSize(2048);
        const std::int64_t prox = ((s0 + 95999) / 96000) * 96000;
        if (prox < s0 + BLOCO && (ateOFim || prox + 105600 <= total) && (ph == nullptr || ph->tocando)) // o último rolo termina antes
        {
            const juce::uint8 on[3] = {0x90, 60, 110};
            midi.addEvent(on, 3, static_cast<int>(prox - s0));
        }
        p.processBlock(buf, midi);
        while (p.medidor().pendentes() > ciphra::medidor::Medidor::FIFO_N / 2)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        if ((s0 / BLOCO) % 3 == 0)
        {
            e.tique();
            e.lupa().tique(); // sem message loop o timer da LUPA não roda: drena a FIFO aqui (512 pedaços = 2,7 s)
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    e.tique();
}

// Uma captura do E1: processor novo, ajuste, ~10 s tocando, PNG.
bool capturaE1(const juce::File& dir, const char* nome, ciphra::plugin::estadoui::Tema tema,
               const std::function<void(CIPHRAProcessor&)>& ajuste, bool parado)
{
    CIPHRAProcessor p;
    if (ajuste)
        ajuste(p);
    p.definirTema(tema);
    p.setRateAndBufferSizeDetails(FS, BLOCO);
    p.prepareToPlay(FS, BLOCO);
    if (!esperarFundicao(p, 1)) // CHAVE inviável: a FUNDIÇÃO não constrói a ImageTable
        return false;
    bool ok = false;
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        auto& e = dynamic_cast<ciphra::plugin::ui::EditorCIPHRA&>(*ed);
        Playhead ph;
        tocarComEditor(p, e, 10.0, &ph);
        if (parado)
        {
            ph.tocando = false;
            tocarComEditor(p, e, 3.0, &ph);
        }
        ok = gravarPng(e.createComponentSnapshot(e.getLocalBounds(), true, 1.0f), dir.getChildFile(nome));
    }
    p.setPlayHead(nullptr);
    p.releaseResources();
    return ok;
}
// Sequência E2 (Revelacao.dc.html / Lupa.dc.html): 34 s tocando (uma nota a cada 2 s até o fim) com o editor aberto (a imagem padrão de 32 s sob a
// Substituição padrão), depois um PNG do painel da LUPA por quadro.
bool capturaE2(const juce::File& dir, ciphra::plugin::estadoui::Tema tema, bool soUltimo)
{
    CIPHRAProcessor p;
    p.definirTema(tema);
    p.setRateAndBufferSizeDetails(FS, BLOCO);
    p.prepareToPlay(FS, BLOCO);
    if (!esperarFundicao(p))
        return false;
    bool ok = true;
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        auto& e = dynamic_cast<ciphra::plugin::ui::EditorCIPHRA&>(*ed);
        auto& l = e.lupa();
        l.definirN(1024);
        l.definirNormalizar(false);
        l.definirContraste(-84.0f); // Lupa.dc.html: −84 dB nos quadros 1–4, −60 dB no 5 (com Normalizar)
        tocarComEditor(p, e, 34.0, nullptr, true);
        const std::string sufixo = tema == ciphra::plugin::estadoui::Tema::Fosforo ? "_fosforo.png" : "_caderno.png";
        auto quadro = [&](int k) {
            l.tique(true);
            l.calcularLente();
            l.atualizar();
            const auto nome = "revelacao_lupa_" + std::to_string(k) + sufixo;
            if (!soUltimo || k == 5)
                ok = ok && gravarPng(l.createComponentSnapshot(l.getLocalBounds(), true, 1.0f), dir.getChildFile(nome));
        };
        quadro(1);
        l.definirN(4096);
        quadro(2);
        l.definirN(16384);
        quadro(3);
        // Quadros 4 e 5: o canvas pede −84 e −60 dB, mas o Contraste conta do topo da vista (desvio D11) e a banda da
        // TINTA do patch padrão tem ~30 dB de faixa (p5 −29 dB, medido): −24 e −18 mostram o rosto.
        l.definirEnquadrar(true);
        l.definirContraste(-24.0f);
        quadro(4);
        l.definirContraste(-18.0f);
        l.definirNormalizar(true);
        quadro(5);
    }
    p.releaseResources();
    return ok;
}
} // namespace

int main(int argc, char** argv)
{
    std::string saida = "out/docs";
    for (int i = 1; i + 1 < argc; i += 2)
        if (std::string(argv[i]) == "--saida")
            saida = argv[i + 1];
    juce::ScopedJuceInitialiser_GUI juce;
    juce::File(juce::File::getCurrentWorkingDirectory().getChildFile(saida)).createDirectory();
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(saida);

    {
        using ciphra::plugin::estadoui::Tema;
        namespace id = ciphra::plugin::id;
        const auto caos = [](CIPHRAProcessor& p) { definir(p, id::quedaModo, 1.0f); };
        const auto inviavel = [](CIPHRAProcessor& p) {
            definir(p, id::tintaChaveN1, 0.0f); // N1 = 8192 com m = 8: δ = 46,9 Hz > δ máx (Chave.h)
            definir(p, id::tintaM, 8.0f);
        };
        if (!capturaE1(dir, "editor_fosforo.png", Tema::Fosforo, nullptr, false) ||
            !capturaE1(dir, "editor_caderno.png", Tema::Caderno, nullptr, false) ||
            !capturaE1(dir, "editor_caos.png", Tema::Fosforo, caos, false) ||
            !capturaE1(dir, "editor_parado.png", Tema::Fosforo, nullptr, true) ||
            !capturaE1(dir, "editor_inviavel.png", Tema::Fosforo, inviavel, false))
            return 1;
        if (!capturaE2(dir, Tema::Fosforo, false) || !capturaE2(dir, Tema::Caderno, true))
            return 4;
    }
    {
        CIPHRAProcessor p;
        if (!render(p, 32.0, nullptr, dir.getChildFile("revelacao_32s.f32").getFullPathName().toStdString()))
            return 2;
        std::printf("revelacao_32s.f32\n");
    }
    {
        CIPHRAProcessor p;
        definir(p, ciphra::plugin::id::tintaInicio, 3.0f);
        definir(p, ciphra::plugin::id::tintaLoop, 1.0f);
        definir(p, ciphra::plugin::id::tintaColunasPorS, 5.0f);
        Playhead ph;
        if (!render(p, 26.0, &ph, dir.getChildFile("tempo_26s.f32").getFullPathName().toStdString()))
            return 3;
        std::printf("tempo_26s.f32\n");
    }
    return 0;
}
