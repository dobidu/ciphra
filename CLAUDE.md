# CLAUDE.md — CIPHRA

Você implementa **CIPHRA**, plugin C++20/JUCE 9.0.5 em que rolos de bateria gerados por física (QUEDA) são o portador de uma imagem escrita em linhas espectrais finas (TINTA), legível só com a CHAVE (N1 = 16384 a 48 kHz). O planejamento foi feito no Projeto Claude "Fábrica de Plugins de Áudio"; aqui você executa com o PAUL.

## Leia antes de qualquer tarefa
1. `.paul/STATE.md` — onde estamos e a próxima ação.
2. `docs/VOCABULARIO.md` — nomes **congelados**. Use-os em código, testes, commits.
3. `docs/SPEC.md` — equações e arquitetura. `docs/PARAMS.md` — IDs estáveis. `docs/ACCEPTANCE.md` — o que é "pronto".
4. `docs/base/NN-*.md` — base de conhecimento citada como `base NN §x` (somente leitura).

## Regras inegociáveis
1. **Nada sem fonte.** Comentário de código com escolha não óbvia cita a origem: `// SPEC §3.1`, `// base 10 §5`, `// F1 Abstract`. Se não houver fonte, escreva `// [pendente]` e registre em `.paul/STATE.md`.
2. **Pesquise antes de afirmar** versão, licença, API de JUCE/CLAP/VST3. Registre "verificado em AAAA-MM-DD" em `docs/FONTES.md`. Não confie em memória para assinatura de API: abra o header da versão fixada.
3. **Fato vs opinião** em documentos: `[fato]`, `[recomendação]`, `[pendente]`, `[medido]`.
4. **Direitos autorais.** Não transcreva trechos de papers/livros em comentários ou docs; resuma e aponte a seção.
5. **Vocabulário congelado.** Termo novo só por ADR em `docs/DECISIONS.md` + nova versão de `VOCABULARIO.md`.
6. **Honestidade de status no APPLY.** Use `DONE_WITH_CONCERNS` ou `NEEDS_CONTEXT` sempre que um número, uma API ou uma tolerância não estiver verificada. Nunca declare AC verde sem a saída do teste.

## Regras de engenharia (detalhe em `docs/base/20`, `16`, `17`)
- **Audio thread:** sem `new/delete/malloc`, containers que crescem, `std::string`/`juce::String`, `std::function` com captura, `shared_ptr` copiado/destruído, locks (inclusive `std::mutex::try_lock`), I/O, `DBG`, exceções. `noexcept` em todo o caminho quente. FTZ/DAZ com `juce::ScopedNoDenormals` no adaptador.
- **Comunicação:** escalares em `std::atomic` com `static_assert(is_always_lock_free)`; fluxos em FIFO SPSC pré-alocada com política de transbordo; Molde/ImageTable/Amostra em **triplo buffer de slots fixos** (SPEC §5). Nada é liberado no audio thread.
- **Contratos de formato:** `numSamples` de 0 a `maxBlock`, buffers nulos, in-place, blocos de tamanho variável (base 20 B3–B6).
- **DSP puro** em `src/core/` (sem JUCE): `prepare(fs, maxBlock, ch) / reset() / setParam() / process()`. JUCE só em `src/plugin/`.
- **Filtros modulados em TPT/SVF** (base 10 §4–5); BP de alto Q em `double`.
- **Não linearidade ou reamostragem nova** passa pela `aliasing-auditor` antes do merge.
- **Determinismo:** toda aleatoriedade vem de PRNG com semente explícita (`queda.semente`, `tinta.semente_fase`); nunca `std::random_device` no núcleo.
- **Tempo do host:** `PositionInfo` uma vez por bloco; campos `Optional` podem faltar (SPEC §3.5).

