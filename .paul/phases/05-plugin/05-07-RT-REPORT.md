# Revisão RT — plano 05-07 (LUPA ao vivo, Exportar revelação, LUPA sobre arquivo)

Skill aplicada: `rt-safety-reviewer`, com o checklist `docs/base/20` (seções A–D). Data: 2026-12-26. JUCE 9.0.5, alvos VST3/AU (CLAP ainda não). Pontos de entrada: `CIPHRAProcessor::processBlock` / `processBlockBypassed`. O CIPHRA-Q não ganhou nada (sem LUPA, PLAN). O escopo é **o que o 05-07 acrescentou** ao grafo; o resto foi revisto em `05-01-RT-REPORT.md` a `05-06-RT-REPORT.md` e não mudou.

## Grafo novo alcançável do audio thread

| Função | Onde | Achado |
|---|---|---|
| `AlimentoUi::ligado` | `AlimentoUi.h` | load acquire de `ligado_` (atômico lock-free, static_assert) |
| `mediaCanais(buffer, nCanais, n, lupaMono_)` | `CIPHRAProcessor.cpp:26`, chamada em `:427` | cópia e soma em `lupaMono_`, pré-alocado com `maxBlock` em `prepareToPlay`; n ≤ maxBlock garantido pelo retorno de RT-19 (bloco > maxBlock → silêncio e retorno antes) |
| `Escrita::relogio` / `RelogioImagem::posicao` / `Escrita::amostras` | `Colunas.h:89` | aritmética em double, `noexcept`, sem estado novo |
| `AlimentoUi::lupa` | `AlimentoUi.h:104` | sem editor, retorna; com editor, ⌈n/256⌉ `PedacoLupa` (1 KB de amostras + 32 B) montados na pilha e enviados a `FifoSpsc<PedacoLupa, 512, DescartarMaisNovo>::enviar`: lock-free, cheia → descarta e conta (base 20 C5). `PedacoLupa` é trivialmente copiável (static_assert); `std::array<float, 256>` sem inicializador (sem zerar 1 KB por pedaço) |

Custo: com o editor aberto, uma média de canais e uma cópia de n floats por bloco (2 pedaços em 512 amostras). Sem editor: um load atômico.

**Fora do audio thread, com contrato com ele:**
- **FUNDIÇÃO** (`Fundicao.cpp:183–187`): copia a ImageTable (512 KB) para o terceiro triplo buffer (`imagensUi_`) e publica, na thread da FUNDIÇÃO, como já fazia para o Medidor. O triplo buffer é preparado **uma vez, no construtor do processor**, porque o leitor (o editor) pode existir antes do `prepareToPlay` (mesmo cuidado de RT-02); o ponteiro é ligado em `prepareToPlay` antes de `iniciar` (como RT-06). Um escritor, um leitor (message thread) por buffer (RT-24).
- **Message thread (LUPA):** drena a FIFO (sem limite por tique; o anel de 64 s absorve), STFT e rasterização, ρ "nesta lente" a 2 Hz, exportação de PNG. Lê a vista do processor por atômicos (`lupaN_`, `lupaFlags_`, `lupaContraste_`, lock-free, static_assert acrescentado nesta revisão). Não chama nada do audio thread.
- **Thread de leitura de arquivo** (`lupa::LeitorArquivo`, `juce::Thread`, prioridade baixa): troca pedido/resultado com a message thread sob `juce::CriticalSection`. **Nenhuma das duas é o audio thread**, e o audio thread nunca toca esse estado (base 20 C1 vale só para a RT). Cancelamento por `threadShouldExit` entre blocos de 65 536 amostras; o destrutor do editor para a thread (até 10 s; `[medido]` fechar o editor com leitura pendente no teste não trava).

## Seção A (proibições)
Nada novo aloca, trava, faz I/O ou lança exceção no caminho do `processBlock`. `[medido]`:
- 0 alocação em 600 blocos com o editor aberto e a LUPA drenando entre blocos, e a saída bit a bit igual à do processor sem editor (`05-07 AC-6: com a LUPA recebendo…`).
- 0 alocação enchendo a FIFO da LUPA até descartar (800 pedaços → 288 descartes contados) e nenhuma cópia com o editor fechado (`05-07 AC-6: FIFO da LUPA cheia…`).
- Os testes do 05-06 (0 alocação e bit a bit com o editor, ROLO) e do 05-05 (Medidor) continuam verdes.

## Seção B (contratos)
- **n = 0, sem canais, não preparado, bloco > maxBlock:** o bloco da LUPA fica depois dos retornos antecipados (B3/B4/B5, RT-19).
- **Bypass:** `processBlockBypassed` não envia pedaços; `amostrasTotal_` avança, e a lacuna em n₀ faz a LUPA recomeçar a revelação (teste `…a revelação recomeça no próximo pedaço`).
- **Bloco variável:** os pedaços levam n₀ absoluto e p₀ = posição da imagem na 1.ª amostra; a revelação não depende do corte (teste da matriz com pedaços irregulares).
- **Editor que fecha no meio de um bloco:** `lupa()` relê `ligado()`; pedaços que sobram na FIFO são descartados pelo próximo editor pela lacuna em n₀.

## Seção C (comunicação)
| Dado | Mecanismo | Verificado |
|---|---|---|
| Saída → LUPA | FIFO SPSC 512 `PedacoLupa`, DescartarMaisNovo, contador | teste de FIFO cheia; TSan |
| ImageTable → LUPA | terceiro triplo buffer de slots fixos (FUNDIÇÃO escreve, message thread lê) | TSan |
| Vista da LUPA (estado de UI) | 3 atômicos lock-free; leitura em `getStateInformation` pode misturar campos de duas vistas válidas | CPUI v2 em ida e volta |
| Arquivo (pedido/resultado) | `CriticalSection` entre message thread e thread de leitura | TSan nos testes `[arquivo]` |

## Seção D (numérico)
Nada novo no DSP. A média de canais é a mesma operação do Medidor.

## TSan
`build-tsan-plugin` (clang, `-fsanitize=thread`), `[lupa],[ui],[medidor]`: 25 casos, 696 asserções, **0 avisos** em duas rodadas seguidas. Numa primeira rodada, com o código do commit da Task 2, o teste de recusas levou um SIGSEGV dentro do Catch sem aviso de corrida do TSan; não se repetiu em 2 + 3 rodadas (3 sob gdb) nem isolado. Ver "Pendências".

## Achados
Nenhum S1, S2 ou S3. Ajuste feito durante a revisão: `static_assert(is_always_lock_free)` para os atômicos da vista da LUPA no processor (regra de engenharia do CLAUDE.md; não são lidos no audio thread).

## Caixas-pretas
- `juce::AudioFormatReader` (WAV/FLAC) e `GZIPCompressorOutputStream` (zlib): só na thread de leitura e na message thread; fora do grafo do audio thread.

## Pendências
- SIGSEGV único sob TSan no teste `05-07 AC-4: recusas` (ver TSan): sem reprodução. Se voltar, o backtrace do gdb fica em `out/tsan-gdb*.log`.

## Veredito
**Aprovado** (0 S1, 0 S2, 0 S3).
