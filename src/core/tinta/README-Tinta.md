# TINTA — Positivo (02-01), Entalhe (04-01), Substituição (04-02), VÉU, PINCEL e Escrita (04-03)

Escrita da imagem em linhas espectrais finas (SPEC §4.1–4.4, §4.6). As seções abaixo seguem a ordem dos planos: Positivo sem portador (02-01), banco BP e Entalhe (04-01), Substituição (04-02), fases de Schroeder, VÉU, PINCEL e `Escrita` (04-03). O ponto de entrada do adaptador é `tinta::Escrita`.

Fontes: SPEC §4 e §5; `reference/tinta_ref.py` (`tinta`, `rosto`); `reference/viabilidade.py`; ADR-006 (banco de osciladores, sem iSTFT), ADR-009 (c = 2 col/s), ADR-014 (fases pseudoaleatórias com semente).

## Arquivos

| Arquivo | Papel | Thread |
|---|---|---|
| `Chave.h` | Linhas f_r, δ e validação da CHAVE | qualquer (UI na fase 05) |
| `ImageTable.{h,cpp}` | Tabela fileira × coluna (R ≤ 128, C ≤ 1024), brilho, fases | construída fora do audio thread |
| `Colunas.h` | Envelope de coluna em cosseno elevado | audio |
| `BancoOsc.{h,cpp}` | Osciladores em quadratura (fasor double) | audio |
| `EscritaPositivo.{h,cpp}` | Modo Positivo: soma a tinta no buffer; VÉU e PINCEL (04-03) | audio |
| `BancoBP.{h,cpp}` | Banco de passa-bandas SVF TPT em double, proteção anti-denormal (04-01) | audio (`configurar` na troca de tabela) |
| `EnvelopeColunas.h` | Pontos de controle do envelope de coluna, compartilhados pelos modos (04-01) | audio |
| `EscritaEntalhe.{h,cpp}` | Modo Entalhe (04-01) | audio |
| `PassaBaixaTPT.h` | LP Butterworth de 2.ª ordem em SVF TPT (Ē, VÉU) (04-02) | audio |
| `EscritaSubstituicao.{h,cpp}` | Modo Substituição com Ē causal e fases de Schroeder (04-02, 04-03) | audio |
| `DetectorBanda.{h,cpp}` | Detector do VÉU: Butterworth passa-banda de ordem 4 + LPs (04-03) | audio (projeto na troca de banda) |
| `Escrita.{h,cpp}` | `tinta.modo`: os 4 modos, núcleo BP compartilhado, crossfade de 50 ms (04-03) | audio |

## Equações

1. k₀ = round(f_lo·N1/fs_ref), arredondamento half-even (`int(round(...))` do Python 3).
2. f_r = (k₀ + m·r)·fs_ref/N1, r = 0..R−1, r = 0 grave; fs_ref = 48 000 (SPEC §4.1).
3. δ = m·fs_ref/N1.
4. Janela viável: κ·fs_ref/N1 ≤ δ ≤ 4·fs_ref/(N2·8), κ = 2,5, N2 = 1024 (SPEC §4.2; viabilidade.py).
5. Nyquist do host: f_{R−1} + δ/2 < fs/2 (o envelope tem banda < δ/2, SPEC §4.3).
6. A[r, c] = img[R−1−r, c]; Log: A > 0 → 10^(−3(1−A)), senão 0; Gama: A^2,2 (tinta_ref.tinta).
7. φ_r = 2π·U_r, U_r ~ uniforme [0, 1) do `comum::Prng` (SplitMix64) com semente (ADR-014).
8. pos[n] = n·c/fs − 0,5; i0 = clip(⌊pos⌋, 0, C−1); i1 = clip(i0 + 1, 0, C−1) (SPEC §4.3; tinta_ref).
9. w = ½ − ½·cos(π·(pos − ⌊pos⌋)); env_r = (1 − w)·A[r, i0] + w·A[r, i1].
10. Taxa de controle: env_r exato em n = 32·j (grade absoluta), rampa linear entre pontos (SPEC §4.6).
11. c ∈ [0,25; δ/2] (SPEC §4.3); no process, c ← min(c, δ/2 da tabela).
12. ω_r = 2π·f_r/fs; z_r[n] = e^{j(ω_r·n + φ_r)}; z ← z·e^{jω_r}; saída Im(z) = sin(ω_r·n + φ_r).
13. Reancoragem (troca de tabela, tempo sem buffer): z = e^{j((ω_r·n mod 2π) + φ_r)}.
14. Renormalização por bloco: z ← z·(1,5 − 0,5·|z|²).
15. y[n] = x[n] + G·(1/√R)·Σ_r env_r[n]·sin(ω_r·n + φ_r) (SPEC §4.4 com G constante; escala de tinta_ref).

