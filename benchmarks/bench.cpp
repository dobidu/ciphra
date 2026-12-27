// CIPHRA_bench — pior caso do tempo por bloco (plano 06-02; ACCEPTANCE AC-P1; base 17 T5; base 16 R1: pior caso > caso
// médio). Mede o processBlock do CIPHRAProcessor real, bloco a bloco, e grava p50/p99/p99,9/máximo em JSON.
//
// Uso: CIPHRA_bench [--json caminho] [--rapido] [--blocos N] [--nucleo K]
//
// Casos:
//   max      matriz 64/256/1024 × 44,1/48/96 kHz na configuração máxima do AC-P1 (FTZ do adaptador).
//   troca    96 kHz / 64, configuração máxima com tinta.modo alternando Entalhe ↔ Substituição (SPEC §4.6) [informativo].
//   nucleo   96 kHz / 64, só tinta::Escrita (Substituição, R = 128) sobre portador pré-gerado, FTZ ligado e
//            desligado (base 17 T5). O adaptador liga FTZ sempre (CIPHRAProcessor.cpp, ScopedNoDenormals), então
//            o caso sem FTZ só existe no nível do núcleo [informativo].
#include "CIPHRAProcessor.h"
#include "Parametros.h"
#include "comum/Prng.h"
#include "comum/TriploBuffer.h"
#include "tinta/Escrita.h"
#include "tinta/ImageTable.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#if defined(__linux__)
#include <pthread.h>
#include <sched.h>
#endif
// Nome do compilador para o JSON: __VERSION__ é do GCC/clang; no MSVC, _MSC_FULL_VER (plano 06-06).
#if defined(__VERSION__)
#define CIPHRA_BENCH_COMPILADOR __VERSION__
#elif defined(_MSC_FULL_VER)
#define CIPHRA_BENCH_STR2(x) #x
#define CIPHRA_BENCH_STR(x) CIPHRA_BENCH_STR2(x)
#define CIPHRA_BENCH_COMPILADOR "MSVC " CIPHRA_BENCH_STR(_MSC_FULL_VER)
#else
#define CIPHRA_BENCH_COMPILADOR "desconhecido"
#endif
#if defined(__SSE__) || defined(__x86_64__)
#include <xmmintrin.h>
#define CIPHRA_BENCH_MXCSR 1
#endif

#ifndef CIPHRA_BUILD_TYPE
#define CIPHRA_BUILD_TYPE "?"
#endif
#ifndef CIPHRA_CXX_FLAGS
#define CIPHRA_CXX_FLAGS "?"
#endif
#ifndef CIPHRA_GOLDEN_DIR
#define CIPHRA_GOLDEN_DIR "tests/golden"
#endif

using namespace ciphra;
namespace pid = ciphra::plugin::id;

