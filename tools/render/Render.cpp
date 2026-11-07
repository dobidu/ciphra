#include "Render.h"

#include "comum/TriploBuffer.h"
#include "golpe/PoolVozes.h"
#include "queda/Agendador.h"
#include "queda/Plano.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace ciphra::render
{

std::vector<float> renderPortador(const ParamsPortador& p, const golpe::Amostra& amostra)
{
    const long total = std::lround(p.segundos * FS);
    auto moldes = std::make_unique<comum::TriploBuffer<queda::Molde>>();
    queda::Molde m;
    queda::moldePlano(p.e, 1.0, 0.003, m); // SPEC §3.1, L = 1 s
    if (m.n == 0)
        throw std::runtime_error("molde Plana inválido");
    moldes->prepare(m);
    moldes->escrita() = m;
    moldes->publicar();

    auto amostras = std::make_unique<comum::TriploBuffer<golpe::Amostra>>();
    amostras->prepare(amostra);
    amostras->escrita() = amostra;
    amostras->publicar();

    auto ag = std::make_unique<queda::Agendador>();
    ag->prepare(FS, BLOCO, 113); // R3a: B = 113
    ag->ligarMoldes(moldes.get());
    queda::Parametros par;
    par.sync = false;
    par.duracaoMs = 1000.0;
    ag->setParametros(par);

    auto pool = std::make_unique<golpe::PoolVozes>();
    pool->prepare(FS, BLOCO);
    pool->ligarAmostras(amostras.get());
    golpe::ParamsGolpe pg;
    pg.afinacaoSt = p.afinacaoSt;
    pg.semente = p.semente;
    pool->setParametros(pg);

    std::vector<float> y(static_cast<std::size_t>(total), 0.0f);
    std::array<queda::EventoGolpe, 113> ev{};
    const long inicio = std::lround(p.inicioRolosS * FS);
    for (long s0 = 0; s0 < total; s0 += BLOCO)
    {
        const int n = static_cast<int>(std::min<long>(BLOCO, total - s0));
        queda::EventoNota nota{};
        int nNotas = 0;
        // Uma nota por segundo a partir de `inicio` (gatilho Nota; rolo de L = 1 s).
        const long prox = s0 <= inicio ? inicio : inicio + ((s0 - inicio + static_cast<long>(FS) - 1) / static_cast<long>(FS)) * static_cast<long>(FS);
        if (prox >= s0 && prox < s0 + n)
        {
            nota = {static_cast<int>(prox - s0), 60, 100};
            nNotas = 1;
        }
        queda::SaidaEventos saida{ev.data(), static_cast<int>(ev.size()), 0};
        ag->process(queda::Transporte{}, nNotas ? &nota : nullptr, nNotas, n, &saida);
        pool->process(ev.data(), saida.n, y.data() + s0, n);
    }
    return y;
}

std::vector<float> aplicarTinta(const std::vector<float>& portador, const tinta::ImageTable& tabela, const ParamsTinta& p)
{
    auto tb = std::make_unique<comum::TriploBuffer<tinta::ImageTable>>();
    tb->prepare(tabela);
    tb->escrita() = tabela;
    tb->publicar();
    auto e = std::make_unique<tinta::Escrita>();
    e->setModo(p.modo);
    e->prepare(FS, BLOCO, 1);
    e->ligarImagem(tb.get());
    if (!e->setColunasPorS(p.colunasPorS) || !e->setBanda(p.banda) || !e->setVeu(p.smrDb) || !e->setPincel(p.pincel))
        throw std::runtime_error("parâmetro de tinta fora de PARAMS");
    std::vector<float> y = portador;
    const long total = static_cast<long>(y.size());
    for (long s0 = 0; s0 < total; s0 += BLOCO)
    {
        if (p.trocaEm >= 0 && s0 >= p.trocaEm)
            e->setModo(p.modoDepois);
        const int n = static_cast<int>(std::min<long>(BLOCO, total - s0));
        float* canal = y.data() + s0;
        e->process(&canal, 1, n);
    }
    return y;
}

std::unique_ptr<tinta::ImageTable> tabelaRosto(const std::vector<float>& rosto64)
{
    if (rosto64.size() != 64u * 64u)
        throw std::runtime_error("rosto64 com tamanho inesperado");
    std::array<double, 64> fases{};
    tinta::fasesDeSemente(7, 64, fases.data()); // tinta.semente_fase padrão (ADR-014)
    auto t = std::make_unique<tinta::ImageTable>();
    tinta::Chave k;
    k.linhas = 64;
    if (!tinta::construir(rosto64.data(), 64, 64, tinta::Brilho::Linear, k, fases.data(), *t))
        throw std::runtime_error("construir ImageTable falhou");
    return t;
}

std::vector<float> trecho(const std::vector<float>& x, double inicioS, double duracaoS)
{
    const std::size_t a = static_cast<std::size_t>(std::lround(inicioS * FS));
    const std::size_t n = static_cast<std::size_t>(std::lround(duracaoS * FS));
    if (a + n > x.size())
        throw std::runtime_error("trecho fora do render");
    return std::vector<float>(x.begin() + static_cast<std::ptrdiff_t>(a), x.begin() + static_cast<std::ptrdiff_t>(a + n));
}

} // namespace ciphra::render
