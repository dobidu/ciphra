# Revisão RT, fechamento da fase 01 (skill `rt-safety-reviewer`)

**Data:** 2026-11-05. **Base:** `docs/base/20-checklist-real-time-safety.md`. **Comparado com:** `phases/00-fundacao/00-RT-REVIEW-FASE.md`.

**Veredito:** aprovado com S3. Nenhum S1 ou S2.
- RT-03 fechado.
- RT-02 fechado no núcleo; reverificar no adaptador (fase 05).
- RT-04 achado e corrigido nesta revisão.
- RT-05 e RT-06 ficam como contratos S3.

## Escopo e pontos de entrada

| Ponto de entrada | Formato | Estado |
|---|---|---|
| `CIPHRAProcessor::processBlock` | VST3, AU, Standalone (JUCE 9.0.5) | Inalterado desde a fase 00 (silêncio + `ScopedNoDenormals`); ainda não chama o QUEDA |
| `queda::Agendador::process` | núcleo, sem JUCE | Novo (01-02); entra no adaptador na fase 05 |

## Grafo de chamadas de `Agendador::process`

| Função | Fonte | Observação |
|---|---|---|
| `TriploBuffer<Molde>::atualizar`, `leitura` | `comum/TriploBuffer.h` | Um `exchange` atômico lock-free; sem laço |
| `enumerarTransporte` | `Agendador.cpp` | Laço limitado a 1024 iterações |
| `disparar` → `agendarMolde` | `Agendador.cpp` | O(K) com entrada monotônica (K ≤ 256); arrays fixos dentro de `Rolo` |
| `cancelarTransporte`, `amostraDe`, `amostraDoPpq` | `Agendador.cpp` | Aritmética |
| `emitir` → `velocidadeMidi` | `Agendador.cpp`, `Velocity.h` | Intercalação de 4 rolos; laço limitado pelos golpes |
| `std::optional::operator*`, `value_or` | libstdc++/libc++ | Não lançam (`operator*` sem checagem; `value_or` não lança para `int`/`double`) |
| `std::llround`, `nearbyint`, `log10`, `pow`, `ceil`, `isfinite`, `abs` | libm | Caixa-preta (ver abaixo) |
| `std::atomic<uint64_t>::fetch_add` (relaxed) | STL | `static_assert(is_always_lock_free)` em `Agendador.h` |

## Seção A (proibições): limpa

- **Alocação:** nenhuma no grafo. `[medido]` 0 alocações em 10 080 blocos que cobrem as 24 combinações (Nota/Transporte × sync × inverter × q ∈ {0; 0,7; 1}), com loop, campos ausentes e orçamento estourado (`tests/test_queda_rt.cpp`).
- **Lock e espera:** nenhum.
- **I/O e exceções:** nenhum. `process` e todos os auxiliares privados são `noexcept`; há `static_assert(noexcept(...process...))`.
- **Contêineres:** só `std::array`. `Agendador` ≈ 18 KB de membros, sem nada grande na pilha.

## Seção B (contratos)

- **B3:** `n ∈ [0, maxBlock]` com clamp. `n = 0` passa (teste AC-RT2).
- **B4:** in-place × out-of-place não se aplica, porque o Agendador não tem buffer de áudio.
- **Saída e entrada nulas:** saída nula, `dados` nulo e notas nulas passam; os golpes são contados como descartados (teste).
- **Tamanho de bloco variável:** 1, 7, 64, 333, 480, 512 e 4096 cobertos nos testes; a lista é idêntica entre blocos (AC-Q2).
- **CLAP thread-check:** `thread_local` só existe no guarda de teste, não no núcleo.

## Seção C (comunicação)

- **Molde:** chega por triplo buffer; o leitor nunca libera nada.
- **Contadores:** `descartados()` e `atrasados()` são atômicos lock-free com leitura relaxed para a UI (base 20 C1, C5).

## Seção D (numérico)

- Sem IIR nem estado recursivo em ponto flutuante: não há risco de denormais.
- `reset()` só desliga flags (4 rolos); não há `memset` grande no callback.

