---
phase: 02-tinta
plan: 01
subsystem: dsp-core
tags: [tinta, chave, imagetable, banco-osc, positivo, fasor-quadratura, triplo-buffer, golden, catch2, rt-safety]

requires:
  - phase: 00-fundacao
    provides: "TriploBuffer, Prng (SplitMix64), rt_alloc_guard, CI com TSan, gen_golden.py --check"
  - phase: 01-queda
    provides: "padrões de teste (valores do oráculo embutidos com origem, README com equação → linha)"
provides:
  - "tinta::Chave: f_r = (k₀+m·r)·48000/N1 com k₀ half-even, janela de δ igual a viabilidade.janela, ErroChave com 7 códigos"
  - "tinta::ImageTable (R ≤ 128, C ≤ 1024, trivialmente copiável) + construir() com espelho e brilho Linear/Log/Gama + fasesDeSemente()"
  - "tinta::Colunas: envelope em cosseno elevado (envelopeExato) e validação de c ∈ [0,25; δ/2]"
  - "tinta::BancoOsc: fasores em quadratura em double, reancoragem e renormalização por bloco"
  - "tinta::EscritaPositivo: y = x + G/√R·Σ env·sin, envelope em taxa de controle de 32 amostras na grade absoluta"
  - "Golden de 16 s (tinta_positivo_rosto64_c2_0a16s.f32) e tinta_linhas_rosto64.json (freqs e fases do oráculo)"
  - "src/core/tinta/README-Tinta.md: equações 1–15, equação → linha, tolerâncias e custo medidos"
affects: [02-tinta (02-02), 04-acoplamentos, 05-plugin, 06-qualidade]

tech-stack:
  added: []
  patterns:
    - "Fasor complexo em double renormalizado por bloco (z ← z·(1,5 − 0,5|z|²)); reancoragem só em troca de tabela ou tempo sem buffer"
    - "Envelope exato nos pontos de uma grade absoluta de 32 amostras com rampa linear: saída independe do tamanho de bloco"
    - "Fases de produção do comum::Prng; testes de fidelidade injetam as fases do golden (PCG64 ≠ SplitMix64)"

key-files:
  created: [src/core/tinta/Chave.h, src/core/tinta/ImageTable.h, src/core/tinta/ImageTable.cpp, src/core/tinta/Colunas.h, src/core/tinta/BancoOsc.h, src/core/tinta/BancoOsc.cpp, src/core/tinta/EscritaPositivo.h, src/core/tinta/EscritaPositivo.cpp, src/core/tinta/README-Tinta.md, tests/test_tinta_chave.cpp, tests/test_tinta_positivo.cpp, tests/test_tinta_rt.cpp, tests/tinta_teste.h, tests/golden/tinta_linhas_rosto64.json, tests/golden/tinta_positivo_rosto64_c2_0a16s.f32]
  modified: [src/core/CMakeLists.txt, tests/CMakeLists.txt, tests/golden_leitor.h, reference/gen_golden.py, tests/golden/MANIFEST.json]

key-decisions:
  - "Fasor em double (float medido em −46,9 dB, reprovado)"
  - "Renormalizar por bloco, não reancorar (mesmo erro, reancorar custa +6 %)"
  - "Nyquist do host: f_{R−1} + δ/2 < fs/2 (SPEC §4.3), no lugar de 0,45·fs sem fonte"
  - "Teste do envelope contra a cota analítica (32c/fs)²·π²/16, não 1e-6 fixo"
  - "API só in-place (soma no buffer)"

patterns-established:
  - "Golden de áudio longo (16 s) acompanhado de JSON com os parâmetros internos do oráculo (freqs, fases) para injeção no teste"
  - "Teste de deriva de longo prazo (10 min) para todo estado recursivo de oscilador"

duration: "~2h (APPLY + CI)"
started: 2026-11-05
completed: 2026-11-05
description: "TINTA modo Positivo em C++ puro: CHAVE validada (AC-T1), ImageTable em triplo buffer e banco de fasores em double iguais a tinta_ref com −130,1 dB em 16 s (AC-T3), independente de bloco e sem alocação"
type: Summary
about: "CIPHRA"
---

# Fase 02 Plano 01: TINTA modo Positivo — Summary

