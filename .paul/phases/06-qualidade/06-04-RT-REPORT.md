# Revisão RT — plano 06-04 (wrapper CLAP)

Skill: rt-safety-reviewer (base 20). Data: 2026-12-26.

- **Entrada da audio thread:** `ClapJuceWrapper::process` (clap-juce-extensions `b37119e`, `src/wrapper/clap-juce-wrapper.cpp`), que chama `CIPHRAProcessor::processBlock` / `CIPHRAQProcessor::processBlock` (JUCE 9.0.5).
- **Escopo:** o caminho novo, do `process` do CLAP até o `processBlock`. O `processBlock` e tudo abaixo dele não mudaram neste plano e foram auditados no `05-08-RT-REPORT.md` e no `06-01-RT-REPORT.md`.
- **Mudança nossa no plano:** só o texto dos parâmetros (`Parametros.cpp`: `flutuante()` e a inversa de `queda.duracao`), que roda no message thread (o host pede texto pela extensão `params`, fora do `process`).

## Grafo do `process` (l. 1612–1881)

| Passo | Linha | Observação |
|---|---|---|
| Ponteiro do transporte | 1616–1628 | Guarda o ponteiro do host; o `getPosition()` (l. 869) devolve `Optional<PositionInfo>` por valor |
| `pushUIQueueToOutputEvents` | 1904–1935 | `pop` de fila lock-free (l. 101, sobre `AbstractFifo`) + `try_push` do host |
| Eventos de entrada → `MidiBuffer` | 1648–1656, 1936–1983 | `addEvent` com `MidiMessage` de 3 bytes (armazenamento interno, sem heap) |
| Divisão do bloco | 1680–1684 | `CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES` = 0 (padrão, `ClapTargetHelpers.cmake:38`): bloco inteiro, uma chamada a `processBlock` por `process` |
| Buffers | 1663–1828 | `std::array` de 128 ponteiros na pilha; `AudioBuffer<float>` sobre os ponteiros do host (sem alocar); entrada copiada para a saída quando o host não faz in-place (`FloatVectorOperations::copy`) |
| `processBlock` | 1837 | Nosso; `ScopedNoDenormals` no início (CIPHRAProcessor.cpp:358, CIPHRAQProcessor.cpp:118) |
| Notas de saída | 1846–1868 | Itera o `MidiBuffer`, monta `clap_event_midi` na pilha e faz `try_push` |
| `midiBuffer.clear()` | 1870 | Não libera memória (JUCE `MidiBuffer::clear` mantém a capacidade) |

O `MidiBuffer` do wrapper recebe `ensureSize(2048)` no `activate` (l. 945), fora do audio thread. São os mesmos 2048 B dos wrappers VST3/AU (FONTES S2), então o orçamento R3a da `SaidaMidi` vale igual. O processor nasce por `::createPluginFilter()` (l. 2668) sem `wrapperType` próprio. O valor fica `wrapperType_Undefined` e o MIDI out continua ligado: a ADR-032 só desliga o Standalone.

## Seção A (proibições)

- **RT-33 [S2, terceiro] `clap-juce-wrapper.cpp:1979` e `:1955–1979`: alocação do wrapper no audio thread, em dois casos.**
  - **Sysex de entrada:** `juce::MidiMessage(buffer, size)` aloca no heap acima do armazenamento interno.
  - **Excesso de entrada:** `MidiBuffer::addEvent` realoca se a entrada passar dos 2048 B reservados.
  - **Alcance:** só com sysex do host, ou com mais de ~227 eventos curtos num bloco (9 B cada no `MidiBuffer`: tempo int32 + tamanho uint16 + 3 bytes; a mesma conta do R3a, 18 B por golpe). O CIPHRA não usa sysex, mas o dialeto MIDI declarado (l. 1106) permite que o host mande. O wrapper VST3 do JUCE tem o mesmo limite de 2048 B (S2).
  - **Regra:** base 20 §A1 (alocação no callback).
  - **Correção:** não há correção no adaptador, porque o `MidiBuffer` e a conversão são do wrapper. Um patch local exige ADR (limite do plano).
  - **[recomendação]** Relatar ao projeto clap-juce-extensions: reservar mais no `activate` e ignorar sysex quando o processor não o consome. **Pendência aberta.**
