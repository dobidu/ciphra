# STATE — CIPHRA

**Atualizado.** 2026-11-06 (APPLY do 02-02; antes: 02-01 fechado com UNIFY; antes: fase 01 concluída, UI/UX importada em `docs/ui/`); antes 2026-11-04 (planejamento no Projeto Claude "Fábrica de Plugins de Áudio").

## Posição no loop
- Milestone: **M1** · Fase: **02-tinta** (3 de 3 no M1) · Planos: 02-01 (Chave, ImageTable, Colunas, BancoOsc, Positivo; AC-T1, T3) → 02-02 (ρ em C++, AC-T2, fases de Schroeder, revisão RT da fase, gate M1)
- Fase 01 (queda) ✅ concluída em 2026-11-05: 01-01 e 01-02 com `PLAN ✓ → APPLY ✓ → UNIFY ✓`. SUMMARYs em `phases/01-queda/01-0{1,2}-SUMMARY.md`; revisão RT da fase em `phases/01-queda/01-02-RT-REPORT.md` (aprovado com S3).
- Loop 02-01: `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/02-tinta/02-01-SUMMARY.md`; AC-T1 e AC-T3 verdes, −130,1 dB)
- Loop 02-02: `PLAN ✓ (revisado 2026-11-06) → APPLY ✓ → UNIFY ○` (APPLY-LOG e RT-REPORT em `phases/02-tinta/`)
- Progresso: M1 [████████░░] 83% (fases 00 e 01 completas; fase 02 com 1/2 planos)
- Gate M1: AC-Q1–Q4, Q7, Q8 verdes em Linux/macOS (AC-Q7 contra host simulado); RT do QUEDA sem S1/S2. AC-T1, T2, T3 verdes (CI run 42167507080). Revisão RT da fase 02 aprovada com S3 (`02-02-RT-REPORT.md`, com o checklist do gate). Gate M1 aguarda aprovação do Carlos na transição da fase 02.
- Próxima ação única: `/paul:unify .paul/phases/02-tinta/02-02-PLAN.md`

## Git
- Último commit da fase: `c46b4c5` feat(01-queda) em `main` (fast-forward de `paul/01-02`). Branches `paul/01-01` e `paul/01-02` mantidos no remoto.
- Fase anterior: `de0ae24` feat(00-fundacao).

## Continuidade
- Retomar por: `phases/02-tinta/02-02-APPLY-LOG.md`.
- Branch atual: `paul/02-02` (merge em `main` só na transição da fase 02, como na fase 01).

## Métricas
| Plano | Duração | Tarefas |
|---|---|---|
| 00-01 | ~1h10 | 3/3 (2 com preocupações) |
| 00-02 | ~1h30 | 4/4 (1 com preocupações; 3 execuções de CI) |
| 01-01 | ~1h | 3/3 (1 checkpoint ADR-015) |
| 01-02 | ~45 min de APPLY + revisão do plano | 3/3 (RT-04 corrigido no APPLY; 2 execuções de CI) |
| 02-01 | ~2h (APPLY + CI) | 3/3 (2 desvios de limite do plano, D1/D2; 1 execução de CI) |

## Decisões acumuladas
Ver `docs/DECISIONS.md`. Aceitas: 001, 002, 003, 004, 005, 006, 008, 009, 010, 011, 012 (condicionada), 013, 014, 015.

| Decisão | Fase | Impacto |
|---|---|---|
| 2026-11-05: ADR-001 GPLv3 (LICENSE com o texto oficial) | 00-02 | Fontes e dependências precisam ser compatíveis com a GPLv3 |
| 2026-11-05: ADR-002 nome CIPHRA, códigos Lavd/Cphr | 00-02 | Busca formal de marca antes do release público |
| 2026-11-05: ADR-003 dois alvos (CIPHRA + CIPHRA-Q) | 00-02 | 2º `juce_add_plugin` com `IS_MIDI_EFFECT` na fase 01/05 |
| 2026-11-05: ADR-012 CLAP condicionado ao clap-validator na fase 06 | 00-02 | CLAP entra no build na fase 05 |
| 2026-11-05: ADR-015 AC-Q1 = k_max + 1 golpes | 01-01 | Testes de contagem usam ⌊x⌋ + 2 |
| 2026-11-05: AC-Q2 sem descarte e com BPM constante | 01-02 | Degrau de BPM e descarte testados no AC-Q7/R3a |
| 2026-11-05: fasor da TINTA em double, renormalizado por bloco (float −46,9 dB) | 02-01 | Custo 0,7 ns/linha/amostra |
| 2026-11-05: Nyquist da CHAVE = f_{R−1} + δ/2 < fs/2 | 02-01 | UI recusa CHAVE com código AcimaDeNyquist |
| 2026-11-06: ADR-014 mantida (fases pseudoaleatórias; Schroeder sem ganho de pico com imagem real) | 02-02 | ρ₂ com Schroeder (−0,05) a remedir com portador na fase 04 |
| 2026-11-05: R3a B = ⌊2048/18⌋ = 113 golpes/bloco, descarta o mais novo e conta | 01-02 | Adaptador deriva B dos bytes e desconta o MIDI de entrada |