namespace
{
using Relogio = std::chrono::steady_clock;

// ---------------------------------------------------------------- configuração máxima (AC-P1)
// ACCEPTANCE AC-P1: R = 128, 4 rolos a Δt_min, 32 vozes, Substituição. Escolhas do 06-02 [recomendação]:
// Δt_min = 1 ms (mínimo de PARAMS); restituição 0,98 (máximo útil de PARAMS) e rolo de 1/4 de compasso, para muitos
// golpes por rolo; 4 notas escalonadas a cada L/4, para 4 rolos vivos (SPEC §3.5 item 7: ≤ 4); portador Ambos com
// ruído no sidechain (o portador mais caro, ADR-024).
constexpr float DURACAO_U = 2.0f / 6.0f; // queda.duracao em sync: passos 1/16,1/8,1/4,... → u = 2/6 = 1/4 compasso
constexpr double BPM_SEM_HOST = 120.0;   // ADR-024
constexpr double L_SEGUNDOS = 0.25 * 4.0 * 60.0 / BPM_SEM_HOST; // 1/4 de compasso 4/4 a 120 BPM = 0,5 s
constexpr int MODO_ENTALHE = 2, MODO_SUBSTITUICAO = 3; // ordem de tinta.modo em PARAMS
constexpr float RUIDO_AMP = 0.25f;

struct Estatistica
{
    double p50 = 0, p99 = 0, p999 = 0, max = 0, media = 0; // µs
};

Estatistica estatistica(std::vector<double> us)
{
    Estatistica e;
    if (us.empty())
        return e;
    double soma = 0;
    for (double v : us)
        soma += v;
    e.media = soma / static_cast<double>(us.size());
    auto quantil = [&](double q) {
        const auto k = static_cast<std::size_t>(std::min<double>(static_cast<double>(us.size() - 1),
                                                                  std::ceil(q * static_cast<double>(us.size())) - 1));
        std::nth_element(us.begin(), us.begin() + static_cast<std::ptrdiff_t>(k), us.end());
        return us[k];
    };
    e.p50 = quantil(0.50);
    e.p99 = quantil(0.99);
    e.p999 = quantil(0.999);
    e.max = *std::max_element(us.begin(), us.end());
    return e;
}

struct Resultado
{
    std::string nome, nivel;
    double fs = 0;
    int n = 0;
    bool ftz = true;
    std::size_t blocos = 0;
    Estatistica est;
    double prazoUs = 0;
    double fracCargaMax = -1; // < 0: não se aplica
    int rolosMax = 0, vozesMax = 0;
    double rolosMedio = 0, vozesMedio = 0;
    std::uint64_t guarda = 0, midiDescartados = 0;
};

void definir(CIPHRAProcessor& p, const char* id, float valor)
{
    auto* par = p.parametros().getParameter(id);
    if (par == nullptr)
    {
        std::cerr << "parâmetro ausente: " << id << "\n";
        std::exit(2);
    }
    par->setValueNotifyingHost(par->convertTo0to1(valor));
}

bool esperarFundicao(const CIPHRAProcessor& p, std::uint64_t minimo)
{
    const auto fim = Relogio::now() + std::chrono::seconds(10);
    auto ult = p.contadoresFundicao().construidos;
    auto desde = Relogio::now();
    while (Relogio::now() < fim)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const auto c = p.contadoresFundicao().construidos;
        if (c != ult)
        {
            ult = c;
            desde = Relogio::now();
        }
        else if (c >= minimo && Relogio::now() - desde >= std::chrono::milliseconds(400))
            return true;
    }
    return false;
}

