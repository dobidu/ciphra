// capturas_q — editor E6 do CIPHRA-Q (plano 05-06) nos dois temas. Executável próprio: dois targets JUCE não cabem
// no mesmo binário (como ciphra_tests_q). Uso: xvfb-run -a ./build/tools/docs/ciphra_capturas_q --saida out/docs
#include "CIPHRAQProcessor.h"
#include "ui/EditorQ.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

namespace
{
constexpr double FS = 48000.0;
constexpr int BLOCO = 512;

bool capturar(const juce::File& dir, const char* nome, ciphra::plugin::estadoui::Tema tema)
{
    CIPHRAQProcessor q;
    q.definirTema(tema);
    q.setRateAndBufferSizeDetails(FS, BLOCO);
    q.prepareToPlay(FS, BLOCO);
    std::this_thread::sleep_for(std::chrono::milliseconds(800)); // Molde e ImageTable da MESA
    std::unique_ptr<juce::AudioProcessorEditor> ed(q.createEditor());
    auto& e = dynamic_cast<ciphra::plugin::ui::EditorQ&>(*ed);
    juce::AudioBuffer<float> buf(2, BLOCO);
    juce::MidiBuffer midi;
    for (int b = 0; b < 250; ++b) // 2,7 s; nota no início: o ROLO mostra o primeiro rolo
    {
        midi.clear();
        if (b == 0)
        {
            const juce::uint8 on[3] = {0x90, 38, 127};
            midi.addEvent(on, 3, 0);
        }
        q.processBlock(buf, midi);
        if (b % 3 == 0)
            e.tique();
    }
    e.tique();
    const auto img = e.createComponentSnapshot(e.getLocalBounds(), true, 1.0f);
    const auto arq = dir.getChildFile(nome);
    arq.deleteFile();
    juce::FileOutputStream out(arq);
    if (!out.openedOk() || !juce::PNGImageFormat().writeImageToStream(img, out))
        return false;
    std::printf("%s %d×%d\n", nome, img.getWidth(), img.getHeight());
    return true;
}
} // namespace

int main(int argc, char** argv)
{
    std::string saida = "out/docs";
    for (int i = 1; i + 1 < argc; i += 2)
        if (std::string(argv[i]) == "--saida")
            saida = argv[i + 1];
    juce::ScopedJuceInitialiser_GUI juce;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(saida);
    dir.createDirectory();
    using ciphra::plugin::estadoui::Tema;
    if (!capturar(dir, "editor_q_fosforo.png", Tema::Fosforo) || !capturar(dir, "editor_q_caderno.png", Tema::Caderno))
        return 1;
    return 0;
}
