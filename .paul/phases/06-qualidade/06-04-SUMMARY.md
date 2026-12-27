---
phase: 06-qualidade
plan: 04
subsystem: plugin (formatos, validação, distribuição)
tags: [clap, clap-juce-extensions, clap-validator, juce, ctest, empacotamento]
requires:
  - phase: 06-01
    provides: Validators.cmake (pluginval, VST3 validator), contratos de process, ADR-032
  - phase: 06-03
    provides: empacotar.sh, THIRD-PARTY-LICENSES.md, INSTALAR, kit 0.9.0
provides:
  - CLAP no CIPHRA e no CIPHRA-Q (IDs cc.npiq.*, ADR-034)
  - clap-validator 0.4.1 como alvo CTest (0 falhas nos dois alvos)
  - texto de parâmetro estável na volta valor → texto → valor (teste [clap])
  - revisão RT do wrapper CLAP
  - ZIP do beta com .clap e licenças MIT do CLAP
affects: [06-05 (CLAP em macOS/Windows e em host real; RT-33), M5 (distribuição)]
tech-stack:
  added: [clap-juce-extensions b37119e (MIT), CLAP 1.2.10 (MIT), clap-helpers a380c97 (MIT), clap-validator 0.4.1 (só teste)]
  patterns: [teste do adaptador compilado nos dois executáveis com CIPHRA_CONTRATOS_Q]
key-files:
  created: [tests/test_plugin_clap.cpp, .paul/phases/06-qualidade/06-04-RT-REPORT.md, .paul/phases/06-qualidade/06-04-APPLY-LOG.md]
  modified: [CMakeLists.txt, src/plugin/CMakeLists.txt, src/plugin/Parametros.cpp, cmake/Validators.cmake, tests/CMakeLists.txt, scripts/empacotar.sh, THIRD-PARTY-LICENSES.md, docs/INSTALAR.md, docs/USAGE.md, TESTING.md, docs/FONTES.md, docs/DECISIONS.md]
key-decisions:
  - "ADR-034: IDs CLAP cc.npiq.ciphra / cc.npiq.ciphra-q, fixos depois do release; features instrument+drum-machine+stereo / note-effect"
  - "ADR-012 cumprida no Linux: o CLAP entra no beta (checkpoint aprovado pelo Carlos em 2026-12-26), com o RT-33 do wrapper como pendência"
  - "clap-juce-extensions em b37119e (HEAD de 2026-12-24), não no commit do spike"
patterns-established:
  - "Texto de parâmetro float com casas pela faixa e inversa explícita sempre que o texto é próprio"
duration: ~3h
started: 2026-12-26
completed: 2026-12-26
description: "CLAP no CIPHRA e no CIPHRA-Q (cc.npiq.*), clap-validator 0.4.1 com 0 falhas como alvo CTest, texto de parâmetro corrigido, RT do wrapper aprovado com S3 e .clap no ZIP 0.9.0"
type: Summary
about: "CIPHRA"
---

# Fase 06 Plano 04: CLAP + clap-validator — Summary

**O CLAP entra no beta.** CIPHRA e CIPHRA-Q têm alvo CLAP via clap-juce-extensions, com os IDs `cc.npiq.*` da ADR-034. O clap-validator 0.4.1 dá 0 falhas nos dois e roda como alvo CTest. A volta valor → texto → valor dos parâmetros foi corrigida e tem teste. A revisão RT do wrapper foi aprovada com S3 no que é nosso. Os `.clap` estão no ZIP 0.9.0. Com isso a condição da ADR-012 está cumprida no Linux.

## Performance

| Métrica | Valor |
|---|---|
| Duração | ~3h (APPLY, com 3 builds completos: build, build-validacao, build-beta) |
| Tarefas | 3/3 + checkpoint (aprovado pelo Carlos) |
| Arquivos | 13 modificados, 3 criados |

## Resultado dos ACs

| AC | Status | Evidência |
|---|---|---|
| AC-1: CLAP no build principal | **Pass** | `CIPHRA.clap` e `CIPHRA-Q.clap` gerados por `clap_juce_extensions_plugin`; IDs e features da ADR-034; commit, CLAP 1.2.10 e licenças MIT em FONTES "CLAP (plano 06-04)" (verificado em 2026-12-26); build sem avisos no nosso código; ctest 212/212; `gen_golden --check` com 45 arquivos e 0 divergência |
| AC-2: clap-validator passa | **Pass** | `ctest -L validadores`: 6/6. clap-validator: CIPHRA 34 passaram / 0 falharam / 1 aviso / 9 pulados; CIPHRA-Q 33 / 0 / 1 / 10. Motivo de cada pulado e do aviso no TESTING v1.3. A falha do primeiro passe (`param-conversions`) foi classificada como **code** e tem teste `[clap]` que reprovava sem a correção. SHA-256 do binário fixado (F17) |
| AC-3: caminho RT do wrapper | **Pass** (com ressalva) | `06-04-RT-REPORT.md`: 0 S1/S2 nossos. RT-33 (S2, do wrapper: sysex e entrada acima de 2048 B) e RT-34 (S3, do JUCE, igual ao VST3). O MIDI out do CLAP sobre os 2048 B reservados no `activate` (l. 945) foi conferido por leitura com as linhas citadas. A medição com o wrapper instanciado não foi feita (D4); as caixas-pretas estão listadas |
| AC-4: CLAP no kit do beta | **Pass** | ZIP `CIPHRA-0.9.0-linux-x86_64.zip` (SHA-256 `ad87bdf0…a4c8`) com os dois `.clap` e 24 licenças (+ clap, clap-helpers, clap-juce-extensions). Descompactado: clap-validator com 0 falhas nos `.clap` e pluginval nível 10 SUCCESS (25 grupos) nos `.vst3`. INSTALAR com os caminhos CLAP do `entry.h`; USAGE cita o CLAP |

