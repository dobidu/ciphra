---
phase: 02-tinta
plan: 02
subsystem: testing
tags: [tinta, legibilidade, rho, stft, fft-radix2, schroeder, fator-de-crista, rt-safety, gate-m1]

requires:
  - phase: 02-tinta
    provides: "EscritaPositivo, ImageTable, fasesDeSemente, golden de 16 s e tinta_linhas_rosto64.json (02-01)"
  - phase: 01-queda
    provides: "01-02-RT-REPORT (QUEDA), ACs Q1–Q4, Q7, Q8"
provides:
  - "tests/espectro_teste.h: FFT radix-2 e legivel/rho iguais a tinta_ref (Δ ~1e-14), só para testes"
  - "AC-T2 verde: ρ₁ = 0,9964 (c = 2) e 0,9939 (c = 4), com fases do oráculo e de produção"
  - "Decisão ADR-014 mantida, com comparação medida contra Schroeder (DECISIONS, FONTES)"
  - "02-02-RT-REPORT.md: revisão RT da fase 02 (aprovado com S3) e checklist do gate M1"
affects: [04-acoplamentos, 05-plugin, 06-qualidade]

tech-stack:
  added: []
  patterns:
    - "Métrica do oráculo reimplementada em C++ de teste e conferida em dois níveis: mesmo sinal (métrica pura) e render C++ (métrica + DSP)"
    - "Valores de referência do oráculo embutidos no teste com origem e ambiente (venv numpy/scipy)"

key-files:
  created: [tests/espectro_teste.h, tests/test_tinta_legibilidade.cpp, .paul/phases/02-tinta/02-02-RT-REPORT.md, .paul/phases/02-tinta/02-02-APPLY-LOG.md]
  modified: [tests/CMakeLists.txt, docs/FONTES.md, docs/DECISIONS.md]

key-decisions:
  - "ADR-014 mantida (Carlos, 2026-11-06): Schroeder não reduz pico/CF com imagem real; ganho de ρ₂ (−0,05) a remedir com portador na fase 04"
  - "Issue 00-01 C2 (sem perda × triplo buffer): proposta fechar sem ADR (estado, não fluxo); confirmação no gate M1"

patterns-established:
  - "Checklist de gate dentro do RT-REPORT de fechamento, com run de CI por AC"

duration: "~1h30 (APPLY, pesquisa em paralelo, 1 execução de CI)"
started: 2026-11-06
completed: 2026-11-06
description: "Métrica ρ em C++ de teste igual a tinta_ref (Δ ~1e-14), AC-T2 verde (ρ₁ 0,9964/0,9939), ADR-014 mantida com comparação medida contra Schroeder, revisão RT da fase 02 aprovada com S3 e checklist do gate M1"
type: Summary
about: "CIPHRA"
---

# Fase 02 Plano 02: legibilidade, fases e fechamento RT — Summary

**A legibilidade com a CHAVE agora é medida em C++ com a mesma métrica do oráculo (diferença ~1e-14), o AC-T2 passa com folga (ρ₁ = 0,9964), as fases pseudoaleatórias foram mantidas depois da comparação medida com Schroeder, e a revisão RT da fase fecha sem S1/S2.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~1h30 |
| Início / fim | 2026-11-06 / 2026-11-06 |
| Tarefas | 3/3 (1 checkpoint de decisão) |
| Arquivos | 7 (4 criados, 3 modificados) + STATE |
| Testes | 56/56 local e CI (4 novos) |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: métrica igual à da referência (≤ 1e-3) | **Pass** | Mesmo sinal: Δρ ≤ 1e-14 (golden 16 s e caso com padding). Render C++: Δρ₁ ≤ 6,4e-8, Δρ₂ ≤ 1,4e-8 |
| AC-2 (= AC-T2): ρ₁ ≥ 0,98 | **Pass** | Fases do oráculo: 0,99644 (c = 2), 0,99385 (c = 4). Fases de produção: 0,99644 / 0,99385. ρ₂ = 0,783 / 0,782 registrado |
| AC-3: fases iniciais com fonte | **Pass com ressalva** (D1) | CF e ρ medidos para as duas opções; fórmula de Schroeder por fontes secundárias lidas (NIST, Ojarand & Min 2017); texto integral de 1970 não lido (paywall). Decisão do Carlos: **manter** |
| AC-4: revisão RT e gate M1 | **Pass** | Aprovado com S3 (0 S1, 0 S2, 6 S3); checklist Q1–Q4, Q7, Q8, T1–T3 com CI Linux/macOS; issue C2 com decisão proposta |

## Realizações

