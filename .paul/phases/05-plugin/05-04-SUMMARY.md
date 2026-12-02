---
phase: 05-plugin
plan: 04
subsystem: plugin (CIPHRA-Q, MIDI out) + higiene de build
tags: [ciphra-q, midi-fx, saida-midi, rt-20, avisos, float-equal]
requires:
  - phase: 05-plugin
    provides: "05-01 a 05-03: adaptador, ponte, estado, tempo da tinta"
provides:
  - "CIPHRA-Q (Lavd/CphQ, MIDI FX, VST3; AU no macOS) com 21 parâmetros (ADR-027)"
  - "plugin::SaidaMidi comum aos dois alvos; RT-20 fechado"
  - "criarParametros/criarLayoutQ; ponte com padrões para parâmetros ausentes"
  - "build sem nenhum aviso nosso (comum::igualExato)"
  - "NOTA_TRANSPORTE 36 e BPM 120 (ADR-024) aplicados"
affects: [05-06 (UI do Q, quadro E6), 06 (auval, hosts reais, RT-21, RT-26)]
tech-stack:
  added: []
  patterns: ["fonte única de parâmetros filtrada por alvo", "igualdade exata intencional por função com aviso desligado só ali", "um executável de teste por target JUCE"]
key-files:
  created: [src/plugin/SaidaMidi.h, src/plugin/SaidaMidi.cpp, src/plugin/CIPHRAQProcessor.h, src/plugin/CIPHRAQProcessor.cpp, src/core/comum/Exato.h, tests/test_plugin_q.cpp, tests/params_md.h, .paul/phases/05-plugin/05-04-RT-REPORT.md]
  modified: [src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/Parametros.h, src/plugin/Parametros.cpp, src/plugin/Ponte.h, src/plugin/Ponte.cpp, src/plugin/Estado.cpp, src/plugin/CMakeLists.txt, src/core/queda/Agendador.h, src/core/queda/README-Queda.md, src/core/tinta/BancoBP.h, src/core/tinta/DetectorBanda.h, src/core/tinta/EnvelopeColunas.h, src/core/tinta/ImageTable.h, src/core/tinta/Colunas.h, tests/*, docs/SPEC.md, docs/USAGE.md, src/plugin/README-Plugin.md]
key-decisions:
  - "ADR-027: CphQ, \"CIPHRA-Q\", 21 parâmetros; avisos corrigidos no núcleo, sem SYSTEM"
duration: "~3h"
started: 2026-12-01
completed: 2026-12-01
description: "CIPHRA-Q como MIDI FX com MIDI out idêntico ao QUEDA do núcleo; saída MIDI comum com notas liberadas em bypass (RT-20); build sem avisos, com errata dos planos 05-01 a 05-03"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 04: CIPHRA-Q e MIDI

**Foi criado o segundo alvo, o CIPHRA-Q: só MIDI, para tocar qualquer sampler com o rolo físico. O MIDI out dele é idêntico ao do QUEDA do núcleo. Os dois alvos usam o mesmo código de saída MIDI, e nenhuma nota fica presa em bypass. O build passou a sair sem avisos, e uma afirmação errada dos planos anteriores foi corrigida.**

## Desempenho
| Métrica | Valor |
|---|---|
| Tarefas | 3/3 |
| Commits | `fe3f8f1` (PLAN + ADR-027), `79b6403` (T1), `a7761a4` (T2), `ec54383` (T3 + APPLY) |
| Testes | 145/145; TSan: núcleo 122/122, plugin 19 casos, CIPHRA-Q 4 casos, 0 avisos; golden 0 divergências |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 SaidaMidi comum, RT-20 | **Pass** | Testes do 05-01 ao 05-03 inalterados; note-off pendente sai em bypass, pelo parâmetro e por `processBlockBypassed`, nos dois alvos, com 0 alocações |
| AC-2 CIPHRA-Q, 21 parâmetros, MIDI FX | **Pass** | 21 IDs = PARAMS filtrado; nome, faixa, padrão e passos iguais aos da lista validada; `isMidiEffect`; 0 canais |
| AC-3 MIDI out = QUEDA do núcleo | **Pass** | Idêntico a `Agendador` + `SaidaMidi` de referência em blocos de 1, 64, 512 e variáveis; nota 36 no Transporte; estado; 0 alocações |
| AC-4 Sem aviso | **Pass** | 58 → 0 avisos em `src/`, `tests/` e `tools/`; golden e testes intactos |
| AC-5 Revisão RT | **Pass** | Aprovado com S3; RT-20 fechado; RT-26 aberto (memória) |

Skill audit: rt-safety-reviewer e plugin-test-harness (required) carregadas na sessão ✓.

## Realizações
- **CIPHRA-Q pronto** (`CIPHRA-Q.vst3`), compartilhando parâmetros, ponte, estado e saída MIDI com o CIPHRA, sem duplicar código.
- **Fonte única de parâmetros** (`criarParametros`). O layout do Q e os padrões da ponte saem dela; o teste do Q confere contra a lista que o teste do 05-01 valida contra o PARAMS.md.
- **Higiene de build com honestidade.** A busca por avisos revelou que o filtro usado desde o 05-01 nunca funcionou. Há errata nos logs dos planos 05-01 a 05-03.

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-027 (Carlos, antes do PLAN) | Código e nome fixos do Q; parâmetros; avisos | Segundo `juce_add_plugin`; `comum/Exato.h` |
| Estado do CIPHRA no próprio processor | O target Q compila o `Estado.cpp` e não pode depender de símbolos do CIPHRA | `Estado.cpp` ficou só com o formato |
| `igualExato` com o aviso desligado só dentro da função | Igualdade exata intencional (cache, mudança, bit a bit); a flag continua valendo no projeto | Padrão para o futuro |

## Desvios
| Tipo | Quant. | Impacto |
|---|---|---|
| Estrutura | 3 | Estado movido; `params_md.h`; helpers de teste em template |
| Errata | 1 | "Sem avisos" dos planos 05-01 a 05-03 estava errado (filtro quebrado) |
| Pendente novo | 1 | RT-26 (memória do Q) → fase 06 |

## Prontidão para o próximo plano
**Pronto:**
- Os dois alvos funcionam e o build está limpo.
- O próximo é o **05-05**: a Margem de mascaramento em C++ (porta do `mascaramento_ref.py`) e o medidor ao vivo de ρ₁, ρ₂ e Margem (AC-L3).

**Preocupações:**
- O CIPHRA-Q não foi validado em host real nem no auval, que exige macOS (fase 06).
- RT-21 (Standalone) e RT-26.

**Bloqueios:** nenhum.

---
*Fase: 05-plugin, plano: 04 · Concluído: 2026-12-01*
