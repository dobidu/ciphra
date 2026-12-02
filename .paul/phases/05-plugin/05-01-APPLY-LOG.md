# APPLY-LOG — 05-01 (adaptador, APVTS, estado)

Branch `paul/05-01`. Datas: 2026-12-01 (com uma interrupção: a máquina travou durante a verificação; os arquivos foram conferidos, sem bytes nulos, e o trabalho foi commitado antes de seguir).

**Skills carregadas antes da Task 1:** `/plugin-test-harness` e `/rt-safety-reviewer`.

**APIs JUCE 9.0.5 conferidas nos headers** (verificado em 2026-12-01):

| API | Arquivo |
|---|---|
| `AudioParameter{Float,Int,Bool,Choice}` com Attributes | `juce_audio_processors_headless/utilities` |
| `ParameterID(id, versionHint)` | `juce_AudioProcessorParameterWithID.h` |
| `NormalisableRange::setSkewForCentre` | `juce_NormalisableRange.h` |
| `AudioProcessorValueTreeState::{getRawParameterValue, copyState, replaceState}` | — |
| `AudioPlayHead::PositionInfo` (Optional; `getIsPlaying`/`getIsLooping` = bool) | — |
| `MidiMessageMetadata` (data, numBytes, samplePosition) | — |
| `MidiBuffer::data` público, sem acesso à capacidade | — |
| `GZIP{Compressor,Decompressor}*Stream` | — |
| `ValueTree::{writeToStream, readFromData}` | — |
| `AudioProcessor::{copyXmlToBinary, getXmlFromBinary}` | — |
| `juce_add_binary_data`; shared code = target `CIPHRA` | `JUCEUtils.cmake` |

## Task 1 — APVTS e ponte: DONE · qualify PASS

- `Parametros.*`:
  - 42 parâmetros, na ordem e com os nomes de PARAMS;
  - `queda.duracao` como posição u ∈ [0, 1], lida por `queda.sync` (7 passos de compasso ou 20·200^u ms);
  - `queda.grade` com tercinas 1/8T, 1/16T, 1/32T `[recomendação]`.
- `Ponte.*`: leitura dos atômicos, setters no audio thread, pedidos F à FUNDIÇÃO só quando mudam, `bombear()`, limitação de c e B ao δ/2 da CHAVE com contagem.

**Correções no qualify:**
1. **Teto de c e B no APVTS.** Eu tinha usado δ de m = 16 e N1 = 8192 (93,75 Hz), mas a Escrita só aceita até o δ viável da SPEC §4.2 (23,4375 Hz). Agora o teto vem das constantes do núcleo (`FS_REF/N2_REF/LINHAS_POR_LOBULO`).
2. **Bug de codificação**, achado pelo teste: nomes e escolhas em UTF-8 viravam mojibake ("SubstituiÃ§Ã£o") porque `juce::String(const char*)` lê ASCII. Tudo passa agora por `String::fromUTF8`, e o teste compara também os nomes com a coluna Nome de PARAMS.

**Verificação:** `ciphra_tests_plugin "[params]"`: 391 asserções, 2 casos ✓.

## Task 2 — processBlock: DONE_WITH_CONCERNS · qualify PASS

**Cadeia:** transporte → ponte → bypass → MIDI in → Agendador (B = 113) → PoolVozes → canais → Escrita → rampa de ganho → MIDI out. Detalhes em `src/plugin/README-Plugin.md`.

**Correções no qualify:**
1. **PIC.** O VST3 é objeto compartilhado e não linkava `ciphra_core` e `ciphra_fundicao`, que não eram PIC. `POSITION_INDEPENDENT_CODE` agora é ligado pelo CMake do plugin, sem mexer nos CMakes do núcleo.
2. **Capacidade do `MidiBuffer`.** `getNumAllocated()` não existe na 9.0.5 (`juce::Array` não expõe capacidade). Volta o orçamento fixo do R3a: 2048 B, confirmados no código dos wrappers (VST3:3844, AU_1:276, AUv3:563, AAX:1938), menos o MIDI in presente.
3. **Note-off dependente do bloco**, achado pelo teste AC-2: com `min(off + 1, n − 1)`, o MIDI out mudava com o tamanho de bloco. Agora o note-off cai sempre em off + 1 absoluto; quando isso passa do fim do bloco, sai na amostra 0 do bloco seguinte, com prioridade no orçamento. Classificação: **code**.
4. **Testes do plugin.** O target `CIPHRA` não propaga os includes do JUCE (módulos PRIVATE); o teste espelha `INCLUDE_DIRECTORIES` e `COMPILE_DEFINITIONS` do shared code.

