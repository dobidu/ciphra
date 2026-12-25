---
phase: 05-plugin
plan: 05
subsystem: análise (núcleo) + medidor ao vivo (thread) + plugin
tags: [margem, nmr, peaq, legibilidade, rho, fft, medidor, seqlock, fifo-spsc, triplo-buffer, ac-l3]
requires:
  - phase: 04-acoplamentos
    provides: "04-07: oráculo mascaramento_ref.py (NMR do PEAQ básico, Kabal 2003); AC-T4 (ρ₁/ρ₂ da Substituição)"
  - phase: 05-plugin
    provides: "05-01 a 05-04: adaptador, sidechain, relógio da imagem (ADR-026), FUNDIÇÃO no plugin"
provides:
  - "analise:: no núcleo: Fft (radix-2 + FftTabelada), Legibilidade (ρ₁/ρ₂ por posição da imagem), Margem (NMR M/C, p5, fração; ADR-028)"
  - "medidor::Medidor: thread própria, FIFO SPSC de pedaços de 256, anel de 8 s, cálculo a cada 0,5 s, números por seqlock"
  - "FUNDIÇÃO publica a ImageTable também num segundo triplo buffer (leitor = Medidor)"
  - "plugin: médias portador/saída, posição da imagem, liga/desliga pelo editor (contagem)"
  - "golden analise_margem_par.json e analise_rho_janela.json; oráculo reference/analise_ref.py"
affects: [05-06 (UI do medidor: mostrar números, "medindo" após troca de CHAVE), 06 (AC-P1 com Medidor; RT-27/28), M5 (recalibração medida pelo Medidor)]
tech-stack:
  added: []
  patterns: ["dois quadros reais por FFT complexa (simetria hermitiana)", "seqlock sobre atômicos lock-free para números UI ← thread", "mesmo produtor publica em dois triplos buffers (um leitor por buffer)", "liga/desliga de thread pelo ctor/dtor do editor com contador"]
key-files:
  created: [src/core/analise/Fft.h, src/core/analise/Legibilidade.h, src/core/analise/Legibilidade.cpp, src/core/analise/Margem.h, src/core/analise/Margem.cpp, src/core/analise/README-Analise.md, src/medidor/Medidor.h, src/medidor/Medidor.cpp, src/medidor/CMakeLists.txt, reference/analise_ref.py, tests/test_analise.cpp, tests/test_medidor.cpp, tests/test_plugin_medidor.cpp, tests/golden/analise_margem_par.json, tests/golden/analise_rho_janela.json, .paul/phases/05-plugin/05-05-RT-REPORT.md]
  modified: [reference/gen_golden.py, tests/golden/MANIFEST.json, tests/espectro_teste.h, tests/plugin_teste.h, tests/CMakeLists.txt, src/core/CMakeLists.txt, src/core/tinta/Escrita.h, src/fundicao/Fundicao.h, src/fundicao/Fundicao.cpp, src/plugin/Ponte.h, src/plugin/Ponte.cpp, src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/CMakeLists.txt, src/plugin/README-Plugin.md, CMakeLists.txt, docs/SPEC.md]
key-decisions:
  - "Saída para o Medidor antes do ganho de saída (D3): o ganho não conta como ruído na Margem"
  - "Desligamento no dtor do editor: editorBeingDeleted não é virtual no JUCE 9.0.5"
  - "Thread atrasada calcula só a janela mais nova; lacuna no fluxo reinicia a janela"
  - "Margem só a 48 kHz (Kabal §2.1); noutra fs inválida [pendente: reamostrar]"
patterns-established:
  - "Oráculo de janela em reference/analise_ref.py; golden novos juntados ao MANIFEST sem tocar os antigos"
  - "Testes de thread esperam quietude e usam o fimJanela publicado, nunca o total tocado"
duration: "~5h"
started: 2026-12-25
completed: 2026-12-25
description: "Margem de mascaramento e ρ₁/ρ₂ portados para C++ (|Δ| ~1e-13 dB e ~1e-8 contra os oráculos) e medidos ao vivo numa thread própria com janela de 8 s, iguais ao offline, sem alocação nem efeito no áudio"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 05: Margem e ρ em C++, medidor ao vivo

**A Margem de mascaramento (NMR do PEAQ básico) e a Legibilidade/Ocultação (ρ₁, ρ₂) agora existem em C++ no núcleo, iguais aos oráculos Python. O plugin as mede ao vivo numa thread própria, sobre uma janela deslizante de 8 s recalculada a cada 0,5 s (ADR-028). Os números publicados são idênticos ao cálculo offline da mesma janela; o audio thread não aloca, não espera, e a saída fica bit a bit igual com o Medidor ligado.**

