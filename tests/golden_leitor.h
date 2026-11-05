#pragma once

// Leitor mínimo dos golden files de QUEDA (tests/golden/queda_*.json, gerados por
// reference/gen_golden.py). Só para testes: aloca, usa std::string; nunca entra no núcleo.
// Lê os arrays "molde" ([[t, v, x, zona], ...]) e "vel_midi" ([int, ...]) sem dependência nova.

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef CIPHRA_GOLDEN_DIR
#error "CIPHRA_GOLDEN_DIR precisa ser definido pelo CMake"
#endif

namespace ciphra::teste
{

struct GoldenMolde
{
    std::vector<std::vector<double>> molde; // linhas [t_norm, v_norm, x_norm, zona]
    std::vector<int> velMidi;               // vazio nos moldes Caos
};

namespace detalhe
{
inline std::string lerArquivo(const std::string& nome)
{
    std::ifstream f(std::string(CIPHRA_GOLDEN_DIR) + "/" + nome, std::ios::binary);
    if (!f)
        throw std::runtime_error("golden não encontrado: " + nome);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Devolve o trecho entre o '[' que segue "chave": e o ']' correspondente.
inline std::string trechoArray(const std::string& s, const std::string& chave)
{
    const auto k = s.find("\"" + chave + "\"");
    if (k == std::string::npos)
        return {};
    const auto a = s.find('[', k);
    int prof = 0;
    for (auto i = a; i < s.size(); ++i)
    {
        if (s[i] == '[')
            ++prof;
        else if (s[i] == ']' && --prof == 0)
            return s.substr(a, i - a + 1);
    }
    throw std::runtime_error("array malformado: " + chave);
}

inline std::vector<double> numeros(const std::string& s)
{
    std::vector<double> v;
    const char* p = s.c_str();
    while (*p)
    {
        if (std::isdigit(static_cast<unsigned char>(*p)) || *p == '-' || *p == '.')
        {
            char* fim = nullptr;
            v.push_back(std::strtod(p, &fim));
            p = fim;
        }
        else
            ++p;
    }
    return v;
}
} // namespace detalhe

inline GoldenMolde lerGoldenMolde(const std::string& nome)
{
    const std::string s = detalhe::lerArquivo(nome);
    GoldenMolde g;
    const auto vals = detalhe::numeros(detalhe::trechoArray(s, "molde"));
    if (vals.size() % 4 != 0)
        throw std::runtime_error("molde com campos faltando: " + nome);
    for (std::size_t i = 0; i < vals.size(); i += 4)
        g.molde.push_back({vals[i], vals[i + 1], vals[i + 2], vals[i + 3]});
    for (double x : detalhe::numeros(detalhe::trechoArray(s, "vel_midi")))
        g.velMidi.push_back(static_cast<int>(x));
    return g;
}

// Array numérico de um JSON golden (ex.: "freqs", "fases" de tinta_linhas_rosto64.json). Plano 02-01.
inline std::vector<double> lerArrayJson(const std::string& nome, const std::string& chave)
{
    const std::string t = detalhe::trechoArray(detalhe::lerArquivo(nome), chave);
    if (t.empty())
        throw std::runtime_error("chave ausente: " + chave + " em " + nome);
    return detalhe::numeros(t);
}

// Arquivo f32 little-endian (tests/golden/*.f32). Plano 02-01.
inline std::vector<float> lerF32(const std::string& nome)
{
    const std::string s = detalhe::lerArquivo(nome);
    if (s.size() % sizeof(float) != 0)
        throw std::runtime_error("f32 com tamanho inválido: " + nome);
    std::vector<float> v(s.size() / sizeof(float));
    std::memcpy(v.data(), s.data(), s.size()); // x86_64 e arm64 são little-endian
    return v;
}

} // namespace ciphra::teste