## Banco BP e Entalhe (plano 04-01)

Arquivos: `BancoBP.{h,cpp}` (audio; `configurar` na troca de tabela), `EnvelopeColunas.h` (pontos de controle extraídos do Positivo, mesma conta), `EscritaEntalhe.{h,cpp}` (audio). Oráculo: `reference/bancobp_ref.py`.

16. SVF TPT (base 10 §5; Zavalishin cap. 4, Simper): g = tan(π·f_r/fs), k = B/f_r; a1 = 1/(1 + g(g + k)), a2 = g·a1, a3 = g·a2; v3 = x − ic2; v1 = a1·ic1 + a2·v3; v2 = ic2 + a2·ic1 + a3·v3; ic1 ← 2v1 − ic1; ic2 ← 2v2 − ic2; BP = k·v1 (ganho 1 em f_r). Estado e coeficientes em double.
17. Mesma H(z) do oráculo: bilinear com pré-distorção em f_r de k·s/(s² + k·s + 1); b = [kg, 0, −kg]/a0, a = [1, 2(g² − 1)/a0, (1 − kg + g²)/a0], a0 = 1 + kg + g².
18. Entalhe (SPEC §4.4): y = x − Σ_r E_r·BP_r(x), E_r do EnvelopeColunas (grade de 32 amostras); B ← min(B, δ/2); um banco por canal (≤ 2).
19. Anti-denormal (AC-RT4): no fim de cada bloco, estados com |valor| < 1e-30 viram 0 (`limparEstadosPequenos`). O offset DC de −200 dB (base 13 §5) não protege: o BP tem zeros em DC e em Nyquist.

| Eq. | Arquivo:linha |
|---|---|
| 16 | `BancoBP.cpp:24`–`29` (coeficientes); `BancoBP.h:60`–`65` (amostra) |
| 18 | `EscritaEntalhe.cpp:88` (envelope), `97` (pesos), `104` (subtração) |
| 19 | `BancoBP.h:37`; `EscritaEntalhe.cpp:110` |

`[medido]` (2026-11-06, WSL2, gcc 13.3):

| Medida | Valor | Limite |
|---|---|---|
| BancoBP × oráculo (64 linhas × 3 fs × B ∈ {1; 4; δ/2}) | pior −218,9 dB | ≤ −100 dB |
| Ganho em f_r | \|g − 1\| ≤ 3,6e-8 | ≤ 1e-6 |
| Largura de −3 dB × previsão da bilinear | ≤ 0,012 % | ≤ 0,5 % |
| Largura de −3 dB × B nominal | até 4,7 % (44,1 kHz, linha de cima) | registrado (B é a banda do protótipo analógico, como Q = f_r/B em gravura_ref) |
| Diferença para `iirpeak` (gravura_ref) | ≈ −30 dB | registrado (projeto de banda diferente) |
| Entalhe × golden de 16 s | −152,0 dB | ≤ −100 dB |
| Entalhe: blocos {1, 7, 64, 4096, variável} × 512 | max \|Δ\| = 0 | ≤ 1e-6 |
| ρ₁ / ρ₂ do Entalhe (16 s, sinal invertido) | 0,5419 / −0,0033 (Δ ≤ 4e-8 do oráculo) | ≤ 1e-3 |
| Denormais: 60 s de silêncio, R = 128, FTZ off, sem proteção | 256/256 estados subnormais; pior janela 238–251 µs | — |
| Idem com proteção | 0 estados subnormais; pior janela ≤ 139 µs (teto do ruído do WSL, bimodal 65/138 µs) | 0 subnormais |
| Custo do Entalhe, 2 canais | R = 64: 202 ns/amostra (0,97 % de um núcleo a 48 kHz); R = 128: 326 ns (1,56 %) | informativo |

