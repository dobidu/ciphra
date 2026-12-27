# CIPHRA — Desenvolvimento

Para quem compila, testa ou estuda o código. Para instalar e usar o beta, veja o [README](../README.pt-BR.md)
([English](../README.md)). O estado detalhado do projeto e a próxima ação ficam em [`.paul/STATE.md`](../.paul/STATE.md).

## Estado

| Marco | Fases | Estado |
|---|---|---|
| **M1** — núcleos provados contra a referência | 00 fundação, 01 queda, 02 tinta | ✅ gate aprovado em 2026-11-06 |
| **M2** — fusão | 03 golpe, 04 acoplamentos | ✅ gate aprovado em 2026-12-01, com a tinta declarada audível (ADR-021) |
| **M3** — beta | 05 plugin (8 planos ✅), 06 qualidade (validadores, benchmark, CLAP, distribuição pelo GitHub, hosts reais) | em andamento |
| **M4** — pesquisa | 07 gravura | não iniciado |
| **M5** — release público | escuta com testers, recalibração da tinta, notarização, marca | depois do beta (ADR-020, ADR-035) |

O CI (`.github/workflows/ci.yml`) compila e testa em Linux, macOS e Windows e roda os validadores de formato; a
Release (`.github/workflows/release.yml`) gera os pacotes a partir de uma tag `v*` (plano 06-06).

## Critérios de aceite principais `[medido]`

| AC | O que mede | Resultado |
|---|---|---|
| AC-Q1–Q4, Q7, Q8 | Molde Plana, agendamento independente de bloco, inversão, quantização, host, velocity | ✓ (fase 01; Linux e macOS no CI da época) |
| AC-Q5, Q6 | Caos igual à referência; física sem saída para dentro do piso | ✓ \|Δt\| ≤ 7,5e-13 nos 9 golden (fase 04) |
| AC-T1–T3 | CHAVE, legibilidade da tinta isolada, fidelidade ao oráculo | ✓ ρ₁ = 0,9964; −130 dB (fase 02) |
| AC-T4 | Substituição padrão legível e oculta sob o portador | ✓ ρ₁ 0,8096 (≥ 0,78), ρ₂ 0,3691 (≤ 0,50), ΔE −1,92 dB |
| AC-T6 | Queda de ρ₁ em MP3 e AAC a 128k, no plugin | 0,007 e 0,012 (meta ≤ 0,05; 06-03) |
| AC-RT1, RT2, RT4 | Sem alocação; nulos e n = 0; sem denormais com FTZ off | ✓ no núcleo e no `processBlock` do plugin |
| AC-RT3 | Revisão RT por plano | aprovada com S3 (fases 01–05, planos 06-01 a 06-04) |
| AC-F2 | Salvar → recarregar → saída idêntica | ✓ bit-exata, com imagem e amostra do usuário (05-01) |
| AC-E1a | Margem de mascaramento (NMR do PEAQ básico) | **reprova** (até ~60 dB acima do limiar na banda da tinta); aceito no gate M2 pela ADR-021 |
| AC-E1b | Escuta cega do autor | **detecção** (16/16); idem |
| AC-E1 | Escuta ABX com ≥ 5 ouvintes (ADR-019) | gate M5, com os beta testers |
| AC-F1 | pluginval 10, VST3 validator, clap-validator (auval no macOS) | ✓ Linux (06-01, 06-04); macOS/Windows pelo CI (06-06) |
| AC-F3, L1–L3 | Presets, LUPA/PNG/arquivo, medidor ao vivo | ✓ (05-05 a 05-08) |
| AC-P1 | Pior caso por bloco ≤ 25 % do prazo | ✓ pelo custo intrínseco, 42 µs de 166,7 µs (ADR-033) |
| AC-Q7 em hosts reais | Saltos de loop em ≥ 3 DAWs | roteiro do 06-05, em andamento |

Definições completas em [`docs/ACCEPTANCE.md`](ACCEPTANCE.md).

---

---

## Imagens do README

As imagens de `docs/img/` saem do próprio plugin:

```bash
xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs     # editor E1 + renders (sem monitor: Xvfb)
xvfb-run -a ./build/tools/docs/ciphra_capturas_q --saida out/docs   # editor E6 do CIPHRA-Q
python3 tools/docs/figuras.py --entrada out/docs --saida docs/img  # espectrogramas
```

