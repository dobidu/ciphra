# Revisão RT — plano 05-05 (Medidor ao vivo)

Skill aplicada: `rt-safety-reviewer`, com o checklist `docs/base/20` (seções A–D). Data: 2026-12-25. JUCE 9.0.5, alvos VST3/AU/CLAP. O ponto de entrada é `CIPHRAProcessor::processBlock` / `processBlockBypassed`, e o escopo é **o que o 05-05 acrescentou** ao grafo. O resto foi revisto em `05-01-RT-REPORT.md` a `05-04-RT-REPORT.md` e não mudou: a saída de áudio fica bit a bit igual com o Medidor ligado (teste `FIFO do medidor cheia… sem afetar o áudio`).

## Grafo novo alcançável do audio thread

| Função | Onde | Achado |
|---|---|---|
| `medidor::Medidor::ligado()` | `Medidor.h` | load atômico (acquire), lock-free |
| `mediaCanais` | `CIPHRAProcessor.cpp:24` | laços sobre `getReadPointer`, sem alocação; buffers `portadorMono_`/`saidaMono_` pré-alocados em `prepareToPlay` |
| `tinta::Escrita::relogio()`, `amostras()` | `Escrita.h` | getters triviais |
| `RelogioImagem::posicao` | `Colunas.h` | aritmética |
| `Medidor::empurrar` | `Medidor.cpp:73` | ver abaixo |
| `comum::FifoSpsc<Pedaco, 1024>::enviar` | `FifoSpsc.h` | lock-free (índices de 64 bits, `is_always_lock_free`); política DescartarMaisNovo (base 20 C5) |
| `Ponte::aplicar` (+2 atribuições: `chaveN1`, `loop`) | `Ponte.cpp:226–227` | sem efeito RT |

`Medidor::empurrar` (noexcept):
- faz um load e um store relaxed/release do contador `nProd_`, que só o audio thread escreve;
- faz um load relaxed de `ligado_`;
- monta um `Pedaco` na pilha (2 × 256 floats + cabeçalho ≈ 2,1 KB) com `std::copy_n` e chama `enviar`.

Nada aloca, trava ou faz I/O. Com o Medidor desligado, retorna depois do contador, sem cópia. `[medido]` pior `empurrar(512)` = 1,6 µs com a thread do Medidor calculando (`test_medidor`). Alocações no `processBlock` com o Medidor ligado = 0 em 20 s (`test_plugin_medidor`, `rt_alloc_guard`).

## Seção B (contratos)
- **n = 0, sem canais, não preparado:** o `processBlock` retorna antes de chegar ao Medidor (B3/B4/B5). `processBlockBypassed` só chama `empurrar` com `preparado_` verdadeiro, e `empurrar` ignora n ≤ 0.
- **Ponteiros nulos:** `empurrar(nullptr, nullptr, …)` só conta as amostras. É assim que o bypass e o Medidor desligado passam.
- **Bloco variável:** `empurrar` fatia em pedaços de 256 amostras, e um bloco de qualquer n ≤ maxBlock vira ⌈n/256⌉ envios.
- **In-place:** as médias são copiadas do buffer antes e depois da `Escrita`, sem escrever nele.
- **`prepareToPlay`:** para o Medidor (`parar()`) junto com a FUNDIÇÃO antes de preparar o triplo buffer de que ele é o leitor (RT-02), e o reinicia depois.

## Seção C (comunicação)
| Dado | Mecanismo | Veredito |
|---|---|---|
| Blocos audio → Medidor | FIFO SPSC de slots fixos, descarte e contagem quando cheia (base 20 C5, C6). A lacuna de índice reinicia a janela na thread | ok |
| ImageTable FUNDIÇÃO → Medidor | segundo triplo buffer, um leitor (thread do Medidor, RT-24). A cópia de 512 KB é feita na thread da FUNDIÇÃO (`Fundicao.cpp:180`) | ok |
| Números Medidor → UI | seqlock sobre atômicos lock-free (`static_assert` em `Medidor.h`) | ok para leitor não RT; ver RT-28 |
| Liga/desliga (UI → audio, Medidor) | `std::atomic<bool>`; contagem de editores em `std::atomic<int>` | ok |

