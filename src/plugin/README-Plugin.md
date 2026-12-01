# src/plugin — adaptador JUCE do CIPHRA

Plano 05-01. Única pasta com JUCE (CLAUDE.md). O núcleo (`src/core`) e a FUNDIÇÃO (`src/fundicao`) não sabem que o JUCE existe.

## Arquivos

| Arquivo | Papel |
|---|---|
| `Parametros.*` | `ParameterLayout` do APVTS a partir de `docs/PARAMS.md`: 42 IDs estáveis, `ParameterID` versão 1, nomes e escolhas em UTF-8 (`String::fromUTF8`) |
| `Ponte.*` | Uma vez por bloco, no audio thread: lê os atômicos, preenche `queda::Parametros` e `golpe::ParamsGolpe`, chama os setters da `tinta::Escrita` só quando mudam, transforma parâmetros F em pedidos à FUNDIÇÃO e chama `bombear()` |
| `CIPHRAProcessor.*` | `prepareToPlay` (aloca, liga triplos buffers, inicia a FUNDIÇÃO, envia as fontes) e `processBlock` (cadeia abaixo) |
| `Estado.*` | Blob v1 "CPHS" (ADR-023); migrador v0 → v1 |

## Cadeia do `processBlock`

1. `ScopedNoDenormals` (RT-10).
2. 0 amostras, sem canais ou não preparado → retorno (base 20 B3/B4).
3. `PositionInfo` → `queda::Transporte`. Campos `Optional` ausentes ficam ausentes (SPEC §3.5).
4. Ponte (parâmetros → núcleo, pedidos à FUNDIÇÃO).
5. Bypass (`saida.bypass`, também `getBypassParameter`) → silêncio, com o MIDI in intacto.
6. MIDI in: note-ons → `EventoNota`, até 128 por bloco, com o excesso contado (RT-05).
7. Agendador, com orçamento B = 113 golpes por bloco para a voz (R3a).
8. `PoolVozes` num buffer mono.
9. Cópia para os canais.
10. `tinta::Escrita` nos canais.
11. Rampa linear de `saida.ganho`.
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
- **1 compasso = 4 PPQ (4/4):** `[pendente]`, como no núcleo.

## O que ainda não está aqui

| Item | Onde |
|---|---|
| `tinta.portador` (Sidechain, Ambos), teto de Ē contra realimentação | 05-02 |
| `tinta.inicio`, `tinta.loop`, rampa de c | 05-02 (o núcleo ainda não tem âncora de coluna) |
| Fades de troca de CHAVE (RT-08/RT-15); NOTA_TRANSPORTE e BPM sem host | 05-02 |
| CIPHRA-Q | 05-02 |
| Margem de mascaramento e medidor ao vivo | 05-03 |
| Editor próprio (temas B/A), LUPA, cargas | 05-04, 05-05 |

**Standalone:** o `AudioProcessorPlayer` não reserva o `MidiBuffer`, então o MIDI out pode realocar nos primeiros blocos. O lado JUCE fica `[pendente]`.