## Substituição (plano 04-02)

Arquivos: `PassaBaixaTPT.h` (LP do envelope Ē), `EscritaSubstituicao.{h,cpp}` (audio). Oráculo: `reference/bancobp_ref.substituicao` (causal); métricas em `reference/substituicao_ref.py` → `reference/out/metricas_substituicao.json`.

20. Substituição (SPEC §4.4; ADR-009): y = x − Σ_r BP_r(x) + √2·Ē·Σ_r E_r·sin(2π·f_r·n/fs + φ_r). Banco BP por canal (eq. 16), tinta do BancoOsc (fasor double, mesma de todos os canais).
21. Ē = √(max(LP{(1/R)·Σ_r BP_r²}, 0) + 1e-20); LP = SVF TPT passa-baixa com k = √2 (Butterworth), g = tan(π·fc/fs), fc = δ/4. Mesma H(z) de `scipy.signal.butter(2, δ/4)`. O 1e-20 é o da referência.
22. **Causal.** gravura_ref/varredura_ref filtram Ē com `sosfiltfilt` (fase zero, irrealizável no audio thread); o C++ e o oráculo usam o mesmo filtro só no sentido direto. Custo em legibilidade `[medido]`: ρ₁ 0,8096 → 0,8072, ρ₂ 0,4515 → 0,4418.
23. Troca de linhas, fases, B ou δ: banco BP, LP e fasores reconfigurados e zerados (RT-15). Anti-denormal da LP: o mesmo limiar da eq. 19.

| Eq. | Arquivo:linha |
|---|---|
| 20 | `EscritaSubstituicao.cpp:104` (tinta), `121` (BP por linha), `130` (saída) |
| 21 | `PassaBaixaTPT.h:32`–`34` (coeficientes), `48`–`57` (amostra); `EscritaSubstituicao.cpp:128`–`129` |
| 23 | `EscritaSubstituicao.cpp:135`–`136` |

`[medido]` (2026-11-06, WSL2, gcc 13.3):

| Medida | Valor | Limite |
|---|---|---|
| PassaBaixaTPT × butter(2) (3 fs × fc ∈ {δ/4; 100; 5000} Hz) | pior −173,3 dB | ≤ −100 dB |
| Substituição × golden de 16 s | −152,1 dB | ≤ −100 dB |
| Blocos {1, 7, 64, 4096, variável} × 512 | max \|Δ\| = 4,7e-10 | ≤ 1e-6 |
| AC-T4, 32 s, rosto64, B = 4, c = 2: ρ₁ / ρ₂ | 0,8072 / 0,4418 (Δ ≤ 4e-8 do oráculo causal) | ≥ 0,78 / ≤ 0,50 |
| ΔE na banda [f_0 − 20, f_{R−1} + 20] (soma de bins, FFT 2^21) | −1,92 dB (Δ 9e-8 do oráculo); butter4 filtfilt da referência: −2,11 dB | \|ΔE\| ≤ 3 dB |
| AC-T6 (oráculo): ρ₁ após MP3 / AAC 128k | 0,7957 / 0,7943 (queda 0,011 / 0,013) | meta ≤ 0,05 (informativo no M2) |
| Fases de Schroeder sob portador (oráculo) | ρ₁ 0,8096, ρ₂ 0,3691 (−0,073 contra as pseudoaleatórias) | informativo (ADR-014) |
| Denormais: impulso + 60 s, 2 canais, FTZ off (48 e 96 kHz) | 0 estados subnormais no BP e na LP; LP sem proteção: 2/2 subnormais | 0 |
| Custo, 2 canais | R = 64: 198 ns/amostra (0,95 % de um núcleo a 48 kHz); R = 128: 395 ns (1,90 %) | informativo |

Limite: realimentar a saída na entrada (laço externo sem atenuação) diverge. A tinta reposta só sai pelo BP depois do transitório (~1/(π·B) ≈ 80 ms com B = 4 Hz), e o ganho do laço na banda passa de 1. Não é contrato de `process`; registrado para a fase 05. **Medido no 05-02 (ADR-025):** a causa principal é estrutural, |1 − Σ_r H_r(f)| até +2,71 dB perto da borda da banda; diverge para ganho de laço ≥ −1,5 dB e é estável a ≤ −2,5 dB; um teto de Ē não atua nos casos divergentes. O adaptador tem guarda de segurança; a correção do banco fica para o M5.

