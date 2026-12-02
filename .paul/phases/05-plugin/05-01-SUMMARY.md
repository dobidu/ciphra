---
phase: 05-plugin
plan: 01
subsystem: plugin (adaptador JUCE)
tags: [juce, apvts, midi, estado, rt-safety, tsan]
requires:
  - phase: 04-acoplamentos
    provides: "núcleo completo (QUEDA, GOLPE, TINTA) e FUNDIÇÃO com pedir*/bombear/carregar*"
provides:
  - "CIPHRA VST3/AU/Standalone tocando a cadeia inteira, com o editor genérico"
  - "APVTS com os 42 IDs de PARAMS (Parametros.*) e ponte por bloco (Ponte.*)"
  - "MIDI out com orçamento R3a e note-off independente de bloco"
  - "estado v1 'CPHS' bit-exato com imagem e amostra (ADR-023), migrador v0"
  - "testes de plugin: ciphra_tests_plugin (10 casos)"
affects: [05-02 (CIPHRA-Q, sidechain, proteções da tinta), 05-03 (medidor), 05-04 (editor), 06 (validadores)]
tech-stack:
  added: [juce_add_binary_data (CiphraDados)]
  patterns: ["ponte por bloco: atômicos → setters no audio thread; F → pedido à FUNDIÇÃO", "teste que lê docs/PARAMS.md como fonte normativa", "estado com fonte inteira em float32 gzip"]
key-files:
  created: [src/plugin/Parametros.h, src/plugin/Parametros.cpp, src/plugin/Ponte.h, src/plugin/Ponte.cpp, src/plugin/Estado.h, src/plugin/Estado.cpp, src/plugin/README-Plugin.md, tests/plugin_teste.h, tests/test_plugin_params.cpp, tests/test_plugin_process.cpp, tests/test_plugin_estado.cpp]
  modified: [src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/CMakeLists.txt, tests/CMakeLists.txt, docs/DECISIONS.md, docs/SPEC.md, docs/PARAMS.md]
key-decisions:
  - "ADR-023: estado em float32 gzip + padrões embutidos (D1, D2)"
  - "Note-off em off+1 absoluto; pendente sai na amostra 0 do bloco seguinte [recomendação]"
  - "Orçamento de MIDI out = 2048 B fixos (wrappers) − MIDI in; capacidade do juce::Array não é pública"
duration: "~3h (com uma interrupção por travamento da máquina)"
started: 2026-12-01
completed: 2026-12-01
description: "Adaptador JUCE do CIPHRA: APVTS de PARAMS, ponte por bloco, cadeia do núcleo igual ao ciphra_render (≤ 1e-6), MIDI out independente de bloco e estado bit-exato (ADR-023); 126/126, TSan 0 avisos, RT aprovado com S3"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 01: adaptador, APVTS e estado

**O plugin CIPHRA toca o núcleo inteiro.**
- Os 42 parâmetros de PARAMS ficam automatizáveis.
- O áudio fica a ≤ 1e-6 do `ciphra_render`, e o MIDI out é idêntico em qualquer tamanho de bloco.
- O estado recarrega bit-exato com imagem e amostra.
- Não há alocação no `processBlock`, e o TSan não deu nenhum aviso.

## Desempenho
| Métrica | Valor |
|---|---|
| Duração | ~3h (máquina travou na verificação; trabalho conferido e retomado) |
| Tarefas | 3/3 |
| Commits | `f2df3e4` (PLAN + ADR-022), `2362827` (T1/T2), `faceaf0` (T3, WIP), `a696936` (RT-18/19 + APPLY) |
| Testes | 126/126 (116 do núcleo + 10 do plugin, 288 mil asserções no plugin) |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 APVTS espelha PARAMS | **Pass** | Teste lê `docs/PARAMS.md`: 42 IDs com tipo, faixa, padrão e **nome**; nada a mais; bypass = `getBypassParameter`; ponte limita c e B ao δ/2 e conta |
| AC-2 Igual ao núcleo e independente de bloco | **Pass** | Blocos 1, 7, 64, 512 e 4096: erro ≤ 1e-6 relativo ao `ciphra_render`, L = R, MIDI out idêntico; 2048 B respeitados com descarte contado |
| AC-3 Contratos e RT | **Pass** | 0 amostras, 0 canais, sem prepare, bloco > maxBlock (silêncio), playhead vazio, parcial ou em loop, bloco variável; 0 alocações em 4 modos × voz on/off com troca F/G/SB e Caos; TSan 0 avisos |
| AC-4 Estado (AC-F2) | **Pass** | Saída e MIDI bit-exatos depois de recarregar (imagem 100×80, amostra a 44,1 kHz, Positivo, parâmetros alterados); vazio, truncado, esquema futuro e lixo não aplicam nada; v0 → v1 |
| AC-5 Revisão RT | **Pass** | `05-01-RT-REPORT.md`: aprovado com S3; RT-18/19 corrigidos; 9 contratos herdados fechados |

