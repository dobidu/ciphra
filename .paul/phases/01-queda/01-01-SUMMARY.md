---
phase: 01-queda
plan: 01
subsystem: dsp-core
tags: [queda, molde, forma-fechada, velocity, golden-files, catch2]

requires:
  - phase: 00-fundacao
    provides: "ciphra_core sem JUCE, rt_alloc_guard, golden queda_plano_* com MANIFEST, CI"
provides:
  - "queda::Golpe, queda::Molde (std::array<Golpe, 256> + n, trivialmente copiável)"
  - "queda::moldePlano(e, L, Δt_min, Molde&): forma fechada da SPEC §3.1, igual ao oráculo"
  - "queda::velocidadeMidi(v, Peso, γ, D): SPEC §3.5 item 8, igual a vel_midi"
  - "tests/golden_leitor.h e executável ciphra_tests_queda"
  - "ADR-015: AC-Q1 = k_max + 1 golpes"
affects: [01-02, 04-acoplamentos, 05-plugin]

tech-stack:
  added: []
  patterns:
    - "Um executável de teste por módulo do núcleo, cada um com sua TU do guarda de alocação"
    - "Detalhes que a SPEC não fixa seguem o oráculo Python e ficam citados no código"

key-files:
  created: [src/core/queda/Golpe.h, src/core/queda/Molde.h, src/core/queda/Plano.h, src/core/queda/Plano.cpp, src/core/queda/Velocity.h, tests/golden_leitor.h, tests/test_queda_plano.cpp, tests/test_queda_velocity.cpp]
  modified: [src/core/CMakeLists.txt, tests/CMakeLists.txt, docs/ACCEPTANCE.md (AC-Q1, ADR-015), docs/DECISIONS.md]

key-decisions:
  - "ADR-015: o AC-Q1 contava k_max (índice) como número de golpes; o certo é k_max + 1"
  - "velocity com arredondamento half-even (std::nearbyint) e clamp em [1, 127], como o oráculo e o AC-Q8"

patterns-established:
  - "Saída grande (Molde, 6 KB) por referência, não por valor"

duration: ~1h (inclui CI e rerun do job macOS)
started: 2026-11-05T12:20:00-03:00
completed: 2026-11-05T12:50:00-03:00
description: "Molde sem heap, molde Plano em forma fechada e velocity MIDI batendo com o oráculo nos 27 casos golden, e a contagem de golpes do AC-Q1 corrigida pela ADR-015"
type: Summary
about: "CIPHRA"
---

# Fase 01, plano 01: Molde, Plano e Velocity — Summary

**O QUEDA tem seu primeiro núcleo:** `Molde` sem heap, `moldePlano` em forma fechada e `velocidadeMidi`. Os 27 casos (9 moldes × 3 fs) batem com os golden ± 1 amostra, e a velocity é exatamente igual ao oráculo. O AC-Q1 contava um golpe a menos que a SPEC e foi corrigido pela ADR-015.

## Performance

| Métrica | Valor |
|---|---|
| Duração | ~1 h (inclui CI e o rerun do job macOS) |
| Tarefas | 3 de 3: 1 checkpoint de decisão e 2 auto, todas DONE |
| Testes | 15/15 local e no CI (Linux, macOS, TSan) |

## Resultado dos critérios de aceite

| Critério | Status | Evidência `[medido]` 2026-11-05 |
|---|---|---|
| AC-1 (= AC-Q1): forma fechada | **Pass** | 3504 asserções: 230 golpes × 3 fs × 5 verificações + 27 × 2 contagens. n_k ± 1 amostra; contagem igual ao golden e à ADR-015 |
| AC-2 (= AC-Q8): velocity | **Pass** | Monotônica e em [1, 127] em 81 combinações; igual a `vel_midi` em 230 golpes (v em double e em float) |
| AC-3: sem heap e sem JUCE | **Pass** | 0 alocações em 1000 chamadas de `moldePlano`; `static_assert` de cópia trivial; `nm … \| grep -c juce::` = 0 |

## Realizações

