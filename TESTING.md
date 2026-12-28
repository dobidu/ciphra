# TESTING — CIPHRA (v1.4, planos 06-01 a 06-06)

Como testar o CIPHRA localmente e o que cada nível valida. Os critérios estão em `docs/ACCEPTANCE.md`; as versões das
ferramentas, com a data de verificação, estão em `docs/FONTES.md`. Skill aplicada: plugin-test-harness (base 17).

**Estado do CI.** [medido] Desde o 06-06 o GitHub Actions roda nos 3 sistemas (run 52195015326, 2026-12-27, tudo verde):

| Workflow / job | ubuntu-22.04 | macos-15 (arm64) | windows-2022 (MSVC) |
|---|---|---|---|
| `ci.yml` build: compilação + ctest (218 testes, inclui `ciphra.t6.codec` com ffmpeg) | ✓ + golden `--check` | ✓ | ✓ |
| `ci.yml` validadores: pluginval nível 10, VST3 validator, clap-validator (CIPHRA e CIPHRA-Q) | ✓ (xvfb) | ✓ + AU (pluginval e `auval`) | ✓ |
| `ci.yml` tsan: núcleo sob ThreadSanitizer (clang) | ✓ | — | — |
| `release.yml` pacote (`scripts/empacotar.sh`): ZIP + conferências | ✓ `ldd`, GLIBC ≤ 2.35 | ✓ universal, codesign ad hoc, minos 11.0 | ✓ `dumpbin`: sem VC++ Redistributable |

O `release.yml` roda em ensaio (sem publicar) em push de `paul/**` que mexa no empacotamento ou por `workflow_dispatch`;
numa tag `v*` publica uma Release `prerelease` com os 3 ZIPs e `SHA256SUMS.txt` (notas tiradas do `CHANGELOG.md`). A
tag precisa bater com `project(CIPHRA VERSION …)` (`scripts/versao_da_tag.sh`, testes `ciphra.release.*`). As rodadas
e o que cada falha ensinou estão em `.paul/phases/06-qualidade/06-06-RESULTADOS.md`.

Particularidades do Windows (só nos testes): pilha de 8 MB e manifesto UTF-8 (`tests/utf8.manifest`) nos executáveis
de teste; `PYTHONUTF8=1` nos testes em Python; opções do MSBuild/dumpbin com `-` (o Git Bash converte `/x` em caminho).

**Documentação.** `ciphra.docs.pares` confere que cada documento do tester tem as mesmas seções em PT e EN e que os
links relativos existem; `ciphra.docs.formularios` valida os formulários de issue (pula sem PyYAML).

## Níveis

| Nível | O que valida | Onde | ACs |
|---|---|---|---|
| T1 unitários | módulos do núcleo (QUEDA, GOLPE, TINTA, FUNDIÇÃO, Medidor) e do adaptador; Catch2, um executável por módulo | `ctest` | AC-Q*, AC-T1, AC-L*, AC-F2/F3 |
| T2 golden | saída do C++ contra os oráculos Python (`reference/*.py`), com tolerância declarada no MANIFEST | `ctest` + `gen_golden.py --check` | AC-T2, AC-T3, AC-T4 |
| T3 propriedades e contratos | n = 0, sem canais, bloco variável (1–512 contra 512, ≤ 1e-6 rel., MIDI igual), in-place, sidechain fora do contrato, nos dois processors e a 44,1/48/96 kHz | `ctest` (`[contratos]`, `[process]`) | AC-RT2 |
| T4 tempo real | 0 alocação em `processBlock` (contador de `operator new`, `tests/rt_alloc_guard.h`); data races (TSan); revisão RT por fase | `ctest`, build TSan, `*-RT-REPORT.md` | AC-RT1, AC-RT3 |
| T5 validadores | pluginval nível 10 com o editor; validator do VST3 SDK; clap-validator | `ctest -L validadores` (opt-in) | AC-F1 (parte Linux) |
| T2b codec | AC-T6 normativo: render do plugin no preset Padrão (32 s), MP3/AAC 128k pelo ffmpeg, queda de ρ₁ ≤ 0,05 (oráculo `analise_ref`) | `ctest` (`ciphra.t6.codec`, rótulo `codec`; ~5 s; SKIP sem ffmpeg/libmp3lame) | AC-T6 |
| T6 benchmark | p50/p99/p99,9 por bloco na configuração máxima (64/256/1024 × 44,1/48/96 kHz), custo intrínseco do caso AC-P1, FTZ ligado/desligado no núcleo | `CIPHRA_bench` (fumaça no `ctest`; rodada completa manual) | AC-P1, AC-RT4 (informativo) |

Tolerâncias: o bloco variável fica em ≤ 1e-6 relativo ao pico, por causa da renormalização dos fasores por bloco (plano
02-01). Os golden usam a tolerância por arquivo do `tests/golden/MANIFEST.json`, nunca igualdade bit a bit entre
plataformas (skill plugin-test-harness). Estado salvo e recarregado, e in-place: bit a bit, na mesma máquina.

## Comandos (Linux)

