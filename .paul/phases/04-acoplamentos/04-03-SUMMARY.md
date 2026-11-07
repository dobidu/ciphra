---
phase: 04-acoplamentos
plan: 03
subsystem: dsp-core
tags: [tinta, schroeder, veu, pincel, escrita, crossfade, detector, rt-safety]

requires:
  - phase: 04-acoplamentos
    provides: "BancoBP, EscritaEntalhe (04-01); EscritaSubstituicao, PassaBaixaTPT, ADR-017 aceita (04-02)"
  - phase: 02-tinta
    provides: "BancoOsc, ImageTable, EscritaPositivo"
provides:
  - "ADR-017 implementada: fases de Schroeder na Substituição (calculadas de R); AC-T4 verde com ρ₂ 0,3691"
  - "ADR-018: VÉU causal (DetectorBanda butter(4) como o scipy, RMS_tinta analítico na ImageTable) e PINCEL lento ↔ rápido no Positivo"
  - "tinta::Escrita: tinta.modo com os 4 modos, crossfade de ganho igual de 50 ms, banco BP compartilhado entre Entalhe e Substituição"
  - "RT-09 corrigido (reancoragem preguiçosa do Positivo)"
affects: [04-acoplamentos (04-04 MESA usa a ImageTable; 04-05 FUNDIÇÃO e AC-E1 usam a Escrita), 05-plugin (adaptador chama Escrita; RT-07/14/15/16; teto de Ē)]

tech-stack:
  added: []
  patterns:
    - "Projeto de filtro igual ao do scipy (zpk) com SOS do scipy em golden JSON para o teste"
    - "Um consumidor por triplo buffer; troca de slot detectada pelo endereço de leitura()"
    - "Crossfade verificado contra contrafactuais renderizados em modo fixo"

key-files:
  created: [src/core/tinta/DetectorBanda.h, src/core/tinta/DetectorBanda.cpp, src/core/tinta/Escrita.h, src/core/tinta/Escrita.cpp, reference/veu_ref.py, reference/out/metricas_veu.json, tests/test_tinta_veu.cpp, tests/test_tinta_escrita.cpp, tests/golden/tinta_veu_rosto64_c4_smr-12_p05_0a16s.f32, tests/golden/tinta_veu_detector_sos.json]
  modified: [src/core/tinta/BancoOsc.{h,cpp}, src/core/tinta/ImageTable.{h,cpp}, src/core/tinta/EscritaPositivo.{h,cpp}, src/core/tinta/EscritaSubstituicao.{h,cpp}, src/core/tinta/README-Tinta.md, reference/bancobp_ref.py, reference/substituicao_ref.py, reference/gen_golden.py, reference/README.md, reference/out/metricas_substituicao.json, tests/golden/MANIFEST.json, tests/golden/tinta_substituicao_rosto64_c2_B4_0a16s.f32, tests/test_tinta_substituicao.cpp, tests/test_tinta_rt.cpp, docs/DECISIONS.md, docs/SPEC.md, src/core/CMakeLists.txt, tests/CMakeLists.txt]

key-decisions:
  - "ADR-018 (Carlos): VÉU causal com RMS_tinta global; PINCEL = (1 − p)·E_lento(0,1 Hz) + p·E_rápido(δ/4), só no Positivo"
  - "Crossfade de ganho igual (potência igual daria +2,9 dB)"
  - "Pedido de modo durante a troca: guardado, o último vence"

patterns-established:
  - "Modos isolados ficam como oráculo de equivalência da classe composta"

duration: "~2h"
started: 2026-11-06
completed: 2026-11-06
description: "ADR-017 implementada (AC-T4: ρ₁ 0,8096, ρ₂ 0,3691), VÉU causal e PINCEL no Positivo iguais ao oráculo (−145 dB; ρ a ≤ 0,043 da SPEC §4.5), e tinta::Escrita com os 4 modos e troca de 50 ms sem clique nem salto de nível, bit a bit igual aos modos isolados; evidência só local (CI parado)"
type: Summary
about: "CIPHRA"
---

