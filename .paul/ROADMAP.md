# ROADMAP — CIPHRA

Investimento por marcos com gate (o marco seguinte só começa com o gate aprovado e registrado em `STATE.md`).

## M1 — Núcleos provados contra a referência
Progresso: 3 de 3 fases concluídas [██████████] 100% — **gate M1 aprovado (Carlos, 2026-11-06)**
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 00 | fundacao ✅ concluída em 2026-11-05 (2/2 planos) | Repositório CMake/JUCE 9.0.5/Catch2, CI esqueleto, alvos de teste do núcleo, golden files gerados pela referência Python, spikes das pendências (CLAP+JUCE 9, MidiBuffer, MIDI FX) | AC-RT1 (infra) |
| 01 | queda ✅ concluída em 2026-11-05 (2/2 planos) | `queda::Molde`, forma fechada, agendador PPQ→amostra, inversão, quantização, velocity, MIDI out em harness sem host | AC-Q1–Q4, Q7, Q8 |
| 02 | tinta ✅ concluída em 2026-11-06 (2/2 planos) | `tinta::BancoOsc`, `ImageTable` + triplo buffer, modo Positivo, métrica ρ em C++ de teste | AC-T1–T3 |

**Gate M1.** Todos os ACs acima verdes em Linux e macOS; relatório `rt-safety-reviewer` sem S1/S2 nos dois núcleos. **Estado (2026-11-06):** critérios cumpridos (checklist em `phases/02-tinta/02-02-RT-REPORT.md`, CI run 42167507080); **aprovado pelo Carlos em 2026-11-06**, com a issue 00-01 C2 fechada sem ADR.

## M2 — Fusão
Progresso: 1 de 2 fases [█████░░░░░] 50% (fase 03 ✅) — em andamento
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 03 | golpe ✅ concluída em 2026-11-06 (3/3 planos; evidência só local, CI parado) | Pool de 32 vozes, Hermite, variação por golpe, Peso, auditoria de aliasing da leitura | AC-RT1, relatório `aliasing-auditor` |
| 04 | acoplamentos 🔵 em andamento (04-01 a 04-05 ✓; 5 de 6 planos; AC-T4, AC-Q5, AC-Q6 verdes; RT da fase aprovada com S3) | Banco BP (SVF TPT double), Entalhe, Substituição, VÉU, PINCEL, FUNDIÇÃO com Caos e MESA | AC-Q5, Q6, T4, T6, RT4 |

**Gate M2.** AC-T4 verde e AC-E1 executado (resultado registrado, ADR se negativo).

## M3 — Plugin publicável
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 05 | plugin | Adaptador JUCE (APVTS com IDs de `PARAMS.md`), estado versionado, sidechain, CIPHRA e CIPHRA-Q, UI com LUPA conforme `docs/ui/` (E1–E7, estados, F4/F5) | AC-F2, R6 |
| 06 | qualidade | `plugin-test-harness` completo: pluginval 10, auval, VST3 validator, clap-validator, benchmark p99,9, CI com codesign/notarização, `TESTING.md`, `USAGE.md` | AC-F1, P1, RT2, RT3 |

**Gate M3.** AC-F1 e AC-P1 verdes; release candidate assinado.

## M4 — Pesquisa
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 07 | gravura | CLI `ciphra-gravura` (LBFGS++), protótipo PyTorch para validar gradiente, estudo de N1 = 32768 e imagens binárias | AC-T7 |

**Gate M4.** AC-T7 atingido ou ADR com o limite empírico encontrado (resultado publicável em DAFx/ICMC/WebMedia-arte).