- **RT-34 [S3, JUCE] `clap-juce-wrapper.cpp:1546–1558` → `juce_AudioProcessorParameter.cpp:113` (`listenerLock`, `CriticalSection`): lock no audio thread quando chega um evento de parâmetro.**
  - É o mesmo caminho do wrapper VST3 do JUCE (`juce_audio_plugin_client_VST3.cpp:3600` → `setValueNotifyingHost`). O APVTS ainda passa pelo `LockedListeners` (`juce_AudioProcessorValueTreeState.cpp:183`).
  - Só há disputa quando o message thread adiciona ou remove um listener, por exemplo um attachment do editor ao abrir ou fechar.
  - Não é regressão do CLAP.
  - **Regra:** base 20 §A2.
  - **Correção:** nenhuma no plano. Está no JUCE, e a alternativa seria trocar o APVTS.
- **Sem achados nossos:** o `processBlock` é o mesmo do VST3; o texto dos parâmetros não roda no `process`.

## Seção B (contratos)
- **`numSamples`:** o host manda `frames_count` entre `minFrameCount` e `maxFrameCount` do `activate`. Com resolução 0 há um único `processBlock` por bloco, e os contratos do 06-01 (`[contratos]`: 0, 1, 7, …, `maxBlock`, in-place) cobrem o que chega.
- **Barramentos:** o `AudioBuffer` junta entradas e saídas como o JUCE espera (l. 1809). No CIPHRA-Q sem entrada de áudio, o validador pula os testes de entrada ("does not have any input audio ports").
- **Parâmetros:** chegam no início do bloco, com resolução 0. A Ponte lê os atômicos uma vez por bloco, então não há perda (SPEC §5).
- **`FIXME("Handle bypass and deactivated states")` (l. 1821, 1836):** o wrapper não trata bypass do host. O CIPHRA tem `saida.bypass` próprio (RT-20) e o CIPHRA-Q também.
- **Thread-check:** o wrapper usa a extensão `thread-check` do host quando existe (l. 948) e não usa `thread_local`.

## Seção C (comunicação)
- Fila UI → host: lock-free (l. 101). O nosso lado não mudou.

## Seção D (numérico)
- FTZ/DAZ: o wrapper não liga; o nosso `processBlock` liga (RT-10).
- Áudio de 64 bits: não suportado (`supportsDoublePrecisionProcessing` = false). O wrapper usa o caminho `float`, e o validador pula os testes de 64 bits.

## Medido / verificado
- **clap-validator 0.4.1:** 44 testes nos dois alvos.
  - CIPHRA: 34 passaram, 0 falharam, 1 aviso, 9 pulados.
  - CIPHRA-Q: 33 passaram, 0 falharam, 1 aviso, 10 pulados.
  - Os testes de processamento passam com notas e transporte: `process-note-out-of-place-basic`, `process-note-inconsistent`, `process-audio-basic-*`, `process-audio-denormals`, `process-varying-*`, `param-fuzz-*`, `state-reproducibility-*` e `transport-fuzz-*`.
- **Alocação:** não foi medida com o wrapper instanciado, porque não há host CLAP no harness de teste. A ausência de alocação própria no caminho comum (notas de 3 bytes, até 2048 B) vem da leitura acima, com as linhas citadas. Os `[contratos]` contam 0 alocações em `processBlock` com `MidiBuffer` de 2048 B (06-01).

## Contagem
- S1: 0 · S2: 1 (RT-33, de terceiro) · S3: 1 (RT-34, do JUCE, igual ao VST3).
- Nossos: 0.

## Caixas-pretas
- **Host CLAP real:** a ordem de `activate` / `start_processing`, a thread do `params.flush` e a reentrância só se provam num host. Bitwig ou Reaper, no checkpoint ou no 06-05.
- **`juce::MidiMessage` com sysex:** o limite exato do armazenamento interno não foi lido nesta revisão (o JUCE guarda até `sizeof(uint8*)` bytes inline). Não muda a classificação.

## Veredito
**Aprovado com S3** no que é nosso.

- O RT-33 (S2) é do wrapper e fica como pendência para o host real (06-05) e para relatar ao projeto. Não bloqueia pela ADR-012, porque o clap-validator passa.
- Se o Carlos não aceitar o S2 de terceiro no beta, a alternativa é tirar o CLAP da v1 (ADR-012).
