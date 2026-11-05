---
phase: 00-fundacao
plan: 01
subsystem: infra
tags: [cmake, cpm, juce-9.0.5, catch2, triple-buffer, spsc-fifo, splitmix64, tsan, golden-files]

requires: []
provides:
  - "Build CMake/CPM com JUCE 9.0.5 e Catch2 v3.16.1; alvos ciphra_core (sem JUCE), ciphra_tests, CIPHRA (VST3 + Standalone)"
  - "Primitivas RT de src/core/comum/: TriploBuffer, FifoSpsc (DescartarMaisNovo, Coalescer), Prng"
  - "Infraestrutura de teste: rt_alloc_guard.h, propriedades.h (base 17 §3), opção CIPHRA_TSAN"
  - "tests/golden/ (20 arquivos) + MANIFEST, regeneráveis por reference/gen_golden.py [--check]"
affects: [00-02, 01-queda, 02-tinta, 03-golpe, 04-acoplamentos, 06-qualidade]

tech-stack:
  added: ["JUCE 9.0.5 (d60b7a7)", "Catch2 v3.16.1", "CPM.cmake v0.43.2"]
  patterns:
    - "Triplo buffer com estado num único atomic<uint32_t> (índice + bit novo)"
    - "FIFO SPSC com política de transbordo como parâmetro de template"
    - "Adaptador de teste genérico para módulos prepare/reset/process"

key-files:
  created: [CMakeLists.txt, src/core/comum/TriploBuffer.h, src/core/comum/FifoSpsc.h, src/core/comum/Prng.h, src/plugin/CIPHRAProcessor.cpp, tests/rt_alloc_guard.h, tests/propriedades.h, tests/test_comum.cpp, reference/gen_golden.py, tests/golden/MANIFEST.json]
  modified: [docs/FONTES.md, .gitignore]

key-decisions:
  - "Nome do produto numa variável CMake (CIPHRA_PRODUCT_NAME) até o ADR-002"
  - "Guarda de alocação desligado em builds com sanitizer; a contagem vale no build normal"
  - "Golden da TINTA = primeiros 4 s de um render de 64 colunas a 2 col/s (32 s)"

patterns-established:
  - "-Wall -Wextra -Wpedantic só no nosso código (alvo ciphra_warnings); JUCE com as flags recomendadas dele"
  - "Toda versão pinada vai para FONTES.md com 'verificado em'"
  - "Testes de alocação usam ::operator new direto quando a elisão de new-expression for possível"

duration: ~1h10min
started: 2026-11-05T00:55:00-03:00
completed: 2026-11-05T02:05:00-03:00
description: "Esqueleto CMake/JUCE 9.0.5/Catch2 com primitivas RT (triplo buffer, FIFO SPSC, SplitMix64) testadas sem alocação e sem data race, e golden files determinísticos da referência Python"
type: Summary
about: "CIPHRA"
---

# Fase 00, plano 01: Esqueleto, primitivas RT e golden files — Summary

**O repositório CIPHRA compila em Linux com JUCE 9.0.5. Triplo buffer, FIFO SPSC e PRNG passam 10⁶ operações com 0 alocações no lado RT e 0 avisos do TSan. Os 20 golden files da referência Python são reprodutíveis bit a bit na mesma plataforma.**

## Performance

| Métrica | Valor |
|---|---|
| Duração | ~1h10 (o build limpo sozinho leva 7 min 42 s) |
| Tarefas | 3 de 3 concluídas: 1 DONE, 2 DONE_WITH_CONCERNS |
| Arquivos | 14 de código (1 212 linhas) + 20 golden + 1 MANIFEST |

## Resultado dos critérios de aceite

| Critério | Status | Evidência `[medido]` 2026-11-05 |
|---|---|---|
| AC-1: Build reprodutível em Linux | **Pass** | Build limpo com exit 0. 0 warnings no nosso código; 1 em dependência (JUCE `juce_LookAndFeel_V2.cpp:413`). `nm -C libciphra_core.a \| grep -c juce::` = 0. Artefatos VST3 e Standalone gerados. |
| AC-2: Primitivas RT-safe | **Pass** (ver C2) | `ctest`: 9/9. Nos estresses com 10⁶ operações, `alocRt == 0`. Build TSan com clang 18: 8 passaram, 1 foi pulado e houve 0 relatórios do ThreadSanitizer (172 símbolos `__tsan_` no binário). |
| AC-3: Golden files determinísticos | **Pass** (ver C3) | Duas execuções deram `sha256sum` idêntico nos 20 arquivos; `json.tool` passa em todos. `--check` sai com 0, e com 1 depois de um byte ser alterado. |

