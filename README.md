# CIPHRA

Rolos de bateria gerados por física que escrevem uma imagem oculta no próprio som, legível só com a janela de análise certa.

Um corpo cai e quica (**QUEDA**); cada quique vira um golpe com o som de uma amostra (**GOLPE**); esse som é o portador de uma imagem escrita em linhas espectrais finas (**TINTA**). A imagem só aparece num espectrograma com a **CHAVE** (N1 = 16384 a 48 kHz). Com a janela comum (N = 1024), quem olha vê só o rolo. A mesma imagem pode ser a mesa em que o corpo quica (**MESA**), e o rolo pode ser o pincel que a pinta (**PINCEL**). Os termos estão definidos em [`docs/VOCABULARIO.md`](docs/VOCABULARIO.md).

O projeto funde os conceitos BUCEPHALUS (QUEDA) e EQUATION (TINTA). É um plugin C++20 / JUCE 9.0.5 com alvos VST3, AU e Standalone; o CLAP depende de passar no clap-validator (ADR-012). Licença GPLv3.

> **A CHAVE não é criptografia.** Qualquer pessoa que tente janelas longas encontra a imagem; é um segredo de ofício.

---

## Estado (2026-11-07)

| Marco | Fases | Estado |
|---|---|---|
| **M1** — núcleos provados contra a referência | 00 fundação, 01 queda, 02 tinta | ✅ concluído; gate aprovado em 2026-11-06 |
| **M2** — fusão | 03 golpe, 04 acoplamentos | ✅ fases concluídas; **gate pendente da escuta AC-E1** |
| **M3** — plugin publicável | 05 plugin, 06 qualidade | não iniciado (depende do gate M2) |
| **M4** — pesquisa | 07 gravura | não iniciado |

**O que já existe.** Todo o DSP em tempo real está implementado como núcleo C++ puro, sem JUCE, em `src/core/`:
- rolos Plana e Caos com MESA;
- agendamento no tempo do host;
- voz interna com 32 vozes;
- os quatro modos de escrita da tinta, com VÉU, PINCEL e troca de 50 ms.

Também estão prontos:
- a thread de construção (`src/fundicao/`);
- as ferramentas de render e de escuta (`tools/`).

Tudo é testado contra oráculos Python (`reference/`): 116 testes passam no Linux, também com ThreadSanitizer.

**O que ainda não existe:**
- O plugin ainda não usa os núcleos: `CIPHRAProcessor::processBlock` só limpa o buffer. Ligar os núcleos ao plugin, a UI e a LUPA são da fase 05.
- A escuta AC-E1 com ouvintes ainda não foi feita.
- O CI do GitHub Actions está parado (`startup_failure` desde 2026-11-06, provavelmente cota da conta). Por isso a evidência das fases 03 e 04 é só local; macOS sem evidência.

O estado detalhado e a próxima ação ficam em [`.paul/STATE.md`](.paul/STATE.md).

### Critérios de aceite principais `[medido]`

| AC | O que mede | Resultado |
|---|---|---|
| AC-Q1–Q4, Q7, Q8 | Molde Plana, agendamento independente de bloco, inversão, quantização, host, velocity | ✓ (fase 01; Linux e macOS no CI da época) |
| AC-Q5, Q6 | Caos igual à referência; física sem saída para dentro do piso | ✓ \|Δt\| ≤ 7,5e-13 nos 9 golden (fase 04) |
| AC-T1–T3 | CHAVE, legibilidade da tinta isolada, fidelidade ao oráculo | ✓ ρ₁ = 0,9964; −130 dB (fase 02) |
| AC-T4 | Substituição padrão legível e oculta sob o portador | ✓ ρ₁ 0,8096 (≥ 0,78), ρ₂ 0,3691 (≤ 0,50), ΔE −1,92 dB |
| AC-T6 | Queda de ρ₁ em MP3 e AAC a 128k (informativo) | 0,013 e 0,011 (meta ≤ 0,05) |
| AC-RT1, RT2, RT4 | Sem alocação; nulos e n = 0; sem denormais com FTZ off | ✓ em todos os núcleos |
| AC-RT3 | Revisão RT por fase | aprovada com S3 nas fases 01–04 |
| AC-E1 | Tinta inaudível (ABX, ≥ 5 ouvintes, ADR-019) | **pendente**; o kit está pronto |
| AC-F1, F2, P1 | Validadores, estado, desempenho de pior caso | fases 05–06 |

Definições completas em [`docs/ACCEPTANCE.md`](docs/ACCEPTANCE.md).

---

## Como funciona

