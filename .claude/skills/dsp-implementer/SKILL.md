---
name: dsp-implementer
description: Transforma um algoritmo de DSP descrito em paper, livro ou equação em código C++/JUCE real-time-safe, com objeto DSP puro (sem dependência de framework), adaptador de plugin e testes (golden file, propriedades, independência de tamanho de bloco). Use quando o usuário pedir para implementar, portar ou reescrever um filtro, oscilador, efeito, sintetizador ou módulo de síntese; quando disser "implementa isto do paper X"; ou quando um protótipo em Python/Faust/MATLAB precisar virar C++ de produção.
---

# dsp-implementer

## Entradas esperadas
- O algoritmo: equações, pseudocódigo, referência (paper com seção/página, ou arquivo da base `10`–`15`).
- Alvo: formato(s) de plugin, framework (JUCE 9 por padrão), taxa(s) de amostragem, canais, se há modulação de parâmetros em tempo real.
- Restrições: orçamento de CPU, latência admissível, licença do projeto (GPLv3 para BAQUE; ver `21`).

Se faltar algo acima, pergunte antes de escrever código. Nunca invente a equação: cite a fonte (arquivo da base + seção) ou peça.

## Procedimento
1. **Derivar.** Escreva as equações em notação discreta com todas as dependências de `fs` explícitas. Marque o que é coeficiente (recalculado em `prepare()` ou por sub-bloco) e o que é estado (por amostra). Se houver não linearidade, consulte `13` §8 e decida antialiasing antes de codar.
2. **Escolher estrutura.** Filtros modulados → TPT/SVF (`10` §4–5), nunca direct form; osciladores → PolyBLEP/mip-map (`13` §3, `12` §3); delays → buffer potência de 2 com interpolação Lagrange/Hermite (`10` §7).
3. **Projetar a API** do objeto DSP puro (sem JUCE):
   ```cpp
   struct Module {
     void prepare(double fs, int maxBlock, int channels); // aloca tudo aqui
     void reset();                                        // zera estado, sem alocar
     void setParam(ParamId id, float v);                  // só escreve atômico/alvo de smoothing
     void process(float* const* io, int n) noexcept;      // in-place, n pode ser 0..maxBlock
   };
   ```
4. **Implementar** obedecendo `20` seções A–D: sem alocação, lock, I/O, exceção; smoothing por sub-bloco (`16` §3); FTZ via `juce::ScopedNoDenormals` no adaptador; `double` para estado de IIR de alto Q.
5. **Adaptador** JUCE (`AudioProcessor`) ou CLAP: só traduz parâmetros/eventos e chama `process`. Reportar latência em `prepareToPlay`.
6. **Testes** (gerar junto com o código, conforme `17` §2–3):
   - Golden file contra implementação de referência (Python/NumPy ou MATLAB do paper) com tolerância declarada.
   - Propriedades: sem NaN/Inf; silêncio → silêncio; independência de tamanho de bloco (1, 7, 64, 512, 4096); in-place = out-of-place; `n = 0` não quebra.
   - Contador de alocações = 0 em `process`.
   - Se houver não linearidade: medição de SAR com a `aliasing-auditor`.
7. **Entregar**: código, testes, nota de custo (ops/amostra estimadas e medidas), e tabela "equação → linha de código" para auditoria.

## Regras
- Cada escolha não óbvia leva comentário com a fonte (`// Zavalishin 2.1.0 §3.10, p. 76`).
- Nunca `std::vector::push_back`, `new`, `std::function` com captura, `std::string`, `DBG` no caminho quente.
- Parâmetros chegam por `std::atomic<float>` ou `AudioProcessorValueTreeState`; o DSP não lê a UI.
- Se a fonte for paga e não tiver sido lida, diga isso e marque a implementação como "a validar contra a fonte".

## Saída
Arquivos: `Module.h/.cpp`, `ModuleProcessor.h/.cpp` (adaptador), `test_Module.cpp` (Catch2), `README-Module.md` com equações, fontes, custo e tolerâncias.
