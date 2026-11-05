# STATE — CIPHRA

**Atualizado.** 2026-11-05 (UI/UX importada em `docs/ui/`); antes 2026-11-04 (planejamento no Projeto Claude "Fábrica de Plugins de Áudio").

## Posição no loop
- Milestone: **M1** · Fase: **00-fundacao**, 1 de 2 planos concluído · Próximo: **00-02**
- Loop 00-02: `PLAN ✓ → APPLY ○ → UNIFY ○` (00-01 fechado)
- Progresso: Fase 00 [█████░░░░░] 50% · M1 [██░░░░░░░░] ~17%
- Último: 2026-11-05. UNIFY do 00-01 concluído; SUMMARY em `phases/00-fundacao/00-01-SUMMARY.md`. AC-1 (Linux), AC-2 e AC-3 Pass.
- Git: branch `paul/00-01`, ainda sem remoto.
- 00-02 revisado em 2026-11-05: spikes vêm primeiro, depois o checkpoint do remoto, o CI e as decisões. Aguarda aprovação.
- Próxima ação única: aprovar e rodar `/paul:apply .paul/phases/00-fundacao/00-02-PLAN.md`.

## Métricas
| Plano | Duração | Tarefas |
|---|---|---|
| 00-01 | ~1h10 | 3/3 (2 com preocupações) |

## Decisões acumuladas
Ver `docs/DECISIONS.md`. Aceitas: 004, 005, 006, 008, 009, 010, 011, 013, 014.

## Decisões pendentes (Carlos)
- Direção de UI padrão: A (Caderno) / B (Fósforo) / ambas como tema — `docs/ui/README.md`.
- ADR-001 licença GPLv3 · ADR-002 nome · ADR-003 dois alvos · ADR-007 objetivo da GRAVURA · ADR-012 CLAP condicionado.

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
| `gen_golden.py --check` estrito × plataformas (hash do numpy no macOS) | 00-02 |
| Moldes Caos do oráculo não monotônicos em e_base (revisar antes de AC-Q5/Q6) | 01 |
| Licenças Eigen, pocketfft, LTFAT/PHASERET | 07 |
| Fases de Schroeder (fonte) | 02 |
| Protocolo ABX (fonte) | 04 |
| Tamanho máximo de janela em Sonic Visualiser/Audacity | 05 |

## Issues adiadas
| Issue | Origem | Esforço | Revisitar |
|---|---|---|---|
| AC-2 "sem perda" × triplo buffer "o mais novo vence" (possível ADR de spec) | 00-01 C2 | S | Gate M1 |
| Contagem de alocações em builds com sanitizer | 00-01 C1 | S | Fase 06 |
| `TriploBuffer::prepare`/`escrita` como contrato (RT-02, RT-03) | 00-01 revisão RT | S | Fase 01 |
| Códigos `Lavd`/`Cphr` provisórios | 00-01 | S | ADR-002 |