## Desempenho
| Métrica | Valor |
|---|---|
| Tarefas | 3/3 (todas PASS no qualify) |
| Commits | `0ea76f8` (PLAN + ADR-028), `4d0cea9` (T1), `1009229` (T2), `2621a38` (T3 + APPLY) |
| Testes | 161/161; TSan: núcleo + Medidor 135/135, plugin 20 + 2 pulados, CIPHRA-Q 4/4, 0 avisos; golden 0 divergências; build 0 avisos |
| Custo `[medido]` (WSL2) | janela de 8 s 67 ms (meta < 100 ms); `empurrar(512)` pior 1,6 µs; processBlock ~110 µs com ou sem Medidor |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 Margem em C++ = oráculo | **Pass** | NMR máx. por quadro Δ 9e-14 dB (M) / 1,3e-13 dB (C); por banda 3,2e-7 / 2,8e-12 dB; totais Δ 7e-15; RelDistFrames Δ 0; autoteste do oráculo repetido |
| AC-2 ρ₁/ρ₂ em C++ = oráculo | **Pass** | Imagem inteira Δ −3,2e-8 / −2,7e-8 contra o AC-T4 (0,8096 / 0,3691); janela de 8 s Δ ~1e-16, contagens exatas. ρ₂ com hop N2/4 (D2) |
| AC-3 Medidor ao vivo (AC-L3) | **Pass** | 20 s no plugin: ρ₁ 0,8346, ρ₂ 0,3467, p5 −45,89 dB, fração 0,7647 = offline (tol. ±0,02 / ±1 dB / ±0,02); 0 alocações; desligado não calcula; FIFO cheia descarta e conta sem afetar o áudio |
| AC-4 Tempo real e threads | **Pass** | TSan 0 avisos (núcleo, Medidor, plugin, Q); RT aprovado com S3 (`05-05-RT-REPORT.md`) |

Skill audit: dsp-implementer, plugin-test-harness e rt-safety-reviewer (required) invocadas ✓; aliasing-auditor não se aplica (sem não linearidade nem reamostragem nova).

## Realizações
- **AC-L3 fechado de ponta a ponta:** o plugin mostra (via API; UI no 05-06) o quanto a imagem é legível com a CHAVE, o quanto fica oculta sem ela e o quanto a tinta é audível.
- **Porta fiel do PEAQ básico**, com tabela equação → linha em `README-Analise.md`; a pendência "Margem em C++" do STATE fechou.
- **Custo da janela 163 → 67 ms** por FFT com tabela e dois quadros reais por FFT complexa.
- Medida coerente com a ADR-021: no par golden a Margem p5 é −41,95 dB e 70 % dos quadros perturbados (tinta audível).

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-028 (Carlos, no PLAN) | Janela de 8 s / 0,5 s; p5 + fração na pior variante; thread ligada com o editor | AC-L3 |
| Saída antes do ganho de saída (D3) | Com ganho ≠ 0 dB a Margem contaria o ganho como ruído | Guarda disparada → Medidor recebe silêncio |
| Medidor desligado não copia nada (D5) | Custo zero com o editor fechado | Nada a drenar no audio thread |
| Só a janela mais nova quando atrasado | Medida ao vivo; FIFO com 5,5 s de folga | Menos cálculos que passos quando drenado rápido (testes ajustados) |

## Desvios
| Tipo | Quant. | Impacto |
|---|---|---|
| Arquivos fora de `files_modified` | 2 (D1 `analise_ref.py`; D7 Escrita/Ponte/plugin_teste/CIPHRAProcessor.h) | Mínimos, sem mudar o áudio |
| Método | 5 (D2 hop N2/4; D3 antes do ganho; D4 dtor do editor; D6 ⌊p + 1e-9⌋; D8 pedaços de 256) | Seguem AC-T4, API do JUCE e FifoSpsc |
| Escopo | 1 (D5 desligado sem cópia) | Melhor que o planejado |
| Correções de teste no qualify | 3 (contagem de cálculos; segfault de estáticos do JUCE; fim de janela no TSan) | Nenhuma no código entregue |

Detalhe em `05-05-APPLY-LOG.md`.

### Itens adiados
- Margem a fs ≠ 48 kHz (reamostrar) `[pendente]` → 05-06/06.
- N1 do Medidor é o pedido na Ponte: na troca de CHAVE a medida mistura por até uma janela → UI do 05-06 mostra "medindo".
- RT-27 (Pedaco zera 2 KB) e RT-28 (`numeros()` nunca no audio thread) → fase 06.

## Prontidão para o próximo plano
**Pronto:**
- `CIPHRAProcessor::numerosMedidor()` e `ligarMedidor()` prontos para a UI.
- Próximo: **05-06** — UI base com temas B (Fósforo) e A (Caderno) (ADR-022), incluindo o mostrador do medidor.

**Preocupações:**
- Custo e TSan só locais (WSL2); CI parado. AC-P1 com o Medidor ligado na fase 06.

**Bloqueios:** nenhum.

---
*Fase: 05-plugin, plano: 05 · Concluído: 2026-12-25*