Dependências: as do JUCE para Linux (`docs/Linux Dependencies.md` do JUCE 9.0.5), `xvfb` (para `xvfb-run`), git e rede
na primeira configuração. Para T2: Python ≥ 3.10 com numpy e scipy (venv do projeto: `~/.venvs/ciphra`).

```bash
# T1–T4 (build normal)
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build -j
ctest --test-dir build --output-on-failure            # 209 testes [medido, 06-02]
python3 reference/gen_golden.py --check               # 45 arquivos, 0 divergência

# Só os contratos de process (T3)
./build/tests/ciphra_tests_plugin "[contratos]"
./build/tests/ciphra_tests_q "[contratos]"

# T4 TSan: núcleo
CC=clang CXX=clang++ cmake -B build-tsan -DCIPHRA_TSAN=ON -DCIPHRA_BUILD_PLUGIN=OFF && cmake --build build-tsan -j && ctest --test-dir build-tsan
# T4 TSan: plugin (o contador de alocações fica desligado: o TSan substitui operator new)
CC=clang CXX=clang++ cmake -B build-tsan-plugin -DCIPHRA_TSAN=ON && cmake --build build-tsan-plugin -j
./build-tsan-plugin/tests/ciphra_tests_plugin "[plugin]"
./build-tsan-plugin/tests/ciphra_tests_q

# T5 validadores (opt-in; baixa o pluginval e clona o VST3 SDK na configuração)
cmake -B build-validacao -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCIPHRA_VALIDADORES=ON
cmake --build build-validacao -j                      # inclui o validator do SDK (alvo vst3sdk_validator)
ctest --test-dir build-validacao -L validadores --output-on-failure

# T6 benchmark (build normal; ~10 min; máquina ociosa)
./build/benchmarks/CIPHRA_bench --nucleo 4 --json out/bench.json
```

## T6 em detalhe

O comando e os casos estão em `benchmarks/README.md`; a rodada de referência, em `.paul/phases/06-qualidade/06-02-BENCH.md`.

- **Núcleo de referência** [fato, ADR-033, checkpoint do 06-02]: AMD Ryzen 9 9900X3D em WSL2,
  gcc 13.3.0, RelWithDebInfo, thread fixada no núcleo lógico 4.
- **Duas medidas do caso AC-P1** (96 kHz, bloco 64, configuração máxima):
  - **tempo bruto:** p99,9 do tempo de parede de cada `processBlock`;
  - **custo intrínseco:** mínimo de cada bloco em 5 repetições determinísticas, depois o p99,9 desses mínimos.
    **É o que julga a AC-P1** (ADR-033); o bruto é informativo e é conferido em Linux nativo no 06-05.
- [medido] 2026-12-26:
  - intrínseco: 42,2–42,7 µs (6,4 % do prazo de 666,7 µs);
  - bruto: 143,6–179,9 µs (21,5–27,0 %), instável entre rodadas, porque o WSL2 e o SO entram na cauda.
- **Sem limiar de tempo em teste automático.** O `ciphra.bench.fumaca` (rótulo `bench`) só confere que o benchmark
  roda e que o JSON é válido.
- **Ressalvas:**
  - O tempo de parede inclui interrupções, migração e a preempção pelo hipervisor (WSL2), por isso os máximos
    chegam a 4–10 ms em qualquer caso, inclusive no núcleo puro.
  - Não há como fixar a frequência no WSL2.
  - macOS e Windows ficam para o 06-05.

Os testes T5 rodam sobre os `.vst3` do próprio build: reconstrua antes do `ctest`. O pluginval grava o relatório
completo em `build-validacao/_validadores/logs/` (o ctest só mostra a saída quando falha).

## Kit do beta (plano 06-03)

```bash
bash scripts/empacotar.sh            # build Release em build-beta/ (sem testes) e out/beta/CIPHRA-<versão>-<so>-<arch>.zip
bash scripts/empacotar.sh --sem-build # só reempacota um build-beta existente
```

- **Conteúdo do pacote:** CIPHRA.vst3, CIPHRA-Q.vst3 e o Standalone (no macOS também os AUs); `LICENSE.txt`,
  `THIRD-PARTY-LICENSES.md`, `INSTALAR.md` e `USAGE.md`; a pasta `licencas/` com os textos de terceiros e as OFL das
  fontes.
- **Conferência no Linux** (06-03): descompactar num diretório novo e rodar:
  - pluginval nível 10 nos dois `.vst3`;
  - o Standalone sob `xvfb-run` por alguns segundos, sem crash.
- **macOS e Windows:** ramos escritos no script, `[pendente]` até o 06-05. No macOS a assinatura é ad hoc
  (`codesign -s -`), sem notarização (ADR-020).

## T5 em detalhe