```
 MIDI / transporte ──► QUEDA ─ Agendador (PPQ → amostra) ──► golpes ──► MIDI out
                        ▲  Molde Plana (forma fechada) ou Caos (eventos + MESA)
                        │                                   │
                        │                                   ▼
                        │                         GOLPE ─ PoolVozes (32 vozes, Hermite,
                        │                                 níveis por oitava, variação)
                        │                                   │ portador
                        │                                   ▼
                        │                         TINTA ─ tinta::Escrita
                        │                                 Positivo (osciladores + VÉU/PINCEL)
                        │                                 Entalhe / Substituição (banco BP SVF TPT double)
                        │                                   │
                        │                                   ▼ saída
 FUNDIÇÃO (thread de trabalho) ── triplo buffer ──► Molde, ImageTable, Amostra
```

- **Tempo real:** sem alocação, lock, I/O nem exceção no audio thread; tudo o que é grande é construído pela FUNDIÇÃO e trocado por triplo buffer (SPEC §5).
- **Modo padrão: Substituição** (ADR-009). As linhas da CHAVE são retiradas do portador por um banco de passa-bandas de B = 4 Hz e repostas com a tinta, na mesma energia. Fases de Schroeder (ADR-017).
- **Duas janelas:** com N1 = 16384 as linhas (δ = 11,72 Hz) se resolvem e a imagem aparece; com N = 1024 elas se fundem no portador.

Equações e arquitetura em [`docs/SPEC.md`](docs/SPEC.md).

---

## Compilar e testar

**Requisitos:**
- CMake ≥ 3.25 e compilador C++20 (testado com gcc 13.3 e clang 18 no Linux; o CI cobria macOS).
- JUCE 9.0.5 e Catch2 3.16.1, baixados pelo CPM.
- No Linux, as dependências do JUCE (ALSA, X11, freetype etc.; ver `.github/workflows/ci.yml`).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
ctest --test-dir build --output-on-failure
```

| Opção CMake | Padrão | Efeito |
|---|---|---|
| `CIPHRA_BUILD_PLUGIN` | ON | Alvo do plugin (VST3, Standalone; AU no macOS). Requer JUCE |
| `CIPHRA_BUILD_TESTS` | ON | Testes Catch2 (prefixos `comum.`, `queda.`, `tinta.`, `golpe.`, `fundicao.`, `render.`) |
| `CIPHRA_BUILD_TOOLS` | ON | `tools/render` (estímulos de escuta) |
| `CIPHRA_TSAN` | OFF | ThreadSanitizer no núcleo e nos testes |

```bash
# Núcleo e testes sem JUCE (mais rápido):
cmake -B build -DCIPHRA_BUILD_PLUGIN=OFF && cmake --build build -j && ctest --test-dir build

# ThreadSanitizer (clang):
CC=clang CXX=clang++ cmake -B build-tsan -DCIPHRA_TSAN=ON -DCIPHRA_BUILD_PLUGIN=OFF
cmake --build build-tsan -j && ctest --test-dir build-tsan

