---
phase: 03-golpe
plan: 01
subsystem: dsp-core
tags: [golpe, voz, hermite, catmull-rom, tpt, reamostragem, aliasing, golden, rt-safety]

requires:
  - phase: 00-fundacao
    provides: "TriploBuffer, rt_alloc_guard, CI com TSan, gen_golden.py --check"
  - phase: 02-tinta
    provides: "padrão de slot fixo trivialmente copiável (ImageTable) e README com equação → linha"
provides:
  - "golpe::hermite4: Hermite de 4 pontos (Niemitalo 2001 §6.4, lida)"
  - "golpe::Amostra: slot fixo de 2^18 amostras + margens, trivialmente copiável, carregar()"
  - "golpe::Voz: razão de leitura, atraso, 1 polo TPT em double, ganho, fade de 1 ms; = golpe_ref (≤ −153 dB)"
  - "reference/golpe_ref.py e 11 golden golpe_* (amostras de teste e 9 casos de voz)"
  - "03-01-ALIASING.md com scripts reprodutíveis; decisão: mitigar no 03-02"
affects: [03-golpe (03-02), 04-acoplamentos, 05-plugin]

tech-stack:
  added: []
  patterns:
    - "Posição de leitura sem acumulação (p = (k − atraso)·r): independência de bloco exata e igualdade com oráculo vetorizado"
    - "Margem de zeros no slot da Amostra: a Hermite nunca lê fora do buffer"
    - "Auditoria de aliasing feita no oráculo idêntico ao C++, com scripts versionados na pasta da fase"

key-files:
  created: [src/core/golpe/Hermite.h, src/core/golpe/Amostra.h, src/core/golpe/Voz.h, src/core/golpe/Voz.cpp, src/core/golpe/README-Golpe.md, reference/golpe_ref.py, tests/golpe_teste.h, tests/test_golpe_voz.cpp, tests/test_golpe_rt.cpp, .paul/phases/03-golpe/03-01-ALIASING.md]
  modified: [src/core/CMakeLists.txt, tests/CMakeLists.txt, reference/gen_golden.py, reference/README.md, tests/golden/MANIFEST.json, docs/FONTES.md]

key-decisions:
  - "Aliasing da leitura: mitigar (Carlos) com níveis por oitava pré-filtrados, escolhidos no disparo; fonte 2× se a memória permitir (03-02)"
  - "Tolerância voz × oráculo = −100 dB confirmada (pior caso −153 dB)"
  - "AMOSTRA_MAX = 2^18 (5,46 s a 48 kHz) [recomendação]"
  - "Fade linear de 1 ms; filtro desligado com fc ≥ fs/2 [recomendação, lacunas da SPEC §3.6]"

patterns-established:
  - "Lacuna de SPEC resolvida no código vira [recomendação] no README do módulo e desvio no APPLY-LOG"

duration: "~2h (APPLY, pesquisa em paralelo, auditoria e 1 CI)"
started: 2026-11-06
completed: 2026-11-06
description: "Voz do GOLPE em C++ puro (Hermite de 4 pontos com fonte lida, 1 polo TPT, fade de 1 ms) igual ao oráculo novo golpe_ref (7/9 casos bit a bit, pior −153 dB), independente de bloco e sem alocação; aliasing medido e mitigação decidida para o 03-02"
type: Summary
about: "CIPHRA"
---

# Fase 03 Plano 01: voz do GOLPE — Summary

**Uma voz do GOLPE lê a amostra com Hermite de 4 pontos (fonte primária lida), filtra com 1 polo TPT e solta com fade de 1 ms, igual ao oráculo novo `golpe_ref.py` (7 de 9 casos bit a bit), sem alocação; a auditoria de aliasing mostrou dobra forte em pitch-up e a mitigação foi decidida para o 03-02.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h |
| Início / fim | 2026-11-06 / 2026-11-06 |
| Tarefas | 3/3 (1 checkpoint de decisão) |
| Testes | 65/65 local e CI (9 novos em `ciphra_tests_golpe`) |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: Hermite com fonte e propriedades | **Pass** | Niemitalo 2001 §6.4 lido (coeficientes conferidos); η = 0 → x0 bit a bit; grau ≤ 2: 1,8e-15; r = 1 → amostra bit a bit |
| AC-2: Voz = oráculo, independente de bloco | **Pass** | 9 casos: 7 com erro 0, r = 0,5 −168 dB, r = 4 −153 dB (limite −100 dB); blocos: max \|Δ\| = 0; fim e fade liberam a voz |
| AC-3: aliasing medido e decidido | **Pass** | SAR 29 dB a 10 kHz (imagens); dobra até 0 dBFS com +12/+24 st; pré-filtro por oitava → ≤ −120 dBFS; fonte 2× → +20 dB. Decisão: **mitigar** |
| AC-4: RT (= AC-RT1, RT2) | **Pass** | 0 alocações (3 fs × 3400 blocos, 4 vozes, Amostra por triplo buffer); noexcept; n ≤ 0 e saída nula; revisão RT aprovada com S3 (RT-10, RT-11) |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `5b81560` | 03-01: planeja a fase 03 |
| Tarefas 1–2 | `e37a8c2` | 03-01: implementa Hermite, Amostra e Voz do GOLPE com oráculo golpe_ref |
| Tarefa 3 | `4e0eb2c` | 03-01: registra auditoria de aliasing da leitura Hermite |
| APPLY-LOG, decisão | `cb2b0ee`, `dd3c7be` | registro do APPLY, decisão de aliasing, CI |

