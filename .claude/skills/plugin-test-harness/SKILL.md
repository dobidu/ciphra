---
name: plugin-test-harness
description: Gera a infraestrutura de testes e CI de um plugin — testes unitários de DSP com golden files, testes de propriedade, contador de alocações/RADSan, execução de pluginval (nível 10), auval, VST3 validator e clap-validator, benchmarks de pior caso, e workflow GitHub Actions multiplataforma com codesign e notarização — conforme 17-testes-qualidade-distribuicao.md. Use quando o usuário pedir testes, CI, validação de plugin, "configura o pluginval", "como testo isto", pipeline de release ou notarização.
---

# plugin-test-harness

## Entradas
- Repositório (CMake + JUCE 9 ou CLAP), formatos alvo, plataformas alvo.
- Se existem implementações de referência (Python/MATLAB) para golden files.
- Segredos disponíveis para CI (certificados Apple, Apple ID/team, certificado Windows) — nunca peça os valores; peça só os nomes das secrets.

## Procedimento
1. **Testes unitários** (Catch2 via CPM): um arquivo por módulo DSP; golden files em `tests/golden/*.wav` (float32) com tolerância declarada por teste (`17` §2); script `tests/gen_golden.py` que regenera a partir da referência.
2. **Propriedades** (`17` §3): gere um template parametrizável que aplica as 7 propriedades (NaN/Inf, silêncio→silêncio, homogeneidade/superposição quando linear, determinismo com `reset()`, independência de bloco {1,7,64,512,4096}, in-place, `n=0`) a qualquer objeto com a API `prepare/reset/process`.
3. **RT-safety** (`17` §4): `tests/rt_alloc_guard.h` substituindo `operator new/delete` com contador atômico; teste que falha se houver alocação em `process`; opção `-DENABLE_RADSAN` para clang com `-fsanitize=realtime` (verificar disponibilidade; ver `99` P-45).
4. **Validadores**: target CTest que roda pluginval (nível 10, headless no Linux com `Xvfb`, GUI no Windows), `auval -v`, VST3 `validator`, `clap-validator`; usar o módulo CMake do pluginval 2.0 quando estável, senão download do release 1.0.3 (`17` §5).
5. **Benchmark**: executável que mede p50/p99/p99,9 do tempo por bloco em blocos de 64/256/1024 a 44,1/48/96 kHz, com FTZ ligado e desligado, e grava JSON (`15` §5).
6. **CI**: `.github/workflows/ci.yml` baseado no padrão pamplejuce (`17` §6): matriz Linux/macOS/Windows, cache, build, ctest, pluginval com relatório JUnit publicado como artefato, codesign + `notarytool submit --wait` + `stapler` só em tags (`17` §7), empacotamento (`.pkg`/Inno Setup) e release.
7. **Licenças**: passo que gera `THIRD-PARTY-LICENSES.md` a partir de `JUCE.spdx.json` e das dependências CPM, e falha se aparecer licença incompatível com a do projeto (`21`).

## Saída
Árvore `tests/`, `benchmarks/`, `.github/workflows/ci.yml`, `cmake/Validators.cmake`, `scripts/notarize.sh`, e `TESTING.md` explicando como rodar localmente e o que cada nível valida.

## Regras
- Tolerâncias de golden file nunca bit-exatas entre plataformas; declare a tolerância e o porquê.
- Pluginval abaixo do nível 10 só com justificativa escrita no `TESTING.md`.
- Toda etapa de CI que depende de segredo deve ser opcional (skip limpo quando a secret não existe) para forks e PRs externos.
