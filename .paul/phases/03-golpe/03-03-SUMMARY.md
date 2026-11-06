---
phase: 03-golpe
plan: 03
subsystem: dsp-core
tags: [golpe, pool-de-vozes, roubo, variacao, prng, adr-016, triplo-buffer, rt-safety, tsan]

requires:
  - phase: 03-golpe
    provides: "Voz com níveis por oitava (03-01, 03-02)"
  - phase: 01-queda
    provides: "Agendador e EventoGolpe (offset, v)"
provides:
  - "golpe::PoolVozes: 32 vozes + 8 slots de fade, roubo da mais antiga, disparo sample-accurate, descarte contado"
  - "golpe::Variacao: ParamsGolpe, variar (semente, índice), corteDoGolpe (ADR-016)"
  - "TriploBuffer::temNovo(): o leitor vê publicação nova sem soltar o slot"
  - "Troca de Amostra segura: fade de todas, golpes descartados, atualizar() com o pool vazio (≤ 1 ms + 1 bloco)"
  - "03-03-RT-REPORT.md: revisão RT da fase 03 (aprovado com S3)"
affects: [04-acoplamentos (portador real para AC-T4), 05-plugin (contratos RT-10, RT-13)]

tech-stack:
  added: []
  patterns:
    - "Variação por golpe = função pura de (semente, índice do golpe): determinística e independente de bloco"
    - "Leitor de triplo buffer que segura o slot enquanto há consumidores (temNovo + atualizar adiado)"

key-files:
  created: [src/core/golpe/PoolVozes.h, src/core/golpe/PoolVozes.cpp, src/core/golpe/Variacao.h, tests/test_golpe_pool.cpp, .paul/phases/03-golpe/03-03-RT-REPORT.md]
  modified: [src/core/comum/TriploBuffer.h, tests/test_comum.cpp, tests/test_golpe_rt.cpp, src/core/golpe/README-Golpe.md, src/core/CMakeLists.txt, tests/CMakeLists.txt, docs/DECISIONS.md, docs/SPEC.md]

key-decisions:
  - "ADR-016 (Carlos): corte por oitavas na curva da velocity, ganho linear em v·Peso, início = atraso causal U[0, var], troca de Amostra com fade de 1 ms"
  - "Emenda RT-12 (Carlos): golpes durante a troca são descartados e contados"
  - "8 slots extras só para o fade dos roubos"

patterns-established:
  - "Lacuna de SPEC resolvida por checkpoint com tabela de números → ADR + nota na SPEC"

duration: "~2h"
started: 2026-11-06
completed: 2026-11-06
description: "Pool de 32 vozes do GOLPE com roubo, variação determinística por golpe e mapeamento v·Peso (ADR-016), ligado ao Agendador real com saída idêntica em qualquer bloco; troca de Amostra sem data race (TSan local); revisão RT da fase 03 aprovada com S3"
type: Summary
about: "CIPHRA"
---

# Fase 03 Plano 03: pool de vozes do GOLPE — Summary

**O Agendador real agora dispara um pool de 32 vozes, com variação determinística por golpe e o mapeamento de corte e ganho da ADR-016. A saída é idêntica em qualquer tamanho de bloco e depois de `reset()`. A troca de Amostra não deixa voz lendo o slot devolvido ao escritor (TSan local limpo). A revisão RT da fase 03 fecha sem S1/S2.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h (checkpoint, 3 tarefas, emenda RT-12) |
| Tarefas | 3/3 (incluindo a Tarefa 0, `temNovo`) |
| Testes | Linux 80/80; TSan local 80/80 com 0 avisos; CI parado |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: pool e roubo | **Pass** | 33.º golpe: 1 roubo, 0 descartes, 33 vozes ativas, 32 depois do fade. Pool cheio: 10 roubos e 12 descartes contados |
| AC-2: determinismo e blocos | **Pass** | Agendador real + pool, 2 s, blocos {1, 7, 64, 512, 4096, variável}: max \|Δ\| = 0. `reset()` repete bit a bit. A variação é função de (semente, índice) |
| AC-3: mapeamento golpe → voz | **Pass** | Corte em [200, min(20 kHz, 0,45·fs)] e monotônico (3 fs × 3 lp_base × 3 lp_vel). Tabela 12 000 / 5 555 / 3 000 Hz conferida. Cents, atraso e ganho nas faixas |
| AC-4: troca de Amostra, RT, fase | **Pass** (sem CI) | Troca: soltar todas → descartar golpes → `atualizar()` com o pool vazio. Com golpes a cada 10 amostras, troca em 2 blocos. 0 alocações em 10 000 blocos. TSan local com escritor concorrente limpo. Revisão RT: aprovado com S3 |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| ADR-016 e revisão do plano | `91ac204` | 03-03: registra ADR-016 e revisa o plano |
| Tarefas 0–2 | `bc65fda` | 03-03: implementa pool de vozes, variação por golpe (ADR-016) e revisão RT da fase 03 |
| APPLY-LOG | `19c7b2a` | 03-03: registra APPLY-LOG |
| Emenda RT-12 | `fb41240` | 03-03: descarta golpes durante a troca de Amostra |

## Decisões

| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-016 (4 itens, todas as opções recomendadas) | A SPEC §3.6 não fixava corte, ganho, início nem a troca | SPEC §3.6 atualizada; `temNovo()` em comum/ |
| Emenda RT-12: descartar golpes durante a troca | Com golpes densos a troca podia não acontecer | Troca em ≤ 1 ms + 1 bloco |
| 8 slots de fade | A voz roubada precisa terminar o fade enquanto o golpe novo toca | Pior caso: 40 vozes por 1 ms |

## Desvios

| # | Desvio | Classe |
|---|---|---|
| D1 | 8 slots extras de fade (40 no total) | code |
| D2 | Corte limitado a 0,45·fs | spec (lacuna, registrada na ADR-016) |
| D3 | TSan e revisão RT só locais (CI parado) | ambiente |
| D4 | Emenda RT-12 feita no APPLY, depois da revisão | spec (ADR emendada com decisão do Carlos) |

## Revisão RT da fase 03 (anexo)

`03-03-RT-REPORT.md`: **aprovado com S3**, 0 S1, 0 S2.
- RT-11 e RT-12 fechados.
- RT-10 (FTZ) e RT-13 (contrato de thread do pool) ficam para a fase 05.
- QUEDA e TINTA não mudaram desde a fase 02.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | Carregada na sessão; aplicada ao pool e à variação |
| `/rt-safety-reviewer` | ✓ | Revisão de fechamento da fase |
| `/aliasing-auditor` | — | Não se aplica: sem leitura nova (o pool usa a Voz do 03-02) |

## Prontidão para a fase 04

**Pronto:** portador GOLPE completo e determinístico (Agendador → pool → saída mono), com a mesma semente.

**Preocupações:**
- CI parado desde `b4db33c`: macOS e TSan do CI sem evidência na fase 03 inteira (há TSan local).
- Perda de agudos em pitch-up (03-02), para escuta na fase 04.
- A troca de Amostra depende do tamanho de bloco no instante exato (ação rara).

**Bloqueios:** CI (conta do GitHub Actions).

---
*Fase: 03-golpe, Plano: 03*
*Concluído: 2026-11-06*