---

## Como funciona

```
 MIDI / transporte ──► QUEDA ─ Agendador (PPQ → amostra) ──► golpes ──► MIDI out
                        ▲  Molde Plana (forma fechada) ou Caos (eventos + MESA)
                        │                                   │
                        │                                   ▼
                        │                         GOLPE ─ PoolVozes (32 vozes, Hermite,
                        │                                 níveis por oitava, variação)
                        │            sidechain ──┐          │ voz
                        │                        ▼          ▼
                        │                        portador (GOLPE / Sidechain / Ambos)
                        │                                   │
                        │                                   ▼
                        │                         TINTA ─ tinta::Escrita
                        │                                 Positivo (osciladores + VÉU/PINCEL)
                        │                                 Entalhe / Substituição (banco BP SVF TPT double)
                        │                                 relógio da imagem (compasso do host ou interno)
                        │                                   │
                        │                                   ▼ ganho de saída → guarda → saída
 FUNDIÇÃO (thread de trabalho) ── triplo buffer ──► Molde, ImageTable, Amostra
```

- **Tempo real:** sem alocação, lock, I/O nem exceção no audio thread. Tudo o que é grande é construído pela FUNDIÇÃO e trocado por triplo buffer (SPEC §5).
- **Modo padrão: Substituição** (ADR-009). As linhas da CHAVE são retiradas do portador por um banco de passa-bandas de B = 4 Hz e repostas com a tinta, na mesma energia. Fases de Schroeder (ADR-017).
- **Duas janelas:** com N1 = 16384 as linhas (δ = 11,72 Hz) se resolvem e a imagem aparece. Com N = 1024 elas se fundem no portador.
- **Adaptador fino** (`src/plugin/`): APVTS → ponte por bloco → setters do núcleo no audio thread; parâmetros pesados viram pedidos à FUNDIÇÃO. Detalhes em [`src/plugin/README-Plugin.md`](../src/plugin/README-Plugin.md).

Equações e arquitetura em [`docs/SPEC.md`](SPEC.md); uso em [`docs/USAGE.md`](USAGE.md).

---

## Compilar e testar

**Requisitos:**
- CMake ≥ 3.25 e compilador C++20 (gcc 13.3 e clang 18 no Linux; o CI compila também com Apple clang no macOS e MSVC 2022 no Windows).
- JUCE 9.0.5 e Catch2 3.16.1, baixados pelo CPM.
- No Linux, as dependências do JUCE (ALSA, X11, freetype etc.; ver `.github/workflows/ci.yml`).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
ctest --test-dir build --output-on-failure     # ~216 testes
```

O plugin sai em `build/src/plugin/CIPHRA_artefacts/RelWithDebInfo/` (VST3, CLAP, Standalone; AU no macOS) e o CIPHRA-Q em `CIPHRAQ_artefacts/`. O pacote do beta: `bash scripts/empacotar.sh` (ver [`TESTING.md`](../TESTING.md)).

| Opção CMake | Padrão | Efeito |
|---|---|---|
| `CIPHRA_BUILD_PLUGIN` | ON | Alvo do plugin (VST3, Standalone; AU no macOS). Requer JUCE |
| `CIPHRA_BUILD_TESTS` | ON | Testes Catch2 (prefixos `comum.`, `queda.`, `tinta.`, `golpe.`, `fundicao.`, `render.`, `plugin.`) |
| `CIPHRA_BUILD_TOOLS` | ON | `tools/render` (estímulos de escuta); com o plugin, também `tools/docs` (capturas do README) |
| `CIPHRA_TSAN` | OFF | ThreadSanitizer |
| `CIPHRA_CLAP` | ON | Formato CLAP via clap-juce-extensions (ADR-012, ADR-034) |
| `CIPHRA_VALIDADORES` | OFF | Alvos CTest de pluginval, validator do VST3 SDK, clap-validator e auval (baixa as ferramentas na configuração; ver `TESTING.md`) |

```bash
# Núcleo e testes sem JUCE (mais rápido):
cmake -B build -DCIPHRA_BUILD_PLUGIN=OFF && cmake --build build -j && ctest --test-dir build

