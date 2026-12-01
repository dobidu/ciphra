// AC-1 do plano 05-01: o APVTS espelha docs/PARAMS.md (IDs, tipo, faixa, padrão), sem parâmetro a mais.
#include "Parametros.h"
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

namespace
{
struct Linha
{
    std::string id, nome, faixa, padrao;
};

std::string aparar(const std::string& s)
{
    const auto a = s.find_first_not_of(" \t");
    const auto b = s.find_last_not_of(" \t");
    return a == std::string::npos ? std::string{} : s.substr(a, b - a + 1);
}

void trocar(std::string& s, const std::string& de, const std::string& para)
{
    for (std::size_t i = s.find(de); i != std::string::npos; i = s.find(de, i + para.size()))
        s.replace(i, de.size(), para);
}

// Linhas de tabela de PARAMS cuja primeira coluna é um ID em crase: | `id` | Nome | Faixa | Padrão | ...
std::vector<Linha> lerParams()
{
    std::ifstream f(CIPHRA_DOCS_DIR "/PARAMS.md");
    REQUIRE(f.good());
    std::vector<Linha> out;
    std::string l;
    while (std::getline(f, l))
    {
        if (l.rfind("| `", 0) != 0)
            continue;
        std::vector<std::string> c;
        std::stringstream ss(l);
        std::string cel;
        while (std::getline(ss, cel, '|'))
            c.push_back(aparar(cel));
        // c[0] vazio (antes do primeiro |), c[1] ID, c[2] nome, c[3] faixa, c[4] padrão
        REQUIRE(c.size() >= 5);
        std::string id = c[1];
        trocar(id, "`", "");
        out.push_back({id, c[2], c[3], c[4]});
    }
    return out;
}

// "0,05" → 0.05; "−24" → −24; "+6" → 6.
double numero(std::string s)
{
    trocar(s, "\xE2\x88\x92", "-"); // U+2212 (sinal de menos)
    trocar(s, ",", ".");
    trocar(s, "+", "");
    return std::stod(s);
}

// "a–b" (en dash U+2013) → {a, b}; ignora prefixo não numérico ("compasso 1–999").
std::pair<double, double> faixaNumerica(std::string s)
{
    const std::string traco = "\xE2\x80\x93";
    const auto p = s.find(traco);
    REQUIRE(p != std::string::npos);
    std::string a = s.substr(0, p), b = s.substr(p + traco.size());
    const auto ini = a.find_first_of("0123456789\xE2+-");
    a = a.substr(ini);
    return {numero(aparar(a)), numero(aparar(b))};
}

std::vector<std::string> itens(const std::string& s)
{
    std::vector<std::string> v;
    std::size_t i = 0;
    while (true)
    {
        const auto p = s.find(", ", i);
        v.push_back(aparar(s.substr(i, p == std::string::npos ? std::string::npos : p - i)));
        if (p == std::string::npos)
            break;
        i = p + 2;
    }
    return v;
}
} // namespace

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
            CHECK(f->range.start == 0.0f);
            CHECK(f->range.end == 1.0f);
            CHECK(plugin::duracaoCompassos(f->get()) == 1.0);
            CHECK(plugin::duracaoCompassos(0.0f) == Approx(1.0 / 16));
            CHECK(plugin::duracaoCompassos(1.0f) == 4.0);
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