A macOS do AC-1 do plano original foi para o 00-02 (CI), como replanejado.

## Realizações

- A fronteira "núcleo sem JUCE" é verificável: `ciphra_core` é uma biblioteca estática e o `nm` confirma que não há nenhum símbolo `juce::`.
- O lado RT da SPEC §5 está implementado e medido:
  - triplo buffer "o mais novo vence";
  - FIFO com descarte;
  - FIFO com coalescência que nunca perde o último pedido;
  - nenhum lock nem laço de espera.
- `propriedades.h` aplica as propriedades 1–7 da base 17 §3 a qualquer módulo por meio de um adaptador. As fases 01–04 só precisam escrever o adaptador.
- Os golden files trazem origem, parâmetros e tolerância por arquivo. O `--check` está pronto para o CI.

## Commits por tarefa

| Tarefa | Commit | Tipo | Descrição |
|---|---|---|---|
| (base) | `05e31ca` | docs | Importa planejamento, base, UI e referências (o repositório nasceu neste plano) |
| 1: Esqueleto CMake | `b8b643e` | feat | CMake/CPM/JUCE/Catch2, alvos, LICENSE placeholder, FONTES F12–F15 |
| 2: Primitivas e testes | `95b50db` | feat | TriploBuffer, FifoSpsc, Prng, guarda de alocação, propriedades, estresses |
| 3: Golden files | `2dc512e` | feat | `gen_golden.py`, 20 arquivos + MANIFEST |
| metadados | `8891630` | docs | APPLY-LOG, revisão RT, STATE |

## Arquivos criados/modificados

| Arquivo | Mudança | Propósito |
|---|---|---|
| `CMakeLists.txt`, `cmake/CPM.cmake` | Criado | Build raiz, versões pinadas, `CIPHRA_TSAN`, alvo `ciphra_warnings` |
| `src/core/CMakeLists.txt`, `ciphra_core.cpp` | Criado | Biblioteca do núcleo sem JUCE |
| `src/core/comum/TriploBuffer.h` (79 linhas) | Criado | Molde/ImageTable/Amostra → audio (SPEC §5) |
| `src/core/comum/FifoSpsc.h` (126 linhas) | Criado | Golpes/blocos → UI; pedidos → FUNDIÇÃO |
| `src/core/comum/Prng.h` (40 linhas) | Criado | SplitMix64 com semente explícita |
| `src/plugin/*` | Criado | `CIPHRAProcessor` em silêncio, com `ScopedNoDenormals` |
| `tests/rt_alloc_guard.h`, `propriedades.h`, `test_comum.cpp`, `CMakeLists.txt` | Criado | Infraestrutura de teste e os 9 casos |
| `reference/gen_golden.py`, `tests/golden/*` | Criado | Oráculo → golden files |
| `docs/FONTES.md` | Modificado | F12 (JUCE 9.0.5), F13 (Catch2), F14 (CPM), F15 (SplitMix64) |
| `.gitignore`, `LICENSE` | Criado | `LICENSE` é placeholder até o ADR-001 |

## Decisões tomadas

| Decisão | Justificativa | Impacto |
|---|---|---|
| `CIPHRA_PRODUCT_NAME` como variável de cache | O ADR-002 (nome) está aberto | Renomear vira uma linha (00-02) |
| `PLUGIN_MANUFACTURER_CODE Lavd`, `PLUGIN_CODE Cphr` | Exigidos pelo `juce_add_plugin` | `[pendente]` até o ADR-002; trocar antes de qualquer release, porque hosts guardam esses códigos |
| FifoSpsc `Coalescer` com "pendente" local do produtor | Garante que o último pedido chega sem bloquear e sem alocar | Uso na FUNDIÇÃO (fase 04): chamar `bombear()` uma vez por bloco |
| Golden TINTA recortado em 4 s de um render de 32 s | 64 col a 2 col/s = 32 s; o teto de c é δ/2 ≈ 5,86 col/s | O teste C++ da fase 02 compara os primeiros 192 000 amostras |

## Desvios do plano

### Resumo

