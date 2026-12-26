---
phase: 06-qualidade
plan: 02
subsystem: testing
tags: [benchmark, ac-p1, steady-clock, p99.9, custo-intrinseco, ftz, wsl2]
requires:
  - phase: 06-qualidade
    provides: 06-01 (validadores, contratos de process, TESTING.md v1)
provides:
  - CIPHRA_bench (pior caso por bloco do CIPHRAProcessor real; matriz 64/256/1024 × 44,1/48/96 kHz; troca; FTZ no núcleo; custo intrínseco)
  - Fumaça do bench no ctest (rótulo bench, sem limiar de tempo)
  - Veredito da AC-P1 [medido]: aprovada pelo custo intrínseco (ADR-033)
  - Núcleo de referência declarado em TESTING.md (v1.1)
affects: [06-03 (kit do beta), 06-05 (conferência do bruto em Linux nativo, benchmark macOS/Windows, gate M3)]
tech-stack:
  added: []
  patterns:
    - "Custo intrínseco: mesma sequência determinística K vezes, mínimo por bloco, p99,9 dos mínimos"
    - "Telemetria do processor por getters const lidos entre blocos, na thread do processBlock"
key-files:
  created: [benchmarks/CMakeLists.txt, benchmarks/bench.cpp, benchmarks/README.md, .paul/phases/06-qualidade/06-02-BENCH.md, .paul/phases/06-qualidade/06-02-bench-r1.json, .paul/phases/06-qualidade/06-02-bench-r2.json, .paul/phases/06-qualidade/06-02-APPLY-LOG.md]
  modified: [CMakeLists.txt, src/plugin/CIPHRAProcessor.h, TESTING.md, docs/SPEC.md, docs/FONTES.md, docs/DECISIONS.md, docs/ACCEPTANCE.md]
key-decisions:
  - "ADR-033 aceita (Carlos, checkpoint, opção (c)): AC-P1 julgada pelo custo intrínseco; bruto informativo, conferido em Linux nativo no 06-05"
  - "Núcleo de referência: Ryzen 9 9900X3D, WSL2, gcc 13.3.0, RelWithDebInfo, núcleo lógico 4"
patterns-established:
  - "Métrica de desempenho instável → separar custo do código do ruído do ambiente antes de julgar"
duration: "~1h"
started: 2026-12-26
completed: 2026-12-26
description: "CIPHRA_bench mede o pior caso por bloco do plugin inteiro; AC-P1 aprovada pelo custo intrínseco (42,2–42,7 µs, 6,4 % do prazo) por ADR-033, com o p99,9 bruto instável no WSL2 deixado como informativo e conferência em Linux nativo no 06-05"
type: Summary
about: "CIPHRA"
---

# Fase 06 Plano 02: benchmark de pior caso (AC-P1)

**O CIPHRA custa ~40–43 µs por bloco de 64 a 96 kHz na configuração máxima, 6,4 % do prazo. A AC-P1 passa pelo custo
intrínseco (ADR-033). O p99,9 do tempo de parede no WSL2 oscila entre 143,6 e 179,9 µs e mede o ambiente.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~1h (inclui 4 rodadas completas de ~5 min) |
| Início / fim | 2026-12-26 / 2026-12-26 |
| Tarefas | 3/3 auto (1 DONE_WITH_CONCERNS) + checkpoint decidido |
| Arquivos | 7 criados, 7 modificados |

## Critérios de aceitação

