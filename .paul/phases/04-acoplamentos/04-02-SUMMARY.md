---
phase: 04-acoplamentos
plan: 02
subsystem: dsp-core
tags: [tinta, substituicao, ac-t4, ac-t6, schroeder, passa-baixa, svf-tpt, rt-safety]

requires:
  - phase: 04-acoplamentos
    provides: "BancoBP (amostraPorLinha), EnvelopeColunas, proteção anti-denormal (04-01)"
  - phase: 02-tinta
    provides: "BancoOsc, ImageTable, métrica ρ em C++"
provides:
  - "tinta::PassaBaixaTPT: SVF TPT Butterworth de 2.ª ordem em double, igual a butter(2, fc)"
  - "tinta::EscritaSubstituicao: modo padrão da v1 com Ē causal"
  - "AC-T4 verde no C++ (metade do gate M2)"
  - "AC-T6 medido (informativo) e ρ₂ com Schroeder sob portador → ADR-017"
  - "Oráculo bancobp_ref.substituicao, golden do portador de 32 s e da Substituição de 16 s, substituicao_ref.py"
affects: [04-acoplamentos (04-03: fases por modo pela ADR-017, troca de modo com fade, VÉU), 04-05 (AC-E1), 05-plugin (teto de Ē, RT-14/15)]

tech-stack:
  added: []
  patterns:
    - "Oráculo causal quando a referência usa processamento não causal (filtfilt)"
    - "Métrica de energia por bins de FFT, igual no oráculo e no teste C++"

key-files:
  created: [src/core/tinta/PassaBaixaTPT.h, src/core/tinta/EscritaSubstituicao.h, src/core/tinta/EscritaSubstituicao.cpp, reference/substituicao_ref.py, reference/out/metricas_substituicao.json, tests/test_tinta_substituicao.cpp, tests/golden/tinta_portador_0a32s.f32, tests/golden/tinta_substituicao_rosto64_c2_B4_0a16s.f32]
  modified: [reference/bancobp_ref.py, reference/gen_golden.py, reference/README.md, tests/golden/MANIFEST.json, tests/test_tinta_entalhe.cpp, tests/test_tinta_rt.cpp, src/core/tinta/README-Tinta.md, src/core/CMakeLists.txt, tests/CMakeLists.txt, docs/DECISIONS.md, docs/SPEC.md]

key-decisions:
  - "Ē causal: sosfilt de butter(2, δ/4) no lugar do filtfilt da referência"
  - "ADR-017 (Carlos): fases de Schroeder no modo Substituição"
  - "Realimentação externa: teto de Ē na fase 05 (Carlos)"

patterns-established:
  - "Testes RT de modos que somam energia reabastecem a entrada a cada bloco (não reaproveitar a saída)"

duration: "~1h30"
started: 2026-11-06
completed: 2026-11-06
description: "Modo Substituição com Ē causal igual ao oráculo (−152,1 dB), AC-T4 verde no C++ (ρ₁ 0,8072, ρ₂ 0,4418, ΔE −1,92 dB), AC-T6 com queda de ρ₁ de 0,011/0,013 em MP3/AAC 128k, e Schroeder sob portador (ρ₂ −0,073) aceito como ADR-017; evidência só local (CI parado)"
type: Summary
about: "CIPHRA"
---

# Fase 04 Plano 02: modo Substituição, AC-T4 e AC-T6 — Summary

**O modo Substituição, padrão da v1, está implementado com Ē causal e bate com o oráculo novo. O AC-T4, metade do gate M2, está verde no C++: ρ₁ 0,8072, ρ₂ 0,4418 e ΔE −1,92 dB. Os codecs custam pouco: a queda de ρ₁ é de 0,011 em MP3 e 0,013 em AAC. As fases de Schroeder escondem melhor a imagem (ρ₂ −0,073), e o Carlos aceitou a mudança como ADR-017. A evidência é só local (Linux 93/93, TSan local 93/93).**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~1h30 |
| Tarefas | 2/2 (1 com preocupação, C1) |
| Testes | 93/93 local; 93/93 TSan local, 0 avisos (2 pulados, issue 00-01 C1); CI não rodou |
| Golden | `gen_golden.py --check`: 35 arquivos, 0 divergências |
| Núcleo sem JUCE | 0 símbolos `juce::` |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: oráculo causal e métricas | **Pass** | `metricas_substituicao.json`: Ē causal ρ₁ 0,8072, ρ₂ 0,4418, ΔE −2,11 dB (butter4) / −1,92 dB (FFT); filtfilt 0,8096, 0,4515, −2,12 dB. AC-T6: MP3 0,7957 e AAC 0,7943 (queda 0,011 e 0,013; meta ≤ 0,05). Schroeder: ρ₂ 0,3691 |
| AC-2: igual ao golden e independente de bloco | **Pass** | −152,1 dB contra o golden de 16 s; max \|Δ\| = 4,7e-10 entre blocos; PassaBaixaTPT × butter(2): −173,3 dB; Entalhe e Positivo verdes |
| AC-3 (= AC-T4) | **Pass** | Render C++ de 32 s: ρ₁ 0,8072 (≥ 0,78), ρ₂ 0,4418 (≤ 0,50), ΔE −1,92 dB (\|ΔE\| ≤ 3). Diferença para o oráculo causal ≤ 9e-8 |
| AC-4: RT | **Pass** (só Linux) | 0 alocações; nulos e n = 0 tratados; `noexcept`. 60 s com FTZ off: 0 estados subnormais no BP e na LP (sem proteção, a LP chega a 2/2). Custo com 2 canais: 198 ns/amostra com R = 64 (0,95 %) e 395 ns com R = 128 (1,90 %) |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `ae22137` | 04-02: planeja modo Substituição com Ē causal, AC-T4 e AC-T6 |
| Tarefas 1–2 | `425bbe5` | 04-02: implementa modo Substituição com Ē causal e mede AC-T4, AC-T6 e Schroeder |
| APPLY-LOG | `6aec97c` | 04-02: registra APPLY-LOG e atualiza STATE |