CI: run 42177885660 (`cb2b0ee`), success — ubuntu, macOS e TSan 65/65; `--check` 32 arquivos, 0 divergências; clap-spike falha informativa, como esperado.

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/golpe/Hermite.h` | Criado | Interpolação de 4 pontos |
| `src/core/golpe/Amostra.h` | Criado | Slot fixo, margens, `carregar` |
| `src/core/golpe/Voz.{h,cpp}` | Criado | Voz: leitura, 1 polo TPT, fade |
| `src/core/golpe/README-Golpe.md` | Criado | Equações, equação → linha, tolerâncias, limites |
| `reference/golpe_ref.py` | Criado | Oráculo da voz |
| `reference/gen_golden.py`, `reference/README.md` | Modificado | Saídas `golpe_*`, TOL_GOLPE |
| `tests/golden/golpe_*`, `MANIFEST.json` | Criado / Modificado | 11 golden; `nota_03_01` |
| `tests/test_golpe_{voz,rt}.cpp`, `tests/golpe_teste.h` | Criado | AC-1, AC-2, AC-4 |
| `docs/FONTES.md` | Modificado | Seção "Hermite de 4 pontos" |
| `.paul/phases/03-golpe/03-01-ALIASING.md` + `aliasing/` | Criado | Relatório e scripts |

## Decisões

| Decisão | Motivo | Impacto |
|---|---|---|
| Mitigar aliasing (Carlos) | Dobra cheia em pitch-up; pré-filtro por oitava resolve sem CPU extra | 03-02: `Amostra` com níveis, nível escolhido no disparo, AC-5 novo |
| Posição sem acumulação | Bloco e oráculo idênticos | Custo 1 mult por amostra |
| AMOSTRA_MAX = 2^18 | Golpes de dezenas de ms; 1 MB por slot | Revisar com os níveis (≈ 3,75× se B + C) |

## Desvios

| # | Desvio | Classe |
|---|---|---|
| D1 | `queda_caos_*` restaurados do HEAD (mesmo caso do 02-01) | code |
| D2 | `tests/golpe_teste.h` fora de `files_modified` | code |
| D3 | Scripts da auditoria versionados em `phases/03-golpe/aliasing/` | code |
| D4 | fc ≥ fs/2 desliga o filtro; fade conta durante o atraso | spec (lacuna SPEC §3.6) |
| D5 | Limiar de aliasing proposto sem fonte (dobra ≤ −60 dBFS; SAR ≥ 40 dB até 10 kHz) | spec (lacuna) |

**Impacto total:** nenhum aumento de escopo neste plano; a mitigação foi para o 03-02.

## Revisão RT (parcial, `Voz`)

Aprovado com S3: **RT-10** (estado do 1 polo subnormal em cauda longa → FTZ no adaptador, fase 05) e **RT-11** (tempo de vida da Amostra → política de troca no 03-02). Caixas-pretas: libm.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | Início do APPLY |
| `/rt-safety-reviewer` | ✓ | Tarefa 2 (parcial) |
| `/aliasing-auditor` | ✓ | Tarefa 3 |
| `/plugin-test-harness` | — | Não se aplica (fases 00 e 06) |

Todas as skills obrigatórias aplicáveis foram invocadas ✓.

## Prontidão para o 03-02

**Pronto:** Voz validada; scripts de aliasing prontos para reaplicar ao C++; golden da voz como regressão.

**Preocupações:**
- Níveis por oitava mudam a `Amostra` (memória 3–4×): rever AMOSTRA_MAX e o custo do triplo buffer.
- Lacunas da SPEC §3.6 (corte × v·Peso, ganho, "início ±", troca de Amostra) vão ao checkpoint do 03-02.

**Bloqueios:** nenhum.

---
*Fase: 03-golpe, Plano: 01*
*Concluído: 2026-11-06*
