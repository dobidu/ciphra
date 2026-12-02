# src/plugin — adaptadores JUCE do CIPHRA e do CIPHRA-Q

Planos 05-01 a 05-04. Dois targets: `CIPHRA` (instrumento, Lavd/Cphr) e `CIPHRAQ` (MIDI FX, Lavd/CphQ, ADR-027), com as mesmas fontes comuns (Parametros, Ponte, Estado, SaidaMidi). Única pasta com JUCE (CLAUDE.md). O núcleo (`src/core`) e a FUNDIÇÃO (`src/fundicao`) não sabem que o JUCE existe.

## Arquivos

| Arquivo | Papel |
|---|---|
| `Parametros.*` | `ParameterLayout` do APVTS a partir de `docs/PARAMS.md`: 42 IDs estáveis, `ParameterID` versão 1, nomes e escolhas em UTF-8 (`String::fromUTF8`) |
| `Ponte.*` | Uma vez por bloco, no audio thread: lê os atômicos, preenche `queda::Parametros` e `golpe::ParamsGolpe`, chama os setters da `tinta::Escrita` só quando mudam, transforma parâmetros F em pedidos à FUNDIÇÃO e chama `bombear()` |
| `CIPHRAProcessor.*` | `prepareToPlay` (aloca, liga triplos buffers, inicia a FUNDIÇÃO, envia as fontes) e `processBlock` (cadeia abaixo) |
| `Estado.*` | Formato do blob v1 "CPHS" (ADR-023) e migrador v0 → v1, comum aos dois alvos; os métodos `get/setStateInformation` ficam em cada processor |
| `SaidaMidi.*` | MIDI out comum (05-04): orçamento de 2048 B menos o MIDI in, note-off em off + 1, pendente no bloco seguinte, liberado também em bypass (RT-20) |
| `CIPHRAQProcessor.*` | CIPHRA-Q (ADR-003, ADR-027): MIDI FX, só QUEDA; 21 parâmetros (`criarLayoutQ`); a ponte usa o padrão de PARAMS para os ausentes |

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
10. `tinta::Escrita` nos canais.
11. Rampa linear de `saida.ganho`.
11b. Guarda de segurança (ADR-025): saída não finita ou |y| > 8 (+18 dBFS) → bloco em silêncio, `Escrita::reset()`, `guardaAtivada()`.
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

## O que ainda não está aqui

| Item | Onde |
|---|---|
| Margem de mascaramento e medidor ao vivo | 05-05 |
| Editor próprio (temas B/A), LUPA, cargas, presets | 05-06 a 05-08 |

**Standalone:** o `AudioProcessorPlayer` não reserva o `MidiBuffer`, então o MIDI out pode realocar nos primeiros blocos. O lado JUCE fica `[pendente]`.
