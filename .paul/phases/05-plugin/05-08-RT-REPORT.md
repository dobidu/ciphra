# Revisão RT — plano 05-08 (cargas F4/F5, presets de fábrica) e fechamento da fase 05

Skill aplicada: `rt-safety-reviewer`, com o checklist `docs/base/20` (seções A–D). Data: 2026-12-26. JUCE 9.0.5, alvos VST3/AU/Standalone (CLAP ainda não). Pontos de entrada: `CIPHRAProcessor::processBlock` / `processBlockBypassed` e `CIPHRAQProcessor::processBlock`.

Escopo: (1) o que o 05-08 acrescentou; (2) a fase 05 inteira, pelo grafo já revisto em `05-01-RT-REPORT.md` a `05-07-RT-REPORT.md`, conferindo que nada mudou nele e revisitando os achados abertos.

## 1. O que o 05-08 acrescentou

### Grafo alcançável do audio thread
**Nada novo.** O diff de `CIPHRAProcessor.cpp` entre o PLAN (f8cf106) e o APPLY não toca `processBlock`, `processBlockBypassed` nem nada que eles chamem; `src/core/**` e `src/fundicao/**` não mudaram (fronteira do PLAN). As cargas chegam ao audio thread pelos caminhos já revistos:
- ImageTable e Amostra novas: área de preparo da FUNDIÇÃO (mutex só entre threads não RT) → triplo buffer de slots fixos (C_MAX × R_MAX; AMOSTRA_MAX), revisto em 04-05/05-01.
- `tinta.linhas` do recorte: parâmetro do APVTS (atômico) → Ponte → `pedirImagem` (FIFO SPSC, RT-17).
- Preset: `setValueNotifyingHost` em cada parâmetro → atômicos do APVTS → Ponte no próximo bloco.

### Fora do audio thread, com contrato com ele
| Caminho | Thread | Mecanismo | Achado |
|---|---|---|---|
| Decodificar PNG/JPG, reduzir, ler WAV/AIFF/FLAC, espectro | `cargas::TarefaFundo` (uma `juce::Thread` por painel) | pedido/resultado sob `std::mutex` entre a message thread e a de trabalho; o último pedido vence; cancelamento por id | nunca o audio thread |
| `carregarImagemUsuario` / `carregarAmostraUsuario` | message thread | `setValueNotifyingHost(tinta.linhas)`, `Fundicao::carregarImagem/Amostra` (mutex da área de preparo), `mutexFontes_` | `mutexFontes_` não é tomado no audio thread (conferido: todas as 21 ocorrências estão em funções de message thread, estado ou FUNDIÇÃO) |
| `setCurrentProgram` | message thread (ver abaixo) | `presets::aplicar` + troca das fontes sob `mutexFontes_` + `enviarFontesParaFundicao` | ok |
| `getCurrentProgram`, `presetAtual`, `versaoAmostra` | qualquer | `std::atomic<int>` / `std::atomic<uint64_t>` | `static_assert(is_always_lock_free)` cobre `int`; ver RT-32 |

**De que thread o host chama `setCurrentProgram`** (conferido nos wrappers do JUCE 9.0.5):
- VST3 (`juce_audio_plugin_client_VST3.cpp:1046`): só em `ProgramChangeParameter::setNormalized`, no **edit controller** (thread de UI no modelo de threads do VST3). No lado do processor, o parâmetro de programa é um `AudioParameterInt` comum (`:721`); mudanças dele em `processParameterChanges` (`:3559`) só gravam o valor e **não** chamam `setCurrentProgram`.
- AU (`juce_audio_plugin_client_AU_1.mm:1670`): em `SetProperty(kAudioUnitProperty_PresentPreset)`, thread principal.
- LV2/VST2 chamam de outros lugares, mas não estão entre os formatos do CIPHRA.

## Seção A (proibições)
Nada novo aloca, trava, faz I/O ou lança exceção no caminho do `processBlock`. `[medido]`:
- `05-08 AC-6: trocas de imagem e amostra sem alocação no processBlock`: 0 alocação tocando antes, durante a construção na FUNDIÇÃO e depois da troca (imagem 96 × 64 do usuário + amostra a 44,1 kHz).
- `05-08 AC-4 (AC-F3)`: 0 alocação em 10 s de render com o Medidor ligado, para cada um dos 7 presets.

