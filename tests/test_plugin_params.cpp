// AC-1 do plano 05-01: o APVTS espelha docs/PARAMS.md (IDs, tipo, faixa, padrão), sem parâmetro a mais.
#include "Parametros.h"
#include "CIPHRAProcessor.h"
#include "params_md.h"
#include "comum/Exato.h"
#include "plugin_teste.h"

#include <catch2/catch_approx.hpp>

#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace ciphra;
using Catch::Approx;

using namespace ciphra::teste::params;

TEST_CASE("AC-1: cada ID de PARAMS existe no APVTS com tipo, faixa e padrão da tabela, e nada a mais", "[plugin][params]")
{
    teste::iniciarJuce();
    CIPHRAProcessor proc;
    const auto linhas = lerParams();
    REQUIRE(linhas.size() == 42); // QUEDA 18 + GOLPE 7 + TINTA 14 + Saída 3

    std::set<std::string> idsParams;
    for (const auto& ln : linhas)
    {
        INFO(ln.id << " | faixa: " << ln.faixa << " | padrão: " << ln.padrao);
        idsParams.insert(ln.id);
        auto* par = proc.parametros().getParameter(ln.id);
        REQUIRE(par != nullptr);
        CHECK(par->getName(200).toStdString() == ln.nome); // UTF-8 íntegro no host (Substituição, VÉU, →)

        if (ln.id == plugin::id::quedaDuracao)
        {
            // Posição u ∈ [0, 1] com leitura por queda.sync (Parametros.h): padrão "1 compasso".
            auto* f = dynamic_cast<juce::AudioParameterFloat*>(par);
            REQUIRE(f != nullptr);
            CHECK(ciphra::comum::igualExato(f->range.start, 0.0f));
            CHECK(ciphra::comum::igualExato(f->range.end, 1.0f));
            CHECK(ciphra::comum::igualExato(plugin::duracaoCompassos(f->get()), 1.0));
            CHECK(plugin::duracaoCompassos(0.0f) == Approx(1.0 / 16));
            CHECK(ciphra::comum::igualExato(plugin::duracaoCompassos(1.0f), 4.0));
            CHECK(plugin::duracaoMs(0.0f) == Approx(20.0));
            CHECK(plugin::duracaoMs(1.0f) == Approx(4000.0));
            continue;
        }
        if (ln.id == plugin::id::quedaGrade)
        {
            auto* c = dynamic_cast<juce::AudioParameterChoice*>(par);
            REQUIRE(c != nullptr);
            const auto lst = itens(ln.faixa); // "1/8, 1/16, 1/32, 1/64, tercinas"
            for (int i = 0; i < 4; ++i)
                CHECK(c->choices[i].toStdString() == lst[static_cast<std::size_t>(i)]);
            CHECK(c->choices.size() == 7); // + 1/8T, 1/16T, 1/32T [recomendação]
            CHECK(c->getCurrentChoiceName().toStdString() == ln.padrao);
            CHECK(plugin::gradePpq(2) == Approx(0.125));
            continue;
        }
        if (ln.id == plugin::id::quedaPadrao)
        {
            auto* in = dynamic_cast<juce::AudioParameterInt*>(par);
            REQUIRE(in != nullptr); // "máscara de 16 passos", padrão "passo 1" = bit 0
            CHECK(in->getRange().getStart() == 0);
            CHECK(in->getRange().getEnd() == 0xFFFF);
            CHECK(in->get() == 1);
            continue;
        }
        if (ln.faixa == "on/off")
        {
            auto* b = dynamic_cast<juce::AudioParameterBool*>(par);
            REQUIRE(b != nullptr);
            CHECK(b->get() == (ln.padrao == "on"));
            continue;
        }
        if (ln.faixa.find("\xE2\x80\x93") == std::string::npos) // sem "a–b": lista de escolhas
        {
            auto* c = dynamic_cast<juce::AudioParameterChoice*>(par);
            REQUIRE(c != nullptr);
            const auto lst = itens(ln.faixa);
            REQUIRE(c->choices.size() == static_cast<int>(lst.size()));
            for (std::size_t i = 0; i < lst.size(); ++i)
                CHECK(c->choices[static_cast<int>(i)].toStdString() == lst[i]);
            CHECK(c->getCurrentChoiceName().toStdString() == ln.padrao);
            continue;
        }
        // Faixa numérica; as que dependem de δ usam o teto viável (DELTA_MAX_HZ/2) e a ponte limita.
        double lo = 0.0, hi = 0.0;
        if (ln.faixa.find("\xCE\xB4") != std::string::npos) // "δ"
        {
            const auto p = ln.faixa.find("\xE2\x80\x93");
            lo = numero(aparar(ln.faixa.substr(0, p)));
            hi = plugin::DELTA_MAX_HZ / 2.0;
        }
        else
            std::tie(lo, hi) = faixaNumerica(ln.faixa);
        const double padrao = numero(ln.padrao);
        if (auto* f = dynamic_cast<juce::AudioParameterFloat*>(par))
        {
            CHECK(f->range.start == Approx(lo));
            CHECK(f->range.end == Approx(hi));
            CHECK(f->get() == Approx(padrao));
        }
        else if (auto* in = dynamic_cast<juce::AudioParameterInt*>(par))
        {
            CHECK(in->getRange().getStart() == static_cast<int>(lo));
            CHECK(in->getRange().getEnd() == static_cast<int>(hi));
            CHECK(in->get() == static_cast<int>(padrao));
        }
        else
            FAIL("tipo inesperado para faixa numérica");
    }

    // Nada no APVTS fora de PARAMS.
    for (auto* par : proc.getParameters())
    {
        auto* comId = dynamic_cast<juce::AudioProcessorParameterWithID*>(par);
        REQUIRE(comId != nullptr);
        CHECK(idsParams.count(comId->paramID.toStdString()) == 1);
    }
    CHECK(proc.getParameters().size() == static_cast<int>(linhas.size()));
    CHECK(proc.getBypassParameter() == proc.parametros().getParameter(plugin::id::saidaBypass));
}

TEST_CASE("AC-1: a ponte limita c e B ao δ/2 da CHAVE atual e conta", "[plugin][params]")
{
    teste::iniciarJuce();
    CIPHRAProcessor proc;
    // m = 4, N1 = 16384: δ = 11,71875 Hz; δ/2 = 5,86. Pedir c = 10 e B = 9 (ambos acima).
    teste::definir(proc, plugin::id::tintaColunasPorS, 10.0f);
    teste::definir(proc, plugin::id::tintaBandaBp, 9.0f);
    proc.prepareToPlay(48000.0, 512);
    CHECK(proc.ponte().limitacoes() == 2);
    CHECK(proc.ponte().recusasNucleo() == 0); // o valor limitado é aceito pela Escrita
    proc.releaseResources();
}
