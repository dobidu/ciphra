# GOLPE — voz interna (plano 03-01)

Uma voz de amostra disparada por um golpe (SPEC §3.6): leitura com reamostragem, passa-baixa de 1 polo e fade de 1 ms para roubo. O pool de 32 vozes, a variação por golpe (semente), o mapeamento v·Peso → corte/ganho e a troca de Amostra com vozes ativas são do plano 03-02.

Fontes: SPEC §3.6, §5; base 10 §4 (1 polo TPT, Zavalishin cap. 3) e §7 (interpolação); Niemitalo 2001 §6.4 (Hermite de 4 pontos, `docs/FONTES.md`); oráculo `reference/golpe_ref.py`; ADR-005 (reamostrar move altura e formantes juntos).

## Arquivos

| Arquivo | Papel | Thread |
|---|---|---|
| `Hermite.h` | Hermite cúbica de 4 pontos (x-form) | qualquer |
| `Amostra.h` | Amostra mono de tamanho fixo (2^18 + margens), trivialmente copiável, `carregar` | construída fora do audio thread; lida no audio |
| `Voz.{h,cpp}` | Uma voz: disparo, leitura, filtro, fade | audio |

## Equações

1. r = 2^(cents/1200)·fs_amostra/fs (razão de leitura; o chamador resolve cents no 03-02).
2. p[k] = (k − atraso)·r para k ≥ atraso; antes disso, saída 0 e filtro parado (k = amostras desde o disparo).
3. i = ⌊p⌋, η = p − i; x[j] = 0 fora de [0, L) (margem de 4 zeros, base 10 §7).
4. Hermite: c0 = x0; c1 = ½(x1 − x−1); c2 = x−1 − 2,5x0 + 2x1 − ½x2; c3 = ½(x2 − x−1) + 1,5(x0 − x1); s = ((c3η + c2)η + c1)η + c0 (Niemitalo §6.4).
5. Fim: p ≥ L + 1 (os 4 pontos são zero daí em diante); a cauda do filtro é cortada aí.
6. 1 polo TPT: g = tan(π·fc/fs), G = g/(1+g); v = (s − z)·G; y = v + z; z ← y + v (base 10 §4). fc ≤ 0 ou ≥ fs/2 → sem filtro [recomendação: a fórmula exige fc < fs/2].
7. Fade: F = round(0,001·fs); a j-ésima amostra depois de `soltar()` é multiplicada por 1 − (j+1)/F; a voz acaba na F-ésima (forma linear: [recomendação], SPEC §3.6 só fixa 1 ms). O fade conta também durante o atraso inicial.
8. saída[m] += ganho·fade·y.

## Equação → linha

| Eq. | Arquivo:linha |
|---|---|
| 2 | `Voz.cpp:69` (antes do início), `82` |
| 3 | `Voz.cpp:88`–`90`; `Amostra.h` (`x(i)`, margens em `carregar`) |
| 4 | `Hermite.h:13`–`17`; chamada em `Voz.cpp:91` |
| 5 | `Voz.cpp:45`, `83` |
| 6 | `Voz.cpp:41`–`42` (coeficiente), `96`–`98` (estado em double) |
| 7 | `Voz.cpp:14` (F), `103`; `73` (durante o atraso) |
| 8 | `Voz.cpp:108`, `115` |

## Tolerâncias e números `[medido]` (2026-11-06, WSL2 x86_64, gcc 13.3, RelWithDebInfo)

| Medida | Valor | Limite |
|---|---|---|
| Hermite com polinômios de grau ≤ 2 | 1,8e-15 | ≤ 1e-12 (AC-1) |
| r = 1, atraso inteiro, sem filtro | amostra idêntica bit a bit | bit a bit (AC-1) |
| Erro RMS contra `golpe_ref` nos 9 casos | 7 casos idênticos (−400 dB = erro 0); r = 0,5: −168 dB; r = 4: −153 dB | ≤ −100 dB (AC-2) |
| max \|Δ\| entre blocos {1, 7, 64, 4096, variável} e 512 | 0 | ≤ 1e-6 |
| Custo (Hermite + 1 polo, r = 2^(17/1200)) | 5,6 ns/amostra | informativo |

A posição é calculada sem acumulação (p = (k − atraso)·r), por isso a saída não depende do tamanho de bloco e bate com o oráculo vetorizado.

## Limites conhecidos

- A Amostra precisa continuar válida enquanto a voz toca: o slot antigo do triplo buffer volta ao escritor depois de `atualizar()`. A política de troca é do 03-02.
- A cauda do passa-baixa é cortada em p ≥ L + 1 (degrau ≤ estado do filtro no fim da amostra; com a amostra de teste, que decai ~60 dB, é desprezível). Amostras sem decaimento no fim precisam de fade na FUNDIÇÃO (fase 04).
- Aliasing da leitura com r ≠ 1: ver `.paul/phases/03-golpe/03-01-ALIASING.md`.
- Sem deslocamento de formantes (ADR-005).
