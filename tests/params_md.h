#pragma once
// Leitura das tabelas de docs/PARAMS.md para os testes de parâmetros (CIPHRA no 05-01, CIPHRA-Q no 05-04).
#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace ciphra::teste::params
{
struct Linha
{
    std::string id, nome, faixa, padrao;
};

inline std::string aparar(const std::string& s)
{
    const auto a = s.find_first_not_of(" \t");
    const auto b = s.find_last_not_of(" \t");
    return a == std::string::npos ? std::string{} : s.substr(a, b - a + 1);
}

inline void trocar(std::string& s, const std::string& de, const std::string& para)
{
    for (std::size_t i = s.find(de); i != std::string::npos; i = s.find(de, i + para.size()))
        s.replace(i, de.size(), para);
}

// Linhas de tabela de PARAMS cuja primeira coluna é um ID em crase: | `id` | Nome | Faixa | Padrão | ...
inline std::vector<Linha> lerParams()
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
inline double numero(std::string s)
{
    trocar(s, "\xE2\x88\x92", "-"); // U+2212 (sinal de menos)
    trocar(s, ",", ".");
    trocar(s, "+", "");
    return std::stod(s);
}

// "a–b" (en dash U+2013) → {a, b}; ignora prefixo não numérico ("compasso 1–999").
inline std::pair<double, double> faixaNumerica(std::string s)
{
    const std::string traco = "\xE2\x80\x93";
    const auto p = s.find(traco);
    REQUIRE(p != std::string::npos);
    std::string a = s.substr(0, p), b = s.substr(p + traco.size());
    const auto ini = a.find_first_of("0123456789\xE2+-");
    a = a.substr(ini);
    return {numero(aparar(a)), numero(aparar(b))};
}

inline std::vector<std::string> itens(const std::string& s)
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
} // namespace ciphra::teste::params
