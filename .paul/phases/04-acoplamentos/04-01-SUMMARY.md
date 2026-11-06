---
phase: 04-acoplamentos
plan: 01
subsystem: dsp-core
tags: [tinta, banco-bp, svf-tpt, entalhe, denormais, ac-rt4, rt-safety]

requires:
  - phase: 02-tinta
    provides: "ImageTable, Colunas, EscritaPositivo, métrica ρ em C++ (espectro_teste.h)"
  - phase: 03-golpe
    provides: "Portador (rolo da QUEDA + GOLPE) usado por tinta_ref.rolo_portador"
provides:
  - "tinta::BancoBP: R ≤ 128 passa-bandas SVF TPT em double, BP normalizado (ganho 1 em f_r), até 2 canais, proteção anti-denormal por limiar"
  - "tinta::EnvelopeColunas: pontos de controle do envelope compartilhados por Positivo e Entalhe"
  - "tinta::EscritaEntalhe: y = x − Σ E_r·BP_r(x), in-place, independente de bloco"
  - "reference/bancobp_ref.py e golden de 16 s (portador e Entalhe)"
  - "AC-RT4 verde: 0 estados subnormais com FTZ desligado"
affects: [04-acoplamentos (04-02 Substituição usa amostraPorLinha; 04-03 troca de modo com fade), 05-plugin (RT-14, RT-15)]

tech-stack:
  added: []
  patterns:
    - "Oráculo com a mesma H(z) do SVF TPT (bilinear pré-distorcida em f_r) e verificação por biquad DF2T em double no teste"
    - "Critério de denormais determinístico (contagem de estados subnormais), não por tempo de bloco"

key-files:
  created: [src/core/tinta/BancoBP.h, src/core/tinta/BancoBP.cpp, src/core/tinta/EnvelopeColunas.h, src/core/tinta/EscritaEntalhe.h, src/core/tinta/EscritaEntalhe.cpp, reference/bancobp_ref.py, tests/test_tinta_bancobp.cpp, tests/test_tinta_entalhe.cpp, tests/golden/tinta_portador_0a16s.f32, tests/golden/tinta_entalhe_rosto64_c2_B4_0a16s.f32]
  modified: [src/core/tinta/EscritaPositivo.h, src/core/tinta/EscritaPositivo.cpp, src/core/tinta/README-Tinta.md, src/core/CMakeLists.txt, reference/gen_golden.py, reference/README.md, tests/golden/MANIFEST.json, tests/CMakeLists.txt, tests/test_tinta_rt.cpp]

key-decisions:
  - "Largura de −3 dB verificada contra a previsão da bilinear; B é a banda do protótipo analógico (Q = f_r/B, como gravura_ref)"
  - "Anti-denormal por limiar 1e-30 no fim do bloco; offset DC da base 13 §5 não serve a BP"
  - "AC-RT4 julgado pela contagem de subnormais; tempo de bloco só informativo (WSL bimodal)"

patterns-established:
  - "Troca de linhas ou de B reinicia o banco (descontinuidade registrada como RT-15, fade na fase 05)"

duration: "~2h"
started: 2026-11-06
completed: 2026-11-06
description: "Banco BP SVF TPT em double e modo Entalhe iguais ao oráculo novo (−218,9 dB por linha; Entalhe −152,0 dB), AC-RT4 verde com proteção por limiar (0 subnormais com FTZ off), 0 alocações, 202/326 ns por amostra; evidência só local (CI parado)"
type: Summary
about: "CIPHRA"
---

# Fase 04 Plano 01: banco BP, Entalhe e AC-RT4 — Summary

**O banco de passa-bandas SVF TPT em double e o modo Entalhe estão implementados e batem com o oráculo novo `bancobp_ref.py`. O AC-RT4 passa: com a proteção por limiar não sobra nenhum estado subnormal, mesmo com FTZ desligado. A evidência é só local (Linux 87/87, TSan local 87/87), porque o CI continua em `startup_failure`.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h |
| Tarefas | 2/2 |
| Testes | 87/87 local; 87/87 TSan local (clang 18), 0 avisos; CI não rodou |
| Golden | `gen_golden.py --check`: 34 arquivos, 0 divergências |
| Núcleo sem JUCE | `nm \| grep -c juce::` = 0 |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: BancoBP igual ao oráculo | **Pass** (critério de largura ajustado, D1) | 64 linhas × fs {44,1; 48; 96} kHz × B {1; 4; δ/2}: pior −218,9 dB por linha (limite −100). \|ganho − 1\| ≤ 3,6e-8 em f_r. Largura de −3 dB: ≤ 0,012 % da previsão da bilinear; até 4,7 % acima do B nominal. Diferença para o `iirpeak` de gravura_ref ≈ −30 dB (registrada) |
| AC-2: Entalhe igual ao golden | **Pass** | −152,0 dB contra o golden de 16 s (limite −100). Blocos {1, 7, 64, 4096, variável}: max \|Δ\| = 0. ρ₁ = 0,5419 e ρ₂ = −0,0033 (sinal invertido), Δ ≤ 4e-8 do oráculo. AC-T3 (Positivo) verde depois da extração do EnvelopeColunas |
| AC-3 (= AC-RT4): denormais | **Pass** (critério determinístico, D2) | Impulso + 60 s, R = 128, 2 fs × 3 B, FTZ off. Sem proteção: 256/256 estados subnormais (B ≥ 4), pior janela 238–251 µs. Com proteção: 0 subnormais em todos os casos, pior janela ≤ 139 µs (teto do ruído do WSL ≈ 138 µs) |
| AC-4: RT e custo | **Pass** (só Linux) | 0 alocações (3 fs × 1/2 canais, troca de tabela, io nulo, canal nulo, n = 0). `noexcept` com `static_assert`. 2 canais: 202 ns/amostra (R = 64, 0,97 % de um núcleo a 48 kHz) e 326 ns/amostra (R = 128, 1,56 %) |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `39224e8` | 04-01: planeja a fase 04 (5 planos) e escreve o 04-01 |
| Tarefas 1–2 | `8314cc8` | 04-01: implementa banco BP SVF TPT, modo Entalhe e proteção anti-denormal |
| README da referência | `9bf5de2` | 04-01: registra bancobp_ref no README da referência |

