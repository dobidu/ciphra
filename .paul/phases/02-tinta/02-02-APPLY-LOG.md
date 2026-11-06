# Registro do APPLY — 02-02

**Data:** 2026-11-06. **Branch:** `paul/02-02` (a partir de `paul/02-01`). **Skills:** `/rt-safety-reviewer` (tarefa 3) invocada; `/dsp-implementer` não se aplicou (a decisão do checkpoint foi "manter", sem mudança no núcleo). Subagente só de pesquisa (fonte de Schroeder). Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | legivel e rho em C++ de teste | DONE | AC-1, AC-2 | PASS |
| 2 | Checkpoint: fases iniciais (ADR-014 × Schroeder) | DONE_WITH_CONCERNS → resolvido | AC-3 | Carlos: **manter**. Preocupação: texto integral de Schroeder 1970 não lido (paywall); fórmula por fontes secundárias (D1) |
| 3 | Revisão RT da fase 02 e gate M1 | DONE | AC-4 | PASS; aprovado com S3 |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3, RelWithDebInfo

- `ctest --test-dir build`: **56/56** (4 novos em `ciphra_tests_tinta`: `test_tinta_legibilidade.cpp`). O executável de legibilidade roda em ~4 s.
- **AC-1 (métrica C++ = tinta_ref, tolerância 1e-3):**
  - Golden de 16 s (C = 32): ρ₁ Δ = 6,9e-15; ρ₂ Δ = −1,2e-15.
  - `golden[:700001]` (precisa de padding, 1633 amostras de resto): ρ₁ Δ = 9,8e-15.
  - Render C++ com as fases do oráculo: c = 2 (32 s) ρ₁ Δ = −1,5e-8, ρ₂ Δ = 3,6e-9; c = 4 (16 s) ρ₁ Δ = −6,4e-8, ρ₂ Δ = 1,4e-8.
  - Valores de referência: `tinta_ref` rodado só para leitura no venv (numpy 1.26.4, scipy 1.17.1), embutidos no teste com a origem.
- **AC-2 (= AC-T2):**
  - Fases do oráculo: ρ₁ = 0,99644 (c = 2), 0,99385 (c = 4); ρ₂ = 0,78277 / 0,78282.
  - Fases de produção (`fasesDeSemente(7, 64)`, SplitMix64): ρ₁ = 0,99644 / 0,99385; ρ₂ = 0,78220 / 0,78222.
- **AC-3 (fases iniciais)** — medição em Python no scratchpad (`cf_tinta.py`, lê `reference/` sem alterar), R = 64, CHAVE padrão:

  | Cenário | Pseudoaleatórias (semente 7) | Schroeder φ_r = −π·r(r−1)/R |
  |---|---|---|
  | CF, amplitudes iguais (4 s) | 2,88 (9,2 dB); 100 sementes: mediana 3,23, p95 3,93, máx 4,48 | 1,90 (5,6 dB) |
  | CF global, `rosto(64)` | 4,46 (13,0 dB) | 4,46 (13,0 dB) |
  | Pico, `rosto(64)` | 1,529 | 1,531 |
  | CF por janela de 1/δ (mediana / máx), c = 2 | 2,92 / 4,00 | 2,85 / 4,19 |
  | ρ₁ (c = 2 / 4) | 0,9964 / 0,9939 | 0,9964 / 0,9939 |
  | ρ₂ (c = 2 / 4) | 0,783 / 0,783 | 0,735 / 0,735 |

  Fases zero (trem de pulsos): CF 11,1. Conclusão: Schroeder só ganha headroom com amplitudes planas; com a imagem o ganho some (Ojarand & Min 2017, eq. 2–3: a forma quadrática vale para potências iguais). Schroeder baixa ρ₂ em ~0,05 sem portador.
- **Decisão (Carlos, 2026-11-06):** manter a ADR-014. Registrada em `docs/DECISIONS.md` (ADR-014 com os números) e em STATE; ρ₂ com Schroeder sob portador vira pendência da fase 04.
- **AC-4:** `02-02-RT-REPORT.md` — aprovado com S3 (0 S1, 0 S2; S3: RT-02, 05, 06 do QUEDA; RT-07, 08, 09 da TINTA). Checklist do gate M1 com evidência de CI; issue 00-01 C2 com decisão proposta (fechar sem ADR).
- **CI:** run 42167507080 (`903cca5`, tarefa 1), success: ubuntu 56/56, macOS 56/56, TSan 56/56, `--check` 21 arquivos e 0 divergências; clap-spike falha informativa, como esperado.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | AC-3 pedia "fonte (Schroeder 1970) lida": só o resumo e o registro foram lidos; a fórmula veio de NIST (Remley et al.) e Ojarand & Min 2017 | spec (plano) / fonte | Texto integral atrás de paywall. FONTES separa o que foi lido do que está pendente; não muda a decisão (o motivo de manter é medido) |
| D2 | Checklist do gate M1 e decisão da issue C2 dentro de `02-02-RT-REPORT.md`, sem arquivo próprio | code | O plano não nomeava arquivo para o checklist |
| D3 | `docs/DECISIONS.md` alterado (linha da ADR-014) sem nova ADR | — | Previsto no plano para a opção "manter" (registro da comparação); o estado passou de "aceita (revisável)" para "aceita, mantida" |

## Preocupações

- **DONE_WITH_CONCERNS (tarefa 2):** fonte primária não lida integralmente (D1). Resolvido para esta decisão; fica em FONTES como pendente de leitura.
- A issue C2 do 00-01 tem decisão **proposta**; a confirmação é do Carlos junto com o gate M1.
