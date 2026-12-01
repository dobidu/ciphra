---
phase: 04-acoplamentos
plan: 07
subsystem: escuta / referência
tags: [peaq, nmr, mascaramento, abx, kabal, gstpeaq]
requires:
  - phase: 04-acoplamentos
    provides: "kit do AC-E1 (04-06): render, nivelamento, página ABX, analisar.py"
provides:
  - "reference/mascaramento_ref.py: Margem de mascaramento (NMR do PEAQ básico), validada contra o GstPEAQ"
  - "AC-E1a medido (reprova) e AC-E1b registrado (16/16)"
  - "analisar.py --autor"
  - "ADR-020 emendada; ADR-021 (gate M2 aprovado com a tinta audível)"
affects: [05-plugin (AC-L3: porta da Margem para C++), M5 (recalibração + AC-E1)]
tech-stack:
  added: []
  patterns: ["critério fixado no PLAN antes da medição", "controles negativo e positivo obrigatórios em métrica perceptual"]
key-files:
  created: [reference/mascaramento_ref.py, reference/out/metricas_mascaramento.json, .paul/phases/04-acoplamentos/04-07-MARGEM.md]
  modified: [tools/escuta/analisar.py, tools/escuta/README.md, docs/FONTES.md, docs/DECISIONS.md, docs/ACCEPTANCE.md, docs/escuta/PROTOCOLO-AC-E1.md, docs/USAGE.md, reference/README.md]
key-decisions:
  - "Só oráculo Python no 04-07; Margem em C++ na fase 05"
  - "AC-E1a = 0 quadros com NMR > 1,5 dB na pior variante (M/C), fixado antes de medir"
  - "ADR-021: gate M2 aprovado com a tinta audível; recalibração no M5"
duration: "~2h de agente (2026-11-30) + escuta do Carlos (2026-12-01)"
started: 2026-11-30
completed: 2026-12-01
description: "Margem de mascaramento (NMR do PEAQ básico) igual ao GstPEAQ; AC-E1a reprova e a escuta cega do autor detecta (16/16); gate M2 aprovado com a tinta declarada audível (ADR-021)"
type: Summary
about: "CIPHRA"
---

# Fase 04, plano 07: Margem de mascaramento e escuta do autor

**O oráculo da NMR do PEAQ básico bate com o GstPEAQ a ≤ 0,001 dB. Ele mostra a Substituição padrão até ~60 dB acima do limiar de mascaramento na banda da tinta, e a escuta cega do Carlos acertou 16/16. O gate M2 foi aprovado com a tinta declarada audível (ADR-021).**

## Desempenho
| Métrica | Valor |
|---|---|
| Duração | ~2h de agente (pesquisa, PLAN, APPLY) + escuta (2026-12-01) |
| Tarefas | 3/3 + 1 checkpoint |
| Commits | `9715d91` (PLAN), `93b8944` (T1), `45c8cdf` (T2), `1ad725c` (T3/APPLY) |

## Critérios de aceitação

| AC | Status | Evidência |
|---|---|---|
| AC-1 Oráculo segue Kabal e passa no autoteste | **Pass** | `autoteste ok`: 109 bandas; calibração de 92,00 dB (G_L = 3,504, igual a Kabal); idêntico → 0 quadros; tom em ruído monotônico; borda dos dados. Bordas não comparadas com as tabelas da BS.1387, que não foram baixadas |
| AC-2 Validação cruzada com o GstPEAQ | **Pass** | Variante M contra o GstPEAQ `7397e49`: Δ ≤ 0,001 dB no Total NMR_B e ≤ 0,0001 no RelDistFrames_B (par1, treino, puro × puro) |
| AC-3 AC-E1a medido com controles válidos | **Pass**: medição feita; o AC-E1a **reprova** | Controles: negativo 0, positivo 221/239. Pares: 185–215 de 281 quadros perturbados (C), Total NMR_B 23,7–25,6 dB. Veredito igual em ±10 dB |
| AC-4 AC-E1b registrado | **Pass**: registrado; resultado **detecção** | 16/16, p ≈ 1,5·10⁻⁵; hash dos estímulos igual ao do manifest; VOLT 2 + DT 990 PRO |
| AC-5 Documentos por ADR | **Pass** | Emenda da ADR-020; AC-E1a sem `[pendente]`; FONTES "Mascaramento (plano 04-07)"; protocolo §9b |

Os ACs do plano pediam medir e registrar, e foram cumpridos. Os ACs do projeto **AC-E1a e AC-E1b ficaram negativos**.

## Realizações
- **Métrica perceptual reprodutível e validada.** `reference/mascaramento_ref.py` reimplementa o caminho até a NMR do modelo FFT do PEAQ básico, com variantes de magnitude e complexa, e serve de oráculo para a porta em C++ do medidor (AC-L3).
- **Diagnóstico localizado:**
  - ≥ 92 % da perturbação está nas bandas da tinta (3,0–3,8 kHz);
  - na banda, a diferença fica a −2,1 dB do portador;
  - a perturbação aparece em todas as fases do rolo.

  A causa vem do desenho: a Substituição troca o conteúdo da banda por linhas com envelope a ~3 Hz, e os ataques somem.
- **Duas evidências independentes concordam:** o modelo e a escuta cega.

## Decisões

| Decisão | Motivo | Impacto |
|---|---|---|
| Só oráculo no 04-07 (Carlos, PLAN) | O gate só precisava medir; o C++ serve ao medidor | Porta da Margem na fase 05 |
| Critério estrito fixado antes de medir (Carlos, PLAN) | Único limiar com fonte (Kabal eq. 118); evita escolher o critério depois de ver o número | AC-E1a reescrito em ACCEPTANCE |
| **ADR-021** (Carlos, UNIFY): aprovar o gate M2 com a tinta audível; recalibrar no M5 | Beta fechado sem terceiros; a imagem continua oculta aos olhos (ρ₂); recalibração com dados de testers | USAGE declara a audibilidade; risco confirmado em PROJECT; M5 ganha a recalibração |

## Desvios

| Tipo | Quantidade | Impacto |
|---|---|---|
| Correções no qualify | 2 | Erro de leitura da eq. 5 (G_L) e tolerância do teste de borda; corrigidos e verificados |
| Escopo adicionado | 0 | — |
| Adiados | 2 | Notas exploratórias e sala/volume da escuta não fornecidos |

- **Fones abertos (DT 990 PRO)** fora do protocolo §5. Registrado; com 16/16, não muda o veredito.
- **Ambiente do GstPEAQ:** sem sudo nem autotools. Resolvido com `.deb` extraídos e gcc direto, tudo no scratchpad.

## Prontidão para a próxima fase
**Pronto:**
- Oráculo da Margem, que é o golden da porta C++ (AC-L3).
- Kit de escuta completo, já testado num navegador real.

**Preocupações:**
- A tinta é audível no modo padrão. O AC-E1 do M5 vai medir quanto isso incomoda.
- As pendências exploratórias (PINCEL, troca fria, pitch +12 st) seguem abertas.

**Bloqueios:**
- Nenhum para o M3. Antes do PLAN da fase 05, o Carlos precisa decidir a direção de UI (A/B).

---
*Fase: 04-acoplamentos, plano: 07 · Concluído: 2026-12-01*
