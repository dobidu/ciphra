// capturas — imagens da documentação geradas pelo próprio plugin (pedido do Carlos, 2026-12-01).
// Uso (Linux sem monitor): xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs
// Grava: editor.png (editor do CIPHRA), revelacao_32s.f32 (32 s, Substituição padrão, uma nota por segundo, sem host)
// e tempo_26s.f32 (host a 120 BPM em 4/4, tinta.inicio = 3, tinta.loop, c = 5). Os .f32 são mono (canal L), 48 kHz;
// tools/docs/figuras.py faz os espectrogramas.
#include "CIPHRAProcessor.h"
#include "Parametros.h"

#include <chrono>
#include <cstdio>
#include <fstream>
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

bool esperarFundicao(const CIPHRAProcessor& p)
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
        else if (c >= 3 && std::chrono::steady_clock::now() - desde > std::chrono::milliseconds(400))
            return true;
    }
    return false;
}

struct Playhead final : juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo pi;
        pi.setIsPlaying(true);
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
        CIPHRAProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        // O editor genérico (JUCE 9.0.5, juce_GenericAudioProcessorEditor.cpp) põe os parâmetros numa TreeView que rola:
        // aumenta a janela até caber o conteúdo inteiro (todos os parâmetros).
        for (auto* filho : ed->getChildren())
            if (auto* tv = dynamic_cast<juce::TreeView*>(filho); tv != nullptr && tv->getViewport() != nullptr &&
                                                                 tv->getViewport()->getViewedComponent() != nullptr)
                ed->setSize(ed->getWidth(), tv->getViewport()->getViewedComponent()->getHeight() + 4);
        const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::FileOutputStream out(dir.getChildFile("editor.png"));
        out.setPosition(0);
        out.truncate();
        if (!juce::PNGImageFormat().writeImageToStream(img, out))
            return 1;
        std::printf("editor.png %d×%d\n", img.getWidth(), img.getHeight());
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
