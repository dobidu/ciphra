// Plano 06-04 (AC-2): o que o clap-validator 0.4.1 exige do adaptador e que dá para provar sem host CLAP.
// param-conversions: a conversão valor → texto → valor → texto de cada parâmetro tem de ser estável
// (FONTES "CLAP (plano 06-04)"); o wrapper converte pelo getText/getValueForText do JUCE.
// Entra nos dois executáveis (dois alvos JUCE não cabem num binário): CIPHRA_CONTRATOS_Q escolhe o processor.
#ifdef CIPHRA_CONTRATOS_Q
#include "CIPHRAQProcessor.h"
using ProcAlvo = CIPHRAQProcessor;
static constexpr const char* NOME_ALVO = "CIPHRA-Q";
#else
#include "CIPHRAProcessor.h"
using ProcAlvo = CIPHRAProcessor;
static constexpr const char* NOME_ALVO = "CIPHRA";
#endif
#include "plugin_teste.h"

#include <cmath>
#include <string>

using namespace ciphra;

namespace
{
template <typename Proc>
void conferirVoltaTexto(Proc& proc, const char* alvo)
{
    int conferidos = 0;
    for (auto* par : proc.getParameters())
    {
        // Grade fixa em [0, 1] mais valores "feios" como os do validador (double aleatório convertido a float).
        for (int k = 0; k <= 400; ++k)
        {
            const float v = k < 201 ? static_cast<float>(k) / 200.0f
                                    : static_cast<float>(std::fmod(0.22105263157894736 * (k - 200) * 1.6180339887, 1.0));
            const auto t1 = par->getText(v, 0);
            const float v2 = par->getValueForText(t1);
            const auto t2 = par->getText(v2, 0);
            INFO(alvo << " | " << par->getName(100).toStdString() << " | v = " << v << " | '" << t1.toStdString()
                      << "' -> " << v2 << " -> '" << t2.toStdString() << "'");
            REQUIRE(t1 == t2);
        }
        ++conferidos;
    }
    CHECK(conferidos == static_cast<int>(proc.getParameters().size()));
}
} // namespace

TEST_CASE("06-04 AC-2: valor → texto → valor → texto estável em todo parâmetro (param-conversions do clap-validator)",
          "[plugin][clap]")
{
    teste::iniciarJuce();
    ProcAlvo proc;
    conferirVoltaTexto(proc, NOME_ALVO);
}
