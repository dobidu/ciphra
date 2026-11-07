# GOLPE — voz interna (planos 03-01, 03-02 e 03-03)

Uma voz de amostra disparada por um golpe (SPEC §3.6): leitura com reamostragem, passa-baixa de 1 polo e fade de 1 ms para roubo. O pool de 32 vozes, a variação por golpe (semente), o mapeamento v·Peso → corte/ganho e a troca de Amostra com vozes ativas são do plano 03-03. Os níveis por oitava contra aliasing são do plano 03-02.

Fontes: SPEC §3.6, §5; base 10 §4 (1 polo TPT, Zavalishin cap. 3) e §7 (interpolação); Niemitalo 2001 §6.4 (Hermite de 4 pontos, `docs/FONTES.md`); oráculo `reference/golpe_ref.py`; ADR-005 (reamostrar move altura e formantes juntos).

## Arquivos

| Arquivo | Papel | Thread |
|---|---|---|
| `Hermite.h` | Hermite cúbica de 4 pontos (x-form) | qualquer |
| `Amostra.h` | Amostra mono de tamanho fixo (até 4 níveis, 5,5 × 2^17 + margens), trivialmente copiável, `carregar` (caminho bruto) | construída fora do audio thread; lida no audio |
| `Niveis.{h,cpp}` | `construirNiveis` (FIR Kaiser, níveis por oitava) e `nivelPara` | construção fora do audio thread; `nivelPara` no disparo |
| `Voz.{h,cpp}` | Uma voz: disparo, leitura, filtro, fade | audio |
| `Variacao.h` | `ParamsGolpe`, `variar` (semente por golpe), `corteDoGolpe` (ADR-016) | audio (no disparo) |
| `PoolVozes.{h,cpp}` | 32 vozes + 8 slots de fade, roubo, disparo no offset do EventoGolpe, troca de Amostra | audio |

## Equações

1. r = 2^(cents/1200)·fs_a/fs (razão de leitura relativa à amostra original; o chamador resolve cents no 03-03).
2. p[k] = (k − atraso)·r para k ≥ atraso; antes disso, saída 0 e filtro parado (k = amostras desde o disparo).
3. i = ⌊p⌋, η = p − i; x[j] = 0 fora de [0, L) (margem de 4 zeros, base 10 §7).
4. Hermite: c0 = x0; c1 = ½(x1 − x−1); c2 = x−1 − 2,5x0 + 2x1 − ½x2; c3 = ½(x2 − x−1) + 1,5(x0 − x1); s = ((c3η + c2)η + c1)η + c0 (Niemitalo §6.4).
5. Fim: p ≥ L + 1 (os 4 pontos são zero daí em diante); a cauda do filtro é cortada aí.
6. 1 polo TPT: g = tan(π·fc/fs), G = g/(1+g); v = (s − z)·G; y = v + z; z ← y + v (base 10 §4). fc ≤ 0 ou ≥ fs/2 → sem filtro [recomendação: a fórmula exige fc < fs/2].
7. Fade: F = round(0,001·fs); a j-ésima amostra depois de `soltar()` é multiplicada por 1 − (j+1)/F; a voz acaba na F-ésima (forma linear: [recomendação], SPEC §3.6 só fixa 1 ms). O fade conta também durante o atraso inicial.
8. saída[m] += ganho·fade·y.

## Níveis por oitava (plano 03-02)

Decisão "mitigar" do 03-01 (`.paul/phases/03-golpe/03-01-ALIASING.md`).

9. FIR sinc-Kaiser: h[k] = 2fc·sinc(2fc(k − M))·I0(β√(1 − ((k−M)/M)²))/I0(β), β = 10, soma normalizada (ganho 2 no interpolador).
10. Nível 0: zeros intercalados + h com fc = 0,25 (taxa 2·fs_a, corte fs_a/2), 65 taps → taxa 2·fs_a.
11. Nível L ≥ 1: a partir do nível 0, h com fc = 1/2^(L+2) (corte fs_a/2^(L+1)) e decimação D = 2^(L−1) → taxa 2·fs_a/D = 8 × corte; taps 129, 255, 511.
12. Escolha no disparo: menor L com r·fs·k_L ≤ fs − min(20 kHz, fs/2), k_0 = ½, k_L = 1,2/2^(L+1) (dobra fora da banda audível; [recomendação] do 03-01).
13. Passo de leitura no nível L: r·fs_L/fs_a (fs_L/fs_a é potência de 2 exata; no caminho bruto passo = r).

## Pool e variação (plano 03-03, ADR-016)

14. Golpe k (contado desde o reset, inclusive descartados): Prng SplitMix64 semeado por (semente·2^40) ⊕ (k·0x9e3779b97f4a7c15), primeira saída descartada; a, b ~ U[0, 1).
15. cents = 100·afinacao + var_cents·(2a − 1); atraso = var_inicio_ms·b (causal, ADR-016 item 3); r = 2^(cents/1200)·fs_a/fs.
16. u = max(0, 1 + 20·log10(v·Peso)/36); fc = lp_base·2^(lp_vel·4·(u − 1)) ∈ [200, min(20 kHz, 0,45·fs)] (ADR-016 item 1).
17. ganho = v·Peso·10^(golpe.ganho/20) (ADR-016 item 2).
18. Roubo: com 32 vozes audíveis (ativas e não soltando), a de menor índice de golpe solta (fade de 1 ms) e o golpe novo usa um slot livre; sem slot livre (40 ocupados), o golpe é descartado e contado.
19. Troca de Amostra (ADR-016 item 4): no início do bloco, `temNovo()` → todas soltam; `atualizar()` no primeiro início de bloco com o pool vazio. Golpes que chegam durante a troca são descartados e contados (emenda RT-12): a troca acontece em ≤ 1 ms + 1 bloco.

