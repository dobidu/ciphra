# Revisão RT — plano 06-01

Skill: rt-safety-reviewer (base 20). Data: 2026-12-26. Entrada da audio thread: `CIPHRAProcessor::processBlock` e
`CIPHRAQProcessor::processBlock` (JUCE 9.0.5; VST3, AU, Standalone no CIPHRA). Escopo: o que o 06-01 mudou no caminho
de `process()` ou no contrato com ele. O resto do grafo foi auditado no `05-08-RT-REPORT.md` e não mudou.

## Mudanças auditadas

| Mudança | Thread | Grafo |
|---|---|---|
| `midiOutPermitido_` (ADR-032) em `SaidaMidi::escrever(..., s.midiOut && midiOutPermitido_)` | audio (leitura) / construtor (escrita) | `processBlock` → `SaidaMidi::escrever` → `liberarPendentes`, `MidiBuffer::addEvent` |
| `Pedaco` sem `{}` nos arrays (RT-27) | audio | `processBlock` → `Medidor::empurrar` → `std::copy_n` → `FifoSpsc::enviar` |
| CIPHRA-Q sem `TriploBuffer<golpe::Amostra>`; `Fundicao::iniciar(..., nullptr)` (RT-26) | message (prepare) / FUNDIÇÃO | fora do audio thread; `Fundicao::construirAmostra` já sai com `amostras_ == nullptr` (Fundicao.cpp:240) |
| `plugin::alinharAoEstado` depois de `replaceState` | message (`setStateInformation`) | `RangedAudioParameter::setValue`, que escreve atômicos lidos pela Ponte; a ponte não muda |
| `CIPHRAQProcessor::getProgramName` com nome | message | fora do audio thread |

## Seção A (proibições)
- `midiOutPermitido_`: um `bool` simples, escrito só no construtor (antes de qualquer `prepareToPlay`) e só lido depois.
  Não há corrida: o host só chama `processBlock` depois de construir o processor e preparar. Sem alocação.
  Com `false`, a `SaidaMidi` só libera note-offs pendentes. Esses não existem, porque nunca escreveu note-on.
  Logo, nenhum `addEvent` acontece no MidiBuffer do Standalone, que não tem reserva.
- `Medidor::empurrar`: deixou de zerar 2 × 1 KB por pedaço (base 20 D3). A cópia para o anel da `FifoSpsc` continua
  sendo do pedaço inteiro (cópia trivial de 2 KB, fixa e sem alocação). Mudar isso tocaria `src/core/`, fora do plano.
  Os bytes além de `p.n` ficam indeterminados no anel, mas o consumidor lê só `i < p.n` (Medidor.cpp, `drenar`).
  Copiar um objeto trivialmente copiável com bytes indeterminados é cópia de representação, sem leitura de valor.
- `alinharAoEstado` / `getProgramName`: message thread. Usam `dynamic_cast`, `juce::String` e `setValue`, todos
  permitidos fora do audio thread. `setValue` só escreve o atômico do parâmetro (APVTS), e a Ponte o lê como antes.

Medido: `[contratos]` conta 0 alocações em `processBlock` nos dois processors, a 44,1, 48 e 96 kHz, com bloco
aleatório e com sidechain fora do contrato. `[rt]` do 05-01 segue verde (ctest 206/206 → 208 com os novos).

## Seção B (contratos)
- B3/B4 (n = 0, sem canais): testados nos dois processors e nas três taxas (`test_plugin_contratos.cpp`).
- B5 (ponteiro nulo): o wrapper VST3 do JUCE 9.0.5 não entrega ponteiro nulo ao `processBlock`. Se o barramento
  está inativo, zera o scratch; se um barramento ativo vem nulo, devolve buffer vazio
  (`juce_VST3Common.h`, `validateLayouts` e `setUpInputChannels`, lidos em 2026-12-26). O caso alcançável, o buffer
  com menos canais que o layout, está testado: a leitura do sidechain checa `idx < buffer.getNumChannels()`.
- B6 (bloco variável): blocos aleatórios de 1 a 512 contra blocos de 512, com |Δ|rel ≤ 1e-6 e MIDI igual, nas três
  taxas e nos dois processors.
- In-place: o buffer que refere a memória do host dá o mesmo resultado, bit a bit, que o buffer próprio, com
  sidechain em Ambos.

## Seção C (comunicação)
Nada novo. `midiOutPermitido_` não é compartilhado entre threads depois da construção, por isso não é atômico.
Ficaria errado se alguém passasse a escrevê-lo depois de `prepareToPlay`; o comentário no header registra isso.

## Seção D (numérico)
RT-27 tira um zeramento por pedaço (D3). Sem outras mudanças.

## Achados
- **RT-21 [S3] → fechado (ADR-032, proposta até o checkpoint).** No Standalone o MidiBuffer do
  `AudioProcessorPlayer` não tem reserva: `incomingMidi` é privado (juce_AudioProcessorPlayer.h:146) e não há
  `ensureSize`. O MIDI out fica desligado no Standalone; VST3 e AU continuam com 2048 B (FONTES S2).
  O wrapperType vem de `createPluginFilterOfType(wrapperType_Standalone)` (juce_StandaloneFilterWindow.h:449) e é
  fixado no construtor do AudioProcessor (juce_AudioProcessor.cpp:52), conferido em 2026-12-26.
- **RT-26 [S3] → fechado.** O CIPHRA-Q aloca [medido] 3,34 MB no construtor + prepare (antes: 14,87 MB). Teste:
  `q.RT-26`, que reprova o código antigo.
- **RT-27 [S3] → fechado em parte.** O zeramento saiu. Resta a cópia trivial de 2 KB por pedaço para o anel da FIFO,
  que é custo fixo, sem alocação nem lock. Fechá-la exige uma API de escrita no lugar na `FifoSpsc` (núcleo):
  fica registrado, sem severidade nova.
- Sem achados novos.

## Contagem
- S1: 0 · S2: 0 · S3: 0 novos; fechados RT-21, RT-26 e RT-27 (RT-27 com resto anotado). Seguem abertos RT-25, RT-28
  e RT-30 (fora do escopo do 06-01).

## Caixas-pretas
- `juce::MidiBuffer::addEvent` (lido no 05-01: não realoca dentro da capacidade, FONTES S2).
- `RangedAudioParameter::setValue` no message thread (fora do audio thread; o atômico é o mesmo de antes).

## Veredito
**Aprovado com S3** (só os abertos de planos anteriores). Nada do que o 06-01 mudou aloca, trava ou faz I/O no audio
thread, e o contador confirma isso nos dois processors.