## Fases de Schroeder, VÉU, PINCEL e Escrita (plano 04-03)

Arquivos: `DetectorBanda.{h,cpp}` (detector do VÉU), `Escrita.{h,cpp}` (tinta.modo e troca), VÉU/PINCEL em `EscritaPositivo`, `rmsTinta` em `ImageTable`, `fasesSchroeder` em `ImageTable`. Oráculos: `reference/veu_ref.py`, `reference/bancobp_ref.fases_schroeder`; ADR-017 e ADR-018.

24. Fases por modo (ADR-017): a Substituição usa φ_r = −π·r(r−1)/R mod 2π, calculadas de R; o Positivo usa as fases de semente da ImageTable (ADR-014).
25. VÉU (ADR-018): G = env·10^(SMR/20)/RMS_tinta; env = (1 − p)·E_lento + p·E_rápido (PINCEL p); E = √max(LP{BP_banda(x̄)²}, 0), x̄ = média dos canais; LP rápida em δ/4 e lenta em 0,1 Hz `[recomendação]`.
26. Detector: Butterworth passa-banda de ordem 4 sobre [f_0, f_{R−1}] com o projeto de `scipy.signal.butter` (buttap → lp2bp nas frequências pré-distorcidas 4·tan(π·f/fs) → bilinear_zpk com fs = 2), 4 biquads DF2T em double (zeros em ±1, ganho na entrada).
27. RMS_tinta global analítico: média de env_r² com o envelope em cosseno elevado = [½a_0² + ½a_{C−1}² + Σ_c ((3/8)(a_c² + a_{c+1}²) + (1/4)·a_c·a_{c+1})]/C, somado em r e dividido por 2R; independente de c.
28. Escrita: T = round(0,05·fs); g_novo = 0,5 − 0,5·cos(π·k/T), g_velho = 1 − g_novo (ganho igual: as saídas compartilham o portador). Entalhe e Substituição saem do mesmo banco BP; o banco roda enquanto um modo BP estiver ativo ou saindo, e parte frio ao voltar do ócio. O detector do VÉU fica aquecido mesmo fora do Positivo.

| Eq. | Arquivo:linha |
|---|---|
| 24 | `ImageTable.cpp` (`fasesSchroeder`); `EscritaSubstituicao.cpp:66`; `Escrita.cpp` (`aplicarTabelaBP`) |
| 25 | `EscritaPositivo.cpp:127`, `139` |
| 26 | `DetectorBanda.cpp:21`–`46` (projeto); `DetectorBanda.h:39`–`45` (amostra) |
| 27 | `ImageTable.cpp:55`–`59` |
| 28 | `Escrita.cpp:326` (crossfade), `187`/`193` (Entalhe/Substituição do mesmo banco), `132` (partida fria), `260` (VÉU aquecido) |

`[medido]` (2026-11-06, WSL2, gcc 13.3):

