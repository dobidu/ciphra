# 06-02 — Benchmark de pior caso (AC-P1)

Data: 2026-12-26. Ferramenta: `benchmarks/CIPHRA_bench` (commit `d620593` + custo intrínseco). JSON das rodadas:
`06-02-bench-r1.json` e `06-02-bench-r2.json` (cópias de `out/bench.json` e `out/bench2.json`).

## Máquina e comando

- **CPU:** AMD Ryzen 9 9900X3D (24 núcleos lógicos), WSL2 (Linux 6.18.33.2-microsoft-standard-WSL2). Sem
  `scaling_governor` no WSL2.
- **Build:** gcc 13.3.0, RelWithDebInfo (`-O2 -g -DNDEBUG`).
- **Execução:** thread fixada no núcleo lógico 4. A máquina estava ociosa (nenhum outro processo do projeto rodando).
- **Comando:** `./build/benchmarks/CIPHRA_bench --nucleo 4 --json out/bench.json`, rodado duas vezes seguidas, com
  100 000 blocos por caso e 2 s de aquecimento.
- **Configuração máxima:** a AC-P1, mais as escolhas do 06-02 (benchmarks/README.md):
  - R = 128, Substituição;
  - portador Ambos, com ruído;
  - Δt_min = 1 ms, e = 0,98, L = 1/4 de compasso;
  - 4 notas escalonadas.
- **Carga atingida [medido]:** 4 rolos e ≥ 32 vozes em **60,0 %** dos blocos medidos, nas duas rodadas (critério: ≥ 50 %).
  Média de 3,60 rolos e 32,9 vozes; máximo de 4 rolos e 36 vozes (as 32 mais as vozes em fade). Guarda: 0 disparos.
  MIDI descartado: 0.

## Tempo bruto por bloco [medido]

Valores das duas rodadas (r1 / r2), em µs. A última coluna é o p99,9 como fração do prazo.

| caso | kHz | bloco | prazo | p50 | p99 | p99,9 | máx. | p99,9 / prazo |
|---|---|---|---|---|---|---|---|---|
| max | 44,1 | 64 | 1451,2 | 41,4 / 40,8 | 80,9 / 79,6 | 187,3 / 139,5 | 1301 / 970 | 12,9 / 9,6 % |
| max | 44,1 | 256 | 5805,0 | 163,1 / 163,5 | 274,4 / 264,5 | 1001,5 / 818,1 | 3665 / 1369 | 17,3 / 14,1 % |
| max | 44,1 | 1024 | 23220,0 | 660,3 / 658,2 | 1148,8 / 1177,8 | 1631,5 / 1710,6 | 3520 / 9938 | 7,0 / 7,4 % |
| max | 48 | 64 | 1333,3 | 41,5 / 41,1 | 83,9 / 78,4 | 167,7 / 164,9 | 3851 / 3005 | 12,6 / 12,4 % |
| max | 48 | 256 | 5333,3 | 162,8 / 162,7 | 283,2 / 274,5 | 954,9 / 970,3 | 8797 / 1451 | 17,9 / 18,2 % |
| max | 48 | 1024 | 21333,3 | 668,4 / 659,0 | 1104,3 / 1186,8 | 1636,0 / 1650,9 | 8724 / 8928 | 7,7 / 7,7 % |
| **max** | **96** | **64** | **666,7** | **42,0 / 41,1** | **86,9 / 78,3** | **179,9 / 143,6** | **4509 / 1382** | **27,0 / 21,5 %** |
| max | 96 | 256 | 2666,7 | 164,6 / 162,6 | 289,7 / 279,9 | 811,9 / 926,3 | 1292 / 1352 | 30,4 / 34,7 % |
| max | 96 | 1024 | 10666,7 | 665,3 / 655,5 | 1129,5 / 1132,0 | 1646,2 / 1609,1 | 9485 / 8683 | 15,4 / 15,1 % |
| troca (inf.) | 96 | 64 | 666,7 | 46,8 / 46,0 | 88,6 / 84,7 | 173,5 / 191,4 | 1231 / 4130 | 26,0 / 28,7 % |
| núcleo, FTZ (inf.) | 96 | 64 | 666,7 | 28,5 / 28,1 | 57,5 / 58,1 | 99,4 / 110,2 | 861 / 1035 | 14,9 / 16,5 % |
| núcleo, sem FTZ (inf.) | 96 | 64 | 666,7 | 27,9 / 28,2 | 55,5 / 56,6 | 109,9 / 103,5 | 1057 / 944 | 16,5 / 15,5 % |