A thread do Medidor nunca é notificada pelo audio thread (polling de 5 ms, base 20 A2), e o audio thread nunca espera por ela.

## Seção D (numérico)
- O audio thread não ganhou nenhum estado de filtro. A FTZ (`ScopedNoDenormals`) continua cobrindo o bloco inteiro.
- A thread do Medidor calcula em double, fora do RT. Não há `std::map` nem `memset` grande no caminho quente.

## Achados

```
RT-27 [S3] src/medidor/Medidor.cpp:83 — Pedaco tem inicializadores {} nos arrays: cada pedaço zera 2 KB na pilha antes
  da cópia.
  Regra: 20 §D (trabalho desnecessário no callback; não é violação de A).
  Medido: 1,6 µs no pior empurrar(512). Correção (se o AC-P1 pedir): tirar o {} dos arrays de Pedaco (o anel da FIFO
  já é value-initialized), copiando só p.n amostras.

RT-28 [S3] src/medidor/Medidor.h — Medidor::numeros() repete a leitura enquanto o seqlock estiver ímpar (espera
  ativa curta, com yield).
  Regra: 20 §A3 (sem espera no audio thread).
  Situação: só a UI (05-06) e os testes leem. O contrato "nunca chamar do audio thread" está no header. Corrigido como
  documentação; sem chamada RT.

RT-29 [S3, corrigido] src/medidor/Medidor.h — nProd_ (escrito pelo audio thread) e ligado_ dividiam a linha de cache
  com membros que a thread do Medidor escreve a cada pedaço (false sharing).
  Regra: 20 §C (comunicação entre threads sem contenção). Correção aplicada: alignas(64) em nProd_, ligado_ e seq_.
```

Também verificado:
- `AudioProcessor::editorBeingDeleted` não é virtual no JUCE 9.0.5 (`juce_AudioProcessor.h:1333`). O desligamento fica no destrutor do editor, na message thread, e não toca o audio thread.
- O `Ponte::saida().chaveN1` é o N1 pedido, não o da tabela publicada. Durante uma troca de CHAVE, o Medidor pode ler uma janela com o N1 novo sobre a tabela velha. Isso é só medida e não afeta o áudio. Aberto como observação para o 05-06 (mostrar "medindo" depois de trocar a CHAVE), sem RT.

## Testes que cobrem
- `medidor.*`: desligado não copia nem calcula; descarte contado com a FIFO cheia; `empurrar` sem alocação com a thread ativa; publicação igual ao offline.
- `plugin.05-05 AC-3*`:
  - 0 alocações no `processBlock` com o Medidor ligado;
  - saída bit a bit igual com e sem Medidor;
  - liga e desliga pelo editor, com contagem.
- TSan `[medido]` em 2026-12-25:
  - núcleo + Medidor + FUNDIÇÃO: 135/135, 0 avisos;
  - plugin: 20 casos passam e 2 são pulados (guarda de alocação sob sanitizer), 0 avisos;
  - CIPHRA-Q: 4 casos, 0 avisos.

## Caixas-pretas não auditadas
- `juce::AudioBuffer::getReadPointer`/`getWritePointer` (já auditados no 05-01; inalterados).
- `std::copy_n` (libstdc++, trivial para float).

## Contagem e veredito
| Severidade | Abertos | Fechados neste plano |
|---|---|---|
| S1 | 0 | — |
| S2 | 0 | — |
| S3 | 2 (RT-27, RT-28) | RT-29 |

**Veredito: aprovado com S3.** Seguem abertos de planos anteriores, sem mudança: RT-21 (Standalone, fase 06), RT-25 (CHAVE sem aviso), RT-26 (CIPHRA-Q, fase 06).
