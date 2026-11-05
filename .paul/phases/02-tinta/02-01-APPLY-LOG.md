# Registro do APPLY — 02-01

**Data:** 2026-11-05. **Branch:** `paul/02-01`. **Skills:** `/dsp-implementer` (início do APPLY) e `/rt-safety-reviewer` (tarefa 3, só o `EscritaPositivo::process`), ambas invocadas. Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Chave, ImageTable, Colunas e golden de 16 s | DONE | AC-1, AC-3 | PASS depois de 1 ajuste de limite do teste do envelope (D2) |
| 2 | BancoOsc e EscritaPositivo | DONE | AC-2, AC-3 (fasor) | PASS |
| 3 | Guarda RT, README e revisão RT da Escrita | DONE | AC-4 | PASS; revisão RT aprovada com S3 (RT-07, RT-08) |

## Evidência `[medido]`, 2026-11-05, Linux x86_64 (WSL2), gcc 13.3, RelWithDebInfo

- `ctest --test-dir build`: **52/52** (21 novos em `ciphra_tests_tinta`).
- **AC-1 (= AC-T1):**
  - |f_r − (k₀+m·r)·48000/N1| = **0 Hz** em todas as CHAVEs válidas × 5 valores de f_lo × R = 128 (referência em long double).
  - k₀ half-even conferido (1024,5 → 1024; 1025,5 → 1026).
  - `deltaViavel` igual a `viabilidade.janela(48000, N1, 1024)` para m = 1..63 nos 3 N1 (listas embutidas com a origem).
  - Códigos de erro: N1, m, δ, f_lo, R e Nyquist (22,05 kHz recusa f_lo = 12 kHz com R = 128).
- **AC-2 (= AC-T3):**
  - Erro RMS contra `tinta_positivo_rosto64_c2_0a16s.f32`: **−130,1 dB** (limite −80 dB).
  - Blocos {1, 7, 64, 4096, variável com semente}: max |Δ| contra o bloco de 512 = **3,0e-8**; todos −130,1 dB.
  - Freqs da tabela = golden ± 1e-9; fases idênticas.
- **AC-3:**
  - Brilho Linear/Log/Gama igual à fórmula de `tinta_ref.tinta` ≤ 1e-6.
  - Envelope em taxa de controle × exato: 1,7e-8 / 1,10e-6 / 4,39e-6 / 9,41e-6 com c = 0,25 / 2 / 4 / 5,86, todos na cota analítica (D2).
  - c fora de [0,25; δ/2] recusado; no process, c acima de δ/2 da tabela dá saída idêntica a c = δ/2.
  - Depois da última coluna o envelope fica nela; antes do centro da coluna 0, fica na coluna 0.
  - ||z| − 1| depois de 10 min = **2,2e-16**.
- **Escolhas medidas** (pedidas no plano):
  - Fasor em float, renormalizado a cada 512: **−46,9 dB** em 16 s → reprovado; o fasor fica em double (programa de medição no scratchpad, não versionado).
  - Reancorar a cada bloco no lugar de renormalizar: −130,1 dB, +6 % de custo com bloco 512 e R senos por bloco → não adotado.
- **AC-4 (= AC-RT1, RT2):**
  - 0 alocações em ~10 000 blocos (fs 44,1/48/96 kHz × 1/2 canais, bloco variável), com troca de ImageTable no meio.
  - `static_assert(noexcept(process))`; n = 0, io nulo, canal nulo, tabela ausente e tabela nunca publicada sem escrita no buffer.
  - Tempo andando com io nulo: a saída depois do salto é igual à do render contínuo (< 1e-6).
  - Troca de tabela por outra thread durante 2000 blocos (cobertura do TSan no CI).
  - In-place = out-of-place: N/A (API só in-place).
