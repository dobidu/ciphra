---
phase: 06-qualidade
plan: 01
subsystem: testing
tags: [pluginval, vst3-validator, ctest, externalproject, contratos, apvts, tsan, rt-safety]
requires:
  - phase: 05-plugin
    provides: CIPHRA e CIPHRA-Q (VST3/Standalone), editor, estado CPHS, Medidor, FUNDIÇÃO, harness de teste do plugin
provides:
  - pluginval 1.0.4 nível 10 (com editor) e VST3 validator v3.8.1 como alvos CTest opt-in (-DCIPHRA_VALIDADORES=ON), Linux headless
  - Contratos de process do plugin inteiro (AC-RT2) nos dois processors
  - Restauração de estado correta no host VST3 (alinharAoEstado)
  - RT-21 (ADR-032), RT-26 e RT-27 (em parte) fechados
  - TESTING.md v1
affects: [06-02 (benchmark), 06-03 (AC-T6, kit do beta), 06-04 (CLAP + clap-validator), 06-05 (hosts reais, validadores macOS/Windows, gate M3)]
tech-stack:
  added: [pluginval 1.0.4 (binário com SHA-256 fixado), VST3 SDK v3.8.1_build_84 (MIT, só o validator, via ExternalProject)]
  patterns:
    - "Validadores opt-in fora do build normal: rótulo CTest `validadores`, caminho do artefato por GENEX_EVAL"
    - "Um arquivo de teste de contratos compilado nos dois executáveis do plugin, escolhido por define"
    - "Depois de replaceState, realinhar o normalizado de cada parâmetro ao valor do APVTS"
key-files:
  created: [cmake/Validators.cmake, tests/test_plugin_contratos.cpp, TESTING.md, .paul/phases/06-qualidade/06-01-APPLY-LOG.md, .paul/phases/06-qualidade/06-01-RT-REPORT.md]
  modified: [CMakeLists.txt, src/plugin/Parametros.h, src/plugin/Parametros.cpp, src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/CIPHRAQProcessor.h, src/plugin/CIPHRAQProcessor.cpp, src/fundicao/Fundicao.h, src/medidor/Medidor.h, tests/rt_alloc_guard.h, tests/CMakeLists.txt, docs/DECISIONS.md, docs/FONTES.md]
key-decisions:
  - "ADR-032 aceita (Carlos, checkpoint): Standalone sem MIDI out; VST3/AU e CIPHRA-Q mantêm"
  - "CLAP entra no beta (Carlos, checkpoint): plano próprio 06-04 com clap-validator; se não passar, sai da v1 (ADR-012)"
  - "VST3 SDK por ExternalProject, não CPM (isola as opções SMTG_*)"
patterns-established:
  - "Falha de validador → classificar (intent/spec/code) → teste que reprova sem a correção → corrigir"
duration: "~5h"
started: 2026-12-26
completed: 2026-12-26
description: "pluginval nível 10 e VST3 validator 47/47 verdes no Linux para CIPHRA e CIPHRA-Q como alvos CTest, contratos de process do plugin inteiro, restauração de estado corrigida para hosts VST3, RT-21/26/27 fechados e TESTING.md v1"
type: Summary
about: "CIPHRA"
---

# Fase 06 Plano 01: validadores no Linux, contratos de process, S3 da fase 05

**pluginval nível 10 (com editor) e o VST3 validator do SDK (47/47) passam no CIPHRA e no CIPHRA-Q no Linux, como alvos CTest; o primeiro contato com um host de verdade achou e corrigiu 2 defeitos (estado e nome do programa).**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~5h (inclui configuração do zero de 431 s e TSan) |
| Início / fim | 2026-12-26 / 2026-12-26 |
| Tarefas | 3/3 auto + checkpoint aprovado |
| Arquivos | 5 criados, 13 modificados |

## Critérios de aceitação

| Critério | Status | Notas |
|---|---|---|
| AC-1: pluginval nível 10 no Linux (parte Linux do AC-F1) | **Pass** [medido] | SUCCESS nos dois, 26 grupos de teste, com editor (xvfb-run). Versão 1.0.4, origem e SHA-256 em FONTES. F1 classificada (code) e corrigida. |
| AC-2: VST3 validator | **Pass** [medido] | 47/47 nos dois. Tag v3.8.1_build_84 e MIT em FONTES. Obtido por ExternalProject, não CPM (D1). F2 corrigida. |
| AC-3: contratos de process (AC-RT2) | **Pass com ressalva** [medido] | n = 0, sem canais, blocos 1–512 aleatórios vs 512 a 44,1/48/96 kHz (≤ 1e-6, MIDI igual, 0 alocação), in-place bit a bit. "Sidechain com ponteiro nulo" não é alcançável no `processBlock` (o wrapper VST3 e o `AudioBuffer` não deixam passar): testado o caso alcançável, menos canais que o layout (D3). O VST3 validator exercita barramentos inativos pelo host. |
| AC-4: S3 baratos (AC-RT3) | **Pass com ressalva** | RT-26 fechado com teste (14,87 → 3,34 MB). RT-21 fechado por ADR-032 (aceita). RT-27 fechado em parte: zeramento saiu, cópia de 2 KB para o anel da FIFO fica (D4, `src/core` fora do limite). RT-REPORT sem S1/S2. ctest e gen_golden verdes. |
| AC-5: TESTING.md | **Pass** [medido] | Comandos seguidos num build limpo: 212/212. Lista o que fica para macOS/Windows. |

## Realizações