| Medida | Valor | Limite |
|---|---|---|
| AC-T4 com Schroeder (32 s): ρ₁ / ρ₂ / ΔE | 0,8096 / 0,3691 / −1,92 dB (Δ ≤ 3e-8 do oráculo) | ≥ 0,78 / ≤ 0,50 / ≤ 3 dB |
| AC-T6 com Schroeder (oráculo): queda de ρ₁ em MP3 / AAC 128k | 0,013 / 0,011 | meta ≤ 0,05 |
| Substituição × golden (Schroeder) | −152,4 dB; blocos max \|Δ\| 1,2e-10 | ≤ −100 dB |
| DetectorBanda × butter(4) do scipy (3 fs) | pior −279,8 dB | ≤ −100 dB |
| RMS_tinta: analítico × numérico (rosto64) | 0,342683 × 0,342698 (−4,3e-5) | ≤ 1 % |
| VÉU × golden (SMR −12, p = 0,5, c = 4) | −145,0 dB; blocos max \|Δ\| 3,7e-9 | ≤ −100 dB |
| VÉU c = 4, p = 1, SMR −24/−12/0: ρ₁ / ρ₂ | 0,015/0,089, 0,295/0,336, 0,880/0,648 (Δ ≤ 1,1e-7 do oráculo; ≤ 0,043 da SPEC §4.5) | ≤ 0,05 da SPEC |
| Escrita × modos isolados (4 modos, blocos {1, 64, 512, variável}) | max \|Δ\| = 0 | ≤ 1e-6 |
| Troca (12 transições): duração | 2400 amostras (50 ms a 48 kHz) | ± 1 |
| Troca: \|Δy\| máx. troca/regime | 0,64–0,65 | ≤ 2 |
| Troca: excesso de RMS (10 ms) | ganho igual ≤ +0,0001 dB; potência igual +2,89 a +2,97 dB | ≤ +1 dB |
| Entalhe ↔ Substituição | sem reinício do banco; saída = crossfade exato dos modos fixos (−210 dB depois da troca) | — |
| Desligada/Positivo → modo BP (banco frio), saída × modo fixo | Entalhe −9,6 / −32,7 / −51,6 dB; Substituição −8,2 / −25,7 / −45,6 dB em 50–100 / 100–200 / 200–400 ms | registrado |
| Subnormais, 60 s, FTZ off (Positivo e Substituição, 2 canais) | 0 | 0 |
| Custo, 2 canais, R = 64 / 128 | Substituição 202 / 394 ns; Positivo com VÉU 51 / 96 ns; troca E ↔ S contínua 236 / 492 ns por amostra (1,1 % / 2,4 % de um núcleo) | informativo |


## Equação → linha

| Eq. | Arquivo:linha |
|---|---|
| 1 | `Chave.h:46` |
| 2 | `Chave.h:48` |
| 3 | `Chave.h:43` |
| 4 | `Chave.h:56`–`63` |
| 5 | `Chave.h:82` (condição na linha anterior) |
| 6 | `ImageTable.cpp:35`, `38`, `40` |
| 7 | `ImageTable.cpp:51` |
| 8 | `Colunas.h:36` (clip nas linhas seguintes) |
| 9 | `Colunas.h:43`, `45` |
| 10 | `EscritaPositivo.cpp:93` (grade), `63` (rampa); `BancoOsc.cpp:49` (env0 + k·denv) |
| 11 | `Colunas.h:28`; `EscritaPositivo.cpp:87` |
| 12 | `BancoOsc.cpp:15` (ω), `49`–`50` (saída e rotação) |
| 13 | `BancoOsc.cpp:30` |
| 14 | `BancoOsc.cpp:63` |
| 15 | `EscritaPositivo.cpp:103`, `111` |

## Tolerâncias e números `[medido]` (2026-11-05, WSL2 x86_64, gcc 13.3, RelWithDebInfo)

| Medida | Valor | Limite |
|---|---|---|
| \|f_r − (k₀+m·r)·48000/N1\| (todas as CHAVEs válidas, R = 128) | 0 Hz | < 1e-9 Hz (AC-T1) |
| Erro RMS contra o golden de 16 s (blocos de 512) | **−130,1 dB** | ≤ −80 dB (AC-T3) |
| max \|Δ\| entre blocos {1, 7, 64, 4096, variável} e 512 | 3,0e-8 | ≤ 1e-6 |
| Envelope linear × exato, c = 0,25 / 2 / 4 / 5,86 | 1,7e-8 / 1,10e-6 / 4,39e-6 / 9,41e-6 | cota (32c/fs)²·π²/16 |
| \|\|z\| − 1\| depois de 10 min a 48 kHz | 2,2e-16 | < 1e-6 |
| Fasor em **float** (renormalizado a cada 512), 16 s | −46,9 dB | reprovado: o fasor fica em double |
| Reancorar a cada bloco no lugar de renormalizar | −130,1 dB, +6 % de custo com bloco 512 | não adotado (custa R senos por bloco; pior com bloco pequeno) |

O erro do envelope linear é o da cota analítica h²/8·max|w''|, com h = 32·c/fs e max|w''| = π²/2. Ele cresce com c²; o efeito na saída fica abaixo de −100 dB mesmo com c = δ/2.

## Custo `[medido]`