- **Contradição de spec encontrada e fechada antes de virar teste errado.** A SPEC define k_max como índice e o AC o lia como contagem. A ADR-015 foi aceita, e só a linha do AC-Q1 mudou.
- **Equivalência exata com o oráculo,** inclusive no arredondamento. O `round()` do Python 3 é "metade para par", então o C++ usa `std::nearbyint`. A velocity também bate quando v é guardado em float.
- **Custo medido:** `velocidadeMidi` = 7,2 ns/chamada. Calcular direto no audio thread é viável; a tabela fica desnecessária, salvo se o AC-P1 do 01-02 apontar outra coisa.

## Commits

| Tarefa | Commit | Descrição |
|---|---|---|
| Plano | `b3927fc` | Fase 01 em dois planos |
| 1: ADR-015 | `4daf41f` | DECISIONS 015; AC-Q1 corrigido |
| 2 e 3: código e testes | `f14d645` | Molde, Plano, Velocity, leitor de golden, testes |
| Metadados | `b0dd304` | APPLY-LOG e STATE |


## Arquivos

| Arquivo | Mudança | Propósito |
|---|---|---|
| `src/core/queda/Golpe.h`, `Molde.h` | Criado | Tipos sem heap (K_MAX = 256) |
| `src/core/queda/Plano.{h,cpp}` | Criado | Forma fechada, SPEC §3.1 |
| `src/core/queda/Velocity.h` | Criado | SPEC §3.5 item 8 |
| `tests/golden_leitor.h` | Criado | Lê `molde` e `vel_midi` dos JSON |
| `tests/test_queda_{plano,velocity}.cpp` | Criado | AC-1 a AC-3 |
| `src/core/CMakeLists.txt`, `tests/CMakeLists.txt` | Modificado | `Plano.cpp`; executável `ciphra_tests_queda` |
| `docs/ACCEPTANCE.md`, `docs/DECISIONS.md` | Modificado | Só a ADR-015 |

## Decisões tomadas

| Decisão | Justificativa | Impacto |
|---|---|---|
| ADR-015 (Carlos) | A SPEC, o oráculo e os golden concordam em ⌊x⌋ + 2 | O AC-Q1 passa a valer como está nos testes |
| Arredondamento half-even + clamp | Lacuna da SPEC §3.5; o oráculo e o AC-Q8 decidem | Candidato a nota na SPEC por ADR (opcional) |

## Desvios do plano

| Tipo | Quantidade | Impacto |
|---|---|---|
| Correção automática (code) | 2 | Executável de teste separado; assinatura por referência |
| Lacuna de spec tratada | 1 | Arredondamento/clamp de velocity, documentado no código |
| Adiado | 0 | — |

**Total:** sem aumento de escopo; tudo dentro dos arquivos previstos.

## Problemas encontrados

| Problema | Resolução |
|---|---|
| Job macOS cancelado sem rodar ("not acquired by Runner … after multiple attempts"; falta de capacidade de runners arm64) | Infraestrutura. `gh run rerun --failed` deu macOS 15/15 |

## Auditoria de skills

| Esperada | Invocada |
|---|---|
| /dsp-implementer | ✓ (ferramenta Skill, início do APPLY) |

Auditoria de skills: todas as skills obrigatórias invocadas ✓

## Prontidão para o próximo plano

**Pronto para o 01-02 (Agendador):**
- `Molde` trivialmente copiável, pronto para `TriploBuffer<Molde>`.
- `moldePlano` fora do audio thread.
- `velocidadeMidi` barata o bastante para rodar por golpe no `process`.

**Preocupações:**
- O orçamento de eventos por bloco (R3a) e o transporte adverso são o grosso do risco da fase.
- Comparar ordem e fusão com `queda_ref.agendar` exige valores embutidos com a origem citada. Não há golden de agendamento; considerar acrescentar um ao `gen_golden.py` num plano futuro (exige plano, porque `reference/` está protegido).

**Bloqueios:** nenhum.

---
*Fase: 01-queda, plano: 01 · concluído em 2026-11-05*
