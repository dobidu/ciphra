#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

// Carga de amostra no GOLPE (F5, canvas Cargas.dc.html; plano 05-08, ADR-031). Sem estado de UI: ler, cortar e medir
// a energia na banda da TINTA. Fora do audio thread (TarefaFundo).
namespace ciphra::cargas
{

// Limite da amostra: AMOSTRA_MAX = 2^17 amostras na fs do arquivo (golpe/Amostra.h; ADR-031 (1)); o canvas dizia 10 s.
inline constexpr int AMOSTRA_MAX_N = 1 << 17;
// Abaixo disto, "portador fraco" (ADR-031 (2)) [recomendação], sem fonte.
inline constexpr double PORTADOR_FRACO = 0.02;

struct AmostraLida
{
    bool ok = false;
    juce::String motivo; // vazio se ok
    juce::String nome, formato;
    double fs = 0.0;
    int canais = 0;
    std::int64_t amostrasNoArquivo = 0;
    bool longaDemais = false;   // > AMOSTRA_MAX_N: `x` traz só as AMOSTRA_MAX_N primeiras
    std::vector<float> x;       // mono (média dos canais)
    double duracaoArquivo() const noexcept { return fs > 0.0 ? static_cast<double>(amostrasNoArquivo) / fs : 0.0; }
};

// WAV, AIFF e FLAC (AudioFormatManager::registerBasicFormats, juce_AudioFormatManager.cpp:63), inteiro ou float, em
// qualquer fs > 0 (ADR-031 (4): a Amostra guarda fs_a; sem reamostrador). Qualquer thread que não a de áudio.
bool extensaoAmostra(const juce::String& nome);
AmostraLida lerAmostra(const juce::File& f, const std::function<bool()>& cancelar = {});
AmostraLida lerAmostra(std::unique_ptr<juce::InputStream> in, const juce::String& nome,
                       const std::function<bool()>& cancelar = {});
// Só o cabeçalho (nome, fs, duração) para o estado "arrastando". ok = false se não der para ler.
AmostraLida cabecalhoAmostra(const juce::File& f);

// Espectro de potência da amostra inteira: uma DFT por FFT radix-2 de tamanho potência de 2 ≥ n, com zeros
// (analise::FftTabelada). p[k] = |X_k|² para k = 0 … nfft/2, já com o peso unilateral (×2 fora de DC e Nyquist).
struct EspectroAmostra
{
    double fs = 0.0;
    std::size_t nfft = 0;
    std::vector<double> p;
    double total = 0.0;
};
EspectroAmostra espectro(const float* x, std::size_t n, double fs);
// Fração da energia em [fLo, fHi] Hz (0 … 1); 0 se o espectro estiver vazio ou sem energia.
double energiaNaBanda(const EspectroAmostra& e, double fLo, double fHi) noexcept;

} // namespace ciphra::cargas
