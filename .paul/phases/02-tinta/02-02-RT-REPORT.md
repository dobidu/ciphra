# Revisão RT, fechamento da fase 02 (skill `rt-safety-reviewer`)

**Data:** 2026-11-06. **Base:** `docs/base/20-checklist-real-time-safety.md`. **Comparado com:** `phases/01-queda/01-02-RT-REPORT.md` e a revisão parcial do 02-01 (`02-01-APPLY-LOG.md`, RT-07/RT-08).

**Veredito:** aprovado com S3. Nenhum S1 ou S2 nos dois núcleos (QUEDA e TINTA).
- RT-07 e RT-08 (02-01) continuam como contratos S3 para o adaptador (fase 05).
- RT-09 é novo (S3, custo).
- QUEDA: `git diff c46b4c5..HEAD -- src/core/queda src/core/comum` vazio; o relatório do 01-02 (RT-02, RT-05, RT-06) vale sem mudança.

## Escopo e pontos de entrada

| Ponto de entrada | Formato | Estado |
|---|---|---|
| `CIPHRAProcessor::processBlock` | VST3, AU, Standalone (JUCE 9.0.5) | Inalterado desde a fase 00 (silêncio + `ScopedNoDenormals`); ainda não chama QUEDA nem TINTA |
| `queda::Agendador::process` | núcleo, sem JUCE | Inalterado desde o 01-02 (reconferido pelo diff) |
| `tinta::EscritaPositivo::process` | núcleo, sem JUCE | Novo (02-01); o 02-02 não mexeu em `src/core/` |

## Grafo de chamadas de `EscritaPositivo::process`

| Função | Fonte | Observação |
|---|---|---|
| `std::clamp`, `std::min` | STL | Aritmética |
| `TriploBuffer<ImageTable>::atualizar`, `leitura` | `comum/TriploBuffer.h` | Um `load` + um `exchange` atômico lock-free (`static_assert`); sem laço |
| `aplicarTabela` → `BancoOsc::configurar` → `reancorar` | `EscritaPositivo.cpp:37`, `BancoOsc.cpp:9`, `:23` | Comparação de R ≤ 128 freqs/fases; se mudou, R × (`cos`, `sin`, `fmod`, `cos`, `sin`) — limitado, sem alocação (RT-08) |
| `pontosDeControle` → `envelopeExato` | `EscritaPositivo.cpp:54`, `Colunas.h:36` | 1 `cos` + `floor` + R interpolações por ponto da grade de 32 amostras |
| `BancoOsc::gerar` | `BancoOsc.cpp:36` | Laço duplo len × R, só aritmética em arrays fixos (`std::array`, alinhados) |
| `BancoOsc::renormalizar` | `BancoOsc.cpp:58` | R multiplicações por bloco |
| `std::sqrt` | libm | Uma vez por bloco |

## Seção A (proibições): limpa

- **Alocação:** nenhuma no grafo. O buffer de trabalho (`unique_ptr<double[]>`) é criado em `prepare`; a ImageTable (512 KB) vive no `TriploBuffer` no heap do dono. `[medido]` 0 alocações em ~10 000 blocos (fs 44,1/48/96 kHz × 1/2 canais, bloco variável, troca de tabela no meio; `tests/test_tinta_rt.cpp`).
- **Lock e espera:** nenhum.
- **I/O e exceções:** nenhum. `process`, `gerar`, `renormalizar`, `reancorar`, `configurar`, `envelopeExato` são `noexcept`; `static_assert(noexcept(process))` no teste.
- **Contêineres:** só `std::array` e o buffer de `prepare`. Membros ≈ 5 KB (`EscritaPositivo`) + arrays do banco; nada grande na pilha.

## Seção B (contratos)

