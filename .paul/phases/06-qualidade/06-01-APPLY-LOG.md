# APPLY-LOG — 06-01 (validadores no Linux, contratos de process, S3 da fase 05)

Data: 2026-12-26. Branch `paul/06-01`. Skills: plugin-test-harness (Tasks 1–3) e rt-safety-reviewer (Task 2).

## Task 1 — Validadores como alvos CTest (AC-1, AC-2)

**Status: DONE.** `cmake/Validators.cmake` (opt-in `-DCIPHRA_VALIDADORES=ON`), com 4 testes CTest e o rótulo `validadores`.

Pesquisa (FONTES "Validadores e contratos (plano 06-01)"):
- pluginval 1.0.4 é a última estável (a 2.0 está em beta3). SHA-256 do zip Linux medido e fixado.
- VST3 SDK v3.8.1_build_84 (MIT): o JUCE não traz o validator.

Falhas encontradas no primeiro passe, classificadas antes de corrigir:

| # | Ferramenta / teste | Falha | Classe | Correção |
|---|---|---|---|---|
| F1 | pluginval nível 10, "Plugin state restoration" (CIPHRA e CIPHRA-Q) | "Voz interna not restored on setStateInformation — Expected 1, Actual 0,618542" | **code** | `AudioParameterBool`/`Choice` guardam o normalizado bruto, e o adaptador do APVTS só reescreve se o valor desnormalizado mudar. O wrapper VST3 copia `getValue()` para o controller em `setComponentState`. Correção: `plugin::alinharAoEstado(apvts)` depois de `replaceState` nos dois processors (Parametros.cpp). Teste novo `06-01 (pluginval)` nos dois executáveis; ele reprova sem a correção (conferido: 0,138 ≠ 1). |
| F2 | VST3 validator (CIPHRA-Q) | "Programlist 000->Program 000: has no name!!!" (46/47) | **code** | `CIPHRAQProcessor::getProgramName` devolve "Padrão" (antes, vazio). |
| F3 | ctest dos validadores (1.º passe pelo CMake) | caminho do .vst3 com genexes não avaliadas | **code** (no meu CMake) | `$<GENEX_EVAL:$<TARGET_PROPERTY:..._VST3,JUCE_PLUGIN_ARTEFACT_FILE>>`. |

Resultado [medido] (`ctest --test-dir build-validacao -L validadores`): 4/4. O pluginval rodou em nível 10 nos dois
plugins, com os testes de editor (26 grupos, log em `_validadores/logs/`, "SUCCESS"). O validator do SDK passou
47/47 nos dois.

## Task 2 — Contratos de process e S3 da fase 05 (AC-3, AC-4)

**Status: DONE_WITH_CONCERNS** (ver D3 e D4).

- **Contratos:** `tests/test_plugin_contratos.cpp`, um só arquivo nos dois executáveis (`CIPHRA_CONTRATOS_Q` escolhe o
  processor). Cobre n = 0, buffer sem canais, blocos aleatórios de 1 a 512 contra 512 a 44,1/48/96 kHz (≤ 1e-6 rel.,
  MIDI igual, 0 alocação), in-place sobre memória do host contra buffer próprio (bit a bit, sidechain em Ambos) e
  sidechain com menos canais que o layout (mono, estéreo, desligado; 1, 2 e 4 canais).
  CIPHRA: 5 casos, 476 asserções. CIPHRA-Q: 4 casos, 71 asserções.
- **RT-26:** `Fundicao::iniciar(..., nullptr)` no Q (a FUNDIÇÃO já ignorava amostras nulo, Fundicao.cpp:240; o contrato
  foi documentado em Fundicao.h). O membro `amostras_` saiu do Q. Teste `q.RT-26`: [medido] 3,34 MB no construtor +
  prepare (antes 14,87 MB; o teste reprova o código antigo, conferido revertendo os arquivos do Q).
- **RT-27:** os arrays de `Pedaco` não são mais zerados. A cópia trivial do pedaço inteiro para o anel da FIFO continua
  (ver D4). Testes `[medidor]` (AC-L3) verdes.
- **RT-21 / ADR-032 (proposta):** não há gancho para reservar o MidiBuffer do `AudioProcessorPlayer`. O MIDI out fica
  desligado no Standalone (`midiOutPermitido_`).
- **Revisão RT:** `06-01-RT-REPORT.md`, aprovado com S3 (0 S1/S2; RT-21, RT-26 e RT-27 fechados).

## Task 3 — TESTING.md (AC-5)

**Status: DONE.** `TESTING.md` v1 tem:
- os níveis T1–T6;
- os comandos e as tolerâncias;
- o que falta no macOS e no Windows (06-04);
- o CI parado.

Para conferir, segui os comandos num `build-validacao` limpo (configuração do zero, 431 s): ctest 212/212 (208 + 4
validadores).

## Verificação final [medido]
- `ctest --test-dir build`: 208/208 (206 antes do teste do pluginval; +1 em cada executável).
- `ctest --test-dir build-validacao`: 212/212.
- `gen_golden.py --check`: 45 arquivos, 0 divergência.
- TSan (`build-tsan-plugin`, clang): `[contratos],[medidor]` 8 casos / 508 asserções; Q `[contratos]` 3 casos + 1 pulado (RT-26 conta bytes: o TSan substitui operator new); `[plugin]` 62 casos (60 passam, 2 pulados pela mesma razão) / 674 215 asserções; **0 avisos** do ThreadSanitizer nas três rodadas.

## Desvios
- **D1** CPM → **ExternalProject** para o VST3 SDK. O `add_subdirectory` do SDK pegaria as opções globais `SMTG_*` e
  os alvos de exemplo; o ExternalProject isola a configuração. O PATCH remove só o CMakeLists do `editorhost` (gtkmm).
- **D2** `tests/rt_alloc_guard.h` ganhou `bytesNestaThread()`, fora da lista de arquivos da Task 2, para o teste do
  RT-26 contar bytes só da thread que chama.
- **D3** "Sidechain ativo com ponteiro nulo" (base 20 B5) não é alcançável no `processBlock`: o wrapper VST3 do JUCE
  trata o nulo e o `AudioBuffer` o recusa (FONTES). O teste cobre o caso alcançável (menos canais que o layout). O
  ponteiro nulo de verdade só pode ser testado via host VST3 (o validator do SDK passa ao plugin buffers de
  barramentos inativos). Fica registrado.
- **D4** RT-27 fechou em parte: a cópia de 2 KB por pedaço para o anel continua. Para tirá-la, a `FifoSpsc` (núcleo)
  precisa de escrita no lugar, e `src/core/**` está fora do limite do plano.
- **D5** Critério do teste RT-26: o primeiro critério (< 1 slot de Amostra) estava errado (classe code, no teste).
  Sobram 3,3 MB legítimos de ImageTable e da área da FUNDIÇÃO; o critério passou a < 3 slots.
- **D6** `CMakeLists.txt` (raiz) recebeu a opção `CIPHRA_VALIDADORES` e o `include` (a Task 1 previa o módulo; o
  gancho na raiz é necessário).

## Para o checkpoint
- ADR-032 (Standalone sem MIDI out): aceitar ou mudar.
- CLAP (ADR-012): fora do 06-01 por padrão. Decidir se volta no 06-04 ou sai da v1.
