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
Progresso: 2 de 2 fases [██████████] 100% (03 ✅, 04 ✅ com 7/7 planos) — **gate M2 aprovado com ressalva (Carlos, 2026-12-01, ADR-021)**
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 03 | golpe ✅ concluída em 2026-11-06 (3/3 planos; evidência só local, CI parado) | Pool de 32 vozes, Hermite, variação por golpe, Peso, auditoria de aliasing da leitura | AC-RT1, relatório `aliasing-auditor` |
| 04 | acoplamentos ✅ concluída em 2026-12-01 (7/7 planos; 04-07 pela ADR-020; evidência só local, CI parado) | Banco BP (SVF TPT double), Entalhe, Substituição, VÉU, PINCEL, FUNDIÇÃO com Caos e MESA; **04-07:** oráculo Python da Margem de mascaramento (NMR do PEAQ básico, Kabal 2003; variantes de magnitude e complexa), AC-E1a com critério fixado no PLAN (0 quadros > 1,5 dB na pior variante), escuta cega do Carlos. A Margem em C++ fica para a fase 05 (AC-L3) | AC-Q5, Q6, T4, T6, RT4; **AC-E1a, E1b** |

**Gate M2 (revisto pela ADR-020, 2026-11-30).** AC-T4 verde; AC-E1a executado; AC-E1b executado; revisão RT da fase 04 aprovada com S3 (o 04-07 não toca `process()`). **Estado (2026-12-01):** AC-T4 ✓ (ρ₁ 0,8096, ρ₂ 0,3691); **AC-E1a reprova** (185–215 de 281 quadros com NMR > 1,5 dB por par, na banda da tinta); **AC-E1b detecta** (16/16). **Aprovado pelo Carlos com a tinta declarada audível (ADR-021)**; a recalibração vai para o M5. Relatório: `phases/04-acoplamentos/04-07-MARGEM.md`.

## M3 — Beta fechado (por convite; ADR-020)
Progresso: 1 de 2 fases [█████░░░░░] 50% — liberado pelo gate M2 (2026-12-01). **Fase 05 ✅ concluída em 2026-12-26** (ADR-024, 8/8 planos; RT da fase em `phases/05-plugin/05-08-RT-REPORT.md`, aprovado com S3; evidência só local, CI parado): 05-01 ✅ adaptador + APVTS + estado → 05-02 ✅ portador (sidechain; guarda contra realimentação, ADR-025) → 05-03 ✅ tempo da tinta (âncora no compasso, inicio/loop, rampa de w, RT-08/15; ADR-026) → 05-04 ✅ CIPHRA-Q (CphQ) + SaidaMidi + RT-20 + build sem avisos (ADR-027) → 05-05 ✅ Margem e ρ em C++ + medidor ao vivo (AC-L3; ADR-028) → 05-06 ✅ editores E1/E6 + temas B/A + ROLO + medidores (ADR-029) → 05-07 ✅ LUPA ao vivo + PNG + arquivo (ADR-030) → 05-08 ✅ cargas F4/F5 + presets de fábrica (AC-F3; ADR-031)
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 05 | plugin ✅ concluída em 2026-12-26 (8/8 planos) | Adaptador JUCE (APVTS com IDs de `PARAMS.md`), estado versionado, sidechain, CIPHRA e CIPHRA-Q, Margem de mascaramento em C++ (porta do oráculo do 04-07), UI conforme `docs/ui/` (E1–E7, estados, F4/F5; direção A/B decidida antes do PLAN) com LUPA; **funções do beta:** exportação PNG da LUPA, LUPA sobre arquivo, medidor ao vivo (ρ₁, ρ₂, Margem), presets de fábrica | AC-F2, F3, L1, L2, L3, R6 |
| 06 | qualidade (em andamento: 5 planos — 06-01 ✅ validadores e contratos (2026-12-26), 06-02 ✅ benchmark, AC-P1 pelo custo intrínseco (ADR-033), 06-03 ✅ AC-T6 no plugin e kit do beta 0.9.0, 06-04 ✅ CLAP + clap-validator (0 falhas; IDs cc.npiq.*, ADR-034), 06-05 hosts reais, validadores macOS/Windows e gate (PLAN ✓; Live + Reaper + GarageBand; pausado no checkpoint), 06-06 distribuição pelo GitHub (CI 3 SOs, Release, docs EN/PT, repositório público; PLAN ✓)) | `plugin-test-harness`: pluginval 10, auval (Mac do Carlos), VST3 validator, clap-validator, benchmark p99,9, AC-T6 normativo, roteiro de AC-Q7 em ≥ 3 hosts (Mac/Windows do Carlos), builds do beta (macOS com assinatura ad hoc, sem notarização), `TESTING.md`, `USAGE.md`, kit de escuta para os testers | AC-F1, P1, RT2, RT3, T6, Q7 (hosts reais) |

**Gate M3.** AC-F1, AC-F3, AC-L1–L3, AC-P1 verdes; AC-Q7 em ≥ 3 hosts reais pelo Carlos; builds do beta para macOS e Windows (Linux opcional) com instruções de instalação. Sem terceiros: evidência por testes, validadores e uso do Carlos.

## M4 — Pesquisa
| Fase | Nome | Entrega | ACs |
|---|---|---|---|
| 07 | gravura | CLI `ciphra-gravura` (LBFGS++), protótipo PyTorch para validar gradiente, estudo de N1 = 32768 e imagens binárias | AC-T7 |

**Gate M4.** AC-T7 atingido ou ADR com o limite empírico encontrado (resultado publicável em DAFx/ICMC/WebMedia-arte).

## M5 — Release público (depois do beta; ADR-020)
| Item | Entrega | ACs |
|---|---|---|
| Escuta | AC-E1 com ≥ 5 beta testers (página ABX offline, JSON por tester, `analisar.py`) | AC-E1 |
| Recalibração da tinta (ADR-021, ADR-025) | Reduzir a audibilidade da Substituição padrão (B, R, banda, modo padrão, Substituição parcial), medida pelo `mascaramento_ref.py` (AC-E1a) e confirmada pelo AC-E1; corrigir o ganho +2,71 dB do banco na borda da banda (`realimentacao_ref.py`) | AC-E1a, AC-E1, AC-T4 |
| Distribuição | Notarização macOS (conta Apple Developer), assinatura Windows [pendente], busca formal de marca CIPHRA (USPTO/EUIPO/INPI) | — |
| Retorno do beta | Correções a partir dos relatos dos testers | por plano |

**Gate M5.** Recalibração avaliada (ADR-021) e AC-E1 executado e registrado (ADR se negativo); builds assinados e notarizados; marca verificada. M4 (pesquisa) é independente e pode correr antes ou depois.