- **B3:** `n ∈ [0, maxBlock]` com clamp; `n = 0` só avança o tempo (zero amostras).
- **B4:** a API é só in-place (soma no buffer); "in-place = out-of-place" não se aplica.
- **Buffers nulos:** `io` nulo, canal nulo, tabela ausente e tabela vazia: sem escrita; o tempo anda e os fasores são reancorados (teste "tempo andando com io nulo").
- **Tamanho de bloco variável:** {1, 7, 64, 512, 4096, variável com semente}; max |Δ| = 3,0e-8 (AC-T3).
- **`nCanais` > `prepare`:** limitado por `min(nCanais, nCanais_)`.
- **CLAP thread-check:** sem `thread_local` no núcleo.

## Seção C (comunicação)

- **ImageTable:** triplo buffer de slots fixos, trivialmente copiável (`static_assert` em `ImageTable.h`); o leitor guarda a referência só durante o bloco e não libera nada. `[medido]` TSan 56/56 no CI (run 42167507080), com troca de tabela por outra thread durante 2000 blocos.
- **Parâmetros:** `c_` e `ganho_` não atômicos → RT-07 (contrato do adaptador).

## Seção D (numérico)

- Fasores com |z| = 1 (renormalizados por bloco; deriva 2,2e-16 em 10 min) e envelopes ≥ 0 sem recursão decrescente: sem cauda que decaia para denormal.
- O peso do envelope é w ≈ π²·frac²/4 perto da borda da coluna; mesmo com frac de arredondamento (~1e-17), w ~ 1e-34 fica muito acima do menor normal em double (2,2e-308); não é recursivo, então não há cauda subnormal.
- A saída em float é `escala·buf`; um valor subnormal em float só aparece se a soma passar perto de zero, sem custo recorrente. FTZ/DAZ fica com `juce::ScopedNoDenormals` no adaptador (CLAUDE.md, fase 05).
- Sem `memset` grande, `std::map` ou `unordered_map`.

## Achados

```
RT-07 [S3] src/core/tinta/EscritaPositivo.h setColunasPorS()/setGanho() — contrato de thread (02-01)
  c_ e ganho_ não são atômicos: chamar de outra thread durante process é data race.
  Regra: 20 §C1. Correção: o adaptador (fase 05) chama no início de processBlock, lendo os
  atômicos do APVTS (mesmo contrato do RT-06 do Agendador). Verificar com TSan na fase 05.

RT-08 [S3] src/core/tinta/EscritaPositivo.cpp:37 aplicarTabela — troca de CHAVE no audio thread (02-01)
  Se R, f_r ou φ_r mudam, reconfigura com R pares sin/cos (≤ 128, sem alocação) e salta a fase.
  Regra: 20 §A (custo limitado); SPEC §5. Correção (fase 05): fade de 50 ms do tinta.modo na
  troca de CHAVE; opcional: levar cos/sin(ω_r) prontos na ImageTable, calculados na FUNDIÇÃO.

RT-09 [S3] src/core/tinta/EscritaPositivo.cpp:80 — reancoragem a cada bloco com io nulo
  Host que manda io nulo (barramento inativo) por muitos blocos paga R × (fmod, cos, sin) por
  bloco (~128 × 3 chamadas de libm) sem gerar nada. Custo limitado, não glitcha.
  Regra: 20 §A (custo por bloco previsível; B6 barramentos inativos).
  Correção proposta (fase 05 ou 06, com o benchmark): marcar "reancorar pendente" e reancorar
  uma vez no próximo bloco que gera.
```

Achados do QUEDA (01-02) sem mudança: RT-02 (reverificar no adaptador), RT-05 e RT-06 (contratos S3, fase 05).

## Contagem

| Severidade | QUEDA | TINTA | Total |
|---|---|---|---|
| S1 | 0 | 0 | 0 |
| S2 | 0 | 0 | 0 |
| S3 | 3 (RT-02, RT-05, RT-06) | 3 (RT-07, RT-08, RT-09) | 6 |

## Caixas-pretas não auditadas

