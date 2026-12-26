# APPLY-LOG — 06-02 (benchmark de pior caso, AC-P1)

Data: 2026-12-26. Branch `paul/06-02`. Skill aplicada: plugin-test-harness, passo 5 (Tasks 1–3). Revisão RT curta, só do
getter (ver Task 1).

## Task 1 — CIPHRA_bench (AC-1, AC-2)

**Status: DONE.** Entregas:
- `benchmarks/` com `CMakeLists.txt`, `bench.cpp` e `README.md`. O alvo `CIPHRA_bench` liga o shared code do CIPHRA,
  como `tools/docs`.
- O CTest `ciphra.bench.fumaca` (rótulo `bench`) roda `--rapido` e valida o JSON com `python3 -m json.tool`. Não tem
  limiar de tempo.
- O benchmark só entra no build quando `CIPHRA_BUILD_PLUGIN` está ligado e `CIPHRA_TSAN` desligado.

O que foi feito, item a item:
- **Casos:** matriz 64/256/1024 × 44,1/48/96 kHz na configuração máxima, mais três casos informativos: `troca`,
  `nucleo_ftz` e `nucleo_sem_ftz`. Os de núcleo usam só `tinta::Escrita`, porque o adaptador sempre liga FTZ.
- **Telemetria:** `rolosAtivosEntreBlocos()` e `vozesAtivasEntreBlocos()` em `CIPHRAProcessor.h`. São getters `const`
  inline, lidos entre blocos pela mesma thread que chama o `processBlock`.
- **Revisão RT (rt-safety-reviewer, curta):**
  - O `processBlock` não chama os getters; o grep só os encontra no bench.
  - Eles não escrevem estado e não são thread-safe por desenho, o que está documentado no comentário.
  - Nada mudou no caminho de `process()` (o diff de `src/` é só o getter). 0 achados.
- **Verificação [medido]:** build sem avisos (os 2 avisos do primeiro passe, `-Wsign-conversion` e `-Wfloat-equal`, foram
  corrigidos). `ctest` 209/209. `--rapido` gera JSON válido. `gen_golden.py --check`: 45 arquivos, 0 divergência.

## Task 2 — rodada de referência (AC-1, AC-3, AC-4)

**Status: DONE_WITH_CONCERNS.** Detalhe em `06-02-BENCH.md`; JSONs em `06-02-bench-r1.json` e `06-02-bench-r2.json`.

Primeira dupla de rodadas, só com o tempo bruto: o caso AC-P1 deu p99,9 de 140,4 µs (aprova) e 183,1 µs (reprova). Os
vereditos divergem, e a AC-1 do plano (o mesmo veredito em duas rodadas) falhou.

**Classificação da falha: spec.** O bench mede corretamente. O que falha é o critério: o p99,9 do tempo de parede no
WSL2 mede o ambiente. Indícios:
- O p50 é estável (39,2 e 39,6 µs).
- O caso de núcleo puro, sem trava, sem disparo e sem FUNDIÇÃO, tem a mesma cauda (p99,9 ≈ 4 × p50).
- Os máximos de 1 a 10 ms aparecem em qualquer caso.

**Ação dentro do limite do plano** (ferramenta, sem DSP): o bench ganhou o **custo intrínseco** (D2). Segunda dupla de
rodadas [medido]:
- Intrínseco: **42,7 / 42,2 µs**. Aprova nas duas rodadas, com 6,4 % do prazo.
- Bruto: **179,9 / 143,6 µs**. Reprova numa rodada e aprova na outra.

Carga máxima atingida em 60,0 % dos blocos (≥ 50 %).

O plano para no checkpoint para decidir o critério. Mudar a `ACCEPTANCE.md` exige ADR.

## Task 3 — documentação (AC-5)

**Status: DONE.**
- **TESTING.md v1.1:** T6 com o comando, o núcleo de referência proposto (a decidir no checkpoint), as duas medidas e as
  ressalvas. As lacunas agora apontam para o 06-05.
- **SPEC §4.6:** parágrafo `[medido]` do 06-02.
- **FONTES:** seção "Benchmark de pior caso (plano 06-02)", com steady_clock, `pthread_setaffinity_np`, máscara do MXCSR
  e `/proc`.

## Desvios

- **D1** Afinidade fixada no núcleo lógico 4 (`--nucleo 4`). O plano a deixava opcional; ela foi usada nas rodadas de
  referência para reduzir a migração entre núcleos.
- **D2** Custo intrínseco (mínimo por bloco em K = 5 repetições, `--repeticoes`) acrescentado ao bench depois da
  primeira dupla de rodadas. Não estava no plano; é a resposta à falha de reprodutibilidade, dentro dos arquivos da
  Task 1.
- **D3** Os JSONs da rodada de referência foram copiados para `.paul/phases/06-qualidade/`, porque `out/` fica fora
  do git.
- **D4** Configuração máxima: R = 128 vem da `tinta.linhas` com a imagem padrão reamostrada pela FUNDIÇÃO (64 → 128
  fileiras). O caso de núcleo duplica as linhas do rosto64.

## Para o checkpoint

1. **Critério da AC-P1.** Opções:
   - (a) ADR: a AC-P1 passa a ser julgada pelo custo intrínseco (mínimo por bloco em ≥ 5 repetições), com o bruto
     reportado como informativo;
   - (b) manter o bruto e julgar num Linux nativo, sem hipervisor (no 06-05 ou numa máquina do Carlos);
   - (c) as duas coisas: (a) já, e (b) como conferência no 06-05.
2. **Núcleo de referência.** Proposta: esta máquina (Ryzen 9 9900X3D, WSL2).
