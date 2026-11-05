#pragma once
// Host simulado (plano 01-02, tarefa 1): gera a sequência de queda::Transporte por bloco a partir
// de um roteiro determinístico. Infraestrutura de AC-1 (= AC-Q2) e AC-3 (= AC-Q7).
//
// Modelo de host (simplificação documentada):
//  - o PPQ é função exata da amostra absoluta dentro de cada trecho de tempo constante
//    (ppq = ppqTrecho + (s − sTrecho)·bpm/(60·fs)), sem acumular erro bloco a bloco;
//  - degrau de BPM, salto e volta de loop só valem a partir do primeiro bloco que começa
//    em ou depois da amostra pedida (hosts reais costumam partir o bloco no ponto de loop;
//    aqui o plugin vê a descontinuidade no início do bloco seguinte, o caso mais duro);
//  - campos ausentes sorteados com comum::Prng semeado (determinístico).

#include "comum/Prng.h"
#include "queda/Transporte.h"

#include <cmath>
#include <cstdint>
#include <optional>

namespace ciphra::teste
{

struct Roteiro
{
    double fs = 48000.0;
    double bpm = 120.0;
    double ppqInicial = 0.0;

    // Degrau de BPM (opcional): a partir da amostra `amostra`, tempo = `bpm`.
    std::optional<std::int64_t> degrauAmostra;
    double degrauBpm = 120.0;

    // Salto (opcional): na amostra `amostra`, PPQ passa a `ppq`.
    std::optional<std::int64_t> saltoAmostra;
    double saltoPpq = 0.0;

    // Loop do host (opcional), em PPQ.
    std::optional<queda::Transporte::Loop> loop;

    // Probabilidades de ausência por bloco.
    double probSemTimeInSamples = 0.0;
    double probSemPosicao = 0.0;
    std::uint64_t semente = 1;

    // Parar o transporte a partir desta amostra (opcional).
    std::optional<std::int64_t> pararAmostra;
};

class HostSimulado
{
public:
    explicit HostSimulado(const Roteiro& r) : rot(r), prng(r.semente)
    {
        bpmAtual = r.bpm;
        ppqTrecho = r.ppqInicial;
    }

    // Transporte do bloco que começa na amostra `amostra` (blocos consecutivos, em ordem).
    queda::Transporte proximo(std::int64_t amostra, int n)
    {
        aplicarEventos(amostra);

        double ppq = ppqEm(amostra);
        if (rot.loop && ppq >= rot.loop->fimPpq)
        {
            // Volta de loop: dobra o PPQ para dentro do laço e reinicia o trecho aqui.
            const double comp = rot.loop->fimPpq - rot.loop->inicioPpq;
            ppq = rot.loop->inicioPpq + std::fmod(ppq - rot.loop->inicioPpq, comp);
            ppqTrecho = ppq;
            sTrecho = amostra;
        }
        ultimoPpq = ppq;

        queda::Transporte t;
        const bool parado = rot.pararAmostra && amostra >= *rot.pararAmostra;
        // Sorteios sempre consumidos, para a sequência não depender de outros campos.
        const double u1 = prng.uniforme01();
        const double u2 = prng.uniforme01();
        if (u2 < rot.probSemPosicao)
            return t; // PositionInfo inteiro ausente (disponivel = false)

        t.disponivel = true;
        t.tocando = !parado;
        if (u1 >= rot.probSemTimeInSamples)
            t.timeInSamples = amostra;
        t.ppq = ppq;
        t.bpm = bpmAtual;
        const double compasso = 4.0;
        t.ppqUltimoCompasso = std::floor(ppq / compasso) * compasso;
        t.compassoNum = 4;
        t.compassoDen = 4;
        if (rot.loop)
        {
            t.loop = rot.loop;
            t.emLoop = true;
        }
        (void)n;
        return t;
    }

    // Mapa amostra → PPQ do host no estado atual (para conferir posições nos testes).
    double ppqEm(std::int64_t amostra) const
    {
        return ppqTrecho + static_cast<double>(amostra - sTrecho) * bpmAtual / (60.0 * rot.fs);
    }

    double bpm() const { return bpmAtual; }

private:
    void aplicarEventos(std::int64_t amostra)
    {
        if (rot.degrauAmostra && !degrauFeito && amostra >= *rot.degrauAmostra)
        {
            ppqTrecho = ppqEm(amostra);
            sTrecho = amostra;
            bpmAtual = rot.degrauBpm;
            degrauFeito = true;
        }
        if (rot.saltoAmostra && !saltoFeito && amostra >= *rot.saltoAmostra)
        {
            ppqTrecho = rot.saltoPpq;
            sTrecho = amostra;
            saltoFeito = true;
        }
    }

    Roteiro rot;
    comum::Prng prng;
    double bpmAtual = 120.0;
    double ppqTrecho = 0.0;
    std::int64_t sTrecho = 0;
    double ultimoPpq = 0.0;
    bool degrauFeito = false;
    bool saltoFeito = false;
};

} // namespace ciphra::teste