## Equação → linha

| Eq. | Arquivo:linha |
|---|---|
| 2 | `Voz.cpp:77` (antes do início), `90` |
| 3 | `Voz.cpp:96`–`98`; `Amostra.h` (`base`, `x`, margens em `carregar`) |
| 4 | `Hermite.h:13`–`17`; chamada em `Voz.cpp:99` |
| 5 | `Voz.cpp:53`, `91` |
| 6 | `Voz.cpp:42`–`43` (coeficiente), `104`–`106` (estado em double) |
| 7 | `Voz.cpp:15` (F), `111`; `81` (durante o atraso) |
| 8 | `Voz.cpp:116`, `123` |
| 9 | `Niveis.cpp:32` (`projetar`) |
| 10 | `Niveis.cpp:91`–`93` |
| 11 | `Niveis.cpp:114`–`116` |
| 12 | `Niveis.cpp:56`–`70`; chamada em `Voz.cpp:48` |
| 13 | `Voz.cpp:50`–`53` |
| 14–17 | `Variacao.h` (`variar`, `corteDoGolpe`) |
| 18 | `PoolVozes.cpp:37`–`70` |
| 19 | `PoolVozes.cpp:83`, `102`–`112` |

## Tolerâncias e números `[medido]` (2026-11-06, WSL2 x86_64, gcc 13.3, RelWithDebInfo)

| Medida | Valor | Limite |
|---|---|---|
| Hermite com polinômios de grau ≤ 2 | 1,8e-15 | ≤ 1e-12 (AC-1) |
| r = 1, atraso inteiro, sem filtro | amostra idêntica bit a bit | bit a bit (AC-1) |
| Erro RMS contra `golpe_ref` nos 9 casos | 7 casos idênticos (−400 dB = erro 0); r = 0,5: −168 dB; r = 4: −153 dB | ≤ −100 dB (AC-2) |
| max \|Δ\| entre blocos {1, 7, 64, 4096, variável} e 512 | 0 | ≤ 1e-6 |
| Custo (Hermite + 1 polo, r = 2^(17/1200)) | 5,6 ns/amostra | informativo |

A posição é calculada sem acumulação (p = (k − atraso)·r), por isso a saída não depende do tamanho de bloco e bate com o oráculo vetorizado.

## Números do plano 03-02 `[medido]` (2026-11-06)

| Medida | Valor | Limite |
|---|---|---|
| Passagem até 0,8·corte, todos os níveis | ≤ 0,0014 dB | ±0,01 dB |
| Rejeição a partir de 1,2·corte (e imagens do nível 0) | ≤ −96,2 dB | ≤ −90 dB |
| Dobra na banda (tons com f0·ρ ≥ fs/2), 3 combinações de taxa × ±24 st | ≤ −105,8 dBFS | ≤ −60 dBFS |
| SAR com f0 e fe ≤ 10 kHz | ≥ 46,5 dB | ≥ 40 dB |
| Independência de bloco com níveis (r 0,25–4,35, 3 fs) | max \|Δ\| = 0 | ≤ 1e-6 |
| Custo da voz com níveis × caminho bruto | 6,2–7,6 × 6,2–7,8 ns/amostra (mesma máquina, 3 rodadas) | ± 10 % |
| `construirNiveis` | ~0,4 µs por amostra original (≈ 53 ms para 2^17) | fora do audio thread |

## Limites conhecidos

- **Perda de agudos em pitch-up (granularidade de oitava):** o nível L corta a fonte em fs_a/2^(L+1). Ex.: +12 st a 48 kHz usa o nível 2 (−6 dB em 12 kHz na saída); +30 cents com 48 → 44,1 kHz usa o nível 1 (−6 dB em ~12,2 kHz). Níveis de meia oitava reduziriam isso com mais memória. Pendente de escuta: item exploratório do AC-E1 (`explora_pitch12.wav`, `docs/escuta/PROTOCOLO-AC-E1.md` §9).

- A troca de Amostra é decidida no início do bloco: o instante exato da troca depende do tamanho de bloco (a saída fora da troca é independente de bloco). Golpes durante a troca (≤ 1 ms + 1 bloco) são descartados.
- A cauda do passa-baixa é cortada em p ≥ L + 1 (degrau ≤ estado do filtro no fim da amostra; com a amostra de teste, que decai ~60 dB, é desprezível). Amostras sem decaimento no fim precisam de um fade final. A FUNDIÇÃO (04-05) ainda não o aplica: `[pendente]`, fase 05, junto com a carga de amostras do adaptador.
- Aliasing da leitura: ver `.paul/phases/03-golpe/03-01-ALIASING.md` (antes e depois dos níveis). Imagens da Hermite com f0 > 10 kHz lido devagar (pitch-down) seguem em ~28–37 dB de SAR.
- Sem deslocamento de formantes (ADR-005).
