---
phase: 04-acoplamentos
plan: 04
subsystem: dsp-core
tags: [queda, caos, mesa, molde, eventos, ac-q5, ac-q6]

requires:
  - phase: 01-queda
    provides: "Molde, Golpe, Agendador, agendarMolde"
provides:
  - "queda::PerfilMesa: piso e restituição da imagem (MESA), igual a queda_ref.piso_de_imagem"
  - "queda::moldeCaos: caixa 2D guiada por eventos com busca de custo fixo, igual a queda_ref.molde_caos (AC-Q5)"
  - "queda::x0DeSemente (comum::Prng) e golden queda_caos_x0.json para os testes"
  - "AC-Q6 verde; não monotonia em e_base explicada (SPEC §3.2)"
affects: [04-acoplamentos (04-05 FUNDIÇÃO chama moldeCaos e reamostra a imagem), 05-plugin (queda.modo Caos)]

tech-stack:
  added: []
  patterns:
    - "Sementes do numpy substituídas por valores injetados do golden nos testes de fidelidade (fases no 02-01, x0 aqui)"

key-files:
  created: [src/core/queda/Caos.h, src/core/queda/Caos.cpp, tests/test_queda_caos.cpp, tests/golden/queda_caos_x0.json]
  modified: [reference/gen_golden.py, reference/README.md, tests/golden/MANIFEST.json, src/core/queda/README-Queda.md, docs/SPEC.md, src/core/CMakeLists.txt, tests/CMakeLists.txt]

key-decisions:
  - "AC-Q6 ≥ 5 golpes vale nas sementes do golden; sem ADR de parada (Carlos, UNIFY do 04-04)"

patterns-established: []

duration: "~1h30"
started: 2026-11-06
completed: 2026-11-06
description: "Superfície Caos com MESA em C++ igual a queda_ref (9 golden: |Δt| ≤ 7,5e-13), física sem saída para dentro do piso em 1200 moldes, Agendador independente de bloco com molde Caos, pior caso de 149 µs; evidência só local (CI parado)"
type: Summary
about: "CIPHRA"
---

# Fase 04 Plano 04: superfície Caos e MESA — Summary

**A imagem agora decide o ritmo. A superfície Caos com MESA está em C++ e bate com a referência em todos os 9 golden (|Δt| ≤ 7,5e-13, contra o limite de 1e-6). A física nunca empurra a bola para dentro do piso, e o molde Caos passa pelo Agendador sem alocação e igual em qualquer bloco. Evidência só local: Linux 110/110, TSan local 110/110.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~1h30 |
| Tarefas | 2/2 |
| Testes | 110/110 local; 110/110 TSan local, 0 avisos; CI não rodou |
| Golden | `gen_golden.py --check`: 38 arquivos, 0 divergências |
| Núcleo sem JUCE | 0 símbolos `juce::` |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1 (= AC-Q5) | **Pass** | 9 golden com a mesma contagem. \|Δt\| ≤ 7,5e-13, \|Δv\| ≤ 2,9e-8, \|Δx\| ≤ 2,7e-8, zona igual. PerfilMesa ≤ 2,8e-17 |
| AC-2 (= AC-Q6) | **Pass** | v_saída·n ≥ 0 em todos os golpes de 1200+ moldes. t_norm crescente, de 0 a 1. Sementes 1–3 com 7 a 28 golpes. Mínimo em 200 sementes: 10 com β = 0,2; 4 com β = 0,5 (1 em 200, registrado) |
| AC-3: integração e custo | **Pass** | Agendador com molde Caos: blocos {1, 7, 64, 512, variável} idênticos, 0 alocações, ordenado e com Δt_min. Recusas OK. Pior caso: 256 golpes em ≤ 149 µs |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `23e32f5` | 04-04: planeja Caos com MESA em C++ (AC-Q5, AC-Q6) |
| Tarefas 1–2 | `9cb563f` | 04-04: implementa superfície Caos com MESA igual a queda_ref (AC-Q5, AC-Q6) |
| APPLY-LOG | `01a3009` | 04-04: registra APPLY-LOG e atualiza STATE |

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/queda/Caos.{h,cpp}` | Criado | PerfilMesa, ParamsCaos, moldeCaos, DiagCaos, x0DeSemente |
| `tests/test_queda_caos.cpp` | Criado | AC-1, AC-2, AC-3 |
| `tests/golden/queda_caos_x0.json` | Criado | x0 do PCG64 e perfil da MESA em 101 pontos |
| `reference/gen_golden.py`, `reference/README.md`, `tests/golden/MANIFEST.json` | Modificado | Golden novo; `nota_04_04` |
| `src/core/queda/README-Queda.md` | Modificado | Seção Caos/MESA: equações C1–C7, linhas e números |
| `docs/SPEC.md` | Modificado | §3.2: nota sobre a não monotonia por semente |

## Desvios

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | x0 injetado do golden nos testes; `comum::Prng` em produção | plano (previsto) | O PCG64 do numpy não é replicado |
| D2 | O perfil da MESA também vai no golden de x0 | code | Teste do PerfilMesa sem Python |
| D3 | `queda_caos_seed*` restaurados de HEAD | code | Como antes |
| D4 | Sem reamostragem da imagem (R × C direto) | plano (previsto) | A reamostragem é da FUNDIÇÃO |
| D5 | Uma semente para por "rolando" | registro | Regra da referência |

## Decisão no UNIFY (Carlos, 2026-11-06)

O "≥ 5 golpes" do AC-Q6 vale nas sementes do golden, como a referência [7–58]. Golpes curtos em sementes quaisquer são físicos e raros: 1 em 200 com β = 0,5 e nenhum com o β = 0,2 padrão. Sem ADR e sem mudança na referência.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | PerfilMesa e moldeCaos; README com C1–C7 |
| `/rt-safety-reviewer` | n/a | moldeCaos roda na FUNDIÇÃO; o caminho do Agendador foi testado com a guarda de alocação |
| `/aliasing-auditor` | n/a | Sem áudio novo |

## Prontidão para o 04-05

**Pronto:** moldePlano, moldeCaos, PerfilMesa, ImageTable (`construir`, `rmsTinta`) e Amostra (`construirNiveis`) existem como funções puras. Falta só a thread que as orquestra.

**04-05:**
- FUNDIÇÃO: thread de trabalho, debounce de 50 ms, publicação por triplo buffer, reamostragem da imagem.
- Revisão RT da fase 04.
- Preparo do AC-E1: protocolo ABX com fonte, renders de escuta e as pendências de escuta (E_lento, partida fria, perda de agudos).

**Bloqueio:** CI do GitHub Actions parado.

---
*Fase: 04-acoplamentos, Plano: 04*
*Concluído: 2026-11-06*