**A imagem já é escrita em linhas espectrais finas, igual ao oráculo `tinta_ref.tinta` a −130,1 dB em 16 s, com CHAVE validada contra `viabilidade.py`, saída independente do tamanho de bloco e zero alocações no `process`.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h (APPLY, revisão RT e 1 execução de CI) |
| Início / fim | 2026-11-05 / 2026-11-05 |
| Tarefas | 3/3 DONE (PASS) |
| Arquivos | 26 no diff do plano (15 criados, 5 modificados no código e testes; o resto em `.paul/` e golden) |
| Testes | 52/52 local e CI (21 novos em `ciphra_tests_tinta`) |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1 (= AC-T1): linhas em bins da CHAVE, janela de δ, códigos de erro | **Pass** | \|f_r − exata\| = 0 Hz (todas as CHAVEs × 5 f_lo × R = 128); `deltaViavel` = `viabilidade.janela` para m = 1..63 nos 3 N1; 7 códigos de erro testados |
| AC-2 (= AC-T3): fidelidade ao oráculo e independência de bloco | **Pass** | −130,1 dB contra o golden de 16 s (limite −80 dB); blocos {1, 7, 64, 4096, variável}: max \|Δ\| = 3,0e-8 (limite 1e-6) |
| AC-3: brilho, envelope, faixa de c, clip, deriva do fasor | **Pass** (com D2) | Brilho ≤ 1e-6; envelope na cota analítica (1,10e-6 com c = 2); c fora de [0,25; δ/2] recusado; clip depois da última coluna; \|\|z\| − 1\| = 2,2e-16 depois de 10 min |
| AC-4 (= AC-RT1/RT2): RT | **Pass** | 0 alocações em ~10 000 blocos (3 fs × 1/2 canais, troca de tabela no meio); n = 0, io nulo, canal nulo, tabela ausente; TSan 52/52 com troca por outra thread |

## Realizações

- Núcleo TINTA do modo Positivo completo em `src/core/tinta/`, sem JUCE (`nm | grep -c juce::` = 0).
- Erro contra o oráculo 50 dB abaixo do limite; o golden passou de 4 s para 16 s para cobrir 32 colunas a 2 col/s.
- Escolhas de implementação decididas por medida (fasor double, renormalização por bloco), com números no README.
- Custo: 45,7 ns/amostra com R = 64 (0,22 % de um núcleo a 48 kHz); 90 ns com R = 128.

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `052404f` | 02-01: revisa plano da fase 02 e divide em 02-01 e 02-02 |
| Tarefas 1–3 | `d1373c9` | 02-01: implementa Chave, ImageTable, Colunas, BancoOsc e EscritaPositivo |
| APPLY-LOG e estado | `1f80dc3` | 02-01: registra APPLY e estado |