**Concerns:**
- **C1:** os headers do núcleo (`ImageTable.h`, `BancoBP.h`, `EnvelopeColunas.h`, `DetectorBanda.h`) geram avisos `-Wsign-conversion`/`-Wfloat-equal` quando compilados com as flags recomendadas do JUCE (no plugin e nos testes do plugin). O padrão do projeto é `-Wall -Wextra -Wpedantic` (`ciphra_warnings`), sob o qual o núcleo compila limpo. Os arquivos do plugin compilam sem aviso. Fica para decidir: marcar o include do núcleo como SYSTEM no plugin ou corrigir o núcleo num plano próprio.
- **C2 (desvio do plano):** `tinta.inicio` e `tinta.loop` existem no APVTS, mas o núcleo não tem âncora de coluna. Vão para o 05-02 junto com a rampa de c (o D4 citava só sidechain, teto de Ē, RT-08/15 e c).
- **C3:** no Standalone, o MidiBuffer não é reservado pelo JUCE (RT-21).
- **C4:** fórmula de compasso fixa em 4/4 (`[pendente]`, herdado do núcleo).

**Verificação** (`ciphra_tests_plugin "[process]"`):
- AC-2: o áudio fica a ≤ 1e-6 relativo do `ciphra_render` nos blocos 1, 7, 64, 512 e 4096; L = R; MIDI out idêntico em todos os tamanhos; orçamento de 2048 B com descarte contado e 0 alocações.
- AC-3: 0 amostras, 0 canais, bloco variável igual ao fixo, playhead vazio, parcial ou em loop; 0 alocações em 4 modos × voz on/off com troca F/G/SB e Caos.

## Task 3 — Estado, ADR-023, revisão RT: DONE · qualify PASS

**Estado:**
- `Estado.*`: blob v1 "CPHS", formato em `Estado.h`; migrador v0 (`copyXmlToBinary`); blobs inválidos não aplicam nada e guardam o motivo em `ultimoErroEstado()`.
- Fontes do usuário ou padrão (`rosto64` e a amostra de teste como BinaryData, D2).

**Documentos:**
- ADR-023 em DECISIONS;
- SPEC §6 atualizada;
- PARAMS: só uma nota na seção não automatizável, apontando a ADR-023 (IDs, faixas e padrões intactos);
- `README-Plugin.md`.

**Revisão RT** (`05-01-RT-REPORT.md`): **aprovado com S3**.
- RT-18 (`preparado_` atômico) e RT-19 (silêncio fora do contrato, com teste novo) corrigidos.
- RT-20 (note-offs pendentes durante o bypass) → 05-02.
- RT-21 (MIDI no Standalone) → 06.
- RT-22 (produtor da SPSC no prepare) documentado.
- Herdados fechados: RT-02, 05, 06, 07, 10, 13, 14, 16, 17. Abertos → 05-02: RT-08, RT-15.

**Verificação** (`"[estado]"`): 54 asserções ✓, com saída e MIDI out bit-exatos depois de recarregar, imagem 100×80 e amostra a 44,1 kHz do usuário, Positivo, parâmetros F, G e SB alterados, 5 cortes de truncamento, esquema futuro, lixo e v0 → v1.

## Verificação do plano

| Verificação | Resultado |
|---|---|
| `cmake --build build -j` | sem erros; sem avisos nos arquivos do plugin (ver C1) |
| `ctest --test-dir build` | **126/126** (116 do núcleo + 10 do plugin) |
| TSan (`build-tsan-plugin`, clang, `CIPHRA_TSAN=ON`, plugin ligado) | 10 casos: 9 ✓, 1 pulado (alocação, de propósito sob sanitizer), **0 avisos** do ThreadSanitizer (binário instrumentado: 172 símbolos `__tsan_`) |
| `gen_golden.py --check` | 38 arquivos, 0 divergências |
| RT-REPORT | aprovado com S3 |
| Standalone tocando com teclado virtual | não feito: verificação opcional do Carlos, fora dos ACs |

## Resumo

| Task | Status | Qualify |
|---|---|---|
| 1 APVTS + ponte | DONE | PASS (2 correções) |
| 2 processBlock | DONE_WITH_CONCERNS (C1–C4) | PASS (4 correções) |
| 3 Estado + RT | DONE | PASS (RT-18/19 corrigidos) |

**Desvios:**
- C2: `tinta.inicio` e `tinta.loop` → 05-02.
- PIC ligado para as libs do núcleo pelo CMake do plugin.
- Nota na seção não automatizável de PARAMS.

> **Errata (2026-12-01, plano 05-04):** a afirmação "sem avisos nos arquivos do plugin" estava errada. O filtro usado (`grep 'warning: .*src/plugin'`) nunca casava, porque o GCC imprime o caminho antes de "warning:". Havia 58 avisos (`-Wfloat-equal`, `-Wsign-conversion`) sob as flags do JUCE, corrigidos no 05-04 (ver `05-04-APPLY-LOG.md`).
