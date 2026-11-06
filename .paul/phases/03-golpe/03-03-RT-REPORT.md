# Revisão RT, fechamento da fase 03 (skill `rt-safety-reviewer`)

**Data:** 2026-11-06. **Base:** `docs/base/20-checklist-real-time-safety.md`. **Comparado com:** `phases/02-tinta/02-02-RT-REPORT.md` e as revisões parciais do 03-01 e 03-02 (APPLY-LOGs).

**Veredito:** aprovado com S3. Nenhum S1 ou S2.
- RT-11 (tempo de vida da Amostra) está **fechado** pela política da ADR-016. TSan local passou com o escritor em outra thread.
- RT-12 é novo (S3): o pool pode adiar a troca de Amostra indefinidamente.
- QUEDA e TINTA não mudaram desde a fase 02 (`git diff 9938bad..HEAD -- src/core/queda src/core/tinta` vazio), e o relatório da fase 02 vale.
- `comum/` mudou em um ponto: `TriploBuffer::temNovo()`, um load acquire.

**Evidência de CI:** o GitHub Actions está em `startup_failure` desde `b4db33c` (bloqueio em STATE). Evidência local, 2026-11-06:
- Linux gcc 13.3: 79/79.
- TSan com clang 18 (`build-tsan`, `CIPHRA_TSAN=ON`): 79/79 e 0 "WARNING: ThreadSanitizer".
- macOS: sem evidência.

## Escopo e pontos de entrada

| Ponto de entrada | Estado |
|---|---|
| `CIPHRAProcessor::processBlock` | Inalterado desde a fase 00; ainda não chama os núcleos |
| `queda::Agendador::process` | Inalterado desde o 01-02 |
| `tinta::EscritaPositivo::process` | Inalterado desde o 02-01 |
| `golpe::PoolVozes::process` | Novo (03-03); usa `Voz` (03-01/03-02) |

## Grafo de chamadas de `PoolVozes::process`

| Função | Fonte | Observação |
|---|---|---|
| `std::clamp`, `std::min`, `std::max` | STL | Aritmética |
| `TriploBuffer<Amostra>::temNovo`, `atualizar`, `leitura` | `comum/TriploBuffer.h` | Um load acquire; um exchange; sem laço |
| `ativas()` | `PoolVozes.cpp` | 40 slots, só leitura de bool |
| `disparar` (por evento, ≤ 113 por bloco pelo orçamento R3a) | `PoolVozes.cpp:37` | Duas varreduras de 40 slots; `variar`; `Voz::disparar` |
| `variar` → `comum::Prng`, `corteDoGolpe` | `Variacao.h` | SplitMix64 (aritmética); `log10`, `exp2`, `pow`, `clamp` uma vez por golpe |
| `Voz::disparar` → `nivelPara`, `tan`, `isfinite` | `Voz.cpp`, `Niveis.cpp` | Laço de até 4 níveis; `tan` uma vez por golpe |
| `Voz::soltar` | `Voz.cpp` | Inteiros |
| `Voz::process` → `hermite4`, `floor` | `Voz.cpp`, `Hermite.h` | Por amostra; ponteiro do nível escolhido |

## Seção A (proibições): limpa

- **Alocação:** nenhuma. Vozes, ordem e contadores ficam em `std::array` dentro do pool. `[medido]` 0 alocações em 10 000 blocos de tamanho variável:
  - até 64 golpes por bloco, com afinação de +7 st e variação de 100 cents e 10 ms;
  - 457 130 golpes, 450 642 roubos;
  - 10 trocas de Amostra no meio.
- **Lock, espera, I/O, exceção:** nenhum. `process`, `disparar`, `soltar` e `variar` são `noexcept`, com `static_assert` em `test_golpe_rt.cpp`.
- **Custo limitado por bloco:** ≤ 113 disparos × (80 testes de slot + ~5 chamadas de libm) + 40 vozes × n amostras.

## Seção B (contratos)