# Só um módulo:
ctest --test-dir build -R tinta
./build/tests/ciphra_tests_tinta "[substituicao]"
```

Os testes de tempo real usam um contador de `operator new` (`tests/rt_alloc_guard.h`). Sob sanitizer, os dois testes de contagem ficam pulados, porque o runtime substitui o `new`.

### Golden files e oráculos Python

A referência em `reference/` (numpy/scipy) é o oráculo dos núcleos. Os golden files em `tests/golden/` são gerados por script, nunca à mão.

```bash
pip install numpy scipy matplotlib            # Python ≥ 3.10; ffmpeg para os testes de codec
python3 reference/gen_golden.py --check       # regenera num diretório temporário e compara pela tolerância
python3 reference/gen_golden.py               # regenera tests/golden/ (só dentro de um plano)
```

As tolerâncias de cada arquivo ficam em `tests/golden/MANIFEST.json`. Os `queda_caos_*` mudam ~1e-14 a cada regeneração e são mantidos da versão anterior. Ver [`reference/README.md`](reference/README.md).

---

## Ferramentas

| Ferramenta | Para quê | Documentação |
|---|---|---|
| `build/tools/render/ciphra_render --saida DIR` | Gera os estímulos de escuta só com o núcleo (portador, tinta, treino, exploratórios), em WAV float32 | [`tools/escuta/README.md`](tools/escuta/README.md) |
| `tools/escuta/preparar.py` | Nivela por loudness (BS.1770) e monta uma página ABX autocontida por ouvinte | idem |
| `tools/escuta/analisar.py` | Binomial exato por ouvinte e agregado (ADR-019); `--autoteste` | idem |
| `reference/*.py` | Oráculos e métricas (ρ, ΔE, codecs, VÉU, Substituição) | [`reference/README.md`](reference/README.md) |

O protocolo da escuta do gate M2 está em [`docs/escuta/PROTOCOLO-AC-E1.md`](docs/escuta/PROTOCOLO-AC-E1.md).

---

## Estrutura do repositório

```
src/core/            DSP puro, sem JUCE (biblioteca ciphra_core)
  comum/             TriploBuffer, FifoSpsc (descarte ou coalescer), Prng (SplitMix64)
  queda/             Molde, Plano, Caos + PerfilMesa (MESA), Agendador, Transporte, Velocity
  golpe/             Amostra, Niveis (FIR Kaiser), Hermite, Voz, PoolVozes, Variacao
  tinta/             Chave, ImageTable, BancoOsc, BancoBP, PassaBaixaTPT, DetectorBanda, EnvelopeColunas,
                     EscritaPositivo (VÉU/PINCEL), EscritaEntalhe, EscritaSubstituicao, Escrita (tinta.modo)
src/fundicao/        thread de trabalho: Fundicao, ReamostraImagem (biblioteca ciphra_fundicao)
src/plugin/          adaptador JUCE (por enquanto só o esqueleto da fase 00)
tests/               Catch2, um executável por módulo; golden/ gerado por reference/gen_golden.py
tools/render/        ciphra_render (estímulos de escuta)
tools/escuta/        preparar.py, abx_modelo.html, analisar.py
reference/           oráculos Python e métricas (out/)
docs/                SPEC, PARAMS, ACCEPTANCE, DECISIONS (ADRs), FONTES, VOCABULARIO, USAGE, escuta/, ui/, base/
spikes/clap/         spike da fase 00 (clap-juce-extensions + JUCE 9)
.paul/               planejamento e registro do processo (STATE, ROADMAP, PROJECT, phases/)
```

Cada módulo do núcleo tem um README com equações, a tabela equação → linha de código, os números medidos e os limites:
- [`README-Queda.md`](src/core/queda/README-Queda.md)
- [`README-Golpe.md`](src/core/golpe/README-Golpe.md)
- [`README-Tinta.md`](src/core/tinta/README-Tinta.md)
- [`README-Fundicao.md`](src/fundicao/README-Fundicao.md)

---

## Documentação

| Documento | Conteúdo |
|---|---|
| [`docs/SPEC.md`](docs/SPEC.md) | Equações, arquitetura, threads, resultados da referência |
| [`docs/PARAMS.md`](docs/PARAMS.md) | Parâmetros com IDs estáveis, faixas, padrões e suavização |
| [`docs/ACCEPTANCE.md`](docs/ACCEPTANCE.md) | Critérios de aceite (o que é "pronto"); muda só por ADR |
| [`docs/DECISIONS.md`](docs/DECISIONS.md) | ADRs 001–019 |
| [`docs/FONTES.md`](docs/FONTES.md) | Fontes com data de verificação e grau de leitura |
| [`docs/VOCABULARIO.md`](docs/VOCABULARIO.md) | Nomes congelados (QUEDA, GOLPE, TINTA, CHAVE, MESA, PINCEL, VÉU, LUPA, FUNDIÇÃO…) |
| [`docs/USAGE.md`](docs/USAGE.md) | Manual de uso (rascunho até a fase 06) |
| [`docs/escuta/PROTOCOLO-AC-E1.md`](docs/escuta/PROTOCOLO-AC-E1.md) | Protocolo de escuta ABX do gate M2 |
| [`docs/ui/README.md`](docs/ui/README.md) | Proposta de UI/UX (direções A e B) |
| `docs/base/` | Base de conhecimento citada como `base NN §x` (somente leitura) |
| [`CLAUDE.md`](CLAUDE.md) | Regras de engenharia e de processo para quem implementa |

---

## Como o projeto é desenvolvido

O trabalho segue o ciclo PAUL (`/paul:plan` → `/paul:apply` → `/paul:unify`). Cada plano tem branch própria (`paul/<fase>-<plano>`), critérios de aceite verificáveis e um `SUMMARY.md` em `.paul/phases/`. As regras que valem em todo o código estão no [`CLAUDE.md`](CLAUDE.md):
- nada sem fonte;
- vocabulário congelado;
- tempo real sem alocação, lock nem I/O;
- DSP puro em `src/core/`;
- filtros modulados em TPT/SVF;
- determinismo por semente;
- documentos, comentários e commits em português.

---

## Licença

GPLv3 (ADR-001; texto em [`LICENSE`](LICENSE)). JUCE 9.0.5 é usado sob AGPLv3. Dependências:
- Catch2: BSL-1.0, só nos testes.
- pyloudnorm: MIT, só nas ferramentas de escuta.
- clap-juce-extensions: MIT, no spike do CLAP.

Detalhes e verificações em [`docs/FONTES.md`](docs/FONTES.md).

Autor: Carlos Eduardo Batista (CI/UFPB, LAViD).
