# src/core/analise — Margem de mascaramento e Legibilidade em C++

Plano 05-05 (ADR-028, AC-L3). C++ puro, sem JUCE, **fora do audio thread** (Medidor, LUPA do 05-07, recalibração do M5): aloca à vontade e reaproveita buffers entre chamadas. Os oráculos são `reference/mascaramento_ref.py` (plano 04-07) e `reference/analise_ref.py` (05-05, generaliza `tinta_ref.legivel/rho`). O C++ segue os oráculos; os golden são `tests/golden/analise_*.json`.

## Arquivos

| Arquivo | Papel |
|---|---|
| `Fft.h` | `fftRadix2` (a de `tests/espectro_teste.h`, promovida; os testes usam esta) e `FftTabelada` (twiddles em tabela, produto complexo à mão) |
| `Legibilidade.*` | `ler`: \|STFT\| Hann, interpolada nas linhas, média por coluna, com a coluna pela posição da imagem; `rho`: Pearson nas colunas presentes |
| `Margem.*` | NMR do PEAQ básico por banda e quadro (variantes M e C), MOVs Total NMR_B e RelDistFrames_B, números do medidor (p5, fração) |

## Margem: equação → código (Kabal 2003, FONTES "Mascaramento")

| Kabal | O quê | `Margem.cpp` |
|---|---|---|
| §2.1 | 48 kHz, quadros de 2048, avanço 1024 | `Margem.h` (constantes) |
| eqs. 1, 3 | janela de Hann escalada | linha 93 |
| eq. 4 | DFT com escala 1/NF | `dftQuadro`, linha 158 |
| eq. 5, §2.4 | G_L (92 dB SPL) | `ganhoGL`, linha 125 |
| eqs. 6–8 | orelha externa e média; peso² | linhas 85, 222 |
| eqs. 9–12, §2.6 | Bark, 109 bandas (centro = média das bordas, interpretação do oráculo) | linhas 17–18, 48 |
| eqs. 13–16 | agrupamento em bandas, piso E_min | linha 62; `agrupar` |
| eqs. 17–18 | ruído interno | linha 101 |
| eqs. 19–22 | espalhamento em frequência, soma de potência 0,4, BS | `excitacaoQuadro` (172), linha 109 |
| eqs. 29–33 | espalhamento no tempo (α por banda, seguidor de subida) | linhas 97, 106–107, 258 |
| eqs. 112, 114 | g_m e máscara | linhas 102, 263 |
| eq. 115 / variante C | ruído M / C | linha 252 |
| eqs. 116–118 | NMR, Total NMR_B, RelDistFrames_B (1,5 dB) | linhas 272, 300, 304 |
| §5.1, eq. 72 | borda dos dados (pela referência) | `bordaDados`, linha 131 |
| §6.8 | último quadro com mais de meio quadro de dados | linha 211 |

**Espalhamento em frequência por séries geométricas.** Em dB, o expoente de S(i, l) é linear em (i − l). Então S = razão^|i − l| e S^0,4 também é geométrica. O laço fica em O(NC²) multiplicações por quadro, sem montar a matriz 109 × 109 com `10^(dB/10)` como o oráculo. A conta é a mesma e muda só o arredondamento.

## Legibilidade

- Mesmas equivalências com `scipy.signal.stft` do `tests/espectro_teste.h` (Hann periódica, 1/Σw, padded, centro em j·hop + n/2, `np.interp`).
- A coluna do quadro é ⌊p + 1e-9⌋, onde p é a posição da imagem no centro do quadro (relógio do 05-03). Sem loop, só conta 0 ≤ p < C; com loop, conta ⌊p mod C⌋ para p ≥ 0.
- O ε absorve a posição somada por bloco no Medidor (p0 + k·dp), que pode ficar 1 ulp abaixo de uma borda exata. Para p = n·c/fs não muda nada, porque o valor não inteiro mais próximo de um inteiro dista ≥ c/fs. `[recomendação]`
- `rho` usa só as colunas com quadro. Com todas presentes, dá `tinta_ref.rho`.
- Dois quadros reais por FFT complexa: z = x_a + i·x_b. A simetria hermitiana separa os dois espectros.

## Tolerâncias e números `[medido]` (Linux/WSL2, GCC, RelWithDebInfo, 2026-12-25)

| Teste | Critério | Medido |
|---|---|---|
| AC-1: NMR máx. por quadro, M e C (6 s, 281 quadros) | ≤ 0,05 dB | 9e-14 / 1,3e-13 dB |
| AC-1: NMR por banda, quadro 140 | ≤ 0,05 dB | 3,2e-7 dB (M: cancelamento em pt − 2√(pt·pr) + pr) / 2,8e-12 dB (C) |
| AC-1: Total NMR_B / RelDistFrames_B | ≤ 0,01 dB / ≤ 0,001 | 7e-15 dB / 0 |
| AC-2: ρ₁, ρ₂ da imagem inteira (32 s) contra o AC-T4 | ≤ 1e-3 | Δ −3,2e-8 / −2,7e-8 |
| AC-2: ρ₁, ρ₂ na janela [4 s, 12 s) contra `analise_ref` | ≤ 1e-3 | Δ 1e-16 / 6e-17 |
| Calibração (seno de 1019,5 Hz em escala cheia) | 92 ± 0,1 dB SPL | 92,0002 |

## Custo `[medido]`

| Cálculo | Antes (cos/sin por k) | `FftTabelada` | + quadros em pares |
|---|---|---|---|
| ρ₁ de 32 s (N1 = 16384) | 464 ms | 369 ms | 187 ms |
| Margem de 6 s | 23 ms | 13 ms | 13 ms |
| Janela do Medidor (8 s: ρ₁ + ρ₂ + Margem) | — | 116 ms | **67 ms** |

A meta da janela é < 100 ms numa thread `[meta]` (PLAN do 05-05). O pocketfft fica fora até a licença ser lida (fase 07).