- libm: `cos`, `sin`, `fmod`, `floor`, `sqrt` (TINTA); `llround`, `nearbyint`, `log10`, `pow`, `ceil` (QUEDA). Supostas sem alocação nem lock em glibc/libSystem; não lidas.
- `std::clamp`/`std::min`/`std::optional`: header-only, sem alocação.

## Testes recomendados

- Feitos: contador de alocações (`rt_alloc_guard.h`), TSan no CI, `n = 0`/buffers nulos, independência de bloco.
- Pendentes: RADSan (`-fsanitize=realtime`, fase 06, base 17 §4); teste de FTZ e AC-RT4 (BP de alto Q, fase 04/06); TSan com o adaptador (fase 05).

## Checklist do gate M1 (ROADMAP: "todos os ACs acima verdes em Linux e macOS; relatório `rt-safety-reviewer` sem S1/S2 nos dois núcleos")

Evidência de CI: run [42167507080](https://github.com/dobidu/ciphra/actions/runs/42167507080) (`paul/02-02`, `903cca5`, 2026-11-06): ubuntu 56/56, macOS 56/56, TSan 56/56, `gen_golden.py --check` 21 arquivos e 0 divergências. O run cobre todos os testes do QUEDA e da TINTA; as fases anteriores também passaram em `main` (run 42109027515, `a7acfb8`).

| AC | Plano | Teste (prefixo ctest) | Linux | macOS | Ressalva |
|---|---|---|---|---|---|
| AC-Q1 forma fechada (ADR-015) | 01-01 | `queda.` (molde plano) | ✓ | ✓ | — |
| AC-Q2 independência de bloco | 01-02 | `queda.` (agendador) | ✓ | ✓ | Sem descarte e com BPM constante (decisão do 01-02) |
| AC-Q3 inversão | 01-02 | `queda.` | ✓ | ✓ | — |
| AC-Q4 quantização | 01-02 | `queda.` | ✓ | ✓ | — |
| AC-Q7 transporte | 01-02 | `queda.` (host simulado) | ✓ | ✓ | Contra host simulado; ≥ 3 hosts reais nas fases 05/06 |
| AC-Q8 velocity | 01-01 | `queda.` | ✓ | ✓ | — |
| AC-T1 linhas em bins da CHAVE | 02-01 | `tinta.AC-T1:*` | ✓ | ✓ | Regra de Nyquist D1 (02-01) |
| AC-T2 legibilidade isolada | 02-02 | `tinta.AC-1/AC-T2:*`, `tinta.AC-T2:*` | ✓ | ✓ | ρ₁ = 0,9964 (c = 2), 0,9939 (c = 4), com fases do oráculo e de produção |
| AC-T3 fidelidade C++ ↔ referência | 02-01 | `tinta.AC-T3:*` | ✓ | ✓ | −130,1 dB (medido em WSL; o CI só confere o limite de −80 dB) |
| RT sem S1/S2 nos dois núcleos | 01-02, 02-02 | este relatório | — | — | 6 S3, nenhum S1/S2 |

AC-Q5 e AC-Q6 (Caos) não fazem parte do gate M1 (ROADMAP: fase 04).

## Issue adiada "AC-2 sem perda × triplo buffer" (00-01 C2)

**Decisão proposta:** fechar sem ADR. O "sem perda" estava no AC-2 do plano 00-01, não em `docs/ACCEPTANCE.md` (o AC-RT1 só pede zero alocações; ver 00-02-APPLY-LOG C3). A semântica "o mais novo vence" é a da SPEC §5: Molde e ImageTable são **estado** (vale o último publicado), não **fluxo** (onde perda importaria; fluxos usam FIFO SPSC com política de transbordo). Interpretação registrada e já testada em `tests/test_comum.cpp`: nada rasgado, nada entregue duas vezes, a última publicação sempre chega. **Confirmado pelo Carlos em 2026-11-06, junto com a aprovação do gate M1.**