- **Custo:** 45,7 ns/amostra com R = 64 (0,71 ns/linha/amostra, 0,22 % de um núcleo a 48 kHz); 90,0 ns com R = 128.
- **Sem JUCE:** `nm -C libciphra_core.a | grep -c juce::` = 0.
- **Golden:** `gen_golden.py --check` com 21 arquivos e 0 divergências (venv numpy 1.26.4, scipy 1.17.1).
- **CI:** run 42130032017 (`d1373c9`), success.
  - ubuntu: 52/52; `--check` com 21 arquivos e 0 divergências (7 `queda_caos_*` em TOLERA: o numpy do CI muda o último dígito, como o venv local; ver D3).
  - macOS: 52/52 (1 warning, da JUCE: `JUCE_DISPLAY_SPLASH_SCREEN`).
  - TSan: 52/52, sem aviso do ThreadSanitizer.
  - clap-spike: falha informativa, como esperado.

## Revisão RT da Escrita (skill `rt-safety-reviewer`, tarefa 3)

Grafo: `process` → `std::clamp`, `TriploBuffer::atualizar/leitura` (um `exchange` atômico), `aplicarTabela` → `BancoOsc::configurar/reancorar` (R × `cos`, `sin`, `fmod`), `pontosDeControle` → `envelopeExato` (`floor`, `cos`, `clamp`), `BancoOsc::gerar`, `renormalizar`, `sqrt`.

- **Seção A:** sem alocação (o buffer de trabalho é alocado em `prepare`), lock, I/O ou exceção; tudo `noexcept`; só `std::array` e um `unique_ptr<double[]>` criado em `prepare`.
- **Seção B:** n ∈ [0, maxBlock] com clamp; io e canais nulos tratados; bloco variável coberto.
- **Seção C:** ImageTable por triplo buffer; o leitor não libera nada.
- **Seção D:** fasores com |z| = 1 e envelopes ≥ 0 sem recursão decrescente: sem risco de denormais. FTZ fica no adaptador (fase 05).

```
RT-07 [S3] src/core/tinta/EscritaPositivo.h setColunasPorS()/setGanho() — contrato de thread
  c_ e ganho_ não são atômicos: chamar de outra thread durante process é data race.
  Regra: 20 §C1. Correção: o adaptador (fase 05) chama no início de processBlock, lendo os
  atômicos do APVTS (mesmo contrato do RT-06 do Agendador).

RT-08 [S3] src/core/tinta/EscritaPositivo.cpp:aplicarTabela — troca de CHAVE no audio thread
  Se R, f_r ou φ_r mudam, a reconfiguração custa R pares sin/cos (≤ 128, sem alocação) e
  causa salto de fase audível. Regra: 20 §A (custo limitado, sem violação); SPEC §5.
  Correção (fase 05): fade de 50 ms do tinta.modo na troca de CHAVE; opcionalmente
  pré-calcular e^{jω} na FUNDIÇÃO e levar na ImageTable.
```

Caixas-pretas: libm (`cos`, `sin`, `fmod`, `floor`, `sqrt`), como no 01-02. **Veredito parcial: aprovado com S3.** O relatório da fase, anexado ao SUMMARY, é do 02-02.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | Regra de Nyquist: f_{R−1} + δ/2 < fs/2, no lugar de "acima de 0,45·fs" | spec (plano) | 0,45 não tinha fonte; δ/2 vem da banda do envelope (SPEC §4.3) |
| D2 | Teste do envelope com a cota analítica (32c/fs)²·π²/16 no lugar de 1e-6 fixo | spec (plano) | Erro medido = cota exata (1,10e-6 com c = 2); 1e-6 fixo reprovaria a própria SPEC §4.6. O efeito na saída fica no AC-T3 (−130 dB) |
| D3 | `queda_caos_*` restaurados do HEAD e suas entradas do MANIFEST mantidas; campo `nota_02_01` no MANIFEST | code | O venv muda o último dígito de alguns floats (~1e-14), dentro da tolerância; `tests/golden/queda_*` está nas fronteiras |
| D4 | `tests/golden_leitor.h` ganhou `lerF32` e `lerArrayJson`; `tests/tinta_teste.h` novo | code | Apoio de teste; fora da lista `files_modified` |
| D5 | `EscritaPositivo::banco()` e `BancoOsc::modulo()` para o teste de \|z\| | code | Só leitura |

## Preocupações

- **DONE_WITH_CONCERNS: nenhuma em aberto.**
- Para o 02-02: a métrica ρ em C++ usa a saída do `EscritaPositivo`; com −130 dB de erro, ρ₁ deve bater com o oráculo (0,9964 com c = 2).
