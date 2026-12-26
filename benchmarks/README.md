# benchmarks — CIPHRA_bench

Este diretório contém o benchmark de pior caso do tempo por bloco (plano 06-02). Ele julga a **AC-P1** do `docs/ACCEPTANCE.md`
(T6 no `TESTING.md`).

```bash
cmake --build build -j --target CIPHRA_bench
./build/benchmarks/CIPHRA_bench --json out/bench.json            # rodada completa (100 000 blocos por caso)
./build/benchmarks/CIPHRA_bench --rapido --json out/bench.json   # fumaça (2 000 blocos; o veredito não vale)
./build/benchmarks/CIPHRA_bench --nucleo 2 --json out/bench.json # fixa a thread no núcleo lógico 2 (Linux)
```

## O que mede

O benchmark mede o tempo de parede (`std::chrono::steady_clock`) de cada `processBlock` do `CIPHRAProcessor` real, com
o adaptador inteiro: QUEDA, GOLPE, TINTA, sidechain, guarda e saída MIDI. Antes da medição há 2 s de áudio de
aquecimento. Para cada caso, o benchmark calcula p50, p99, p99,9, máximo e média, e compara com o prazo `n/fs`.

| Caso | Taxa / bloco | Entra no AC-P1? |
|---|---|---|
| `max` | 64/256/1024 × 44,1/48/96 kHz | só 96 kHz / 64 |
| `troca` (Entalhe ↔ Substituição a cada 60 ms) | 96 kHz / 64 | não (pior caso médio da SPEC §4.6) |
| `nucleo_ftz`, `nucleo_sem_ftz` (só `tinta::Escrita`) | 96 kHz / 64 | não (base 17 T5: com e sem FTZ) |

O adaptador sempre liga FTZ/DAZ (`juce::ScopedNoDenormals` no `processBlock`). Por isso o caso sem FTZ só pode ser
medido no núcleo: `tinta::Escrita` em Substituição com R = 128, sobre um portador de ruído de 0,5 s seguido de 1,5 s de
silêncio. As caudas dos BP decaem e o caso exercita a faixa subnormal (AC-RT4).

## Configuração máxima (AC-P1)

- `tinta.linhas` = 128.
- `tinta.modo` = Substituição.
- `tinta.portador` = Ambos, com ruído (amplitude 0,25, semente 12345) no sidechain estéreo.
- `queda.dt_min` = 1 ms.
- `queda.restituicao` = 0,98.
- `queda.duracao` = 1/4 de compasso (0,5 s a 120 BPM, sem host).
- Gatilho Nota, com 4 notas escalonadas a cada L/4 para manter 4 rolos vivos (SPEC §3.5 item 7).

Esses valores são escolhas do 06-02 [recomendação]. A AC-P1 não fixa a restituição nem a duração.

O benchmark confirma a carga: o JSON traz a fração de blocos com 4 rolos e ≥ 32 vozes ativas
(`CIPHRAProcessor::rolosAtivosEntreBlocos/vozesAtivasEntreBlocos`, lidos entre blocos). Se essa fração ficar abaixo de
50 %, o caso da AC-P1 sai como `invalido`.

## Ressalvas

O tempo de parede inclui o ruído do sistema operacional (interrupções, migração de núcleo, frequência variável e, no
WSL2, o hipervisor). Por isso o p99,9 é conservador. O CTest `ciphra.bench.fumaca` só confere se o benchmark roda e se o
JSON é válido, e não tem limiar de tempo.
