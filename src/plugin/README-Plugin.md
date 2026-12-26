# src/plugin — adaptadores JUCE do CIPHRA e do CIPHRA-Q

Planos 05-01 a 05-05. Dois targets: `CIPHRA` (instrumento, Lavd/Cphr) e `CIPHRAQ` (MIDI FX, Lavd/CphQ, ADR-027), com as mesmas fontes comuns (Parametros, Ponte, Estado, SaidaMidi). Única pasta com JUCE (CLAUDE.md). O núcleo (`src/core`), a FUNDIÇÃO (`src/fundicao`) e o Medidor (`src/medidor`) não sabem que o JUCE existe.

## Arquivos

| Arquivo | Papel |
|---|---|
| `Parametros.*` | `ParameterLayout` do APVTS a partir de `docs/PARAMS.md`: 42 IDs estáveis, `ParameterID` versão 1, nomes e escolhas em UTF-8 (`String::fromUTF8`) |
| `Ponte.*` | Uma vez por bloco, no audio thread: lê os atômicos, preenche `queda::Parametros` e `golpe::ParamsGolpe`, chama os setters da `tinta::Escrita` só quando mudam, transforma parâmetros F em pedidos à FUNDIÇÃO e chama `bombear()` |
| `CIPHRAProcessor.*` | `prepareToPlay` (aloca, liga triplos buffers, inicia o Medidor e a FUNDIÇÃO, envia as fontes) e `processBlock` (cadeia abaixo). O editor próprio liga o Medidor e o `AlimentoUi` enquanto existe (contagem) |
| `Estado.*` | Formato do blob v1 "CPHS" (ADR-023) e migrador v0 → v1, comum aos dois alvos; os métodos `get/setStateInformation` ficam em cada processor |
| `SaidaMidi.*` | MIDI out comum (05-04): orçamento de 2048 B menos o MIDI in, note-off em off + 1, pendente no bloco seguinte, liberado também em bypass (RT-20) |
| `CIPHRAQProcessor.*` | CIPHRA-Q (ADR-003, ADR-027): MIDI FX, só QUEDA; 21 parâmetros (`criarLayoutQ`); a ponte usa o padrão de PARAMS para os ausentes |
| `FonteEditor.h` | O que os editores pedem ao processor (APVTS, AlimentoUi, tema, imagem, Medidor); implementado pelos dois processors |
| `AlimentoUi.h` | Audio → UI (05-06): FIFO SPSC de golpes (1024, descarte e contagem), triplo buffer do Molde publicado pela FUNDIÇÃO, atômicos de carga do bloco, rolos ativos, duração do rolo e transporte. Nada é escrito com o editor fechado |
| `EstadoUi.h` | Bloco `ui` do CPHS: "CPUI" + versão 1 + tema; bloco ausente ou inválido → Fósforo |
| `ui/Tema.*` | Paletas Fósforo/Caderno (canvas `Main.dc.html`), fontes embutidas (OFL 1.1, `resources/fontes`, ADR-029) e o LookAndFeel |
| `ui/Componentes.*` | Folha E5: knob, campo, barra, segmentado, interruptor, lista, indicador CHAVE, medidor, zona de soltar; attachments por ID, teclado de E7, acessibilidade |
| `lupa/Revelacao.*` | Revelação da LUPA (C++ puro): anel de 64 s, STFT Hann com hop N/4 na faixa e duração da vista, medianas por bin (plano 05-07) |
| `lupa/Lente.h` | ρ de um trecho com qualquer N, como o Medidor ("nesta lente", ρ₁/ρ₂ do PNG) |
| `lupa/ExportarPng.*` | PNG de 8 bits cinza com tEXt e CRC-32 da PNG spec (Exportar revelação, AC-L1) |
| `lupa/ArquivoLupa.*` | LUPA sobre arquivo: leitura WAV/FLAC a 48 kHz e STFT/ρ numa thread de trabalho (AC-L2, ADR-030) |
| `ui/Paineis.*`, `ui/Editores.cpp` | Cabeçalho, QUEDA, GOLPE, ROLO, LUPA (espectro, vista, modo arquivo, exportar; medidores), TINTA, Avançado; `EditorCIPHRA` (960 × 600) e `EditorQ` (600 × 360). Timers na message thread: ROLO a 30 Hz, o resto a 10 Hz |

## Cadeia do `processBlock`