## Custo intrínseco do caso AC-P1 [medido]

O processamento é determinístico. O benchmark repete 5 vezes a mesma sequência de 100 000 blocos (96 kHz, bloco 64,
configuração máxima) e guarda o **mínimo de cada bloco**.

| | p50 | p99 | p99,9 | máx. | p99,9 / prazo |
|---|---|---|---|---|---|
| r1 | 40,6 | 42,0 | **42,7** | 56,3 | 6,4 % |
| r2 | 40,4 | 41,7 | **42,2** | 53,0 | 6,3 % |

O p99,9 bruto das 10 repetições ficou entre **134,9 e 182,5 µs** (r1: 139,8 156,7 143,6 154,2 165,1; r2: 145,9 181,9
149,9 182,5 134,9).

## Leitura

1. **O custo do plugin por bloco é quase constante.** Intrinsecamente, o p50 fica em 40,5 µs e o p99,9 em 42,5 µs, e
   isso se repete entre as rodadas com diferença de ≤ 0,5 µs. O banco de 128 BP e os osciladores dominam e custam o
   mesmo em todo bloco. O GOLPE soma ~14 µs (32 vozes × ~7 ns × 64 amostras, SPEC §4.6). O núcleo só da TINTA dá
   28 µs, coerente com os 394 ns/amostra da fase 04 (25 µs por bloco de 64).
2. **A cauda do tempo bruto é ruído do ambiente, não custo do plugin.** O caso de núcleo puro, sem trava, sem disparo
   e sem FUNDIÇÃO, tem a mesma forma de cauda: p99 ≈ 2 × p50, p99,9 ≈ 4 × p50, máximo de ~1 ms. Os máximos de 4 a
   10 ms aparecem em qualquer caso: é preempção pelo hipervisor do WSL2 ou pelo SO. O mínimo por bloco entre
   repetições remove essa cauda quase toda.
3. **FTZ (base 17 T5).** Ligar ou desligar o FTZ não muda o custo do núcleo da TINTA (p50 de 28 µs nos dois). Isso é
   coerente com o anti-denormal por limiar dos BP (fase 04-01) e com a AC-RT4 (0 subnormais com FTZ desligado).
4. **Troca contínua Entalhe ↔ Substituição:** +5 µs no p50 (crossfade com dois modos ativos), coerente com a SPEC
   §4.6 (+25 %).
5. **Blocos de 256:** o p99,9 bruto chega a 34,7 % do prazo a 96 kHz. É o pior bruto, mas fica fora da AC-P1, que só
   avalia o bloco de 64.

## Veredito da AC-P1

- **Pela letra (p99,9 do tempo bruto por bloco ≤ 166,7 µs):** **instável.** Deu 179,9 µs (reprova) na r1 e 143,6 µs
  (aprova) na r2. O critério de reprodutibilidade (AC-1 do plano: duas rodadas com o mesmo veredito) **falha** nesta
  máquina.
- **Pelo custo intrínseco (mínimo por bloco em 5 repetições):** **aprovado** nas duas rodadas, com 42,2 a 42,7 µs
  (6,3–6,4 % do prazo, ~4 × de folga).
- **Classificação (06-02 AC-3): spec.** A AC-P1 não diz como separar o ruído do ambiente do custo do plugin. Num
  núcleo de referência em WSL2, o p99,9 bruto mede sobretudo o hipervisor. Mudar a `ACCEPTANCE.md` exige uma ADR, por
  isso a decisão fica com o Carlos, no checkpoint.
- **Decisão (Carlos, checkpoint, 2026-12-26): opção (c), ADR-033.** A AC-P1 é julgada pelo custo intrínseco →
  **aprovada** [medido] (42,2–42,7 µs ≤ 166,7 µs). O bruto fica informativo e é conferido num Linux sem hipervisor no
  06-05. Núcleo de referência: esta máquina.
