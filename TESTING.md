# TESTING — CIPHRA (v1, plano 06-01)

Como testar o CIPHRA localmente e o que cada nível valida. Os critérios estão em `docs/ACCEPTANCE.md`; as versões das
ferramentas, com a data de verificação, estão em `docs/FONTES.md`. Skill aplicada: plugin-test-harness (base 17).

**Estado do CI.** [fato] O GitHub Actions está em `startup_failure` desde 2026-11-06 (STATE, Bloqueios). Toda a
evidência desde a fase 03 é local (Linux, WSL2). O `ci.yml` não roda os validadores e não foi mexido no 06-01.

## Níveis

| Nível | O que valida | Onde | ACs |
|---|---|---|---|
| T1 unitários | módulos do núcleo (QUEDA, GOLPE, TINTA, FUNDIÇÃO, Medidor) e do adaptador; Catch2, um executável por módulo | `ctest` | AC-Q*, AC-T1, AC-L*, AC-F2/F3 |
| T2 golden | saída do C++ contra os oráculos Python (`reference/*.py`), com tolerância declarada no MANIFEST | `ctest` + `gen_golden.py --check` | AC-T2, AC-T3, AC-T4 |
| T3 propriedades e contratos | n = 0, sem canais, bloco variável (1–512 contra 512, ≤ 1e-6 rel., MIDI igual), in-place, sidechain fora do contrato, nos dois processors e a 44,1/48/96 kHz | `ctest` (`[contratos]`, `[process]`) | AC-RT2 |
| T4 tempo real | 0 alocação em `processBlock` (contador de `operator new`, `tests/rt_alloc_guard.h`); data races (TSan); revisão RT por fase | `ctest`, build TSan, `*-RT-REPORT.md` | AC-RT1, AC-RT3 |
| T5 validadores | pluginval nível 10 com o editor; validator do VST3 SDK | `ctest -L validadores` (opt-in) | AC-F1 (parte Linux) |
| T6 benchmark | p50/p99/p99,9 por bloco | plano 06-02 (ainda não existe) | AC-P1, AC-RT4 |

Tolerâncias: o bloco variável fica em ≤ 1e-6 relativo ao pico, por causa da renormalização dos fasores por bloco (plano
02-01). Os golden usam a tolerância por arquivo do `tests/golden/MANIFEST.json`, nunca igualdade bit a bit entre
plataformas (skill plugin-test-harness). Estado salvo e recarregado, e in-place: bit a bit, na mesma máquina.

## Comandos (Linux)

Dependências: as do JUCE para Linux (`docs/Linux Dependencies.md` do JUCE 9.0.5), `xvfb` (para `xvfb-run`), git e rede
na primeira configuração. Para T2: Python ≥ 3.10 com numpy e scipy (venv do projeto: `~/.venvs/ciphra`).

```bash
# T1–T4 (build normal)
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build -j
ctest --test-dir build --output-on-failure            # 208 testes [medido, 06-01]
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
```

Os testes T5 rodam sobre os `.vst3` do próprio build: reconstrua antes do `ctest`. O pluginval grava o relatório
completo em `build-validacao/_validadores/logs/` (o ctest só mostra a saída quando falha).

## T5 em detalhe

| Teste CTest | Ferramenta | Opções |
|---|---|---|
| `ciphra.pluginval.CIPHRA`, `ciphra.pluginval.CIPHRA-Q` | pluginval 1.0.4 (zip oficial, SHA-256 fixado) | `--strictness-level 10 --validate-in-process --timeout-ms 300000`, com os testes de editor (`xvfb-run -a`) |
| `ciphra.vst3validator.CIPHRA`, `ciphra.vst3validator.CIPHRA-Q` | `validator` do VST3 SDK v3.8.1_build_84 (MIT), construído por ExternalProject | padrão (47 testes) |

- O nível é 10, sem exceções e sem `--skip-gui-tests`.
- O pluginval 2.0 está em beta: a troca fica para quando ele sair estável (FONTES).
- [medido] 2026-12-26: os 4 passam. No primeiro passe falharam dois testes, ambos corrigidos no código (06-01-APPLY-LOG):
  - "Plugin state restoration" do pluginval, por causa do normalizado bruto de bool/choice;
  - "Program 000: has no name" no validator, no CIPHRA-Q.

## O que ainda não está coberto

| Item | Plataforma | Plano |
|---|---|---|
| pluginval e VST3 validator no macOS e no Windows (o hash do zip do pluginval só está fixado para Linux; `Validators.cmake` avisa e pula) | macOS, Windows | 06-05 |
| AU e `auval -v` | macOS | 06-05 |
| CLAP e clap-validator (entra no beta, decisão do checkpoint do 06-01; se não passar, sai da v1, ADR-012) | todas | 06-04 |
| Hosts reais (AC-Q7 em ≥ 3 DAWs) | macOS, Windows | 06-05 |
| Benchmark de pior caso (núcleo de referência a declarar aqui) | Linux | 06-02 |
| CI | — | bloqueado (conta do GitHub Actions) |

Leitor de tela real (NVDA/VoiceOver) e janelas grandes em Sonic Visualiser/Audacity seguem como pendências do STATE.