1. `ScopedNoDenormals` (RT-10).
2. 0 amostras, sem canais ou não preparado → retorno (base 20 B3/B4).
3. `PositionInfo` → `queda::Transporte`. Campos `Optional` ausentes ficam ausentes (SPEC §3.5).
4. Ponte (parâmetros → núcleo, pedidos à FUNDIÇÃO). Tempo da tinta (ADR-026): com o transporte tocando (PPQ e BPM presentes), relógio externo com posição = (PPQ − PPQ do compasso `tinta.inicio`)·60/BPM·c, compasso pela fórmula do host (4/4 se ausente); senão, relógio interno. `tinta.loop` → `setLoop`. Pedido de imagem com CHAVE ou semente de fase nova → `avisarChaveNova()` (troca só com o ganho de tinta em 0).
5. Bypass (`saida.bypass`, também `getBypassParameter`) → silêncio, com o MIDI in intacto.
6. MIDI in: note-ons → `EventoNota`, até 128 por bloco, com o excesso contado (RT-05).
7. Agendador, com orçamento B = 113 golpes por bloco para a voz (R3a).
8. `PoolVozes` num buffer mono.
9. Sidechain (copiado antes de escrever a saída) e portador por `tinta.portador` (ADR-024): GOLPE = voz; Sidechain = sidechain, com a voz muda; Ambos = soma. Saída mono com sidechain estéreo usa a média.
9b. Medidor ligado: média dos canais do portador em `portadorMono_` (referência da Margem).
10. `tinta::Escrita` nos canais. Medidor ligado: média dos canais da saída em `saidaMono_` (antes do ganho de saída: a Margem compara com o portador sem ganho) e posição da imagem no início do bloco, `relogio().posicao(amostras() − n)`, com c/fs.
11. Rampa linear de `saida.ganho`.
11b. Guarda de segurança (ADR-025): saída não finita ou |y| > 8 (+18 dBFS) → bloco em silêncio, `Escrita::reset()`, `guardaAtivada()`. O Medidor recebe o silêncio.
11c. `Medidor::empurrar` (ADR-028): pedaços de 256 amostras na FIFO SPSC, descarte contado se cheia. Desligado, só conta as amostras (sem cópia). Em bypass também só conta: a lacuna reinicia a janela.
12. MIDI out:
    - note-on no golpe e note-off na amostra seguinte, `[recomendação]` "one-shot";
    - o note-off que cai depois do fim do bloco sai na amostra 0 do bloco seguinte, com prioridade. Assim o MIDI out não depende do tamanho de bloco;
    - só escreve o que cabe nos 2048 B que os wrappers reservam (FONTES S2), descontando o MIDI in. O excesso é descartado e contado.

## Escolhas registradas `[recomendação]` (APPLY-LOG do 05-01)

- **`queda.duracao`:** um ID guarda a posição u ∈ [0, 1].
  - Com sync: 7 passos (1/16 a 4 compassos).
  - Sem sync: 20·200^u ms.
- **`queda.grade`:** tercinas = 1/8T, 1/16T e 1/32T.
- **Tetos de c e B no APVTS:** δ_max/2 da janela viável (SPEC §4.2). A ponte limita ao δ/2 da CHAVE atual e conta (`limitacoes()`).
- **1 compasso = 4 PPQ (4/4):** `[pendente]` no QUEDA, como no núcleo. A âncora da tinta usa a fórmula do host (4·num/den).
- **BPM variável dentro do trecho:** a posição da tinta usa o BPM do bloco (exata com BPM constante) `[pendente]`.

## Cargas e presets (plano 05-08, ADR-031)
- `cargas/CargaImagem`: leitura PNG/JPG (`ImageFileFormat::loadFrom`), luminância BT.709, `propor()` (recorte / grande demais > 2048 px / colunas demais > 1024 com 64 fileiras), redução por média de área (`fundicao::reamostrarImagem`).
- `cargas/CargaAmostra`: WAV/AIFF/FLAC (`registerBasicFormats`), mono = média, corte em 2^17, espectro unilateral e energia na banda.
- `cargas/TarefaFundo`: uma `juce::Thread` por painel; o último pedido vence, resultado sob mutex; nada passa pelo audio thread.
- `FonteEditor::carregarImagemUsuario/carregarAmostraUsuario`: message thread → FUNDIÇÃO (área de preparo), `tinta.linhas` pelo APVTS.
- `Presets`: 7 programas (`getNumPrograms`/`setCurrentProgram`); aplicar = `setValueNotifyingHost` em todos os parâmetros menos `saida.bypass` e volta às fontes padrão. Índice e nomes das cargas no bloco `ui` (CPUI v3).

## O que ainda não está aqui

| Item | Onde |
|---|---|
| Redimensionar o editor | `[pendente]` (fora do 05-06) |

**Medidor:** `AudioProcessor::editorBeingDeleted` não é virtual no JUCE 9.0.5 (`juce_AudioProcessor.h:1333`, conferido em 2026-12-25), então o desligamento fica no destrutor do editor. `[medido]` com o Medidor ligado, o `processBlock(512)` da Substituição custa o mesmo que desligado (≈ 110 µs médio nos dois, ruído de medida maior que a diferença; `test_plugin_medidor`).

**Standalone:** o `AudioProcessorPlayer` não reserva o `MidiBuffer`, então o MIDI out pode realocar nos primeiros blocos. O lado JUCE fica `[pendente]`.