// Caso do plugin inteiro. `troca`: alterna tinta.modo a cada 60 ms de áudio (troca de 50 ms, PARAMS).
// `brutos` (opcional): recebe o tempo de cada bloco medido, na ordem (para o mínimo por bloco entre repetições).
Resultado medirPlugin(double fs, int n, std::size_t nBlocos, bool troca, std::vector<double>* brutos = nullptr)
{
    auto p = std::make_unique<CIPHRAProcessor>();
    auto layout = p->getBusesLayout();
    layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo(); // sidechain ligado (ADR-024)
    if (!p->setBusesLayout(layout))
    {
        std::cerr << "layout recusado\n";
        std::exit(2);
    }
    definir(*p, pid::tintaLinhas, 128.0f);
    definir(*p, pid::tintaModo, static_cast<float>(MODO_SUBSTITUICAO));
    definir(*p, pid::tintaPortador, static_cast<float>(CIPHRAProcessor::PORTADOR_AMBOS));
    definir(*p, pid::quedaDtMin, 1.0f);
    definir(*p, pid::quedaRestituicao, 0.98f);
    definir(*p, pid::quedaSync, 1.0f);
    definir(*p, pid::quedaGatilho, 0.0f); // Nota
    p->parametros().getParameter(pid::quedaDuracao)->setValueNotifyingHost(DURACAO_U);
    p->setRateAndBufferSizeDetails(fs, n);
    p->prepareToPlay(fs, n);
    if (!esperarFundicao(*p, 3))
    {
        std::cerr << "FUNDIÇÃO não publicou\n";
        std::exit(2);
    }

    const int nCanais = std::max(p->getTotalNumInputChannels(), p->getTotalNumOutputChannels());
    juce::AudioBuffer<float> buf(nCanais, n);
    juce::MidiBuffer midi;
    midi.ensureSize(4096);

    // Ruído de semente fixa (1 s em laço) para o sidechain.
    comum::Prng prng(12345);
    std::vector<float> ruido(static_cast<std::size_t>(fs));
    for (auto& v : ruido)
        v = RUIDO_AMP * static_cast<float>(2.0 * prng.uniforme01() - 1.0);

    const auto intervaloNotas = static_cast<std::int64_t>(std::llround(L_SEGUNDOS / 4.0 * fs));
    const auto duracaoNota = intervaloNotas / 2;
    const auto intervaloTroca = static_cast<std::int64_t>(std::llround(0.060 * fs));
    const auto aquecimento = static_cast<std::size_t>(std::ceil(2.0 * fs / n));

    std::vector<double> us;
    us.reserve(nBlocos);
    std::size_t blocosCargaMax = 0;
    double somaRolos = 0, somaVozes = 0;
    Resultado r;
    std::int64_t pos = 0;
    std::int64_t proxNota = 0;
    int idxNota = 0;
    std::int64_t proxTroca = intervaloTroca;
    bool substituicao = true;
    struct NotaOff
    {
        std::int64_t pos;
        int nota;
    };
    std::vector<NotaOff> offs;
    offs.reserve(16);

    for (std::size_t b = 0; b < aquecimento + nBlocos; ++b)
    {
        // ---- preparo do bloco (fora do intervalo cronometrado)
        midi.clear();
        const std::int64_t fim = pos + n;
        for (auto it = offs.begin(); it != offs.end();)
        {
            if (it->pos < fim)
            {
                midi.addEvent(juce::MidiMessage::noteOff(1, it->nota), static_cast<int>(it->pos - pos));
                it = offs.erase(it);
            }
            else
                ++it;
        }
        while (proxNota < fim)
        {
            const int nota = 60 + (idxNota++ % 4);
            midi.addEvent(juce::MidiMessage::noteOn(1, nota, static_cast<juce::uint8>(110)),
                          static_cast<int>(proxNota - pos));
            offs.push_back({proxNota + duracaoNota, nota});
            proxNota += intervaloNotas;
        }
        if (troca && pos >= proxTroca)
        {
            substituicao = !substituicao;
            definir(*p, pid::tintaModo, static_cast<float>(substituicao ? MODO_SUBSTITUICAO : MODO_ENTALHE));
            proxTroca += intervaloTroca;
        }
        for (int c = 0; c < nCanais; ++c)
        {
            float* d = buf.getWritePointer(c);
            for (int i = 0; i < n; ++i)
                d[i] = ruido[static_cast<std::size_t>((pos + i) % static_cast<std::int64_t>(ruido.size()))];
        }

        // ---- bloco cronometrado
        const auto t0 = Relogio::now();
        p->processBlock(buf, midi);
        const auto t1 = Relogio::now();

        pos = fim;
        if (b < aquecimento)
            continue;
        us.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
        const int rolos = p->rolosAtivosEntreBlocos();
        const int vozes = p->vozesAtivasEntreBlocos();
        r.rolosMax = std::max(r.rolosMax, rolos);
        r.vozesMax = std::max(r.vozesMax, vozes);
        somaRolos += rolos;
        somaVozes += vozes;
        if (rolos >= queda::ROLOS_MAX && vozes >= golpe::PoolVozes::VOZES)
            ++blocosCargaMax;
    }
    p->releaseResources();

    r.nome = troca ? "troca" : "max";
    r.nivel = "plugin";
    r.fs = fs;
    r.n = n;
    r.ftz = true;
    r.blocos = us.size();
    if (brutos != nullptr)
        *brutos = us;
    r.est = estatistica(std::move(us));
    r.prazoUs = 1e6 * n / fs;
    r.fracCargaMax = static_cast<double>(blocosCargaMax) / static_cast<double>(r.blocos);
    r.rolosMedio = somaRolos / static_cast<double>(r.blocos);
    r.vozesMedio = somaVozes / static_cast<double>(r.blocos);
    r.guarda = p->guardaAtivada();
    r.midiDescartados = p->midiDescartados();
    return r;
}