## Layout (atualizado em 2026-12-01, plano 05-03; "(fase NN)" = ainda não existe)
```
CMakeLists.txt            cmake/ (CPM.cmake; Validators.cmake na fase 06)
src/core/queda/           Molde, Plano, Caos + PerfilMesa (MESA), Agendador, Transporte, Velocity
src/core/golpe/           Amostra, Niveis, Hermite, Voz, PoolVozes, Variacao
src/core/tinta/           Chave, ImageTable, BancoOsc, BancoBP, PassaBaixaTPT, DetectorBanda, Colunas (RelogioImagem),
                          EnvelopeColunas, EscritaPositivo (VÉU/PINCEL), EscritaEntalhe, EscritaSubstituicao,
                          Escrita (tinta.modo, tempo da tinta, rampa de w)
src/core/comum/           TriploBuffer, FifoSpsc, Prng (Smoothing na fase 05)
src/fundicao/             Fundicao (thread de trabalho: Molde/ImageTable/Amostra), ReamostraImagem
src/plugin/               CIPHRAProcessor (cadeia, sidechain, guarda), Parametros (APVTS), Ponte (APVTS → núcleo,
                          tempo do host), Estado (blob "CPHS"); CIPHRAQProcessor, Editor, Lupa (05-04, 05-06, 05-07)
tests/                    Catch2, um executável por módulo (inclui ciphra_tests_plugin); tests/golden/ gerados por
                          reference/*.py; rt_alloc_guard.h; plugin_teste.h
tools/render/             ciphra_render (estímulos de escuta, só núcleo)
tools/escuta/             preparar.py, abx_modelo.html, analisar.py (AC-E1; --autor para o AC-E1b)
tools/docs/               ciphra_capturas (roda o plugin) e figuras.py → docs/img/ (README)
benchmarks/               pior caso p50/p99/p99,9 (fase 06)
reference/                oráculos Python (NÃO editar sem plano; regenerar golden pelo script)
tools/CIPHRA-gravura/     (M4)
```

## Comandos
```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build -j
ctest --test-dir build --output-on-failure            # T1–T3
CC=clang CXX=clang++ cmake -B build-tsan -DCIPHRA_TSAN=ON -DCIPHRA_BUILD_PLUGIN=OFF && cmake --build build-tsan -j && ctest --test-dir build-tsan
python3 reference/gen_golden.py --check               # compara tests/golden/ pela tolerância (regenerar só dentro de um plano;
                                                      # restaurar queda_caos_* de HEAD e juntar o MANIFEST no formato canônico)
./build/tools/render/ciphra_render --saida out/escuta/render   # estímulos de escuta (tools/escuta/README.md)
xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs && python3 tools/docs/figuras.py   # imagens do README
./build/benchmarks/CIPHRA_bench --json out/bench.json  # T5 (fase 06)
```
Ambiente da referência: Python ≥ 3.10, numpy, scipy, matplotlib; ffmpeg para os testes de codec; pyloudnorm 0.2.0 só para `tools/escuta`.

## PAUL
- Loop obrigatório: `/paul:plan` → `/paul:apply` → `/paul:unify`. Nenhum plano fica sem `SUMMARY.md`.
- Cada tarefa tem `files`, `action`, `verify`, `done` e aponta um AC de `docs/ACCEPTANCE.md`.
- Falha → classificar antes de corrigir: **intent** (replanejar), **spec** (corrigir SPEC/ACCEPTANCE por ADR), **code** (corrigir código).
- Subagentes só para pesquisa/descoberta (ex.: ler o header de `MidiBuffer` da 9.0.5); implementação fica na sessão.
- Ao fechar cada fase: rodar `rt-safety-reviewer` no que for alcançável de `process()` e anexar o relatório ao `SUMMARY.md`.

## Skills
Cópias em `.claude/skills/`. Mapeamento obrigatório em `.paul/SPECIAL-FLOWS.md`. As skills citam `base NN`: os arquivos estão em `docs/base/`. Diga qual skill está aplicando.

## Limites (DO NOT CHANGE sem ADR)
- `docs/VOCABULARIO.md`, `docs/base/**`, `docs/ACCEPTANCE.md` (só por ADR), `reference/out/*.json` (só regenerando pelo script).
- IDs de parâmetro em `docs/PARAMS.md`.

## Idioma
Documentos, comentários e mensagens de commit em português; termos técnicos em inglês quando forem o uso corrente (block size, oversampling, golden file).