## Decisões pendentes (Carlos)
- Direção de UI padrão: A (Caderno) / B (Fósforo) / ambas como tema — `docs/ui/README.md`.
- ADR-007 objetivo da GRAVURA.
- Busca formal de marca CIPHRA (USPTO/EUIPO/INPI) antes do release público.

## Bloqueios
Nenhum.

## Pendências de verificação (resolver na fase indicada; nunca afirmar antes)
| Pendência | Fase |
|---|---|
| ✓ S1: clap-juce-extensions compila com JUCE 9.0.5 (Linux e macOS); clap-validator 27/44, com as 4 falhas ligadas a estado e parâmetros (fase 05) → rodar de novo na fase 05 | 05 |
| ✓ S2: `addEvent` não realoca dentro da capacidade; o wrapper reserva 2048 B → orçamento de bytes de MIDI out por bloco na fase 01 | 01 |
| ✓ S3: `IS_MIDI_EFFECT` → AU `aumi`; `aumu` com MIDI out é suportado pelo wrapper. Aceitação de cada host: teste em host | 05/06 |
| ✓ S4: `PositionInfo` bate com F7, exceto `getIsPlaying/Recording/Looping`, que devolvem `bool` | — |
| Termos de UI fora do vocabulário + conflito "Piso" (LUPA dB × Piso de intervalo) → ADR | 05 |
| Licenças das fontes da UI (Plex, Caveat, Archivo Narrow, JetBrains Mono) | 05 |
| Moldes Caos do oráculo não monotônicos em e_base (revisar antes de AC-Q5/Q6) | 04 |
| Licenças Eigen, pocketfft, LTFAT/PHASERET | 07 |
| ✓ Fases de Schroeder: fórmula por fontes secundárias (FONTES); texto integral de Schroeder 1970 não lido (paywall). ADR-014 mantida | 02 |
| ρ₂ com fases de Schroeder sob portador (−0,05 sem portador) | 04 |
| Protocolo ABX (fonte) | 04 |
| Tamanho máximo de janela em Sonic Visualiser/Audacity | 05 |
| Nota MIDI dos golpes de gatilho Transporte (`NOTA_TRANSPORTE = 36` provisória) e BPM sem host (120) — lacunas da SPEC §3.5 | 05 |
| RT-05 (note-ons > 64/bloco sem contador), RT-06 (setParametros/ligarMoldes só no audio thread/prepare), RT-02 no adaptador | 05 |
| RT-07 (setColunasPorS/setGanho da TINTA no audio thread), RT-08 (troca de CHAVE: fade de 50 ms e salto de fase), RT-09 (reancoragem lazy com io nulo) | 05 |
| Mudança de c (colunas/s) no meio do áudio faz a coluna saltar: âncora `tinta.inicio` e rampa | 05 |
| Molde Caos precisa vir ordenado por t da FUNDIÇÃO (senão agendarMolde vira O(K²)) | 04 |

## Issues adiadas
| Issue | Origem | Esforço | Revisitar |
|---|---|---|---|
| AC-2 "sem perda" × triplo buffer: decisão proposta no 02-02-RT-REPORT (fechar sem ADR; estado, não fluxo) | 00-01 C2 | S | Confirmar no gate M1 |
| Contagem de alocações em builds com sanitizer | 00-01 C1 | S | Fase 06 |
| `TriploBuffer::prepare` como contrato (RT-02; RT-03 fechado na fase 01) | 00-01 revisão RT | S | Fase 05 (adaptador) |