**CI:** o push de `paul/04-01` terminou em `startup_failure`, como todos os runs desde `b4db33c`.

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/tinta/BancoBP.{h,cpp}` | Criado | SVF TPT por linha, `amostraPonderada`, `amostraPorLinha`, `limparEstadosPequenos`, `estadosSubnormais` |
| `src/core/tinta/EnvelopeColunas.h` | Criado | Envelope de controle (grade absoluta de 32 amostras) extraído do Positivo |
| `src/core/tinta/EscritaEntalhe.{h,cpp}` | Criado | Modo Entalhe; B_eff = min(B, δ/2); banco reiniciado quando mudam linhas ou B |
| `src/core/tinta/EscritaPositivo.{h,cpp}` | Modificado | Usa `EnvelopeColunas`; saída idêntica |
| `src/core/tinta/README-Tinta.md` | Modificado | Equações 16–19, tabela equação → linha, números medidos |
| `reference/bancobp_ref.py` | Criado | `sos_bp`, `banco_bp`, `env_colunas`, `entalhe` |
| `reference/gen_golden.py`, `reference/README.md`, `tests/golden/MANIFEST.json` | Modificado | Golden de portador e Entalhe; tolerâncias −140 dB e −100 dB; `nota_04_01` |
| `tests/test_tinta_bancobp.cpp`, `tests/test_tinta_entalhe.cpp` | Criado | AC-1, AC-2 |
| `tests/test_tinta_rt.cpp` | Modificado | AC-3 (FtzEscopo x86/arm64, contagem de subnormais) e AC-4 |

## Desvios

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | Largura de −3 dB comparada com a previsão da bilinear (±0,5 %), não com B ± 2 % | spec (plano) | A convenção Q = f_r/B da referência fica; a banda digital é até 4,7 % mais larga na linha de cima a 44,1 kHz |
| D2 | AC-RT4 por contagem de subnormais (= 0), não por "tempo ≤ 2×" | spec (plano) | O tempo por bloco no WSL é bimodal (65/138 µs) sem relação com denormais. Tempo registrado como informativo; o p99,9 é do AC-P1 (fase 06) |
| D3 | Proteção por limiar 1e-30 no fim do bloco, não offset DC de −200 dB (base 13 §5) | code (plano) | O BP tem zeros em DC e em Nyquist; o offset não sustenta o estado. Custo R × 2 comparações por bloco |
| D4 | Teste de denormais também com B = 4 e δ/2 | spec (plano) | Com B = 1 o estado não chega a subnormal em 60 s |
| D5 | `BancoBP::estadosSubnormais` (diagnóstico) | code | Evidência do AC-RT4 |
| D6 | `queda_caos_*` restaurados de HEAD; MANIFEST com `nota_04_01` | code | Mesmo caso do 02-01 D3 (~1e-14 por regeneração) |

## Revisão RT (parcial)

Aplicada a skill `/rt-safety-reviewer` em `EscritaEntalhe::process`. Resultado: **aprovado com S3**. Caixas-pretas: libm (`tan`, `cos`, `floor`). O relatório da fase será feito no 04-05.

- **RT-14 [S3]:** `setColunasPorS` e `setBanda` gravam campos não atômicos. Contrato: chamar só no audio thread (padrão do RT-07).
- **RT-15 [S3]:** troca de linhas ou de B reinicia os filtros. Isso gera descontinuidade audível e faz R × `tan` no audio thread, sem alocação. Será resolvido com o fade de 50 ms na fase 05, como o RT-08.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | Banco BP e Entalhe (README com equação → linha, custo e tolerâncias) |
| `/rt-safety-reviewer` | ✓ | Revisão parcial no APPLY-LOG |
| `/aliasing-auditor` | n/a | Sem não linearidade nem reamostragem nova (filtros lineares) |

Todas as skills obrigatórias aplicáveis foram invocadas ✓.

## Prontidão para o 04-02

**Pronto:**
- `BancoBP::amostraPorLinha` entrega a saída de cada linha para a Substituição.
- `EnvelopeColunas` é compartilhado.
- O portador de 16 s está em golden.

**Por fazer no 04-02:**
- Substituição: y = x − Σ BP_r(x) + √2·Ē·Σ E_r·sin(2π·f_r·n/fs + φ_r), com Ē = envelope RMS médio das saídas BP (passa-baixa ≤ δ/4) (SPEC §4.4).
- AC-T4: ρ₁ ≥ 0,78, ρ₂ ≤ 0,50, |ΔE banda| ≤ 3 dB (portador de rolos planos e = 0,8, B = 4 Hz, c = 2).
- AC-T6 (informativo no M2): queda de ρ₁ em MP3 e AAC a 128k, com ffmpeg.
- Remedir ρ₂ com fases de Schroeder sob portador (pendência da fase 02).

**Bloqueio:** CI do GitHub Actions parado; sem evidência de macOS.

---
*Fase: 04-acoplamentos, Plano: 01*
*Concluído: 2026-11-06*