## Seção B (contratos)
- O preset não mexe em `saida.bypass` (é do host).
- A troca de R (64 → 96 → 128 → 51) muda a geometria da ImageTable dentro dos slots fixos; a TINTA já tratava R variável (fase 04).
- Amostra em fs ≠ 48 kHz: `golpe::Amostra` guarda fs_a (03-02); altura conferida a 44,1 e 96 kHz (±1 cent).

## Seção C (comunicação)
Sem mecanismo novo entre o audio thread e as outras threads. Entre threads não RT: o mutex da `TarefaFundo` e `mutexFontes_` (sem espera ocupada; a message thread espera no máximo uma cópia de vetor).

## Seção D (numérico)
Nada novo no DSP.

## 2. Fase 05 inteira

Grafo da fase (05-01 a 05-07): `processBlock` → guarda de bloco (RT-19), `ScopedNoDenormals`, Ponte (parâmetros, tempo do host, CHAVE, loop), Agendador/PoolVozes/Escrita, SaidaMidi (2048 B), sidechain, guarda de +18 dBFS (ADR-025), Medidor (FIFO), AlimentoUi (golpes, carga, LUPA). Nenhum desses arquivos mudou no 05-08 (`git diff f8cf106 -- src/core src/fundicao src/medidor src/plugin/Ponte* src/plugin/AlimentoUi.h src/plugin/SaidaMidi*` vazio). Os testes de 0 alocação e bit a bit de todos os planos da fase continuam verdes (ctest 199/199).

### Achados abertos, revisitados
| Achado | Severidade | Situação no fim da fase 05 |
|---|---|---|
| RT-21 Standalone sem `ensureSize` no `MidiBuffer` do `AudioProcessorPlayer` | S3 | aberto; Standalone só para teste; fase 06 |
| RT-25 aviso de CHAVE nova depende de a Ponte ver a mudança | S3 | aberto, sem mudança (o recorte muda `tinta.linhas` pelo mesmo caminho de qualquer automação) |
| RT-26 CIPHRA-Q aloca o triplo buffer de Amostra sem usar | S3 | aberto; memória, não glitch; fase 06 |
| RT-27 `Pedaco` do Medidor zera 2 KB na pilha por pedaço | S3 | aberto; custo medido desprezível (05-05) |
| RT-28 `Medidor::numeros()` repete a leitura com seqlock ímpar | S3 | aberto; leitor não RT |
| RT-30 `Time::getHighResolutionTicks` duas vezes por bloco com o editor aberto | S3 | aberto; chamada de SO sem lock (vDSO no Linux) |

### Achado novo
RT-32 [S3] `src/plugin/CIPHRAProcessor.h:203` — `std::atomic<std::uint64_t> versaoAmostra_` sem `static_assert(is_always_lock_free)`.
  Regra: base 20 C1; regra de engenharia do CLAUDE.md ("escalares em `std::atomic` com `static_assert`").
  Efeito: nenhum no audio thread (só message thread e estado o tocam); em 32 bits sem atômico de 64 bits seria um lock.
  Correção: acrescentar `std::atomic<std::uint64_t>::is_always_lock_free` ao `static_assert` da linha 201. **Corrigido nesta revisão.**

## TSan
`build-tsan-plugin` (clang, `-fsanitize=thread`), `[cargas],[presets],[lupa],[ui],[medidor]`: 38 casos, 1069 asserções, **0 avisos** em duas rodadas seguidas (inclui a `TarefaFundo` com leitura durante o arraste, troca de cargas com a FUNDIÇÃO construindo, presets com o Medidor ligado). O SIGSEGV único do 05-07 não apareceu.

## Caixas-pretas
- `juce::ImageFileFormat` (libpng/libjpeg embutidos) e `AudioFormatReader` (WAV/AIFF/FLAC): só na `TarefaFundo`; fora do grafo do audio thread.

## Contagem
- S1: 0 · S2: 0 · S3: 1 novo (RT-32, corrigido) + 6 abertos de planos anteriores (RT-21, RT-25, RT-26, RT-27, RT-28, RT-30).

## Veredito
**Aprovado com S3** para o 05-08 e para o fechamento da fase 05: nada alcançável do `processBlock` aloca, trava, faz I/O ou lança exceção (medido por contador em todos os planos da fase), e os S3 abertos são de custo/memória ou de contrato fora do audio thread, com destino na fase 06.