- Validadores rodam com um `ctest -L validadores`, sem passos manuais, com binário de hash fixado.
- Estado: parâmetros bool/choice voltavam com o normalizado bruto no controller VST3 (0,62 em vez de 1). Defeito que nenhum teste interno via; atingiria qualquer DAW que restaure projeto.
- CIPHRA-Q deixou de alocar ~11,5 MB inúteis (triplo buffer de Amostra que nunca usa).
- Contratos de process num arquivo só, compartilhado pelos dois processors.

## Commits

| Tarefa | Commit | Descrição |
|---|---|---|
| PLAN | `85c6ab4` | cria o PLAN |
| Tasks 1–3 | `dc8c4cb` | validadores, contratos, RT-21/26/27, TESTING.md |
| Checkpoint | `264260d` | ADR-032 aceita; CLAP entra no beta |
| UNIFY | (este commit) | SUMMARY, STATE, ROADMAP |

## Arquivos

| Arquivo | Mudança | Para quê |
|---|---|---|
| `cmake/Validators.cmake` | criado | download do pluginval (SHA-256), ExternalProject do VST3 SDK, 4 testes CTest |
| `CMakeLists.txt` | modificado | opção `CIPHRA_VALIDADORES` (D6) |
| `src/plugin/Parametros.{h,cpp}` | modificado | `alinharAoEstado` |
| `src/plugin/CIPHRAProcessor.{h,cpp}` | modificado | `alinharAoEstado`; `midiOutPermitido_` (ADR-032) |
| `src/plugin/CIPHRAQProcessor.{h,cpp}` | modificado | `alinharAoEstado`; programa "Padrão"; sem triplo buffer de Amostra |
| `src/fundicao/Fundicao.h` | modificado | contrato: amostras pode ser nulo |
| `src/medidor/Medidor.h` | modificado | `Pedaco` sem zeramento (RT-27) |
| `tests/test_plugin_contratos.cpp` | criado | AC-RT2, RT-26, restauração de estado |
| `tests/rt_alloc_guard.h` | modificado | `bytesNestaThread()` (D2) |
| `tests/CMakeLists.txt` | modificado | contratos nos dois executáveis |
| `TESTING.md` | criado | níveis T1–T6, comandos, tolerâncias, lacunas |
| `docs/DECISIONS.md` | modificado | ADR-032 (aceita) |
| `docs/FONTES.md` | modificado | pluginval, VST3 SDK, APIs do JUCE lidas (2026-12-26) |

## Decisões

| Decisão | Razão | Impacto |
|---|---|---|
| ADR-032: Standalone sem MIDI out | `incomingMidi` do `AudioProcessorPlayer` é privado e sem reserva; alocação no audio thread | Standalone só para teste; MIDI out do produto via VST3/AU/CIPHRA-Q |
| CLAP no beta | escolha do Carlos no checkpoint | ROADMAP: novo 06-04 (CLAP + clap-validator); hosts reais e gate viram 06-05 |
| ExternalProject para o VST3 SDK | `add_subdirectory` vazaria opções `SMTG_*` e exemplos; `editorhost` exige gtkmm | Build dos validadores isolado; só no Linux por ora |

## Desvios

| Tipo | Qtd | Impacto |
|---|---|---|
| Correções de código achadas pelos validadores | 3 (F1–F3) | essenciais |
| Mudanças de método/limite | 6 (D1–D6) | sem aumento de escopo |
| Adiados | 2 (D3, D4) | registrados em STATE |

- **D1** CPM → ExternalProject (AC-2 dizia CPM).
- **D2** `rt_alloc_guard.h` fora da lista de arquivos (contador por thread para o RT-26).
- **D3** ponteiro nulo de sidechain inalcançável no `processBlock`; `[pendente]` até host real.
- **D4** RT-27 parcial: escrita no lugar na `FifoSpsc` exige mexer em `src/core`.
- **D5** critério do teste RT-26 corrigido (< 3 slots; o antigo reprova o código antigo).
- **D6** gancho na raiz do CMake.

Detalhe em `06-01-APPLY-LOG.md`.

## Auditoria de skills

| Skill exigida (SPECIAL-FLOWS) | Invocada |
|---|---|
| /plugin-test-harness | ✓ (Tasks 1–3) |
| /rt-safety-reviewer | ✓ (`06-01-RT-REPORT.md`, aprovado com S3) |
| /dsp-implementer, /aliasing-auditor | não se aplicam (nada novo em `src/core`, nenhuma não linearidade) |

## Verificação [medido]

- `ctest --test-dir build`: 208/208.
- `ctest --test-dir build-validacao` (do zero): 212/212, com os 4 validadores.
- `python3 reference/gen_golden.py --check`: 45 arquivos, 0 divergência.
- TSan (clang, `build-tsan-plugin`): `[contratos],[medidor]` 8 casos/508 asserções; Q `[contratos]` 3 + 1 pulado; `[plugin]` 62 casos (2 pulados: contam bytes, o TSan substitui `operator new`)/674 215 asserções; 0 avisos.
- CI parado (bloqueio desde 2026-11-06): nada disto rodou em macOS/Windows.

## Prontidão para o próximo plano

**Pronto:** infraestrutura de validadores para pendurar clap-validator (06-04) e os validadores de macOS/Windows (06-05); TESTING.md para o kit do beta (06-03).

**Preocupações:**
- Validadores só no Linux; auval e pluginval em macOS/Windows dependem das máquinas do Carlos.
- CLAP: o último clap-validator deu 27/44 com falhas de estado/parâmetros; `alinharAoEstado` pode ajudar, não verificado.
- RT-27 resto (cópia de 2 KB) e RT-28 abertos (S3).

**Bloqueios:** nenhum para o 06-02.

---
*Fase: 06-qualidade, Plano: 01 · Concluído: 2026-12-26*