## Achados

```
RT-02 [S3] comum/TriploBuffer.h prepare() — FECHADO NO NÚCLEO
  O Agendador nunca chama prepare(); só atualizar()/leitura() (Agendador.cpp, início de process).
  Testes chamam prepare() antes do laço RT. Reverificar no adaptador (fase 05): prepare() só em
  prepareToPlay, com o processamento parado.
  Regra: 20 §A1, §B1/B10.

RT-03 [S3] comum/TriploBuffer.h escrita() — FECHADO
  Molde = std::array<Golpe, K_MAX> + n, trivialmente copiável (static_assert em Molde.h):
  não há contêiner interno que o escritor possa redimensionar.
  Regra: 20 §A1, §C3; SPEC §5.

RT-04 [S2→corrigido] src/core/queda/Agendador.cpp:338 — PPQ/BPM do host sem validação
  Antes: PPQ NaN envenenava a âncora; |PPQ| enorme fazia double → int64 fora de faixa (UB) em
  enumerarTransporte; BPM ≈ 0 fazia spu = inf e llround fora de faixa.
  Regra: 20 §B (entrada do host pode ser qualquer coisa; F7: campos opcionais e não confiáveis).
  Correção aplicada: PPQ não finito ou |PPQ| ≥ 1e9, BPM fora de [1, 1000] e ppqUltimoCompasso
  inválido contam como campo ausente (extrapolação). Teste "Host com PPQ NaN ou BPM absurdo"
  (NaN, 0, 1e-300, 1e300, 1e308, 1e12).

RT-05 [S3] src/core/queda/Agendador.cpp (gatilhos de nota) — excesso de note-ons não é contado
  Mais de 64 note-ons num bloco (DISPAROS_MAX) são ignorados sem contador. Isso não glitcha, mas
  foge da política "descartar e contar" (base 20 C5).
  Correção proposta (fase 05, junto com o adaptador): contador atômico `gatilhosDescartados()`.

RT-06 [S3] src/core/queda/Agendador.h setParametros()/ligarMoldes() — contrato de thread
  par_ e moldes_ não são atômicos: chamar de outra thread durante process é data race.
  Correção: o adaptador chama setParametros no início de processBlock (lendo os atômicos do
  APVTS) e ligarMoldes em prepareToPlay. Documentado no header; verificar na fase 05 com TSan.
```

**Observação para a fase 04, sem achado agora:** `agendarMolde` é O(K) porque o molde Plano tem t crescente. Um molde Caos fora de ordem leva a inserção a O(K²) = 65 536 passos por rolo. Com até 64 disparos por bloco isso vira S2 de CPU. A FUNDIÇÃO da fase 04 deve entregar o Molde já ordenado por t; a verificação fica para a revisão RT da fase 04.

## Caixas-pretas não auditadas

- **libm** (`llround`, `nearbyint`, `log10`, `pow`, `ceil`): sem alocação nem lock nas implementações glibc e Apple. Só ajustam `errno`/flags de FP. Não foram auditadas linha a linha.
- **`std::optional`** de libstdc++/libc++: header-only, auditável, mas não lido nesta revisão.

## Testes recomendados (base 17 §4)

- **Já existem:** contador de alocações (AC-RT1), `n = 0`/saída nula (AC-RT2), TSan no CI.
- **Pendentes:**
  - RADSan (`-fsanitize=realtime`, clang ≥ 20) quando o adaptador chamar o Agendador (fase 06);
  - teste de FTZ no adaptador (fase 05).

## Contagem

| Severidade | Abertos | Fechados nesta fase |
|---|---|---|
| S1 | 0 | 0 |
| S2 | 0 | 1 (RT-04) |
| S3 | 3 (RT-02 no adaptador, RT-05, RT-06) | 1 (RT-03) e RT-02 no núcleo |

**Veredito: aprovado com S3.** Atende ao gate M1, que exige zero S1/S2 no núcleo QUEDA.