**CI:** o run 42303046481 terminou em `startup_failure`, como todos desde `b4db33c`.

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/tinta/PassaBaixaTPT.h` | Criado | LP do Ē (SVF TPT, k = √2, double), com proteção anti-denormal |
| `src/core/tinta/EscritaSubstituicao.{h,cpp}` | Criado | Modo Substituição: BP por canal, Ē causal, tinta do BancoOsc |
| `reference/bancobp_ref.py` | Modificado | `sos_lp_envelope`, `substituicao(causal=True)` |
| `reference/substituicao_ref.py`, `reference/out/metricas_substituicao.json` | Criado | Métricas de AC-T4, AC-T6 e Schroeder |
| `reference/gen_golden.py`, `tests/golden/*` | Modificado | Portador de 32 s (substitui o de 16 s); golden da Substituição |
| `tests/test_tinta_substituicao.cpp` | Criado | LP × butter, AC-2, AC-3 (AC-T4), recusa de parâmetros |
| `tests/test_tinta_rt.cpp` | Modificado | AC-4 da Substituição (alocação, nulos, custo, subnormais) |
| `tests/test_tinta_entalhe.cpp` | Modificado | Lê os 16 s iniciais do portador de 32 s |
| `src/core/tinta/README-Tinta.md` | Modificado | Equações 20–23, equação → linha, números medidos, limite de realimentação |
| `docs/DECISIONS.md`, `docs/SPEC.md` | Modificado | ADR-017; nota de ADR-014; §4.4 com Ē causal e a decisão de fases |

## Desvios

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | Portador de 16 s (3 MB) trocado pelo de 32 s (6 MB) | plano (previsto) | +3 MB no repositório; os 16 s iniciais são idênticos |
| D2 | Teste RT da Substituição reabastece a entrada a cada bloco | code (teste) | Reaproveitar o buffer cria um laço de realimentação que diverge (C1) |
| D3 | ΔE do C++ comparado com a soma de bins da FFT; o butter4 filtfilt fica só registrado | plano (previsto) | −1,92 dB × −2,11 dB, ambos dentro de 3 dB |
| D4 | `queda_caos_*` restaurados de HEAD; MANIFEST no formato canônico | code | Mesmo caso do 04-01 D6 |
| D5 | Acessor `passaBaixa()` para diagnóstico | code | Evidência do AC-RT4 |

## Decisões no UNIFY (Carlos, 2026-11-06)

1. **ADR-017 aceita: fases de Schroeder no modo Substituição.**
   - Motivo: ρ₂ cai de 0,4418 para 0,3691, e ρ₁ sobe de 0,8072 para 0,8096.
   - A ADR-014 continua valendo no Positivo. `tinta.semente_fase` não muda de ID.
   - A implementação é do 04-03: fases da ImageTable por modo, com golden e métricas regenerados.
2. **Realimentação externa (C1): teto de Ē na fase 05.** O teto fica relativo à energia de entrada na banda, para o ganho do laço ficar ≤ 1. A fonte ou a medição vem no plano.

## Revisão RT (parcial)

`/rt-safety-reviewer` em `EscritaSubstituicao::process`: **aprovado com S3**.
- Nenhum achado novo.
- O RT-15 foi estendido: a troca de linhas, fases, B ou δ zera o BP e a LP e reancora os fasores.
- RT-14 vale para os setters da Substituição.
- Caixas-pretas: libm.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | PassaBaixaTPT e Substituição; README com equação → linha, custo e tolerâncias |
| `/rt-safety-reviewer` | ✓ | Revisão parcial no APPLY-LOG |
| `/aliasing-auditor` | n/a | Só filtros lineares; o quadrado de Ē passa pela LP em δ/4 |

Todas as skills obrigatórias aplicáveis foram invocadas ✓.

## Prontidão para o 04-03

**Pronto:**
- Os três modos de escrita (Positivo, Entalhe, Substituição) têm a mesma API.
- O banco BP e a LP estão protegidos contra subnormais.

**Por fazer no 04-03:**
- VÉU.
- PINCEL.
- Troca de modo com fade de 50 ms (PARAMS `tinta.modo`).
- ADR-017: fases de Schroeder na Substituição, com o golden e as métricas regenerados e o AC-T4 medido de novo.

**Bloqueio:** CI do GitHub Actions parado.

---
*Fase: 04-acoplamentos, Plano: 02*
*Concluído: 2026-11-06*