# Fase 04 Plano 03: Schroeder, VÉU, PINCEL e troca de modo — Summary

**Os quatro modos de escrita agora vivem numa classe só, `tinta::Escrita`, que troca entre eles em 50 ms sem clique e sem salto de nível. A Substituição usa as fases de Schroeder (ADR-017), e o AC-T4 segue verde com a imagem mais oculta (ρ₂ 0,3691). O Positivo ganhou VÉU causal e PINCEL (ADR-018), iguais ao oráculo novo. A evidência é só local (Linux 105/105, TSan local 105/105).**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h |
| Tarefas | 3/3 |
| Testes | 105/105 local; 105/105 TSan local, 0 avisos (2 pulados, issue 00-01 C1); CI não rodou |
| Golden | `gen_golden.py --check`: 37 arquivos, 0 divergências |
| Núcleo sem JUCE | 0 símbolos `juce::` |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: ADR-017 e AC-T4 | **Pass** | Golden −152,4 dB; blocos 1,2e-10. AC-T4 no C++: ρ₁ 0,8096, ρ₂ 0,3691, ΔE −1,92 dB, a ≤ 3e-8 do oráculo. AC-T6: queda de ρ₁ de 0,013 (MP3) e 0,011 (AAC). AC-T3 −130,1 dB |
| AC-2: VÉU e PINCEL | **Pass** | Detector × butter(4) do scipy: −279,8 dB. RMS_tinta C++ = analítico (numérico −4,3e-5). Golden −145,0 dB; blocos 3,7e-9. Nos 9 casos SMR × p, ρ fica a ≤ 1,1e-7 do oráculo. Com p = 1, ρ fica a ≤ 0,043 da SPEC §4.5. Silêncio dá tinta nula |
| AC-3: Escrita = modos isolados | **Pass** | 4 modos × blocos {1, 64, 512, variável}: max \|Δ\| = 0 |
| AC-4: troca de 50 ms | **Pass** | 12 transições, 2400 amostras cada. \|Δy\| na troca / no regime = 0,64–0,65. Excesso de RMS ≤ +0,0001 dB (potência igual daria +2,9 dB). Entalhe ↔ Substituição sem reinício do banco e com crossfade exato. Partida fria até modo BP: −45 a −52 dB em 200–400 ms |
| AC-5: RT | **Pass** (só Linux) | 0 alocações com trocas de modo e de tabela e nulos; 0 subnormais em 60 s com FTZ off. Custo com 2 canais e R = 128: Substituição 394 ns, Positivo 96 ns, troca contínua 492 ns por amostra (2,4 %) |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `c96ec10` | 04-03: planeja ADR-017, VÉU causal, PINCEL e troca de modo com crossfade |
| Tarefa 1 | `e8d75cf` | 04-03: implementa fases de Schroeder na Substituição (ADR-017) e remede AC-T4 |
| Tarefa 2 | `9da1274` | 04-03: implementa VÉU causal e PINCEL no Positivo (ADR-018) |
| Tarefa 3 | `917e79d` | 04-03: implementa tinta::Escrita com tinta.modo e crossfade de 50 ms |
| APPLY-LOG | `cdf3733` | 04-03: registra APPLY-LOG e atualiza STATE |

