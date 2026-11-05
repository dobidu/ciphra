# STATE — CIPHRA

**Atualizado.** 2026-11-05 (UI/UX importada em `docs/ui/`); antes 2026-11-04 (planejamento no Projeto Claude "Fábrica de Plugins de Áudio").

## Posição no loop
- Milestone: **M1** · Fase: **00-fundacao** (2 planos) · Plano: **00-01** aplicado
- Loop: `PLAN ✓ → APPLY ✓ → UNIFY ○`
- Último: 2026-11-05. APPLY do 00-01 concluído: 3/3 tarefas, AC-1 (Linux), AC-2 e AC-3 verdes. Duas tarefas ficaram DONE_WITH_CONCERNS; registro em `phases/00-fundacao/00-01-APPLY-LOG.md`. Revisão RT em `00-01-RT-REVIEW.md` (aprovado com S3).
- Git: branch `paul/00-01`, 4 commits, ainda sem remoto.
- Próxima ação única: `/paul:unify .paul/phases/00-fundacao/00-01-PLAN.md`.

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
| clap-juce-extensions compila com JUCE 9.0.5? | 00 |
| `MidiBuffer::ensureSize` evita realocação em `addEvent` (JUCE 9.0.5)? | 00 |
| `IS_MIDI_EFFECT` / MIDI out em AU instrumento no JUCE 9 | 00 |
| `PositionInfo` na 9.0.5 igual à doc lida (F7) | 00 |
| Termos de UI fora do vocabulário + conflito "Piso" (LUPA dB × Piso de intervalo) → ADR | 05 |
| Licenças das fontes da UI (Plex, Caveat, Archivo Narrow, JetBrains Mono) | 05 |
| `gen_golden.py --check` estrito × plataformas (hash do numpy no macOS) | 00-02 |
| Moldes Caos do oráculo não monotônicos em e_base (revisar antes de AC-Q5/Q6) | 01 |
| Licenças Eigen, pocketfft, LTFAT/PHASERET | 07 |
| Fases de Schroeder (fonte) | 02 |
| Protocolo ABX (fonte) | 04 |
| Tamanho máximo de janela em Sonic Visualiser/Audacity | 05 |

## Issues adiadas
Nenhuma.