// Caso do núcleo: tinta::Escrita (Substituição, R = 128) sobre portador pré-gerado (ruído 0,5 s + silêncio 1,5 s,
// para que as caudas dos BP decaiam até a faixa subnormal; AC-RT4).
Resultado medirNucleo(double fs, int n, std::size_t nBlocos, bool ftz)
{
    std::vector<float> rosto(64 * 64);
    {
        std::ifstream f(CIPHRA_GOLDEN_DIR "/rosto64.f32", std::ios::binary);
        if (!f.read(reinterpret_cast<char*>(rosto.data()), static_cast<std::streamsize>(rosto.size() * sizeof(float))))
        {
            std::cerr << "rosto64.f32 não encontrado em " CIPHRA_GOLDEN_DIR "\n";
            std::exit(2);
        }
    }
    // 128 fileiras por duplicação de linhas (a FUNDIÇÃO reamostraria; aqui só importa R).
    constexpr int R = 128, C = 64;
    std::vector<float> img(static_cast<std::size_t>(R * C));
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < C; ++c)
            img[static_cast<std::size_t>(r * C + c)] = rosto[static_cast<std::size_t>((r / 2) * 64 + c)];
    std::array<double, R> fases{};
    tinta::fasesSchroeder(R, fases.data()); // ADR-017
    auto tabela = std::make_unique<tinta::ImageTable>();
    tinta::Chave k;
    k.linhas = R;
    if (!tinta::construir(img.data(), R, C, tinta::Brilho::Linear, k, fases.data(), *tabela))
    {
        std::cerr << "construir ImageTable falhou\n";
        std::exit(2);
    }
    auto tb = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    tb->prepare(*tabela);
    tb->escrita() = *tabela;
    tb->publicar();
    auto e = std::make_unique<tinta::Escrita>();
    e->setModo(tinta::ModoEscrita::Substituicao);
    e->prepare(fs, n, 2);
    e->ligarImagem(tb.get());
    (void)e->setColunasPorS(2.0); // ADR-009
    (void)e->setBanda(4.0);

    comum::Prng prng(777);
    const auto periodo = static_cast<std::size_t>(2.0 * fs);
    const auto ruidoAte = static_cast<std::size_t>(0.5 * fs);
    std::vector<float> portador(periodo, 0.0f);
    for (std::size_t i = 0; i < ruidoAte; ++i)
        portador[i] = RUIDO_AMP * static_cast<float>(2.0 * prng.uniforme01() - 1.0);

    std::vector<float> l(static_cast<std::size_t>(n)), rr(static_cast<std::size_t>(n));
    float* io[2] = {l.data(), rr.data()};

#ifdef CIPHRA_BENCH_MXCSR
    const unsigned int mxcsrOriginal = _mm_getcsr();
    constexpr unsigned int FTZ_DAZ = 0x8040; // bits 15 (FTZ) e 6 (DAZ) do MXCSR
    _mm_setcsr(ftz ? (mxcsrOriginal | FTZ_DAZ) : (mxcsrOriginal & ~FTZ_DAZ));
#endif

    const auto aquecimento = static_cast<std::size_t>(std::ceil(2.0 * fs / n));
    std::vector<double> us;
    us.reserve(nBlocos);
    std::size_t pos = 0;
    for (std::size_t b = 0; b < aquecimento + nBlocos; ++b)
    {
        for (int i = 0; i < n; ++i)
            l[static_cast<std::size_t>(i)] = rr[static_cast<std::size_t>(i)] = portador[(pos + static_cast<std::size_t>(i)) % periodo];
        const auto t0 = Relogio::now();
        e->process(io, 2, n);
        const auto t1 = Relogio::now();
        pos += static_cast<std::size_t>(n);
        if (b >= aquecimento)
            us.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
    }

