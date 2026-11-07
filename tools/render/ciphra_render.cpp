// ciphra_render — estímulos de escuta do AC-E1 (plano 04-06; docs/escuta/PROTOCOLO-AC-E1.md).
// Uso: ciphra_render --saida DIR [--amostra golpe_amostra_48k.f32] [--rosto rosto64.f32]
// Só o núcleo C++ (sem JUCE). Determinístico: sementes fixas. Os SHA-256 vão no manifest do preparar.py.
#include "Render.h"
#include "Wav.h"

#include "golpe/Niveis.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace ciphra;

namespace
{
std::vector<float> lerF32(const std::string& caminho)
{
    std::ifstream f(caminho, std::ios::binary | std::ios::ate);
    if (!f)
        throw std::runtime_error("não abriu " + caminho);
    const auto n = static_cast<std::size_t>(f.tellg()) / sizeof(float);
    std::vector<float> v(n);
    f.seekg(0);
    f.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(n * sizeof(float)));
    return v;
}
} // namespace

int main(int argc, char** argv)
{
    std::string saida, amostraPath = CIPHRA_GOLDEN_DIR "/golpe_amostra_48k.f32", rostoPath = CIPHRA_GOLDEN_DIR "/rosto64.f32";
    for (int i = 1; i + 1 < argc; i += 2)
    {
        const std::string a = argv[i];
        if (a == "--saida")
            saida = argv[i + 1];
        else if (a == "--amostra")
            amostraPath = argv[i + 1];
        else if (a == "--rosto")
            rostoPath = argv[i + 1];
    }
    if (saida.empty())
    {
        std::fprintf(stderr, "uso: ciphra_render --saida DIR [--amostra f32] [--rosto f32]\n");
        return 2;
    }
    try
    {
        std::filesystem::create_directories(saida);
        const auto x = lerF32(amostraPath);
        auto amostra = std::make_unique<golpe::Amostra>();
        if (!golpe::construirNiveis(x.data(), static_cast<int>(x.size()), render::FS, *amostra))
            throw std::runtime_error("amostra inválida");
        const auto tabela = render::tabelaRosto(lerF32(rostoPath));
        auto grava = [&](const std::string& nome, const std::vector<float>& v) {
            if (!render::gravarWavFloat(saida + "/" + nome, v, static_cast<int>(render::FS)))
                throw std::runtime_error("não gravou " + nome);
            std::printf("%s\n", nome.c_str());
        };

        // Pares do AC-E1: portador de 32 s (imagem inteira a c = 2), trechos de 6 s.
        render::ParamsPortador pp;
        const auto puro = render::renderPortador(pp, *amostra);
        render::ParamsTinta pt; // Substituição padrão (ADR-009, ADR-017)
        const auto comTinta = render::aplicarTinta(puro, *tabela, pt);
        const double inicios[4] = {4.0, 10.0, 18.0, 26.0};
        for (int k = 0; k < 4; ++k)
        {
            grava("par" + std::to_string(k + 1) + "_puro.wav", render::trecho(puro, inicios[k], 6.0));
            grava("par" + std::to_string(k + 1) + "_tinta.wav", render::trecho(comTinta, inicios[k], 6.0));
        }
        // Treino: Positivo com VÉU SMR 0 dB (claramente audível).
        render::ParamsTinta treino;
        treino.modo = tinta::ModoEscrita::Positivo;
        treino.smrDb = 0.0;
        treino.pincel = 1.0;
        grava("treino_puro.wav", render::trecho(puro, 10.0, 6.0));
        grava("treino_tinta.wav", render::trecho(render::aplicarTinta(puro, *tabela, treino), 10.0, 6.0));

        // Exploratórios (sem estatística; protocolo §9).
        render::ParamsPortador pSil;
        pSil.segundos = 10.0;
        pSil.inicioRolosS = 2.0;
        const auto portSil = render::renderPortador(pSil, *amostra);
        for (double p : {0.0, 1.0})
        {
            render::ParamsTinta tp;
            tp.modo = tinta::ModoEscrita::Positivo;
            tp.smrDb = 0.0;
            tp.pincel = p;
            grava(p == 0.0 ? "explora_pincel_p0.wav" : "explora_pincel_p1.wav", render::aplicarTinta(portSil, *tabela, tp));
        }
        render::ParamsTinta troca;
        troca.modo = tinta::ModoEscrita::Positivo;
        troca.trocaEm = static_cast<long>(4.0 * render::FS);
        troca.modoDepois = tinta::ModoEscrita::Substituicao;
        grava("explora_troca_frio.wav", render::trecho(render::aplicarTinta(puro, *tabela, troca), 0.0, 8.0));
        for (double st : {0.0, 12.0})
        {
            render::ParamsPortador pp2;
            pp2.segundos = 6.0;
            pp2.afinacaoSt = st;
            grava(st == 0.0 ? "explora_pitch0.wav" : "explora_pitch12.wav", render::renderPortador(pp2, *amostra));
        }

        std::ofstream man(saida + "/render.json");
        man << "{\n  \"gerador\": \"tools/render/ciphra_render (plano 04-06)\",\n"
            << "  \"fs\": 48000, \"bloco\": 512, \"amostra\": \"" << amostraPath << "\", \"rosto\": \"" << rostoPath << "\",\n"
            << "  \"portador\": {\"molde\": \"Plana\", \"e\": 0.8, \"L_s\": 1.0, \"notas\": \"1 por segundo\", \"semente_golpe\": 1},\n"
            << "  \"tinta\": {\"modo\": \"Substituicao\", \"B_Hz\": 4.0, \"c\": 2.0, \"R\": 64, \"fases\": \"Schroeder (ADR-017)\"},\n"
            << "  \"pares_inicio_s\": [4, 10, 18, 26], \"duracao_s\": 6.0,\n"
            << "  \"treino\": {\"modo\": \"Positivo\", \"smr_db\": 0.0, \"pincel\": 1.0, \"inicio_s\": 10}\n}\n";
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "ciphra_render: %s\n", ex.what());
        return 1;
    }
    return 0;
}
