---
phase: 04-acoplamentos
plan: 05
subsystem: fundicao
tags: [fundicao, thread, triplo-buffer, fifo-spsc, coalescer, debounce, reamostragem, rt-safety, gate-m2]

requires:
  - phase: 04-acoplamentos
    provides: "moldeCaos/PerfilMesa (04-04), ImageTable com rmsTinta (04-03), Escrita (04-03)"
  - phase: 03-golpe
    provides: "construirNiveis, Amostra"
provides:
  - "fundicao::Fundicao: thread de trabalho sem JUCE; pedidos do audio por FIFO SPSC com coalescer + bombear(); cargas da UI por área de preparo; debounce de 50 ms com espera máxima de 200 ms; publicação por triplo buffer"
  - "fundicao::reamostrarImagem: média de área separável"
  - "04-05-RT-REPORT.md: revisão RT da fase 04 aprovada com S3; checklist do gate M2"
affects: [04-acoplamentos (04-06 AC-E1 usa os núcleos), 05-plugin (adaptador liga FUNDIÇÃO: RT-17, carregar* no setStateInformation)]

tech-stack:
  added: ["Threads::Threads (std::thread) na biblioteca ciphra_fundicao"]
  patterns:
    - "Pedidos de estado por FIFO com coalescer e bombear() por bloco (o último pedido nunca se perde)"
    - "Debounce com espera máxima (sem starvation sob automação)"
    - "Polling sem condition variable notificada do audio thread"

key-files:
  created: [src/fundicao/Fundicao.h, src/fundicao/Fundicao.cpp, src/fundicao/ReamostraImagem.h, src/fundicao/ReamostraImagem.cpp, src/fundicao/README-Fundicao.md, src/fundicao/CMakeLists.txt, tests/test_fundicao.cpp, .paul/phases/04-acoplamentos/04-05-RT-REPORT.md]
  modified: [CMakeLists.txt, tests/CMakeLists.txt, docs/SPEC.md]

key-decisions:
  - "FIFO com política Coalescer (SPEC §5), e não 'descarta o mais novo' (D1)"
  - "Espera máxima de 200 ms [recomendação] além do debounce de 50 ms (D2)"

patterns-established:
  - "Stress de concorrência de 2 s sob TSan para cada componente multithread"

duration: "~2h"
started: 2026-11-07
completed: 2026-11-07
description: "FUNDIÇÃO sem JUCE publica Molde (Plana/Caos+MESA), ImageTable (com reamostragem) e Amostra iguais às funções do núcleo, coalescendo 1000 pedidos em 1 construção (56,6 ms), sem alocação nem espera no audio e sem data race (TSan, stress de 2 s); revisão RT da fase 04 aprovada com S3; evidência só local"
type: Summary
about: "CIPHRA"
---

# Fase 04 Plano 05: FUNDIÇÃO e revisão RT da fase 04 — Summary

**A FUNDIÇÃO fecha o ciclo pedido → construção → publicação. O audio thread pede sem esperar, e uma thread de trabalho sem JUCE constrói molde, tabela da imagem e amostra exatamente como as funções do núcleo e publica por triplo buffer. A revisão RT da fase 04 aprovou com S3, sem S1 nem S2. Evidência só local: Linux 115/115, TSan local 115/115.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h |
| Tarefas | 2/2 (1 com preocupação resolvida no APPLY) |
| Testes | 115/115 local; 115/115 TSan local, 0 avisos; CI não rodou |
| Núcleo e FUNDIÇÃO sem JUCE | 0 símbolos `juce::` |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: construção e publicação | **Pass** | Molde Plana e Caos, ImageTable 64 × 64 e 2000 × 300 e Amostra iguais campo a campo às funções do núcleo. Reamostragem: identidade exata, média preservada (1,5e-10). Recusas contadas e sem publicação |
| AC-2: coalescer, debounce, audio sem espera | **Pass** (com D1, D3) | 1000 pedidos em 20 ms viram 1 construção, publicada em 56,6 ms. Lado audio: 0 alocações, ≤ 0,25 µs. `parar()` em < 200 ms |
| AC-3: concorrência e determinismo | **Pass** | Stress de 2 s: 9/9/27 publicações lidas, 0 incoerentes, TSan com 0 avisos. Duas execuções iguais |
| AC-4: revisão RT da fase 04 | **Pass** | `04-05-RT-REPORT.md`: 0 S1, 0 S2, 11 S3 abertos. RT-09 fechado, RT-17 novo |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `e29fcad` | 04-05: planeja FUNDIÇÃO e revisão RT da fase 04; AC-E1 passa ao 04-06 |
| Tarefa 1 | `5c71930` | 04-05: implementa FUNDIÇÃO com pedidos coalescidos, debounce e publicação por triplo buffer |
| Tarefa 2 + APPLY-LOG | `de10110` | 04-05: registra revisão RT da fase 04, APPLY-LOG e STATE |

## Desvios

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | FIFO com coalescer e `bombear()`, e não "descarta o mais novo" | spec (plano) | O último pedido de uma rajada nunca se perde; SPEC §5 já pedia isso |
| D2 | Espera máxima de 200 ms | code (desenho) | Sem ela, nada era construído sob automação contínua (achado no stress) |
| D3 | Folga de 20 ms no limite do debounce | spec (plano) | Agendador do SO no WSL |
| D4 | `bombear()` na API | code | Consequência de D1 |
| D5 | Stress exige ≥ 5 publicações de Molde e ImageTable | code (teste) | Regressão de D2 |

## Revisão RT da fase 04

Detalhe em `04-05-RT-REPORT.md`. Aprovada com S3.

| Grupo | S3 abertos |
|---|---|
| QUEDA | RT-02, 05, 06 |
| TINTA | RT-07, 08, 14, 15, 16 |
| GOLPE | RT-10, 13 |
| FUNDIÇÃO | RT-17 |

Fechado: RT-09. Quase todos os S3 são contratos de thread ou de fade que o adaptador da fase 05 resolve.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/rt-safety-reviewer` | ✓ | Revisão da fase (RT-REPORT) e do lado audio da FUNDIÇÃO |
| `/dsp-implementer` | ✓ (opcional) | ReamostraImagem |
| `/aliasing-auditor` | n/a | Sem DSP de áudio novo |

## Prontidão

**Fase 04:** todo o código está pronto. Falta o 04-06: preparo do AC-E1 (protocolo ABX com fonte, renders nivelados por loudness, script do teste binomial).

**Gate M2:**
- AC-T4 ✓.
- AC-E1 espera o 04-06 e a escuta humana (≥ 5 ouvintes × 16 tentativas).

**Bloqueio:** CI do GitHub Actions parado. Sem evidência de macOS para as fases 03 e 04.

---
*Fase: 04-acoplamentos, Plano: 05*
*Concluído: 2026-11-07*
