#include "CargaAmostra.h"

#include "analise/Fft.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace ciphra::cargas
{

bool extensaoAmostra(const juce::String& nome)
{
    const auto e = juce::File::createFileWithoutCheckingPath(nome).getFileExtension().toLowerCase();
    return e == ".wav" || e == ".wave" || e == ".aif" || e == ".aiff" || e == ".flac";
}

namespace
{
std::unique_ptr<juce::AudioFormatReader> leitor(std::unique_ptr<juce::InputStream> in)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats(); // WAV, AIFF, FLAC (JUCE_USE_FLAC = 1)
    return std::unique_ptr<juce::AudioFormatReader>(fm.createReaderFor(std::move(in)));
}
} // namespace

AmostraLida cabecalhoAmostra(const juce::File& f)
{
    AmostraLida a;
    a.nome = f.getFileName();
    if (!extensaoAmostra(a.nome) || !f.existsAsFile())
        return a;
    auto r = leitor(f.createInputStream());
    if (r == nullptr || r->sampleRate <= 0.0)
        return a;
    a.fs = r->sampleRate;
    a.canais = static_cast<int>(r->numChannels);
    a.amostrasNoArquivo = r->lengthInSamples;
    a.formato = r->getFormatName();
    a.ok = true;
    return a;
}

AmostraLida lerAmostra(const juce::File& f, const std::function<bool()>& cancelar)
{
    if (!f.existsAsFile())
    {
        AmostraLida a;
        a.nome = f.getFileName();
        a.motivo = juce::String::fromUTF8("arquivo não encontrado");
        return a;
    }
    return lerAmostra(f.createInputStream(), f.getFileName(), cancelar);
}

AmostraLida lerAmostra(std::unique_ptr<juce::InputStream> in, const juce::String& nome, const std::function<bool()>& cancelar)
{
    AmostraLida a;
    a.nome = nome;
    if (!extensaoAmostra(nome))
    {
        a.motivo = juce::String::fromUTF8("só WAV, AIFF ou FLAC");
        return a;
    }
    if (in == nullptr)
    {
        a.motivo = juce::String::fromUTF8("não deu para abrir o arquivo");
        return a;
    }
    auto r = leitor(std::move(in));
    if (r == nullptr || r->numChannels < 1 || r->lengthInSamples <= 0 || !(r->sampleRate > 0.0))
    {
        a.motivo = juce::String::fromUTF8("arquivo ilegível ou vazio (WAV/AIFF/FLAC)");
        return a;
    }
    a.formato = r->getFormatName();
    a.fs = r->sampleRate;
    a.canais = static_cast<int>(r->numChannels);
    a.amostrasNoArquivo = r->lengthInSamples;
    a.longaDemais = r->lengthInSamples > AMOSTRA_MAX_N;
    const auto n = std::min<std::int64_t>(r->lengthInSamples, AMOSTRA_MAX_N);
    a.x.assign(static_cast<std::size_t>(n), 0.0f);
    constexpr int BLOCO = 32768;
    juce::AudioBuffer<float> buf(a.canais, BLOCO);
    const float g = 1.0f / static_cast<float>(a.canais);
    for (std::int64_t s0 = 0; s0 < n; s0 += BLOCO)
    {
        if (cancelar && cancelar())
        {
            a.x.clear();
            a.motivo = juce::String::fromUTF8("cancelado");
            return a;
        }
        const int m = static_cast<int>(std::min<std::int64_t>(BLOCO, n - s0));
        if (!r->read(buf.getArrayOfWritePointers(), a.canais, s0, m))
        {
            a.x.clear();
            a.motivo = juce::String::fromUTF8("erro de leitura no arquivo");
            return a;
        }
        auto* d = a.x.data() + s0;
        if (a.canais == 1)
            std::copy_n(buf.getReadPointer(0), m, d);
        else
            for (int ch = 0; ch < a.canais; ++ch)
            {
                const float* s = buf.getReadPointer(ch);
                for (int i = 0; i < m; ++i)
                    d[i] += g * s[i];
            }
    }
    a.ok = true;
    return a;
}

EspectroAmostra espectro(const float* x, std::size_t n, double fs)
{
    EspectroAmostra e;
    if (x == nullptr || n == 0 || !(fs > 0.0))
        return e;
    std::size_t nfft = 1;
    while (nfft < n)
        nfft <<= 1;
    analise::FftTabelada fft;
    fft.preparar(nfft);
    std::vector<std::complex<double>> a(nfft);
    for (std::size_t i = 0; i < n; ++i)
        a[i] = static_cast<double>(x[i]);
    fft.transformar(a.data());
    e.fs = fs;
    e.nfft = nfft;
    e.p.resize(nfft / 2 + 1);
    for (std::size_t k = 0; k <= nfft / 2; ++k)
    {
        const double m = std::norm(a[k]);
        e.p[k] = (k == 0 || k == nfft / 2) ? m : 2.0 * m; // unilateral (Parseval)
        e.total += e.p[k];
    }
    return e;
}

double energiaNaBanda(const EspectroAmostra& e, double fLo, double fHi) noexcept
{
    if (e.p.empty() || !(e.total > 0.0) || !(fHi > fLo))
        return 0.0;
    const double df = e.fs / static_cast<double>(e.nfft);
    const auto k0 = static_cast<std::size_t>(std::max(0.0, std::ceil(fLo / df)));
    const auto k1 = std::min(e.p.size() - 1, static_cast<std::size_t>(std::max(0.0, std::floor(fHi / df))));
    double s = 0.0;
    for (std::size_t k = k0; k <= k1 && k < e.p.size(); ++k)
        s += e.p[k];
    return s / e.total;
}

} // namespace ciphra::cargas