- `tests/espectro_teste.h`: STFT como `scipy.signal.stft` (Hann periódica, `boundary=None`, `padded=True`, escala "spectrum"), `np.interp` nas linhas e média por coluna; FFT própria (pocketfft com licença pendente).
- AC-T2 fechado com o DSP de produção, inclusive com as fases SplitMix64 (≠ PCG64 do oráculo).
- Comparação Schroeder × pseudoaleatórias com números: CF 1,90 × 2,88 só com amplitudes iguais; com `rosto(64)` CF 4,46 nos dois e pico igual; ρ₂ 0,735 × 0,783.
- Gate M1 montado: todos os ACs do M1 verdes em Linux e macOS (run 42167507080) e RT sem S1/S2 nos dois núcleos.

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `29170fc` | 02-02: revisa plano contra o SUMMARY do 02-01 |
| Tarefa 1 (+ FONTES) | `903cca5` | 02-02: adiciona legivel/rho em C++ de teste e fonte das fases de Schroeder |
| Tarefas 2–3 | `478222d` | 02-02: registra decisão das fases, revisão RT da fase 02 e gate M1 |

CI: run 42167507080 em `903cca5`, success (ubuntu, macOS e TSan 56/56; `--check` 21 arquivos, 0 divergências; clap-spike falha informativa, como esperado). `478222d` só muda documentos.

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `tests/espectro_teste.h` | Criado | FFT radix-2, `legivel`, `rho` (só testes) |
| `tests/test_tinta_legibilidade.cpp` | Criado | AC-1 e AC-T2 (4 casos) |
| `tests/CMakeLists.txt` | Modificado | Novo fonte em `ciphra_tests_tinta` |
| `docs/FONTES.md` | Modificado | Seção "Fases de Schroeder" (lido × pendente) |
| `docs/DECISIONS.md` | Modificado | ADR-014 "aceita, mantida" com os números |
| `.paul/phases/02-tinta/02-02-RT-REPORT.md` | Criado | Revisão RT da fase 02, gate M1, issue C2 |
| `.paul/phases/02-tinta/02-02-APPLY-LOG.md` | Criado | Registro do APPLY |

## Decisões

| Decisão | Motivo | Impacto |
|---|---|---|
| Manter ADR-014 (Carlos) | Schroeder só baixa o CF com amplitudes planas; com imagem o pico é igual; trocar exige regenerar golden e mudar o núcleo | Golden e núcleo do 02-01 seguem válidos; ρ₂ com Schroeder sob portador vira pendência da fase 04 |
| Métrica com FFT própria em `tests/` | pocketfft com licença pendente (fase 07); a LUPA terá FFT e thread próprias | Nada novo no núcleo |
| Issue C2: fechar sem ADR (proposta) | "Sem perda" só estava no plano 00-01; Molde/ImageTable são estado | Confirmar no gate M1 |

## Desvios do plano

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | Schroeder 1970 lido só no resumo; fórmula por fontes secundárias | fonte | Decisão apoiada na medida, não no texto; FONTES marca o texto integral como pendente |
| D2 | Checklist do gate M1 e issue C2 dentro do RT-REPORT | code | Sem arquivo extra |
| D3 | Linha da ADR-014 atualizada sem nova ADR | — | Previsto para a opção "manter" |

**Impacto total:** nenhum aumento de escopo; `src/core/` intocado.

### Itens adiados

- ρ₂ com fases de Schroeder sob portador (fase 04).
- RT-09 (reancoragem lazy com io nulo) e RT-07/RT-08 no adaptador (fase 05).

### Problemas encontrados

| Problema | Solução |
|---|---|
| venv do scratchpad sumiu entre sessões | Recriado com numpy 1.26.4 e scipy 1.17.1 (mesmas versões) |
| `ctest -R legib` não achou testes | Nomes usam "legivel"; rodado o executável com a tag `[legibilidade]` |

## Revisão RT da fase (anexo)

`02-02-RT-REPORT.md`: **aprovado com S3**. QUEDA sem mudança desde o 01-02 (RT-02, 05, 06). TINTA: RT-07, RT-08 (02-01) e RT-09 (novo). Caixas-pretas: libm.

## Auditoria de skills

| Skill (SPECIAL-FLOWS) | Invocada | Nota |
|---|---|---|
| `/rt-safety-reviewer` | ✓ | Tarefa 3, fechamento da fase |
| `/dsp-implementer` | — | Não se aplica: decisão "manter", sem mudança no núcleo |
| `/plugin-test-harness` | — | Não se aplica (fases 00 e 06) |
| `/aliasing-auditor` | — | Não se aplica: sem não linearidade nem reamostragem |

Todas as skills obrigatórias aplicáveis foram invocadas ✓.

## Prontidão

**Pronto:** M1 com todos os ACs verdes e RT sem S1/S2 → gate M1 para aprovação do Carlos. Métrica ρ em C++ disponível para AC-T4–T7 (fase 04).

**Preocupações:** AC-Q7 provado só contra host simulado (hosts reais nas fases 05/06); fases de produção ≠ oráculo continuam exigindo injeção de fases nos testes de fidelidade.

**Bloqueios:** nenhum.

---
*Fase: 02-tinta, Plano: 02*
*Concluído: 2026-11-06*