## Realizações
- CLAP nos dois alvos, com o commit mais novo do clap-juce-extensions (CLAP 1.2.10, rescan de parâmetros depois de carregar estado, CI com JUCE 9).
- Validador no CTest junto com o pluginval e o VST3 validator. A rodada completa de validadores no Linux é um comando: `ctest -L validadores`.
- Dois defeitos de texto de parâmetro corrigidos:
  - "Corte base" e os demais floats mostravam 7 casas;
  - "Duração L" não tinha inversa.
  - Ambos afetavam também o VST3, porque a automação do host lê o mesmo texto.

## Commits

| Commit | Conteúdo |
|---|---|
| `5ef9fb3` | PLAN |
| `fc61a1a` | APPLY: CLAP, clap-validator, correção do texto, RT, kit, docs |

## Arquivos

| Arquivo | Mudança | Para quê |
|---|---|---|
| `CMakeLists.txt` | modificado | opção `CIPHRA_CLAP` e CPM do clap-juce-extensions (commit fixado) |
| `src/plugin/CMakeLists.txt` | modificado | `clap_juce_extensions_plugin` nos dois alvos (ADR-034) |
| `src/plugin/Parametros.cpp` | modificado | casas pela faixa em `flutuante()`; `duracaoDeTexto()` |
| `cmake/Validators.cmake` | modificado | download e hash do clap-validator; `ciphra.clapvalidator.*` |
| `tests/test_plugin_clap.cpp` | criado | `[clap]`: volta texto em todo parâmetro, nos dois executáveis |
| `tests/CMakeLists.txt` | modificado | o teste nos dois executáveis |
| `scripts/empacotar.sh` | modificado | alvos e cópia dos `.clap`; 3 licenças MIT |
| `THIRD-PARTY-LICENSES.md` | modificado | clap-juce-extensions, CLAP, clap-helpers; clap-validator nas ferramentas |
| `docs/INSTALAR.md` | modificado | formatos, caminhos CLAP, `xattr` dos `.clap` |
| `docs/USAGE.md` | modificado | formatos, MIDI out no CLAP, CIPHRA-Q note-effect |
| `TESTING.md` | modificado (v1.3) | T5 com o clap-validator; pulados e aviso |
| `docs/FONTES.md` | modificado | seção "CLAP (plano 06-04)" |
| `docs/DECISIONS.md` | modificado | ADR-034 |
| `06-04-RT-REPORT.md`, `06-04-APPLY-LOG.md` | criados | revisão RT; registro do APPLY |

## Decisões

| Decisão | Motivo | Efeito |
|---|---|---|
| ADR-034 (Carlos, PLAN): `cc.npiq.ciphra` / `cc.npiq.ciphra-q`; features por alvo | o ID identifica o plugin nas sessões salvas, como os códigos da ADR-002 | fixos depois do release |
| Checkpoint (Carlos, 2026-12-26): aprovado, o CLAP fica no beta | clap-validator 0 falhas; RT-33 é do wrapper, raro e sem correção sem ADR | ADR-012 cumprida no Linux; RT-33 vai para o 06-05 |
| clap-juce-extensions `b37119e` | correções posteriores ao spike, relevantes para estado e parâmetros | FONTES F16 atualizada |
| Casas 1/2/3 pela faixa (≥ 1000 / ≥ 10 / menor) [recomendação] | abaixo da resolução do float em toda a faixa, inclusive com skew | o texto no host e no editor ficou mais curto (D3) |

## Desvios

| Tipo | Qtde | Impacto |
|---|---|---|
| Corrigidos no APPLY | 2 | essenciais (os dois defeitos de texto) |
| Mudança visível | 1 | D3: texto mais curto; capturas do README não regeneradas |
| Evidência por leitura | 1 | D4: alocação do wrapper sem medição com host |
| Pendência de terceiro | 1 | D5 / RT-33 → 06-05 |

- **D1:** commit do clap-juce-extensions diferente do spike (previsto pela pesquisa da Task 1).
- **D2:** o teste `[clap]` achou o segundo defeito (Duração L), que o validador não mostrou porque para no primeiro parâmetro com falha.
- **D3–D5:** como na tabela acima e no `06-04-APPLY-LOG.md`.

## Skills
Skill audit: plugin-test-harness (Tasks 2 e 3) e rt-safety-reviewer (Task 1), as duas exigidas, foram aplicadas ✓.

## Prontidão para o 06-05

**Pronto:**
- CLAP com build, validador e pacote no Linux;
- `Validators.cmake` com três validadores;
- `empacotar.sh` com ramos macOS/Windows já copiando os `.clap`.

**Atenção:**
- RT-33: conferir num host CLAP real se o host manda sysex ou mais de ~227 eventos por bloco, e relatar ao projeto clap-juce-extensions.
- CLAP no macOS (bundle, assinatura ad hoc, `xattr`) e no Windows, com os hashes dos zips do clap-validator dessas plataformas.
- Capturas do README com o texto novo dos parâmetros: regenerar quando o README for revisto.

**Bloqueios:** nenhum novo (o CI continua parado).

---
*Fase: 06-qualidade, Plano: 04 · Concluído: 2026-12-26*