Skill audit: `/plugin-test-harness` e `/rt-safety-reviewer` (required) carregados antes da Task 1 ✓.

## Realizações
- **Ponte por bloco.**
  - **Parâmetros G e SB:** cópia trivial a cada bloco.
  - **Setters da TINTA:** só quando mudam, com nova tentativa se recusados.
  - **Parâmetros F:** viram pedido à FUNDIÇÃO só quando mudam.

  Os contratos RT-06/07/13/14/16/17 ficam cumpridos por construção.
- **Teste normativo.** O teste do AC-1 lê o próprio `docs/PARAMS.md`: qualquer divergência futura entre documento e código falha no CI.
- **Bugs que só apareceriam no host, pegos antes:**
  - nomes com acento em mojibake;
  - MIDI out dependente do tamanho de bloco;
  - lixo no buffer fora do contrato.

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-023 (D1/D2, Carlos no PLAN) | AC-F2 bit-exato; PNG/FLAC re-quantizam | SPEC §6; nota em PARAMS |
| Note-off em off + 1 absoluto, pendente no bloco seguinte | Independência de bloco (AC-Q2) | `[recomendação]`, revisitar com testes em host (AC-Q7) |
| MIDI out: 2048 B fixos − MIDI in | Capacidade do `juce::Array` não é pública; 2048 conferido nos wrappers | Standalone sem reserva (RT-21) |
| `queda.duracao` = posição u; tercinas 1/8T, 1/16T, 1/32T | Um ID estável com duas leituras (PARAMS) | `[recomendação]` |
| Teto de c e B = δ viável/2 (SPEC §4.2) | É o que a Escrita aceita | — |

## Desvios
| Tipo | Quant. | Impacto |
|---|---|---|
| Correções no qualify | 8 | Essenciais: teto δ, UTF-8, PIC, capacidade MIDI, note-off, includes de teste, RT-18, RT-19 |
| Escopo | 1 | `tinta.inicio`/`tinta.loop` no APVTS sem efeito (núcleo sem âncora de coluna) → 05-02 |
| Adiados | 3 | RT-20 → 05-02; RT-21 → 06; avisos de headers do núcleo sob flags JUCE (C1) → 05-02 |

## Prontidão para o próximo plano
**Pronto:**
- Plugin carregável com estado.
- Base de testes de plugin: `novoPronto`, `tocar`, `definir`, `esperarFundicao`.

**Preocupações:**
- Standalone sem reserva de MIDI (RT-21).
- Fórmula de compasso fixa em 4/4.
- Note-off de 1 amostra: aceitação por host a ver no AC-Q7.

**Bloqueios:** nenhum. O 05-02 decide NOTA_TRANSPORTE e o BPM sem host.

---
*Fase: 05-plugin, plano: 01 · Concluído: 2026-12-01*

> **Errata (2026-12-01, plano 05-04):** a afirmação "sem avisos nos arquivos do plugin" estava errada. O filtro usado (`grep 'warning: .*src/plugin'`) nunca casava, porque o GCC imprime o caminho antes de "warning:". Havia 58 avisos (`-Wfloat-equal`, `-Wsign-conversion`) sob as flags do JUCE, corrigidos no 05-04 (ver `05-04-APPLY-LOG.md`).
