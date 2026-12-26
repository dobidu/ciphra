---
phase: 06-qualidade
plan: 03
subsystem: testing
tags: [ac-t6, codec, ffmpeg, presets, ui, empacotamento, licencas, beta]
requires:
  - phase: 06-qualidade
    provides: 06-01 (pluginval, TESTING.md, ADR-032); 05-08 (presets, pendentes C1/C2/C4)
provides:
  - AC-T6 normativo medido no plugin (ciphra.t6.codec)
  - Presets C1/C2/C4 fechados ("Positivo lento", "Positivo"; zona da TINTA sem corte)
  - Kit do beta 0.9.0: scripts/empacotar.sh, ZIP Linux validado, INSTALAR.md, THIRD-PARTY-LICENSES.md, USAGE v1.0
affects: [06-04 (CLAP no pacote), 06-05 (pacotes macOS/Windows, quarentena, AU, gate M3), M5 (licenças pendentes da FSF)]
tech-stack:
  added: [ffmpeg 6.1.1 (só teste, não distribuído)]
  patterns:
    - "Caso Catch oculto que grava artefato + script Python que julga, ligados por um driver sh no CTest (SKIP 77)"
    - "Inventário de terceiros pelo SPDX do JUCE conferido pelos símbolos do binário"
key-files:
  created: [tests/test_plugin_codec.cpp, tools/codec/t6_codec.py, tools/codec/t6.sh, scripts/empacotar.sh, docs/INSTALAR.md, THIRD-PARTY-LICENSES.md, .paul/phases/06-qualidade/06-03-APPLY-LOG.md]
  modified: [CMakeLists.txt, tests/CMakeLists.txt, src/plugin/Presets.cpp, tests/test_plugin_presets.cpp, src/plugin/ui/Componentes.cpp, src/plugin/ui/Editores.cpp, docs/USAGE.md, TESTING.md, docs/FONTES.md, docs/SPEC.md]
key-decisions:
  - "PLAN (Carlos): versão 0.9.0; C1/C2 ajustados no 06-03; kit = script + ZIP Linux"
  - "Checkpoint (Carlos): C1 opção (a) — o índice 3 vira o preset \"Positivo\" (VÉU −12 dB = padrão)"
patterns-established:
  - "Regra de busca de valor de preset precisa olhar o padrão de PARAMS antes (lição do C1)"
duration: "~3h"
started: 2026-12-26
completed: 2026-12-26
description: "AC-T6 normativo aprovado no plugin (quedas de ρ₁ de 0,007 em MP3 e 0,012 em AAC 128k), presets C1/C2/C4 fechados e kit do beta 0.9.0 com ZIP Linux que passa pluginval nível 10 com editor"
type: Summary
about: "CIPHRA"
---

# Fase 06 Plano 03: AC-T6 no plugin, presets e kit do beta 0.9.0

**A imagem sobrevive ao MP3 e ao AAC a 128k medida no próprio plugin: ρ₁ cai 0,007 e 0,012, abaixo da meta de 0,05.
O beta 0.9.0 sai num ZIP Linux que passa pluginval nível 10 com editor, com instruções e licenças de terceiros.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~3h (inclui 2 builds Release do zero e 3 rodadas de pluginval) |
| Início / fim | 2026-12-26 / 2026-12-26 |
| Tarefas | 3/3 auto (1 DONE_WITH_CONCERNS, resolvida no checkpoint) + checkpoint decidido |
| Arquivos | 7 criados, 10 modificados |

## Critérios de aceitação

| Critério | Status | Notas |
|---|---|---|
| AC-1: AC-T6 normativo no plugin | **Pass** [medido] | Preset Padrão, 32 s, ρ₁ 0,860. MP3 128k 0,853 (queda 0,007), AAC 128k 0,848 (queda 0,012). Relógio conferido (máximo em deslocamento 0); SKIP sem ffmpeg conferido. ffmpeg em FONTES. |
| AC-2: presets C1/C2/C4 | **Pass** [medido] | C1: a regra do plano deu −12 dB, que é o padrão do VÉU; no checkpoint o índice 3 virou "Positivo" (ρ₁ 0,37, ρ₂ 0,52). C2: "Positivo lento". C4: nome quebra em até 3 linhas, conferido por captura. AC-F3 verde; tabela remedida. |
| AC-3: pacote Linux | **Pass** [medido] | `CIPHRA-0.9.0-linux-x86_64.zip` (SHA-256 `0372e747…ac1f`). Descompactado: pluginval 1.0.4 nível 10, 25 grupos com editor, SUCCESS nos dois VST3; Standalone 8 s sob xvfb sem crash. Ramos macOS/Windows [pendente] 06-05. |
| AC-4: documentos do beta | **Pass com ressalva** | INSTALAR (VST3 pela Steinberg; AU [recomendação]; quarentena e Windows [pendente] 06-05). THIRD-PARTY: 16 componentes conferidos no binário, nenhum incompatível; libpng, MIT-Modern-Variant e OFL sem confirmação na lista da FSF (página truncada) [pendente] M5. USAGE v1.0 sem "rascunho", com ADR-032, AC-T6 e presets. |

## Desvios

| # | Desvio | Efeito |
|---|---|---|
| D1 | `ciphra.t6.codec` roda no ctest padrão (~5 s; SKIP sem ffmpeg) | AC normativo verificado sempre; ctest com 210 testes |
| D2 | Medida extra do VÉU a −15 dB | Informou a escolha do checkpoint |
| D3 | "Sobre" mostra a versão e aponta `licencas/` (Editores.cpp) | INSTALAR pode pedir a versão; texto antigo apontava pasta fora do pacote |
| D4 | `versaoCore()` em `src/core` segue "0.0.1" | Sem uso; fora do limite do plano |
| D5 | Arquivos do ZIP com modo 777 (NTFS) | Funciona; normalizar no 06-05 se incomodar |
| D6 | Preset do índice 3 renomeado e sem valores próprios (checkpoint) | Estado guarda o índice; nada quebra |

## Decisões

- **PLAN (Carlos, 2026-12-26):** versão 0.9.0; C1/C2 no 06-03; kit = script + ZIP Linux.
- **Checkpoint (Carlos, 2026-12-26):** C1 opção (a): "Véu baixo" vira "Positivo".

## Verificação

- ctest 210/210 [medido].
- `gen_golden --check`: 45 arquivos, 0 divergência.
- Build do projeto sem avisos. A recompilação dos módulos do JUCE pela mudança de versão mostra `-Wdangling-reference` em `juce_LookAndFeel_V2.cpp:413`, código de terceiros.
- Nada alcançável de `process()` mudou (presets e UI na message thread); revisão RT não aplicável. A revisão RT da fase fica para o fechamento da fase 06.

## Adiado

| Item | Para |
|---|---|
| Pacotes macOS (AU, ad hoc) e Windows; quarentena; caminho do AU | 06-05 |
| CLAP no pacote | 06-04 |
| libpng, MIT-Modern-Variant e OFL na lista da FSF (leitura completa) | M5 |
| Modo 777 dos arquivos no ZIP | 06-05 |

## Próximo

06-04: CLAP + clap-validator (se passar, entra no pacote; senão sai da v1, ADR-012).