| R | ns/amostra (2 canais) | ns/linha/amostra | % de um núcleo a 48 kHz |
|---|---|---|---|
| 64 | 45,7 | 0,71 | 0,22 % |
| 128 | 90,0 | 0,70 | 0,43 % |

SPEC §4.6 estima 4 mult + 2 add por linha por amostra no fasor; aqui há também 1 FMA do envelope e 1 FMA da soma (~10 flop/linha/amostra). O laço interno corre em r com estrutura de arrays. É teste informativo (`tests/test_tinta_rt.cpp`); o benchmark p99,9 é da fase 06.

## Limites conhecidos

- Entalhe: troca de linhas (CHAVE) zera o estado do banco (descontinuidade, como RT-08; fade na fase 05). A largura real de −3 dB difere de B pela bilinear (até 4,7 % a 44,1 kHz).

- **Fases ≠ numpy:** a mesma semente não dá as fases de `tinta_ref` (o C++ usa SplitMix64, não PCG64). Os testes de fidelidade injetam as fases do golden (`tests/golden/tinta_linhas_rosto64.json`).
- **Troca de CHAVE no meio do áudio:** se R, f_r ou φ_r mudam, os fasores são reconfigurados no início do bloco (R pares sin/cos, sem alocação), com descontinuidade de fase. A troca de modo já tem crossfade de 50 ms (`Escrita`, 04-03); o fade na troca de CHAVE (RT-08, RT-15) é da fase 05.
- **Mudança de c no meio do áudio:** pos = n·c/fs muda de escala; a coluna salta. A âncora `tinta.inicio` e a rampa de c são da fase 05.
- A imagem é reamostrada para R × C pela FUNDIÇÃO (04-05); a decodificação de PNG é do adaptador (fase 05). Sem `tinta.loop` (depois da última coluna o envelope fica nela, como o clip do oráculo).
- Contrato de thread: `setColunasPorS`/`setGanho` no audio thread, no início do bloco; `ligarImagem` só em prepare (como RT-06 do 01-02).
- API só in-place (soma no buffer): "in-place = out-of-place" (AC-RT2) não se aplica.

## Tempo da tinta (plano 05-03, ADR-026)

Arquivos:
- `Colunas.h`: `envelopePosicao`, `RelogioImagem`; `envelopeExato` virou um invólucro bit-exato.
- `EnvelopeColunas.h`: `pontos` pelo relógio.
- `Escrita.{h,cpp}`: `atualizarTempo`, `aplicarRampa`, API `setRelogioExterno`/`setPosicaoImagem`/`setLoop`/`avisarChaveNova`.
- `EscritaPositivo`: relógio e loop da Escrita; leitor externo.

Oráculo: `reference/relogio_ref.py` (golden `tinta_relogio_*`).

| # | Equação | Linha |
|---|---|---|
| 25 | p(g) = p_A + (g − n_A)·c/fs; mudar c: p_A ← p(n), n_A ← n | `RelogioImagem::posicao`, `mudarC` (Colunas.h) |
| 26 | Dentro: 0 ≤ p < C (loop: p ≥ 0, p mod C; i0 = ⌊p − ½⌋ mod C, i1 = i0 + 1 mod C) | `envelopePosicao` (Colunas.h) |
| 27 | y = x + w·(molhado − x); w → alvo com passo 1/T (T = 50 ms fora; 25 ms trocas) | `Escrita::aplicarRampa` |
| 28 | Salto: \|p_bloco − p(n)\| > ½ coluna; troca aplicada no início do bloco com w = 0 | `Escrita::atualizarTempo` |

**Leitor único:** a Escrita chama `atualizar()` do triplo buffer e avisa o Positivo (`tabelaNova`). Com CHAVE nova avisada (`avisarChaveNova`), o `atualizar()` só acontece com w = 0. A tabela velha segue legível até lá, porque o slot do leitor não é tocado pelo escritor.

`[medido]` (05-03, `test_tinta_relogio`):
- golden −142,5 dB (fora/dentro), −140,6 dB (loop), −144,3 dB (c 2 → 4);
- blocos idênticos;
- troca de CHAVE e de B com a variação da tinta na janela do evento abaixo da do caso sem troca;
- golden antigos inalterados.