| Critério | Status | Notas |
|---|---|---|
| AC-1: benchmark reprodutível | **Pass com ressalva** [medido] | Matriz, quantis, prazo, máquina e configuração no JSON; 100 000 blocos por caso. "Mesmo veredito em duas rodadas" falhou pelo bruto (179,9 / 143,6 µs) e passa pelo intrínseco (42,7 / 42,2 µs), que é o critério depois da ADR-033. |
| AC-2: configuração máxima comprovada | **Pass** [medido] | 4 rolos e ≥ 32 vozes em 60,0 % dos blocos (≥ 50 %); média de 3,60 rolos e 32,9 vozes; R = 128, Substituição, portador Ambos com sidechain de ruído. Guarda 0, MIDI descartado 0. |
| AC-3: AC-P1 julgado | **Pass** [medido] | Falha do bruto classificada como spec antes de qualquer mudança; plano parou no checkpoint. Decisão (c), ADR-033: intrínseco 42,2–42,7 µs ≤ 166,7 µs → aprovada. |
| AC-4: troca e FTZ (informativos) | **Pass** [medido] | Troca Entalhe ↔ Substituição: p50 +5 µs. FTZ só medível no núcleo (o adaptador sempre usa `ScopedNoDenormals`): p50 de 28 µs com e sem FTZ, sem penalidade de denormal. Fora do veredito. |
| AC-5: documentação | **Pass** | TESTING v1.1 (T6, núcleo de referência, duas medidas), SPEC §4.6 [medido], FONTES (steady_clock, afinidade, MXCSR), README do bench. |

## O que foi construído

- `benchmarks/bench.cpp`: laço próprio com `steady_clock` em volta de cada `processBlock`, aquecimento de 2 s,
  quantis por `nth_element`, afinidade opcional (`--nucleo`), `--rapido`, `--blocos`, `--repeticoes`, JSON.
- Configuração máxima por APVTS: R = 128 (imagem padrão reamostrada pela FUNDIÇÃO), Substituição, portador Ambos,
  Δt_min = 1 ms, notas 60–63 a cada L/4 para manter 4 rolos.
- Custo intrínseco do caso AC-P1 (K = 5) e casos de núcleo com e sem FTZ (máscara 0x8040 do MXCSR).
- `CIPHRAProcessor.h`: dois getters `const` de telemetria (`rolosAtivosEntreBlocos`, `vozesAtivasEntreBlocos`),
  fora do caminho de `process()`.
- `ciphra.bench.fumaca` no ctest: roda `--rapido` e valida o JSON; sem limiar de tempo.

## Desvios

| # | Desvio | Efeito |
|---|---|---|
| D1 | Afinidade no núcleo lógico 4 nas rodadas de referência | Menos migração; faz parte do núcleo de referência |
| D2 | Custo intrínseco acrescentado depois da primeira dupla de rodadas | Virou o critério da AC-P1 (ADR-033) |
| D3 | JSONs copiados para a pasta da fase (`out/` fora do git) | Evidência versionada |
| D4 | R = 128 pela FUNDIÇÃO; caso de núcleo duplica fileiras do rosto64 | Custo igual ao de uma imagem nativa de 128 fileiras (mesmo número de linhas) |

## Decisões

- **ADR-033** (aceita, checkpoint): AC-P1 pelo custo intrínseco; bruto informativo; conferência em Linux sem
  hipervisor no 06-05, e se lá o bruto reprovar o caso volta ao Carlos antes do gate. `ACCEPTANCE.md` AC-P1 emendada.
- Núcleo de referência: esta máquina. Assumido a partir da proposta do checkpoint (o Carlos escolheu (c) sem indicar
  outra máquina).

## Verificação

- `ctest`: 209/209 [medido].
- `gen_golden.py --check`: 45 arquivos, 0 divergência [medido].
- Build sem avisos.
- Revisão RT curta (rt-safety-reviewer, só o diff de `src/`): os getters não são chamados pelo `processBlock`; 0
  achados. A revisão RT da fase fica para o fechamento da fase 06.

## Adiado

| Item | Para |
|---|---|
| Bruto em Linux nativo (conferência da ADR-033) | 06-05 |
| Benchmark em macOS e Windows | 06-05 |
| Limiar de tempo em teste automático | não planejado (máquinas de CI variam) |

## Próximo

06-03: AC-T6 e kit do beta (USAGE, pendências de preset C1/C2/C4).