#ifdef CIPHRA_BENCH_MXCSR
    _mm_setcsr(mxcsrOriginal);
#endif

    Resultado r;
    r.nome = ftz ? "nucleo_ftz" : "nucleo_sem_ftz";
    r.nivel = "nucleo (tinta::Escrita)";
    r.fs = fs;
    r.n = n;
    r.ftz = ftz;
    r.blocos = us.size();
    r.est = estatistica(std::move(us));
    r.prazoUs = 1e6 * n / fs;
    return r;
}

// ---------------------------------------------------------------- máquina
std::string lerLinha(const char* arquivo, const char* prefixo)
{
    std::ifstream f(arquivo);
    std::string s;
    while (std::getline(f, s))
        if (prefixo == nullptr || s.rfind(prefixo, 0) == 0)
        {
            if (prefixo == nullptr)
                return s;
            const auto dp = s.find(':');
            return dp == std::string::npos ? s : s.substr(dp + 2);
        }
    return "";
}

std::string escapar(const std::string& s)
{
    std::string o;
    for (char c : s)
    {
        if (c == '"' || c == '\\')
            o += '\\';
        if (static_cast<unsigned char>(c) >= 0x20)
            o += c;
    }
    return o;
}

void escreverEstat(std::ostream& o, const Estatistica& e)
{
    o << "\"p50_us\": " << e.p50 << ", \"p99_us\": " << e.p99 << ", \"p999_us\": " << e.p999 << ", \"max_us\": " << e.max
      << ", \"media_us\": " << e.media;
}

} // namespace

int main(int argc, char** argv)
{
    std::string json;
    bool rapido = false;
    std::size_t blocos = 100000; // ≥ 100 blocos acima do p99,9 (06-02 AC-1)
    int nucleo = -1;
    int repeticoes = 5;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--json" && i + 1 < argc)
            json = argv[++i];
        else if (a == "--rapido")
            rapido = true;
        else if (a == "--blocos" && i + 1 < argc)
            blocos = static_cast<std::size_t>(std::stoul(argv[++i]));
        else if (a == "--repeticoes" && i + 1 < argc)
            repeticoes = std::max(1, std::stoi(argv[++i]));
        else if (a == "--nucleo" && i + 1 < argc)
            nucleo = std::stoi(argv[++i]);
        else
        {
            std::cerr << "uso: CIPHRA_bench [--json caminho] [--rapido] [--blocos N] [--repeticoes K] [--nucleo C]\n";
            return 2;
        }
    }
    if (rapido)
        blocos = 2000;

    bool afinidade = false;
#if defined(__linux__)
    if (nucleo >= 0)
    {
        cpu_set_t cs;
        CPU_ZERO(&cs);
        CPU_SET(static_cast<std::size_t>(nucleo), &cs);
        afinidade = pthread_setaffinity_np(pthread_self(), sizeof(cs), &cs) == 0;
        if (!afinidade)
            std::cerr << "aviso: afinidade no núcleo " << nucleo << " recusada\n";
    }
