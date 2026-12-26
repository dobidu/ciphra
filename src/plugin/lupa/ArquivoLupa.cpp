#include "ArquivoLupa.h"

#include <algorithm>
#include <cmath>

namespace ciphra::lupa
{

namespace
{
bool extensaoAceita(const juce::String& nome)
{
    const auto e = juce::File::createFileWithoutCheckingPath(nome).getFileExtension().toLowerCase();
    return e == ".wav" || e == ".wave" || e == ".flac";
}
} // namespace

Arquivo lerArquivo(const juce::File& f, const std::function<bool()>& cancelar)
{
    if (!f.existsAsFile())
    {
        Arquivo a;
        a.nome = f.getFileName();
        a.motivo = juce::String::fromUTF8("arquivo não encontrado");
        return a;
    }
    return lerArquivo(f.createInputStream(), f.getFileName(), cancelar);
}

Arquivo lerArquivo(std::unique_ptr<juce::InputStream> in, const juce::String& nome, const std::function<bool()>& cancelar)
{
    Arquivo a;
    a.nome = nome;
    if (!extensaoAceita(nome))
    {
        a.motivo = juce::String::fromUTF8("só WAV ou FLAC");
        return a;
    }
    if (in == nullptr)
    {
        a.motivo = juce::String::fromUTF8("não deu para abrir o arquivo");
        return a;
    }
    juce::AudioFormatManager fm;
    fm.registerBasicFormats(); // WAV, AIFF, FLAC (JUCE_USE_FLAC = 1, juce_audio_formats.h)
    std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(std::move(in)));
    if (r == nullptr || r->numChannels < 1 || r->lengthInSamples <= 0)
    {
        a.motivo = juce::String::fromUTF8("arquivo ilegível ou vazio (WAV/FLAC)");
        return a;
    }
    a.formato = r->getFormatName();
    a.fs = r->sampleRate;
    a.canais = static_cast<int>(r->numChannels);
    a.bits = static_cast<int>(r->bitsPerSample);
    a.flutuante = r->usesFloatingPointData;
    a.amostrasNoArquivo = r->lengthInSamples;
    if (std::abs(a.fs - FS_ARQUIVO) > 0.5) // ADR-030
    {
        a.motivo = juce::String::fromUTF8(MSG_FS_48K);
        return a;
    }
    const auto maxN = static_cast<std::int64_t>(ARQUIVO_MAX_S * FS_ARQUIVO);
    const auto n = std::min<std::int64_t>(r->lengthInSamples, maxN);
    a.cortado = r->lengthInSamples > maxN;
    a.x.assign(static_cast<std::size_t>(n), 0.0f);
    constexpr int BLOCO = 65536;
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

bool lerLinhas(const float* x, std::size_t len, double fs, int n, int hopFrac, const double* freqs, int R, int C,
               double c, bool loop, analise::Leitura& saida, analise::Legibilidade& leg)
{
    std::vector<double> pos(len);
    for (std::size_t i = 0; i < len; ++i)
        pos[i] = static_cast<double>(i) * c / fs; // relógio interno desde a amostra 0 (SPEC §3.5, ADR-026)
    return leg.ler(x, len, fs, n, hopFrac, freqs, R, pos.data(), loop, C, saida);
}

LeitorArquivo::LeitorArquivo() : juce::Thread("CIPHRA LUPA arquivo")
{
    startThread(juce::Thread::Priority::low);
}

LeitorArquivo::~LeitorArquivo()
{
    signalThreadShouldExit();
    notify();
    stopThread(10000);
}

std::uint64_t LeitorArquivo::pedir(Pedido p)
{
    std::uint64_t id = 0;
    {
        const juce::ScopedLock l(cs_);
        pendente_ = std::move(p);
        id = ++proximoId_;
        ocupado_.store(true, std::memory_order_release);
    }
    notify();
    return id;
}

std::unique_ptr<LeitorArquivo::Resultado> LeitorArquivo::tomar()
{
    const juce::ScopedLock l(cs_);
    return std::move(pronto_);
}

void LeitorArquivo::run()
{
    while (!threadShouldExit())
    {
        std::optional<Pedido> p;
        std::uint64_t id = 0;
        {
            const juce::ScopedLock l(cs_);
            p.swap(pendente_);
            id = proximoId_;
        }
        if (!p)
        {
            ocupado_.store(false, std::memory_order_release);
            wait(-1.0);
            continue;
        }
        auto res = std::make_unique<Resultado>(processar(*p, [this] { return threadShouldExit(); }));
        res->id = id;
        const juce::ScopedLock l(cs_);
        if (!pendente_) // um pedido mais novo descarta este
            pronto_ = std::move(res);
    }
}

LeitorArquivo::Resultado LeitorArquivo::processar(const Pedido& p, const std::function<bool()>& cancelar)
{
    Resultado r;
    r.dados = p.dados != nullptr ? p.dados : std::make_shared<const Arquivo>(lerArquivo(p.arquivo, cancelar));
    const auto& a = *r.dados;
    if (!a.ok || (cancelar && cancelar()))
        return r;
    const auto len = a.x.size();
    // Revelação: arquivo inteiro (até ARQUIVO_MAX_S) na vista, desde a amostra 0, posição p(n) = n·c/fs.
    auto rev = std::make_unique<Revelacao>();
    rev->preparar(a.fs, std::max<std::size_t>(len, 1), false);
    Vista v = p.vista;
    v.duracaoS = static_cast<double>(len) / a.fs;
    rev->definirVista(v, true);
    rev->empurrar(a.x.data(), len, 0.0, p.c / a.fs);
    rev->atualizar();
    r.rev = std::move(rev);
    if (p.tabela != nullptr && p.tabela->linhas > 0 && p.tabela->colunas > 0 && !(cancelar && cancelar()))
    {
        const auto& t = *p.tabela;
        const auto I = imagemI(t);
        std::vector<double> pos(len);
        for (std::size_t i = 0; i < len; ++i)
            pos[i] = static_cast<double>(i) * p.c / a.fs;
        analise::Legibilidade leg;
        r.lente = rhoTrecho(a.x.data(), pos.data(), len, a.fs, v.n, HOP_FRAC * 2, t, I, p.loop, leg);
        r.rho1 = rhoTrecho(a.x.data(), pos.data(), len, a.fs, p.n1, 8, t, I, p.loop, leg);
        r.rho2 = rhoTrecho(a.x.data(), pos.data(), len, a.fs, 1024, 4, t, I, p.loop, leg);
    }
    return r;
}

} // namespace ciphra::lupa