CI: run 42130032017 em `d1373c9`, success (ubuntu, macOS, TSan 52/52; golden `--check` com 21 arquivos e 0 divergências; clap-spike falha informativa, como esperado).

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/tinta/Chave.h` | Criado | Linhas f_r, δ, janela viável, `validar` com `ErroChave` |
| `src/core/tinta/ImageTable.{h,cpp}` | Criado | Tabela fileira × coluna (column-major), brilho, espelho, fases por semente |
| `src/core/tinta/Colunas.h` | Criado | Envelope em cosseno elevado, `PASSO_CONTROLE = 32`, validação de c |
| `src/core/tinta/BancoOsc.{h,cpp}` | Criado | Fasores em quadratura (SoA, alinhados a 64), reancoragem, renormalização |
| `src/core/tinta/EscritaPositivo.{h,cpp}` | Criado | Modo Positivo: segmenta o bloco na grade de 32, gera e soma nos canais |
| `src/core/tinta/README-Tinta.md` | Criado | Equações, equação → linha, tolerâncias, custo, limites conhecidos |
| `src/core/CMakeLists.txt`, `tests/CMakeLists.txt` | Modificado | 3 fontes no núcleo; alvo `ciphra_tests_tinta` (prefixo `tinta.`) |
| `tests/test_tinta_{chave,positivo,rt}.cpp` | Criado | AC-1/AC-3, AC-2/AC-3 (fasor), AC-4 |
| `tests/tinta_teste.h`, `tests/golden_leitor.h` | Criado / Modificado | Apoio de teste (D4) |
| `reference/gen_golden.py` | Modificado | Recorte de 16 s, `tinta_linhas_rosto64.json` com autoverificação ≤ 1e-12 |
| `tests/golden/*` | Criado / Removido / Modificado | Golden de 16 s no lugar do de 4 s; MANIFEST com `nota_02_01` |

## Decisões

| Decisão | Motivo | Impacto |
|---|---|---|
| Fasor em double | Float renormalizado a cada 512 dá −46,9 dB em 16 s | Custo ~0,7 ns/linha/amostra; aceito |
| Renormalizar por bloco, sem reancorar | Mesmo erro (−130,1 dB); reancorar custa R senos por bloco (+6 % com 512, pior com bloco pequeno) | Reancoragem fica só para troca de tabela e tempo sem buffer |
| Envelope em grade absoluta de 32 amostras | Independência de bloco exige pontos de controle que não dependem da segmentação | Diferença entre blocos ≤ 3e-8 (arredondamento float) |
| c ← min(c, δ/2 da tabela) no `process` | SPEC §4.3; `setColunasPorS` só conhece δ_max | A UI (fase 05) mostra o limite da CHAVE ativa |

## Desvios do plano

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | Regra de Nyquist f_{R−1} + δ/2 < fs/2 no lugar de 0,45·fs | spec (plano) | 0,45 não tinha fonte; a nova regra vem da banda do envelope (SPEC §4.3) |
| D2 | Envelope testado contra a cota analítica (32c/fs)²·π²/16 | spec (plano) | 1e-6 fixo reprovaria a própria SPEC §4.6 (cota exata 1,10e-6 com c = 2); efeito na saída coberto pelo AC-T3 |
| D3 | `queda_caos_*` restaurados do HEAD; MANIFEST com `nota_02_01` | code | Regenerar mudava o último dígito (~1e-14), dentro da tolerância; `tests/golden/queda_*` estava fora das fronteiras |
| D4 | `tests/golden_leitor.h` (+`lerF32`, `lerArrayJson`) e `tests/tinta_teste.h` | code | Apoio de teste fora de `files_modified` |
| D5 | Acessores `EscritaPositivo::banco()` e `BancoOsc::modulo()` | code | Só leitura, para o teste de \|z\| |

**Impacto total:** dois limites do plano corrigidos com fonte; nenhum aumento de escopo.

### Problemas encontrados

| Problema | Solução |
|---|---|
| Teste do envelope reprovava em 1,097e-6 | Classificado como spec: o erro é a cota analítica; D2 |
| Regenerar os golden mexia em `queda_caos_*` | Restaurados do HEAD; `--check` em TOLERA, 0 divergências (local e CI) |
| scipy ausente no Python do sistema | venv no scratchpad (numpy 1.26.4, scipy 1.17.1) |
| Include de `comum/Prng.h` faltando e expectativa errada de `amostraAtual` em teste | Corrigidos antes do commit |

## Revisão RT (parcial, só do `EscritaPositivo::process`)

Skill `rt-safety-reviewer`, detalhe no APPLY-LOG. **Aprovado com S3** (0 S1, 0 S2, 2 S3):
- **RT-07 [S3]** `setColunasPorS`/`setGanho` não atômicos: chamar só no audio thread, no início do bloco (adaptador, fase 05).
- **RT-08 [S3]** troca de CHAVE reconfigura até 128 pares sin/cos no audio thread e salta a fase: fade de 50 ms do `tinta.modo` (fase 05).

Caixas-pretas: libm (`cos`, `sin`, `fmod`, `floor`, `sqrt`). O relatório RT de fechamento da fase é do 02-02.

## Auditoria de skills

| Skill (SPECIAL-FLOWS) | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | Início do APPLY |
| `/rt-safety-reviewer` | ✓ | Tarefa 3 (parcial; a da fase vem no 02-02) |
| `/plugin-test-harness` | — | Não se aplica (fases 00 e 06) |
| `/aliasing-auditor` | — | Não se aplica: soma de senos sem não linearidade nem reamostragem |

Todas as skills obrigatórias aplicáveis foram invocadas ✓.

## Prontidão para o próximo plano

**Pronto:**
- Saída do `EscritaPositivo` para a métrica ρ em C++ do 02-02 (com −130 dB de erro, ρ₁ deve bater com o oráculo: 0,9964 com c = 2, 0,9939 com c = 4).
- Fases injetáveis pela ImageTable: o 02-02 pode trocar por fases de Schroeder sem mudar o banco.

**Preocupações:**
- Fases de produção (SplitMix64) ≠ fases do oráculo (PCG64): ρ do C++ deve ser medido com as fases do golden e também com as de produção.
- Mudança de c e troca de CHAVE no meio do áudio têm descontinuidade (pendências da fase 05 no STATE).

**Bloqueios:** nenhum.

---
*Fase: 02-tinta, Plano: 01*
*Concluído: 2026-11-05*