| Teste CTest | Ferramenta | Opções |
|---|---|---|
| `ciphra.pluginval.CIPHRA`, `ciphra.pluginval.CIPHRA-Q` | pluginval 1.0.4 (zip oficial, SHA-256 fixado) | `--strictness-level 10 --validate-in-process --timeout-ms 300000`, com os testes de editor (`xvfb-run -a`) |
| `ciphra.vst3validator.CIPHRA`, `ciphra.vst3validator.CIPHRA-Q` | `validator` do VST3 SDK v3.8.1_build_84 (MIT), construído por ExternalProject | padrão (47 testes) |
| `ciphra.clapvalidator.CIPHRA`, `ciphra.clapvalidator.CIPHRA-Q` | clap-validator 0.4.1 (zip oficial, SHA-256 fixado; só com `CIPHRA_CLAP=ON`, o padrão) | `validate` sobre o `.clap`, fora do processo (padrão), 44 testes |

- O nível é 10, sem exceções e sem `--skip-gui-tests`.
- O pluginval 2.0 está em beta: a troca fica para quando ele sair estável (FONTES).
- [medido] 2026-12-26: os 4 passam. No primeiro passe falharam dois testes, ambos corrigidos no código (06-01-APPLY-LOG):
  - "Plugin state restoration" do pluginval, por causa do normalizado bruto de bool/choice;
  - "Program 000: has no name" no validator, no CIPHRA-Q.

### clap-validator (plano 06-04)
[medido] 2026-12-26, Linux:
- CIPHRA: 34 passaram, 0 falharam, 1 aviso, 9 pulados.
- CIPHRA-Q: 33 passaram, 0 falharam, 1 aviso, 10 pulados.

No primeiro passe o `param-conversions` falhou nos dois. Foi corrigido no código e é coberto por `[clap]`, nos dois executáveis do adaptador (06-04-APPLY-LOG).

Pulados e aviso, com o motivo:

| Teste | Motivo |
|---|---|
| `preset-discovery-crawl`, `-descriptor-consistency`, `-load` | o wrapper não implementa a fábrica `clap.preset-discovery-factory/2`; os presets de fábrica são programas do JUCE (ADR-031) |
| `process-audio-double-out-of-place`, `-in-place` | sem áudio de 64 bits (`supportsDoublePrecisionProcessing` = false); o núcleo é float com estado em double onde precisa (SPEC §5) |
| `process-note-wildcard` | sem porta de nota com o dialeto CLAP: o wrapper declara MIDI (l. 1106) porque o processor não implementa as extensões de nota do clap-juce-extensions |
| `layout-audio-ports-activation`, `layout-audio-ports-config`, `layout-configurable-audio-ports` | extensões opcionais não implementadas pelo wrapper; o layout vem do JUCE |
| `process-audio-denormals` (só CIPHRA-Q) | o CIPHRA-Q é MIDI FX sem entrada de áudio (ADR-027); no CIPHRA o teste passa |
| `state-invalid-random` (aviso) | o `setStateInformation` do JUCE é `void`, e o wrapper devolve true sempre que lê bytes (l. 2486). O plugin descarta o blob sem quebrar (AC-4 do estado, `[estado]`) |

## Hosts reais (plano 06-05)

O AC-Q7 em host real é julgado sobre o áudio gravado, não a olho:
- **Roteiro:** `docs/beta/ROTEIRO-06-05.md`. Traz o projeto de teste (120 BPM, loop de 1 compasso, gatilho
  Transporte, L = 2 compassos, e = 0,95, sem variação, tinta desligada) e como gravar a saída de forma contínua em
  Ableton Live, Reaper e GarageBand.
- **Referência:** `tests/test_plugin_hosts.cpp` roda o mesmo patch no plugin inteiro contra um host simulado com
  loop. Confere cada volta contra a forma fechada mais a reconstrução no salto (SPEC §3.1 e §3.5), a ±1 amostra, e
  grava `referencia_loop_48000.wav` e `referencia_loop_44100.wav`.
- **Analisador:** `tools/hosts/analisar_loop.py GRAVACAO.wav --referencia build/tests/hosts/referencia_loop_48000.wav`.
  - Alinha as voltas pela correlação.
  - Por volta, exige posição exata (Δ = 0) e resíduo ≤ −60 dB depois de ajustar o ganho.
  - Exige ≥ 8 voltas julgadas e ganho constante.
  - Reprova também volta sem sinal no meio da gravação.
- **Autoteste (CTest `ciphra.hosts.analisador`):**
  - aprova a referência quantizada em 24 bits, com atraso e −3 dB (−120,6 dB);
  - reprova golpe duplicado, volta 1 ms fora, rajada no ponto de loop e volta muda;
  - com o golpe mais fraco duplicado, o resíduo fica 39 dB acima do limiar `[medido]`.

## O que ainda não está coberto

| Item | Plataforma | Plano |
|---|---|---|
| CLAP num host real (Bitwig, Reaper); RT-33 do wrapper (sysex e entrada acima de 2048 B) | todas | 06-05 |
| Hosts reais (AC-Q7 em Live, Reaper e GarageBand): roteiro e analisador prontos, gravações pendentes | macOS, Windows | 06-05 (roteiro) |
| Benchmark em macOS/Windows e em Linux sem hipervisor | macOS, Windows, Linux nativo | 06-05 |

Leitor de tela real (NVDA/VoiceOver) e janelas grandes em Sonic Visualiser/Audacity seguem como pendências do STATE.