**CI:** o push terminou em `startup_failure`, como desde `b4db33c`.

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/tinta/Escrita.{h,cpp}` | Criado | tinta.modo, crossfade, núcleo BP compartilhado, VÉU aquecido |
| `src/core/tinta/DetectorBanda.{h,cpp}` | Criado | Detector do VÉU: butter(4) passa-banda, LPs δ/4 e 0,1 Hz |
| `src/core/tinta/EscritaPositivo.{h,cpp}` | Modificado | VÉU/PINCEL (`ligarVeu`, `setVeu`, `setPincel`), `observar`, reancoragem preguiçosa (RT-09) |
| `src/core/tinta/ImageTable.{h,cpp}` | Modificado | `rmsTinta` analítico; `fasesSchroeder` |
| `src/core/tinta/BancoOsc.{h,cpp}` | Modificado | `configurar` com fases explícitas |
| `src/core/tinta/EscritaSubstituicao.{h,cpp}` | Modificado | Fases de Schroeder (ADR-017) |
| `reference/veu_ref.py`, `reference/out/metricas_veu.json` | Criado | Oráculo causal do VÉU/PINCEL e métricas |
| `reference/bancobp_ref.py`, `substituicao_ref.py`, `gen_golden.py`, `README.md` | Modificado | `fases_schroeder`, métricas com Schroeder, golden novos |
| `tests/test_tinta_veu.cpp`, `tests/test_tinta_escrita.cpp` | Criado | AC-2, AC-3, AC-4 |
| `tests/test_tinta_substituicao.cpp`, `tests/test_tinta_rt.cpp` | Modificado | AC-1 (constantes novas, `fasesSchroeder`); AC-5 |
| `docs/DECISIONS.md`, `docs/SPEC.md`, `README-Tinta.md` | Modificado | ADR-018; §4.3/§4.4; equações 24–28 e números |

## Desvios

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | Crossfade de ganho igual, e não "potência igual" como dizia o texto da opção | spec (plano) | Previsto e medido: potência igual daria +2,9 dB no meio da troca |
| D2 | Pedido durante a troca: guardado, o último vence (o plano dizia "a partir do estado misturado") | code | Mais simples; nunca há três modos ao mesmo tempo |
| D3 | `EscritaPositivo::observar` (API nova) | code | VÉU aquecido fora do Positivo |
| D4 | RT-09 corrigido aqui | code | A Escrita tornava o RT-09 caminho normal (até 256 trig por amostra com blocos de 1) |
| D5 | `queda_caos_*` restaurados de HEAD | code | Como nos planos anteriores |
| D6 | Golden `tinta_veu_detector_sos.json` | code | SOS do scipy para o teste do detector |
| D7 | Detector sobre a média dos canais | spec (ADR-018) | Registrado na ADR |

## Revisão RT (parcial)

`/rt-safety-reviewer` em `Escrita::process` e `EscritaPositivo::process` com VÉU: **aprovado com S3**.
- RT-09 corrigido.
- RT-16 é novo: os setters da Escrita seguem o mesmo contrato de RT-07/RT-14.
- RT-15 vale também para a Escrita.
- Caixas-pretas: libm e `std::complex`.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | DetectorBanda, VÉU/PINCEL, Escrita; README com equações 24–28 |
| `/rt-safety-reviewer` | ✓ | Revisão parcial no APPLY-LOG; achou o RT-09 no caminho normal |
| `/aliasing-auditor` | n/a | Só filtros lineares e ganho lento |

Todas as skills obrigatórias aplicáveis foram invocadas ✓.

## Para a escuta (AC-E1, 04-05)

- E_lento em 0,1 Hz `[recomendação]`: com p = 0 o VÉU leva alguns segundos para assentar depois de silêncio.
- Partida fria Positivo/Desligada → modo BP: cerca de 200 ms até −45 dB. Se incomodar, a alternativa é deixar o banco sempre ativo (~+200 ns/amostra no Positivo).

## Prontidão para o 04-04

**Pronto:** a TINTA está completa no núcleo, com os modos, VÉU, PINCEL e a troca; `Escrita` é o ponto único para o adaptador.

**04-04:** Caos + MESA (AC-Q5, AC-Q6). Antes do AC-Q5/Q6, revisar os moldes Caos do oráculo, que não são monotônicos em e_base.

**Bloqueio:** CI do GitHub Actions parado.

---
*Fase: 04-acoplamentos, Plano: 03*
*Concluído: 2026-11-06*
