# Registro do APPLY — 03-01

**Data:** 2026-11-06. **Branch:** `paul/03-01`. **Skills:** `/dsp-implementer` (início), `/rt-safety-reviewer` (tarefa 2, só `Voz`), `/aliasing-auditor` (tarefa 3), todas invocadas. Subagente só de pesquisa (fonte da Hermite). Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Fonte da Hermite, oráculo golpe_ref.py e golden | DONE | AC-1 (fonte) | PASS |
| 2 | Hermite, Amostra e Voz em C++ com testes | DONE | AC-1, AC-2, AC-4 | PASS depois de 1 ajuste de teste (η do caso de grau 3) |
| 3 | Checkpoint: aliasing da leitura | DONE | AC-3 | Carlos: **mitigar** (escopo do 03-02) |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3, RelWithDebInfo

- `ctest --test-dir build`: **65/65** (9 novos em `ciphra_tests_golpe`); `nm -C libciphra_core.a | grep -c juce::` = 0.
- **AC-1:** Niemitalo 2001 §6.4 lido (subagente; coeficientes conferidos termo a termo); η = 0 devolve x0 bit a bit; polinômios de grau ≤ 2: erro 1,8e-15; r = 1 com atraso inteiro e sem filtro: amostra idêntica bit a bit (48 e 44,1 kHz).
- **AC-2:** 9 casos de `golpe_ref.CASOS`: 7 com erro 0 (−400 dB), r = 0,5: −168,4 dB, r = 4: −153,2 dB (limite −100 dB, confirmado); blocos {1, 7, 64, 4096, variável} × 9 casos: max |Δ| = 0; fim da amostra e fim do fade de 1 ms liberam a voz e silenciam.
- **AC-3:** `03-01-ALIASING.md` — imagens da Hermite (SAR 29 dB a 10 kHz, 16,5 dB a 15 kHz) e dobra em pitch-up (até 0 dBFS com +12/+24 st); mitigação B (pré-filtro por oitava, nível no disparo) leva a dobra a ≤ −120 dBFS; C (fonte 2×) +20 dB de SAR. Decisão: mitigar.
- **AC-4:** 0 alocações em 3400 blocos × 3 fs com 4 vozes (disparos, fins, fades; Amostra por TriploBuffer); `static_assert(noexcept)` de process/disparar/soltar; n ≤ 0 e saída nula (o tempo anda; saída igual à contínua).
- **Custo:** 5,6 ns/amostra por voz (Hermite + 1 polo).
- **Golden:** `--check` 32 arquivos, 0 divergências.
- **CI:** run 42177885660 (`cb2b0ee`, inclui o código de `e37a8c2`; os runs anteriores foram cancelados pelo push seguinte), success: ubuntu 65/65 e `--check` 32 arquivos com 0 divergências; macOS 65/65; TSan 65/65; clap-spike falha informativa, como esperado.

## Revisão RT da Voz (skill `rt-safety-reviewer`, tarefa 2)

Grafo: `Voz::process` → `std::floor`, `hermite4` (aritmética), `Amostra::x` (índice em `std::array`, sem `at`); `Voz::disparar` → `std::isfinite`, `std::tan` (uma vez por golpe); `Voz::soltar` (inteiros). `TriploBuffer<Amostra>::atualizar/leitura` no teste (um `exchange` atômico).

- **Seção A:** sem alocação, lock, I/O ou exceção; tudo `noexcept` (`static_assert` em `test_golpe_rt.cpp`); `Voz` só guarda um ponteiro e escalares; `prepare` não aloca.
- **Seção B:** n ≤ 0 não faz nada; saída nula avança o tempo (teste); tamanho de bloco variável sem efeito (max |Δ| = 0). Índices da Hermite: p ∈ [0, L + 1) → i ∈ [0, L] → x[i−1..i+2] ⊂ [−1, L + 2] dentro da margem de 4 (`Amostra.h`).
- **Seção C:** a Amostra chega por triplo buffer; a voz guarda o ponteiro do slot de leitura (RT-11).
- **Seção D:** estado TPT em double (RT-10).

```
RT-10 [S3] src/core/golpe/Voz.cpp:96 — estado do 1 polo pode virar subnormal em cauda longa de zeros
  Com entrada zero, z decai geometricamente; com fc = 200 Hz a 48 kHz chega a ~1e-308 depois de ~0,5 s
  de zeros dentro da amostra (amostra com silêncio longo no fim). Regra: 20 §D1–D2.
  Correção: FTZ/DAZ com juce::ScopedNoDenormals no adaptador (fase 05, cobre double em SSE/NEON);
  a FUNDIÇÃO (fase 04) pode aparar silêncio final da amostra.

RT-11 [S3] src/core/golpe/Voz.h disparar() — tempo de vida da Amostra
  A voz lê pelo ponteiro do slot de leitura; depois de atualizar() o slot antigo volta ao escritor.
  Ler o slot antigo com o escritor copiando é data race. Regra: 20 §C3; SPEC §5.
  Correção: política de troca no PoolVozes (plano 03-02, checkpoint): fade de todas as vozes no bloco
  da troca, adiar atualizar() até o pool esvaziar, ou 4.º slot.
```

Caixas-pretas: libm (`floor`, `tan`, `isfinite`, `lround`, `pow` só em teste). **Veredito parcial: aprovado com S3.** O relatório da fase é do 03-02.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | `queda_caos_*` restaurados do HEAD de novo; MANIFEST com `nota_03_01` | code | Mesmo caso do D3 do 02-01 (último dígito do venv) |
| D2 | `tests/golpe_teste.h` novo | code | Apoio de teste fora de `files_modified` |
| D3 | Scripts e saídas da auditoria versionados em `.paul/phases/03-golpe/aliasing/` | code | Reprodutibilidade (o plano pedia script no scratchpad e comando no relatório) |
| D4 | Corte do filtro ≥ fs/2 desliga o filtro; fade conta durante o atraso inicial | spec (lacuna) | SPEC §3.6 não define; registrado no README como [recomendação] |
| D5 | Limiar de aliasing proposto sem fonte (dobra ≤ −60 dBFS, SAR ≥ 40 dB até 10 kHz) | spec (lacuna) | Base 13 não tem limiar para reamostragem; vira critério do 03-02 como [recomendação] |

## Preocupações

- **DONE_WITH_CONCERNS: nenhuma em aberto.** Limiar de aliasing sem fonte psicoacústica (D5) e medição com amostras reais ficam pendentes (fase 04).