| Tipo | Quantidade | Impacto |
|---|---|---|
| Correções automáticas | 5 | Essenciais, sem aumento de escopo |
| Adições de escopo | 1 | Commit base com os documentos existentes |
| Adiados | 4 | Registrados em STATE.md |

**Impacto total:** correções de infraestrutura de teste e de build; nenhuma mudança no comportamento planejado.

### Correções automáticas

1. **Link TSan:** o runtime do TSan define `operator new/delete`, e o link falhou com símbolos duplicados. Correção: macro `CIPHRA_SANITIZER_SUBSTITUI_NEW` desliga as substituições, e o autoteste é pulado com `SKIP`. Verificado: TSan com 0 relatórios. Commit `95b50db`.
2. **Elisão de alocação:** o gcc elidiu `make_unique` no autoteste do guarda, que falhou com `0 == 1`. Correção: `::operator new` direto. Verificado: 9/9. Commit `95b50db`.
3. **Falso positivo do GCC:** `-Wmismatched-new-delete` nas substituições. Correção: `#pragma` restrito à implementação. Verificado: 0 warnings no nosso código. Commit `95b50db`.
4. **`.gitignore`:** `out/` ignorava `reference/out/`, que é protegido. Correção: `/out/`. Commit `05e31ca`.
5. **RT-01 (revisão RT):** `tamanhoAproximado()` podia dar underflow. Correção: ler a cauda antes da cabeça. Verificado: ctest e TSan rodados de novo, verdes. Commit `95b50db`.

### Itens adiados

- C3, `--check` estrito entre plataformas → 00-02 (CI macOS).
- C4, moldes Caos não monotônicos em `e_base` → antes de AC-Q5/Q6 (fase 01).
- C5, tolerância −80 dB da TINTA `[pendente]` → fase 02.
- RT-02 e RT-03, contratos de `TriploBuffer::prepare`/`escrita` → fase 01 (Molde com `std::array<Golpe, K_MAX>`).

## Problemas encontrados

| Problema | Resolução |
|---|---|
| Um redirecionamento de shell gravou um `.sha` fora do repositório (`/mnt/e/work/fabrica/ciphra-g1.sha`) | Arquivo movido para o scratchpad; nada no repositório foi afetado |
| A pasta de build em NTFS (WSL `/mnt/e`) é lenta: build limpo de 7 min 42 s | Aceito. `CPM_SOURCE_CACHE=~/.cache/CPM` reduz o configure local; documentar no TESTING.md (fase 06) |

## Auditoria de skills

| Esperada (SPECIAL-FLOWS) | Invocada | Observação |
|---|---|---|
| /plugin-test-harness | ✓ | SKILL.md lido e seguido (passos 1–3); carregado pela leitura do arquivo, não pela ferramenta Skill |
| /rt-safety-reviewer | ✓ | Invocada; relatório em `00-01-RT-REVIEW.md` |

## Revisão de real-time safety

Relatório completo em `00-01-RT-REVIEW.md`. Veredito: **aprovado com S3**. S1 0 · S2 0 · S3 3 (RT-01 corrigido; RT-02 e RT-03 são contrato). Nenhuma caixa-preta: `ScopedNoDenormals`, `AudioBuffer::clear` e `MidiBuffer::clear` foram lidos no fonte da 9.0.5.

## Preocupações herdadas do APPLY (DONE_WITH_CONCERNS)

- **C1:** a contagem de alocações não roda nos builds com sanitizer. Para ASan/RADSan (fase 06), usar hooks de malloc do sanitizer.
- **C2, possível classe spec:**
  - O AC-2 diz "sem perda", mas o triplo buffer é "o mais novo vence" por projeto (SPEC §5).
  - O que foi testado: nenhuma leitura rasgada, nenhuma duplicação, e a última publicação sempre chega.
  - Se Carlos ler "sem perda" como "toda publicação entregue", o AC precisa de ADR.

## Prontidão para o próximo plano

**Pronto:**
- Build e testes locais para o CI do 00-02.
- O fonte do JUCE 9.0.5 já está no cache do CPM, para os spikes S2–S4.
- `gen_golden.py --check` para a etapa de CI.

**Preocupações:**
- C3 decide como o CI macOS roda o `--check`.
- Os códigos de fabricante e de plugin dependem do ADR-002.

**Bloqueios:**
- O 00-02 começa com o checkpoint humano: Carlos cria o remoto no GitHub.

---
*Fase: 00-fundacao, plano: 01 · concluído em 2026-11-05*
