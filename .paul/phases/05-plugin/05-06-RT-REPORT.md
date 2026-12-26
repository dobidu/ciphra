# Revisão RT — plano 05-06 (editores E1/E6, ROLO, temas)

Skill aplicada: `rt-safety-reviewer`, com o checklist `docs/base/20` (seções A–D). Data: 2026-12-25. JUCE 9.0.5, alvos VST3/AU (CLAP ainda não). Pontos de entrada: `CIPHRAProcessor::processBlock` / `processBlockBypassed` e `CIPHRAQProcessor::processBlock` / `processBlockBypassed`. O escopo é **o que o 05-06 acrescentou** ao grafo. O resto foi revisto em `05-01-RT-REPORT.md` a `05-05-RT-REPORT.md` e não mudou: a saída de áudio e o MIDI out ficam bit a bit iguais com o editor aberto (testes `05-06 AC-3` do CIPHRA e do Q).

## Grafo novo alcançável do audio thread

| Função | Onde | Achado |
|---|---|---|
| `AlimentoUi::inicioBloco` | `AlimentoUi.h` | load acquire de `ligado_`; com editor, `Time::getHighResolutionTicks()` |
| `Time::getHighResolutionTicks` | `juce_SystemStats_linux.cpp:387` (`clock_gettime(CLOCK_MONOTONIC)`), `_windows.cpp:444` (`QueryPerformanceCounter`), `_mac.mm:352` (`mach_absolute_time`) | sem lock nem alocação; no Linux é vDSO na prática. Lido no fonte das três plataformas; o custo de syscall no Windows/macOS não foi medido (caixa-preta de SO) |
| `AlimentoUi::golpes` | `AlimentoUi.h` | sem editor, retorna; com editor, um `GolpeUi` (24 B) por golpe em `FifoSpsc<GolpeUi, 1024, DescartarMaisNovo>::enviar`: lock-free, cheia → descarta e conta (base 20 C5) |
| `AlimentoUi::fimBloco` | `AlimentoUi.h` | sem editor, retorna; com editor, aritmética e 4 stores relaxed em atômicos `is_always_lock_free` (static_assert) |
| `Agendador::emitir` (+2 atribuições: `indice`, `rolo`) | `Agendador.cpp:253–254` | sem efeito RT; `EventoGolpe` vai de 16 para 20 B, o array é pré-alocado em `prepare` |
| `amostrasTotal_ += n` | `CIPHRAProcessor.cpp:421, 434`; `CIPHRAQProcessor.cpp:180, 188` | `int64` só do audio thread |

**Fora do audio thread, com contrato com ele:**
- **FUNDIÇÃO** (`Fundicao.cpp:224–227`): copia o Molde (≤ 256 golpes, ~5 KB) para o triplo buffer da UI e publica, na thread da FUNDIÇÃO. O ponteiro `moldesUi_` é ligado em `prepareToPlay` antes de `iniciar` (como RT-06).
- **Editor** (message thread): drena a FIFO (até 512 por tique), lê o triplo buffer e os atômicos, lê o seqlock do Medidor. Não chama nada do audio thread.
- **Carga do bloco:** `AudioProcessLoadMeasurer` não foi usado porque trava um `SpinLock` (try-lock no callback, lock no `reset`; `juce_AudioProcessLoadMeasurer.cpp`). A EMA própria só usa atômicos.

## Seção A (proibições)
Nada novo aloca, trava, faz I/O ou lança exceção no caminho do `processBlock`. `[medido]` 0 alocação no `processBlock` com o editor aberto e o timer da UI rodando entre blocos: 600 blocos no CIPHRA, 400 no CIPHRA-Q (`rt_alloc_guard`, testes `05-06 AC-3`). Também 0 alocação enchendo a FIFO de golpes até descartar (`FIFO de golpes da UI cheia…`).

## Seção B (contratos)
- **n = 0, sem canais, não preparado:** `inicioBloco`/`fimBloco` ficam depois dos retornos antecipados do `processBlock` (B3/B4/B5). `fimBloco` com `t0 == 0` não faz nada.
- **Bypass:** `processBlockBypassed` só avança `amostrasTotal_` (com `preparado_`), para a linha do tempo do ROLO não voltar.
- **Bloco variável:** a amostra absoluta de cada golpe é `amostrasTotal_ + offset`, independente do tamanho do bloco.
- **Editor que fecha no meio de um bloco:** `golpes` e `fimBloco` relêem `ligado_`; um golpe a mais na FIFO é inofensivo (descartado pelo próximo editor ao recomeçar o rolo).

## Seção C (comunicação)
| Dado | Mecanismo | Verificado |
|---|---|---|
| Golpes → UI | FIFO SPSC 1024, DescartarMaisNovo, contador de descartes | teste de FIFO cheia; TSan |
| Molde → UI | triplo buffer de slots fixos, um escritor (FUNDIÇÃO), um leitor (UI) | TSan |
| Carga, rolos ativos, duração do rolo, transporte, fs | atômicos lock-free, escritor único | `static_assert(is_always_lock_free)` |
| Editor aberto (`editores_`, `ligado_`) | contador `fetch_add` acq_rel; `ligado_` release/acquire | dois editores no teste do Medidor (05-05) e do Q |
| Tema | `std::atomic<Tema>` (int32) no processor | estado CPHS, teste de ida e volta |

## Seção D (numérico)
Nada novo no DSP. A EMA da carga é `float` fora do sinal de áudio.

## Achados

RT-30 [S3] `src/plugin/AlimentoUi.h` — `Time::getHighResolutionTicks` duas vezes por bloco com o editor aberto
  Regra: 20 §A (chamadas de SO no callback).
  Situação: no Linux é `clock_gettime(CLOCK_MONOTONIC)`, que roda no vDSO. No Windows (`QueryPerformanceCounter`) e no macOS (`mach_absolute_time`) também é leitura de contador sem lock, mas o custo não foi medido nessas plataformas. Com o editor fechado, a chamada não acontece.
  Correção: nenhuma agora. Medir no benchmark da fase 06 (p99,9 com e sem editor).

RT-31 [S3] `src/plugin/AlimentoUi.h` — golpes velhos na FIFO quando o editor reabre
  Regra: 20 §C5 (política de transbordo explícita).
  Situação: ao fechar o editor, o que já está na FIFO fica lá. O próximo editor lê esses golpes primeiro (no máximo 1024). O ROLO recomeça o rolo pelo índice e o corpo segue o relógio da UI, então nada quebra. Só aparece uma linha do tempo velha por um tique.
  Correção: **feita** — o construtor do editor drena a FIFO antes de `ligar(true)` (`Editores.cpp`), na message thread, que é a única leitora.

Achados anteriores (RT-27, RT-28) seguem como no 05-05.

## TSan
`[medido]` `build-tsan-plugin` (clang, `CIPHRA_TSAN=ON`, binário instrumentado: 172 símbolos `__tsan_`), sob Xvfb:
- `ciphra_tests_plugin "[ui],[medidor]"`: 12 casos, 247 asserções; editores abertos com o audio thread de teste, a FUNDIÇÃO e o Medidor rodando;
- `ciphra_tests_q`: 6 casos, 667 asserções, incluindo os 2 do editor E6;
- **0 avisos** do ThreadSanitizer nos dois.

## Contagem e veredito
- S1: 0 · S2: 0 · S3: 2 (RT-30 aberto; RT-31 corrigido)
- Caixas-pretas: `clock_gettime`/`QueryPerformanceCounter`/`mach_absolute_time` (SO; fonte do JUCE lido, custo não medido fora do Linux).
- **Veredito: aprovado com S3.**
