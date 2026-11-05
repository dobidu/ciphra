# Revisão de real-time safety — plano 00-01

Skill: `rt-safety-reviewer` · Data: 2026-11-05 · Checklist: `docs/base/20-checklist-real-time-safety.md`.

**Veredito:** aprovado com S3. Havia um S3 no código, já corrigido (RT-01). Sobram 2 S3 de contrato, documentados.

## Escopo e ponto de entrada

| Item | Valor |
|---|---|
| Ponto de entrada | `CIPHRAProcessor::processBlock` (`src/plugin/CIPHRAProcessor.cpp`) |
| Código alcançável pelo audio thread nesta fase | `src/core/comum/TriploBuffer.h`, `FifoSpsc.h`, `Prng.h` (ainda não chamados pelo processor, mas destinados ao lado RT, SPEC §5) |
| Formatos | VST3 e Standalone (AU entra no 00-02) |
| Framework | JUCE 9.0.5 (commit `d60b7a7`) |

## Call graph de `processBlock`

Cada chamada foi conferida no fonte da 9.0.5:

- **`juce::ScopedNoDenormals` (construtor e destrutor)**
  - Fonte: `juce_FloatVectorOperations.cpp:1544–1563`.
  - Só lê e escreve o registrador de status de ponto flutuante (FPSR), restaurando-o ao sair.
  - Cumpre D1.
- **`AudioBuffer<float>::clear()`**
  - Fonte: `juce_AudioSampleBuffer.h:587–600`.
  - Retorna cedo se a flag `isClear` estiver ligada.
  - Senão, roda `FloatVectorOperations::clear` por canal, com custo O(canais × amostras do bloco) e sem alocação.
- **`MidiBuffer::clear()`**
  - Fonte: `juce_MidiBuffer.cpp:122`, que chama `Array<uint8>::clearQuick()` (`juce_Array.h:210`).
  - O lock dessa `Array` é `DummyCriticalSection`, a lock padrão (`juce_Array.h:65`), portanto um no-op.
  - `ArrayBase::clear()` (`juce_ArrayBase.h:254`) só destrói os elementos e zera `numUsed`, **sem liberar memória**.

## Achados

```
RT-01 [S3] src/core/comum/FifoSpsc.h tamanhoAproximado() — lia cabeca antes de cauda;
      com o consumidor avançando entre as duas leituras, h − t podia dar underflow (valor enorme).
  Regra: 20 §C2/§C5 (estado da FIFO coerente para quem decide transbordo/fim); R6.
  Correção: APLICADA — ler cauda antes de cabeca (cauda ≤ cabeca, ambas monotônicas).

RT-02 [S3] src/core/comum/TriploBuffer.h prepare() — copia T para os 3 slots (pode alocar) e
      reinicia o estado sem sincronização com um leitor ativo.
  Regra: 20 §A1 (alocação), §B1/B10 (chamada fora do audio thread, sem concorrer com process).
  Correção: contrato documentado no header ("fora do audio thread"). Na fase 01, chamar só a
      partir de prepareToPlay, com o processamento parado. Se um host violar isso, publicar um
      TriploBuffer novo por troca de ponteiro (§C3) em vez de re-preparar no lugar.

RT-03 [S3] src/core/comum/TriploBuffer.h escrita() — devolve T& sem impedir que o escritor
      (FUNDIÇÃO) redimensione contêineres internos do slot.
  Regra: 20 §A1, §C3 (capacidade fixada em prepare; SPEC §5 "slots fixos").
  Correção: sem risco para o audio thread, porque a realocação aconteceria no escritor e o leitor
      nunca libera nada. Mesmo assim, na fase 01 o Molde deve usar std::array<Golpe, K_MAX> + contagem.
```

## Verificações positivas

| Regra | Situação |
|---|---|
| A1 alocação | Nenhum `new`, `make_*` ou contêiner que cresce em `publicar`/`atualizar`/`leitura`/`enviar`/`bombear`/`consumir`/`consumirUltimo`/`proximo`. Medido com `rt_alloc_guard.h`: **0 alocações** no lado RT em 10⁶ operações (ver o SUMMARY). |
| A2/A3 locks e espera ativa | Nenhum lock. Nenhum laço de espera nas primitivas: `consumirUltimo` lê no máximo N itens com uma única fotografia da cabeça. |
| A4/A5 I/O e SO | Nenhum. |
| A6 exceções | Todos os métodos do caminho quente são `noexcept`. O `T` da FifoSpsc tem `static_assert(is_trivially_copyable)`. |
| C1 atômicos | `static_assert(std::atomic<uint32_t/uint64_t>::is_always_lock_free)`. |
| C2/C5 FIFO | SPSC pré-alocada (`std::array`), acquire/release, políticas `DescartarMaisNovo` e `Coalescer` declaradas, sem bloquear o produtor. |
| C3/C6 triplo buffer | Troca por `exchange` acq_rel. TSan (clang 18): **0 avisos** no estresse. |
| D1 FTZ/DAZ | `ScopedNoDenormals` no início de `processBlock`, restaurado no destrutor. |
| Determinismo | `Prng` sem estado global; semente explícita. |

## Caixas-pretas não auditadas

Nenhuma no caminho atual: as três chamadas JUCE foram lidas no fonte da 9.0.5.

**Contagem:** S1 0 · S2 0 · S3 3 (RT-01 corrigido; RT-02 e RT-03 documentados, para a fase 01).