# ThreadSanitizer (clang), núcleo:
CC=clang CXX=clang++ cmake -B build-tsan -DCIPHRA_TSAN=ON -DCIPHRA_BUILD_PLUGIN=OFF
cmake --build build-tsan -j && ctest --test-dir build-tsan

# ThreadSanitizer com o plugin:
CC=clang CXX=clang++ cmake -B build-tsan-plugin -DCIPHRA_TSAN=ON -DCIPHRA_BUILD_PLUGIN=ON
cmake --build build-tsan-plugin -j --target ciphra_tests_plugin && ./build-tsan-plugin/tests/ciphra_tests_plugin

# Só um módulo:
ctest --test-dir build -R tinta
./build/tests/ciphra_tests_plugin "[portador]"
```

Os testes de tempo real usam um contador de `operator new` (`tests/rt_alloc_guard.h`). Sob sanitizer, os testes de contagem ficam pulados, porque o runtime substitui o `new`.

### Golden files e oráculos Python

A referência em `reference/` (numpy/scipy) é o oráculo dos núcleos. Os golden files em `tests/golden/` são gerados por script, nunca à mão.

```bash
pip install numpy scipy matplotlib            # Python ≥ 3.10; ffmpeg para os testes de codec
python3 reference/gen_golden.py --check       # regenera num diretório temporário e compara pela tolerância
python3 reference/gen_golden.py               # regenera tests/golden/ (só dentro de um plano)
```

As tolerâncias de cada arquivo ficam em `tests/golden/MANIFEST.json`. Os `queda_caos_*` mudam ~1e-14 a cada regeneração e são mantidos da versão anterior. Ver [`reference/README.md`](../reference/README.md).

---

## Ferramentas

| Ferramenta | Para quê | Documentação |
|---|---|---|
| `build/tools/render/ciphra_render --saida DIR` | Gera os estímulos de escuta só com o núcleo (portador, tinta, treino, exploratórios), em WAV float32 | [`tools/escuta/README.md`](../tools/escuta/README.md) |
| `tools/escuta/preparar.py` | Nivela por loudness (BS.1770) e monta uma página ABX autocontida por ouvinte | idem |
| `tools/escuta/analisar.py` | Binomial exato por ouvinte e agregado (ADR-019); `--autor` para um ouvinte (AC-E1b); `--autoteste` | idem |
| `build/tools/docs/ciphra_capturas` + `tools/docs/figuras.py` | Imagens deste README, geradas pelo próprio plugin | acima |
| `reference/*.py` | Oráculos e métricas: ρ, ΔE, codecs, VÉU, Substituição, Margem de mascaramento (`mascaramento_ref`), realimentação (`realimentacao_ref`), tempo da tinta (`relogio_ref`) | [`reference/README.md`](../reference/README.md) |

O protocolo de escuta está em [`docs/escuta/PROTOCOLO-AC-E1.md`](escuta/PROTOCOLO-AC-E1.md).

---

## Estrutura do repositório

```
src/core/            DSP puro, sem JUCE (biblioteca ciphra_core)
  comum/             TriploBuffer, FifoSpsc (descarte ou coalescer), Prng (SplitMix64)
  queda/             Molde, Plano, Caos + PerfilMesa (MESA), Agendador, Transporte, Velocity
  golpe/             Amostra, Niveis (FIR Kaiser), Hermite, Voz, PoolVozes, Variacao
  tinta/             Chave, ImageTable, BancoOsc, BancoBP, PassaBaixaTPT, DetectorBanda, Colunas (relógio da imagem),
                     EnvelopeColunas, EscritaPositivo (VÉU/PINCEL), EscritaEntalhe, EscritaSubstituicao, Escrita
src/fundicao/        thread de trabalho: Fundicao, ReamostraImagem (biblioteca ciphra_fundicao)
src/plugin/          adaptador JUCE: CIPHRAProcessor, Parametros (APVTS), Ponte, Estado
tests/               Catch2, um executável por módulo; golden/ gerado por reference/gen_golden.py
tools/render/        ciphra_render (estímulos de escuta)
tools/escuta/        preparar.py, abx_modelo.html, analisar.py
tools/docs/          ciphra_capturas, figuras.py (imagens do README)
reference/           oráculos Python e métricas (out/)
docs/                SPEC, PARAMS, ACCEPTANCE, DECISIONS (ADRs), FONTES, VOCABULARIO, USAGE, escuta/, ui/, img/, base/
spikes/clap/         spike da fase 00 (clap-juce-extensions + JUCE 9)
benchmarks/          CIPHRA_bench (AC-P1)
cmake/               CPM.cmake, Validators.cmake
scripts/             empacotar.sh (pacote do beta), versao_da_tag.sh, notas_da_versao.sh (Release)
.paul/               planejamento e registro do processo (STATE, ROADMAP, PROJECT, phases/)
```

Cada módulo tem um README com equações, a tabela equação → linha de código, os números medidos e os limites:
- [`README-Queda.md`](../src/core/queda/README-Queda.md)
- [`README-Golpe.md`](../src/core/golpe/README-Golpe.md)
- [`README-Tinta.md`](../src/core/tinta/README-Tinta.md)
- [`README-Fundicao.md`](../src/fundicao/README-Fundicao.md)
- [`README-Plugin.md`](../src/plugin/README-Plugin.md)

---

## Documentação

| Documento | Conteúdo |
|---|---|
| [`docs/SPEC.md`](SPEC.md) | Equações, arquitetura, threads, estado, resultados da referência |
| [`docs/PARAMS.md`](PARAMS.md) | Parâmetros com IDs estáveis, faixas, padrões e suavização |
| [`docs/ACCEPTANCE.md`](ACCEPTANCE.md) | Critérios de aceite (o que é "pronto"); muda só por ADR |
| [`docs/DECISIONS.md`](DECISIONS.md) | ADRs (decisões de projeto) |
| [`docs/FONTES.md`](FONTES.md) | Fontes com data de verificação e grau de leitura |
| [`docs/VOCABULARIO.md`](VOCABULARIO.md) | Nomes congelados (QUEDA, GOLPE, TINTA, CHAVE, MESA, PINCEL, VÉU, LUPA, FUNDIÇÃO, Margem de mascaramento…) |
| [`docs/USAGE.md`](USAGE.md) | Manual de uso (v1.0; [English](USAGE.en.md)) |
| [`docs/escuta/PROTOCOLO-AC-E1.md`](escuta/PROTOCOLO-AC-E1.md) | Protocolo de escuta ABX |
| [`docs/ui/README.md`](ui/README.md) | Proposta de UI/UX (direção B padrão, A como tema; ADR-022) |
| `docs/base/` | Base de conhecimento citada como `base NN §x` (somente leitura) |
| [`CLAUDE.md`](../CLAUDE.md) | Regras de engenharia e de processo para quem implementa |

---

## Como o projeto é desenvolvido

O trabalho segue o ciclo PAUL (`/paul:plan` → `/paul:apply` → `/paul:unify`). Cada plano tem branch própria (`paul/<fase>-<plano>`), critérios de aceite verificáveis e um `SUMMARY.md` em `.paul/phases/`. As regras que valem em todo o código estão no [`CLAUDE.md`](../CLAUDE.md):
- nada sem fonte;
- vocabulário congelado;
- tempo real sem alocação, lock nem I/O;
- DSP puro em `src/core/`;
- filtros modulados em TPT/SVF;
- determinismo por semente;
- documentos, comentários e commits em português.

Até o beta, a validação é feita sem terceiros: testes, oráculos, validadores e a escuta do próprio autor (ADR-020).

---

## Licença

GPLv3 (ADR-001; texto em [`LICENSE`](../LICENSE)). JUCE 9.0.5 é usado sob AGPLv3; distribuir o plugin fora da GPL exigiria a licença comercial do JUCE. Dependências:
- Catch2: BSL-1.0, só nos testes.
- pyloudnorm: MIT, só nas ferramentas de escuta.
- clap-juce-extensions, clap e clap-helpers: MIT, no formato CLAP (ADR-034).
- GstPEAQ (LGPL-2+): só compilado fora do repositório, para validar o oráculo de mascaramento; não é distribuído.

Detalhes e verificações em [`docs/FONTES.md`](FONTES.md).

Autor: Carlos Eduardo Batista (CI/UFPB, LAViD).