- **n e buffers:** n ∈ [0, maxBlock] com clamp. Saída nula só avança as vozes. Eventos nulos são aceitos.
- **Offsets:** offset fora de [pos, n) é limitado e nunca anda para trás.
- **Independência de bloco:** `[medido]` Agendador real + pool, 2 s, blocos {1, 7, 64, 512, 4096, variável}: max |Δ| = 0. `reset()` repete a saída bit a bit.
- **Exceção à independência:** a troca de Amostra é decidida no início do bloco, então o instante exato da troca depende do bloco. É ação rara do usuário e fica registrada.

## Seção C (comunicação)

- **Amostra:** triplo buffer. Com publicação nova, `temNovo()` avisa sem trocar de slot. Todas as vozes soltam (fade de 1 ms), e `atualizar()` só acontece com o pool vazio (ADR-016 item 4).
  - O slot antigo só volta ao escritor quando nenhuma voz o lê. Por isso **RT-11 fecha**.
  - `[medido]` TSan local, com o escritor reconstruindo e publicando níveis sem parar durante 3000 blocos: 0 avisos.
- **Parâmetros:** `setParametros` e `ligarAmostras` seguem o contrato de RT-06/RT-07 (chamar no audio thread ou com o processamento parado). Vira **RT-13** para o adaptador.
- **Contadores:** `roubos()` e `descartados()` são atômicos lock-free com leitura relaxed (base 20 C1, C5).

## Seção D (numérico)

- O estado do 1 polo em double pode chegar a subnormal numa cauda longa de zeros (RT-10, herdado; FTZ no adaptador).
- Envelope de fade linear, sem recursão.
- Sem `memset` grande, `map` ou `unordered_map`.

## Achados

```
RT-10 [S3] src/core/golpe/Voz.cpp:104 — estado do 1 polo subnormal em cauda longa (03-01, sem mudança)
  Correção: juce::ScopedNoDenormals no adaptador (fase 05); FUNDIÇÃO apara silêncio final (fase 04).

RT-11 [S3] src/core/golpe/Voz.h — tempo de vida da Amostra — FECHADO
  ADR-016 item 4 + TriploBuffer::temNovo(): atualizar() só com o pool vazio. TSan local limpo.

RT-12 [S3] src/core/golpe/PoolVozes.cpp:83 — troca de Amostra pode ser adiada indefinidamente
  Com a troca pendente, golpes novos ainda disparam (com a amostra antiga) e soltam na hora; cada um
  vive até 1 ms + atraso. Com golpes mais densos que ~1 por ms (4 rolos perto de Δt_min), o pool
  pode nunca estar vazio no início de um bloco, e a troca não acontece enquanto durar a rajada.
  Não glitcha; o efeito é funcional. Regra: 20 §C3 (troca de estado deve ser limitada no tempo).
  Correção proposta: durante a troca pendente, descartar e contar os golpes novos (troca garantida
  em ≤ 1 ms + 1 bloco). Isso emenda o item 4 da ADR-016 e é decisão do Carlos.

RT-13 [S3] src/core/golpe/PoolVozes.h setParametros()/ligarAmostras() — contrato de thread
  par_ e amostras_ não são atômicos (mesmo padrão de RT-06/RT-07). O adaptador chama setParametros
  no início de processBlock e ligarAmostras em prepareToPlay.
```

Herdados sem mudança: RT-02, RT-05, RT-06 (QUEDA) e RT-07, RT-08, RT-09 (TINTA).

## Contagem

| Severidade | QUEDA | TINTA | GOLPE | Total |
|---|---|---|---|---|
| S1 | 0 | 0 | 0 | 0 |
| S2 | 0 | 0 | 0 | 0 |
| S3 abertos | 3 | 3 | 3 (RT-10, RT-12, RT-13) | 9 |

## Caixas-pretas não auditadas

- libm: `floor`, `tan`, `exp2`, `log10`, `pow`, `isfinite`, `lround` (GOLPE); as já listadas para QUEDA e TINTA.
- `construirNiveis` (`sin`, `sqrt`) roda fora do audio thread.

## Testes recomendados

- Feitos: guarda de alocação, TSan local com escritor concorrente, independência de bloco com o Agendador real, `noexcept`.
- Pendentes:
  - TSan e macOS no CI quando o GitHub Actions voltar.
  - RADSan (fase 06).
  - FTZ com o adaptador (fase 05).
  - Teste de inanição da troca, se a correção de RT-12 for aceita.
