# STATE — CIPHRA

**Atualizado.** 2026-11-05 (UI/UX importada em `docs/ui/`); antes 2026-11-04 (planejamento no Projeto Claude "Fábrica de Plugins de Áudio").

## Posição no loop
- Milestone: **M1** · Fase: **01-queda** (2 de 3 no M1) · Planos: 01-01 (Molde, Plano, Velocity, ADR-015) → 01-02 (Agendador, transporte, orçamento de eventos, revisão RT)
- Loop 01-01: `PLAN ✓ → APPLY ✓ → UNIFY ✓` (fechado em 2026-11-05; SUMMARY em `phases/01-queda/01-01-SUMMARY.md`). Fase 01: 1/2 planos.
- Loop 01-02: `PLAN ✓ (revisado 2026-11-05) → APPLY ✓ → UNIFY ○` (APPLY-LOG em `phases/01-queda/01-02-APPLY-LOG.md`; RT-REPORT da fase anexado)
- Progresso: M1 [████░░░░░░] ~42% (fase 00 completa; fase 01 com 1/2 planos)
- Último: 2026-11-05. Fase 00 concluída e transição feita. SUMMARYs `00-01` e `00-02`; revisão RT da fase em `phases/00-fundacao/00-RT-REVIEW-FASE.md` (aprovado com S3).
- Próxima ação única: `/paul:unify .paul/phases/01-queda/01-02-PLAN.md` (fecha o 01-02 e faz a transição da fase 01).

## Git
- Último commit da fase: `de0ae24` feat(00-fundacao) em `main` (fast-forward de `paul/00-02`). Branches `paul/00-01` e `paul/00-02` mantidos no remoto.

## Continuidade
- Retomar por: `.paul/ROADMAP.md` (fase 01) e `phases/00-fundacao/00-02-SUMMARY.md` (prontidão).

## Métricas
| Plano | Duração | Tarefas |
|---|---|---|
| 00-01 | ~1h10 | 3/3 (2 com preocupações) |
| 00-02 | ~1h30 | 4/4 (1 com preocupações; 3 execuções de CI) |
| 01-01 | ~1h | 3/3 (1 checkpoint ADR-015) |

## Decisões acumuladas
Ver `docs/DECISIONS.md`. Aceitas: 001, 002, 003, 004, 005, 006, 008, 009, 010, 011, 012 (condicionada), 013, 014, 015.

| Decisão | Fase | Impacto |
|---|---|---|
| 2026-11-05: ADR-001 GPLv3 (LICENSE com o texto oficial) | 00-02 | Fontes e dependências precisam ser compatíveis com a GPLv3 |
| 2026-11-05: ADR-002 nome CIPHRA, códigos Lavd/Cphr | 00-02 | Busca formal de marca antes do release público |
| 2026-11-05: ADR-003 dois alvos (CIPHRA + CIPHRA-Q) | 00-02 | 2º `juce_add_plugin` com `IS_MIDI_EFFECT` na fase 01/05 |
| 2026-11-05: ADR-012 CLAP condicionado ao clap-validator na fase 06 | 00-02 | CLAP entra no build na fase 05 |
| 2026-11-05: ADR-015 AC-Q1 = k_max + 1 golpes | 01-01 | Testes de contagem usam ⌊x⌋ + 2 |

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
| Fases de Schroeder (fonte) | 02 |
| Protocolo ABX (fonte) | 04 |
| Tamanho máximo de janela em Sonic Visualiser/Audacity | 05 |
| Nota MIDI dos golpes de gatilho Transporte (`NOTA_TRANSPORTE = 36` provisória) e BPM sem host (120) — lacunas da SPEC §3.5 | 05 |
| RT-05 (note-ons > 64/bloco sem contador), RT-06 (setParametros/ligarMoldes só no audio thread/prepare), RT-02 no adaptador | 05 |
| Molde Caos precisa vir ordenado por t da FUNDIÇÃO (senão agendarMolde vira O(K²)) | 04 |

## Issues adiadas
| Issue | Origem | Esforço | Revisitar |
|---|---|---|---|
| AC-2 "sem perda" × triplo buffer "o mais novo vence" (possível ADR de spec) | 00-01 C2 | S | Gate M1 |
| Contagem de alocações em builds com sanitizer | 00-01 C1 | S | Fase 06 |
| `TriploBuffer::prepare`/`escrita` como contrato (RT-02, RT-03) | 00-01 revisão RT | S | Fase 01 |