#endif

    juce::ScopedJuceInitialiser_GUI juceInit;

    std::vector<Resultado> rs;
    const std::array<double, 3> taxas{44100.0, 48000.0, 96000.0};
    const std::array<int, 3> tamanhos{64, 256, 1024};
    for (double fs : taxas)
        for (int n : tamanhos)
        {
            rs.push_back(medirPlugin(fs, n, blocos, false));
            const auto& r = rs.back();
            std::printf("max   %6.1f kHz %5d  p50 %8.2f  p99 %8.2f  p99,9 %8.2f  máx %8.2f µs  prazo %8.2f µs  (%.1f %%)  carga máx. %.0f %%\n",
                        fs / 1000, n, r.est.p50, r.est.p99, r.est.p999, r.est.max, r.prazoUs, 100 * r.est.p999 / r.prazoUs,
                        100 * r.fracCargaMax);
            std::fflush(stdout);
        }
    rs.push_back(medirPlugin(96000.0, 64, blocos, true));
    rs.push_back(medirNucleo(96000.0, 64, blocos, true));
    rs.push_back(medirNucleo(96000.0, 64, blocos, false));
    for (std::size_t i = rs.size() - 3; i < rs.size(); ++i)
    {
        const auto& r = rs[i];
        std::printf("%-15s 96 kHz 64  p50 %8.2f  p99 %8.2f  p99,9 %8.2f  máx %8.2f µs  (%.1f %%)\n", r.nome.c_str(), r.est.p50,
                    r.est.p99, r.est.p999, r.est.max, 100 * r.est.p999 / r.prazoUs);
    }

    // Custo intrínseco do caso AC-P1 (06-02, D2): o processamento é determinístico (sementes fixas, FUNDIÇÃO ociosa
    // antes de medir), então a mesma sequência de blocos se repete K vezes e fica o mínimo de cada bloco. O ruído do
    // ambiente (interrupções, preempção pelo hipervisor do WSL2) raramente cai no mesmo bloco em todas as repetições;
    // o custo do plugin cai sempre. Reporta-se ao lado do tempo bruto, sem substituí-lo.
    std::vector<double> minimos;
    std::vector<double> p999Repeticoes;
    for (int k = 0; k < repeticoes; ++k)
    {
        std::vector<double> v;
        const auto rk = medirPlugin(96000.0, 64, blocos, false, &v);
        p999Repeticoes.push_back(rk.est.p999);
        if (minimos.empty())
            minimos = v;
        else
            for (std::size_t i = 0; i < std::min(minimos.size(), v.size()); ++i)
                minimos[i] = std::min(minimos[i], v[i]);
    }
    const Estatistica intr = estatistica(minimos);
    std::printf("intrínseco 96 kHz 64 (mín. por bloco em %d repetições)  p50 %8.2f  p99 %8.2f  p99,9 %8.2f  máx %8.2f µs\n",
                repeticoes, intr.p50, intr.p99, intr.p999, intr.max);
    std::printf("p99,9 bruto por repetição:");
    for (double v : p999Repeticoes)
        std::printf(" %.2f", v);
    std::printf(" µs\n");

    // AC-P1: 96 kHz, bloco 64, configuração máxima, FTZ ligado; p99,9 ≤ 25 % do prazo.
    const Resultado* ac = nullptr;
    for (const auto& r : rs)
        if (r.nome == "max" && std::lround(r.fs) == 96000 && r.n == 64)
            ac = &r;
    constexpr double FRACAO_PRAZO = 0.25;  // ACCEPTANCE AC-P1
    constexpr double CARGA_MIN = 0.50;     // 06-02 AC-2: fração mínima de blocos com 4 rolos e 32 vozes
    const double limite = FRACAO_PRAZO * ac->prazoUs;
    const bool valido = ac->fracCargaMax >= CARGA_MIN;
    const std::string veredito = !valido ? "invalido" : (ac->est.p999 <= limite ? "aprovado" : "reprovado");
    const std::string vereditoIntr = !valido ? "invalido" : (intr.p999 <= limite ? "aprovado" : "reprovado");
    std::printf("\nAC-P1 intrínseco: p99,9 = %.2f µs, limite %.2f µs → %s\n", intr.p999, limite, vereditoIntr.c_str());
    std::printf("AC-P1: p99,9 = %.2f µs, limite %.2f µs (25 %% de %.2f), carga máx. em %.0f %% dos blocos → %s%s\n",
                ac->est.p999, limite, ac->prazoUs, 100 * ac->fracCargaMax, veredito.c_str(), rapido ? " (rodada rápida: não vale)" : "");

    if (!json.empty())
    {
        std::ofstream o(json);
        const std::string versao = lerLinha("/proc/version", nullptr);
        const bool wsl = versao.find("microsoft") != std::string::npos || versao.find("WSL") != std::string::npos;
        o.precision(6);
        o << "{\n  \"ferramenta\": \"CIPHRA_bench\", \"plano\": \"06-02\",\n";
        o << "  \"maquina\": {\"cpu\": \"" << escapar(lerLinha("/proc/cpuinfo", "model name")) << "\", \"nucleos_logicos\": "
          << std::thread::hardware_concurrency() << ", \"so\": \"" << escapar(versao) << "\", \"wsl\": " << (wsl ? "true" : "false")
          << ", \"governador\": \"" << escapar(lerLinha("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", nullptr))
          << "\", \"afinidade_nucleo\": " << (afinidade ? nucleo : -1) << "},\n";
        o << "  \"build\": {\"compilador\": \"" << escapar(CIPHRA_BENCH_COMPILADOR) << "\", \"tipo\": \"" << CIPHRA_BUILD_TYPE << "\", \"flags\": \""
          << escapar(CIPHRA_CXX_FLAGS) << "\"},\n";
        o << "  \"configuracao\": {\"tinta.linhas\": 128, \"tinta.modo\": \"Substituicao\", \"tinta.portador\": \"Ambos (ruido 0,25, semente 12345)\", "
             "\"queda.dt_min_ms\": 1, \"queda.restituicao\": 0.98, \"queda.duracao\": \"1/4 compasso (0,5 s a 120 BPM)\", "
             "\"notas\": \"4 notas escalonadas a cada L/4\", \"blocos_por_caso\": " << blocos << ", \"aquecimento_s\": 2, \"rapido\": "
          << (rapido ? "true" : "false") << "},\n";
        o << "  \"casos\": [\n";
        for (std::size_t i = 0; i < rs.size(); ++i)
        {
            const auto& r = rs[i];
            o << "    {\"nome\": \"" << r.nome << "\", \"nivel\": \"" << r.nivel << "\", \"fs\": " << r.fs << ", \"bloco\": " << r.n
              << ", \"ftz\": " << (r.ftz ? "true" : "false") << ", \"blocos\": " << r.blocos << ", ";
            escreverEstat(o, r.est);
            o << ", \"prazo_us\": " << r.prazoUs << ", \"p999_fracao_prazo\": " << r.est.p999 / r.prazoUs;
            if (r.fracCargaMax >= 0)
                o << ", \"fracao_carga_max\": " << r.fracCargaMax << ", \"rolos_max\": " << r.rolosMax << ", \"vozes_max\": " << r.vozesMax
                  << ", \"rolos_medio\": " << r.rolosMedio << ", \"vozes_medio\": " << r.vozesMedio << ", \"guarda\": " << r.guarda
                  << ", \"midi_descartados\": " << r.midiDescartados;
            o << "}" << (i + 1 < rs.size() ? "," : "") << "\n";
        }
        o << "  ],\n";
        o << "  \"ac_p1\": {\"p999_us\": " << ac->est.p999 << ", \"limite_us\": " << limite << ", \"fracao_carga_max\": "
          << ac->fracCargaMax << ", \"carga_min\": " << CARGA_MIN << ", \"veredito\": \"" << veredito << "\", \"vale\": "
          << (rapido ? "false" : "true") << ",\n    \"intrinseco\": {\"repeticoes\": " << repeticoes << ", ";
        escreverEstat(o, intr);
        o << ", \"veredito\": \"" << vereditoIntr << "\", \"p999_bruto_por_repeticao_us\": [";
        for (std::size_t i = 0; i < p999Repeticoes.size(); ++i)
            o << (i ? ", " : "") << p999Repeticoes[i];
        o << "]}}\n}\n";
        if (!o)
        {
            std::cerr << "falha ao gravar " << json << "\n";
            return 1;
        }
    }
    return 0;
}
