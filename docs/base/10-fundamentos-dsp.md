# 10 — Fundamentos de DSP para áudio (área A)

**Escopo.** Amostragem e aliasing; filtros IIR/FIR, biquads, 1-pole e SVF em forma ZDF/TPT, ladder; interpolação e delays fracionários; STFT e janelas; CQT; wavelets (apontador). Para cada algoritmo: equações, onde está na fonte, armadilhas em tempo real, custo e código de referência. Oversampling, BLEP e ADAA ficam na área D (`13`); modelagem analógica na E (`14`).

**Data de verificação.** 2026-11-04. Equações transcritas em notação própria a partir das fontes; onde a fonte é paga e não foi relida nesta rodada, está marcado.

**Convenções.** `[fato]` com fonte; `[recomendação]` opinião minha com justificativa; `[pendente]` não verificado nesta rodada.

**Lista de fontes.**
- A1. Julius O. Smith III, *Introduction to Digital Filters with Audio Applications*, CCRMA/W3K, ed. set. 2007, versão online atualizada (copyright 2026-01-14 na página): https://ccrma.stanford.edu/~jos/filters/ (índice e prefácio lidos em 2026-11-04). Acesso: **aberta** (HTML completo; impresso pago, ISBN 978-0-9745607-1-7). Citações por título de capítulo/seção, que é o identificador estável da versão online.
- A2. Julius O. Smith III, *Mathematics of the DFT with Audio Applications*, CCRMA: https://ccrma.stanford.edu/~jos/mdft/ (não relido nesta rodada; estrutura conhecida). Acesso: aberta. **[pendente]** confirmar títulos de seção citados.
- A3. Julius O. Smith III, *Spectral Audio Signal Processing*, CCRMA: https://ccrma.stanford.edu/~jos/sasp/ (não relido nesta rodada). Acesso: aberta. **[pendente]** idem.
- A4. Julius O. Smith III, *Physical Audio Signal Processing*, CCRMA: https://ccrma.stanford.edu/~jos/pasp/ (não relido nesta rodada). Acesso: aberta. Usado para interpolação em linhas de atraso. **[pendente]** idem.
- A5. Vadim Zavalishin, *The Art of VA Filter Design*, rev. 2.1.0 (2018-10-28), PDF: https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf (sumário completo e capítulos 1–3.5 lidos em 2026-11-04). Revisão corrente: **2.1.2 (2020-02-14)**, correção de erratas, mesma estrutura; espelho https://www.discodsp.net/VAFilterDesign_2.1.2.pdf (anunciado pelo autor no fórum KVR). Acesso: **aberta** (cópia livre permitida se íntegra). Páginas citadas são da 2.1.0.
- A6. Andrew Simper (Cytomic), "Solving the continuous SVF equations using trapezoidal integration and equivalent currents" (2013) e versão simplificada "SVF Linear Trapezoidal" (2014): https://cytomic.com/files/dsp/SvfLinearTrapezoidalSimplified.pdf e índice em https://cytomic.com/technical-papers (URLs vistos em 2026-11-04 em citações de terceiros; PDF não relido). Acesso: aberta. **[pendente]** reler para confirmar numeração de equações.
- A7. Robert Bristow-Johnson, "Cookbook formulae for audio EQ biquad filter coefficients": https://www.musicdsp.org/en/latest/Filters/197-rbj-audio-eq-cookbook.html (texto clássico; não relido nesta rodada). Acesso: aberta.
- A8. T. I. Laakso, V. Välimäki, M. Karjalainen, U. K. Laine, "Splitting the unit delay: tools for fractional delay filter design", *IEEE Signal Processing Magazine* 13(1):30–60, 1996. DOI 10.1109/79.482137. Acesso: **paga/institucional** (IEEE Xplore via CAPES). Não relida nesta rodada; citada pelo conteúdo conhecido (seções sobre interpolação de Lagrange e allpass de Thiran). **[pendente]** páginas exatas.
- A9. F. J. Harris, "On the use of windows for harmonic analysis with the discrete Fourier transform", *Proc. IEEE* 66(1):51–83, 1978. DOI 10.1109/PROC.1978.10837. Acesso: **paga/institucional**. Não relida; tabelas de janelas conhecidas. **[pendente]**.
- A10. J. C. Brown, "Calculation of a constant Q spectral transform", *JASA* 89(1):425–434, 1991. DOI 10.1121/1.400476. Acesso: **paga/institucional**. **[pendente]**.
- A11. C. Schörkhuber, A. Klapuri, "Constant-Q transform toolbox for music processing", *Proc. SMC 2010*. Acesso: **aberta** (anais SMC). URL **[pendente]**.
- A12. A. V. Oppenheim, R. W. Schafer, *Discrete-Time Signal Processing*, 3.ª ed., Pearson, 2010. Acesso: **paga**. Referência geral; sem citação de página nesta rodada.

---

## 1. Amostragem e aliasing

`[fato]` Teorema da amostragem: um sinal limitado em banda a |f| < fs/2 é recuperável exatamente das amostras x[n] = x(nT); frequências acima de fs/2 rebatem (alias) para dentro da banda (A2, capítulo "Sampling Theory"; A1, apêndice "Sampling Theory" — **[pendente]** confirmar nomes exatos das seções).

Consequência prática que atravessa toda a base: qualquer não linearidade (saturação, FM, sync, ring mod) gera harmônicos acima de fs/2 e portanto aliasing — tratado em `13` (oversampling, BLEP, ADAA).

`[recomendação]` Tratar fs como parâmetro de `prepare()`, nunca constante; todos os coeficientes abaixo dependem de fs e devem ser recalculados em `prepareToPlay` e quando o host muda a taxa.

## 2. Transformada z, polos e zeros, estabilidade

`[fato]` Para um sistema LTI discreto, H(z) racional; estabilidade BIBO ⇔ todos os polos dentro do círculo unitário; resposta em frequência H(e^{jω}) (A1, capítulos "Transfer Function Analysis" e "Pole-Zero Analysis"). `[fato]` O mesmo raciocínio no domínio analógico — polos no semiplano esquerdo — está em A5, §2.9 "Poles and zeros", pp. 19–24, incluindo rolloff de 6(Np−Nz) dB/oct e definição de fase mínima/máxima (pp. 21–24).

Armadilha: `[fato]` função de transferência, resposta em amplitude/fase e polos só existem no caso LTI; com parâmetros modulados, valem só aproximadamente se a modulação for "lenta" (A5, §2.3, pp. 11–12; §2.5, p. 13). `[fato]` A exceção importante: modulação de **cutoff** com o ganho ωc **antes** do integrador equivale a reparametrizar o tempo e **não destrói a estabilidade** (A5, §2.16 "Cutoff as time scaling", pp. 40–43). Isto é o argumento central para preferir estruturas TPT/ZDF a direct forms em filtros modulados.

## 3. Biquad (direct forms, RBJ cookbook)

`[fato]` H(z) = (b0 + b1 z⁻¹ + b2 z⁻²)/(1 + a1 z⁻¹ + a2 z⁻²); as quatro direct forms (I, II, transposta I, transposta II) e decomposições série/paralelo estão em A1, capítulo "Implementation Structures". `[fato]` Fórmulas de coeficientes para LP/HP/BP/notch/peak/shelf a partir de (f0, Q ou S, dBgain), via transformação bilinear com pré-warp ω0 = 2π f0/fs, α = sin ω0/(2Q): A7 (texto integral online).

Equações (A7, transcritas): para lowpass, b0 = (1−cos ω0)/2, b1 = 1−cos ω0, b2 = b0, a0 = 1+α, a1 = −2cos ω0, a2 = 1−α; normalizar por a0.

Armadilhas:
- `[recomendação]` Use **transposta direct form II (TDF-II)** em ponto flutuante: um estado por atraso, melhor comportamento numérico que DF-II em alto Q/baixa frequência. Justificativa: A1, "Implementation Structures" (discussão de sensibilidade; **[pendente]** citar a seção específica).
- `[fato]` A5 argumenta que direct forms se comportam mal sob modulação porque a topologia não corresponde ao circuito (A5, §3.11 "Direct forms", pp. 78–82). `[recomendação]` Para EQ estático, biquad TDF-II é suficiente e mais barato; para filtros modulados (Grano, BAQUE), SVF TPT (§5 abaixo).
- Custo: 5 multiplicações + 4 somas por amostra por canal; recálculo de coeficientes envolve `sin`/`cos` — fazer por bloco ou por sub-bloco com smoothing, não por amostra.

Código de referência: `juce::dsp::IIR` (AGPL/comercial, ver `21`); `chowdsp_utils` (BSD-3, **[pendente]** confirmar); Faust `fi.tf2` em `filters.lib` (LGPL+exceção, `21`).

## 4. Filtro de 1 polo em forma ZDF/TPT

`[fato]` Modelo analógico: ẏ = ωc (x − y), H(s) = ωc/(s+ωc); o ganho de cutoff fica **antes** do integrador (A5, §2.1–2.3, pp. 7–11; §2.7, pp. 15–17). `[fato]` Discretização: integrador naïve (Euler) funciona só para ωc ≪ fs e fica instável (A5, §3.3, pp. 47–48); o integrador trapezoidal (BLT) com pré-warp é o padrão (A5, §3.6–3.8, pp. 53–73). `[fato]` O laço de realimentação sem atraso ("zero-delay feedback") resolve-se algebricamente em vez de inserir z⁻¹ (A5, §3.9, p. 73; implementações em §3.10, pp. 76–78).

Equações (transcritas da estrutura de A5, cap. 3, com g = tan(ωc T/2) — pré-warp, §3.8):
- Entrada do integrador: v = (x − s)·g/(1+g), onde s é o estado;
- Saída lowpass: y = v + s;
- Atualização: s ← y + v;
- Highpass: x − y; multimodo e shelving por combinação linear (A5, §2.11–2.12, pp. 25–28).

Custo: ~1 divisão por recálculo de coeficiente (G = g/(1+g)) e 2 mult + 3 somas por amostra. Armadilha: `[fato]` ωc deve ser estritamente positivo (uniformemente limitado por baixo) para a garantia de estabilidade sob modulação (A5, §2.16, p. 41).

## 5. SVF 2-polos em forma TPT (Grano, BAQUE)

`[fato]` Modelo analógico do SVF: dois integradores em série com realimentação de 2R (damping) e do passa-baixas; saídas LP, BP, HP simultâneas; resonance ↔ R (A5, §4.1–4.2, pp. 95–103). `[fato]` Modelo digital via TPT: A5, §4.4 "Digital model", pp. 109–111; tipos adicionais (notch, peak, allpass, shelving) §4.7, pp. 117–122.

`[fato]` Simper deriva o mesmo filtro por integração trapezoidal com "correntes equivalentes" e fornece pseudocódigo com coeficientes pré-calculados (A6). Forma usual (transcrita; conferir numeração em A6 **[pendente]**):
- g = tan(π fc/fs); k = 1/Q (ou 2R);
- a1 = 1/(1 + g(g+k)); a2 = g·a1; a3 = g·a2;
- por amostra: v3 = x − ic2eq; v1 = a1·ic1eq + a2·v3; v2 = ic2eq + a2·ic1eq + a3·v3; ic1eq ← 2v1 − ic1eq; ic2eq ← 2v2 − ic2eq;
- LP = v2, BP = v1, HP = x − k·v1 − v2.

Custo: ~6 mult + 7 somas por amostra; coeficientes: 1 `tan` + 1 divisão por recálculo.

Armadilhas:
- `[fato]` Não linearidades no laço (tanh no damping ou nos integradores) tornam a equação ZDF não linear; soluções por iteração (Newton), aproximação ou tabulação em A5, cap. 6, §6.4–6.8, pp. 183–199; A5 §6.13 trata o antialiasing de waveshaping, pp. 220–236 (ligação com `13`).
- `[recomendação]` Para auto-oscilação (k→0), limitar k ≥ ε pequeno e saturar o BP; justificativa: com k = 0 o filtro é marginalmente estável e acumula erro numérico.
- `[fato]` Chamberlin SVF (Euler misto) é barato mas instável em cutoff alto — apontado em discussões sobre A5 e no texto de Dattorro (**[pendente]** citar Dattorro, "Effect Design Part 1", JAES 1997, seção sobre SVF).

Código de referência: `juce::dsp::StateVariableTPTFilter`; Faust `fi.svf` (`filters.lib`); Cytomic (pseudocódigo em A6).

## 6. Ladder (Moog) e diode ladder

`[fato]` Quatro 1-poles em série com realimentação global k; resonance até auto-oscilação em k = 4; modelo digital TPT com resolução do laço global (A5, cap. 5, §5.1–5.3, pp. 133–138); variantes multimodo (§5.5, pp. 141–145), HP/BP (§5.6–5.7), Sallen–Key (§5.8, pp. 149–158), diode ladder (§5.10, pp. 164–172).

`[recomendação]` Para BAQUE, ladder com saturação no laço (A5 §6.3, pp. 179–183) e oversampling 2× — custo 4 1-poles + solução do laço por amostra. Para Grano, SVF basta.

## 7. Interpolação e delays fracionários

`[fato]` Linear, Lagrange de ordem N e allpass de Thiran são as famílias canônicas; Lagrange é FIR de fase aproximadamente linear com atenuação em altas frequências; Thiran é IIR allpass com atraso de fase plano em baixas frequências mas transiente ao mudar o atraso (A8 — conteúdo conhecido, páginas **[pendente]**; A4, seção "Delay-Line Interpolation" **[pendente]** título exato).

Equações:
- Linear: y[n] = (1−η) x[n−D] + η x[n−D−1], η = fração.
- Lagrange ordem N: h[k] = ∏_{i≠k} (η − i)/(k − i), k = 0..N; para N=3 (cúbica) 4 taps.
- Thiran ordem 1: a = (1−η)/(1+η); y[n] = a·x[n] + x[n−1] − a·y[n−1] (notação para o atraso fracionário puro; combinar com atraso inteiro).

Armadilhas (tempo real):
- `[recomendação]` Modulação de delay (chorus, flanger, Grano): preferir Lagrange cúbica ou Hermite de 4 pontos; Thiran produz artefatos ao variar η porque o estado IIR não acompanha. Justificativa: A8 discute a transição de coeficientes.
- `[recomendação]` Buffer circular com tamanho potência de 2 e máscara; leitura com índice fracionário garante 4 amostras válidas (margem) — nunca `std::vector::at`.
- Custo: linear 2 MAC; cúbica 4 MAC + cálculo de 4 coeficientes (3 mult) por amostra; Thiran 1.ª ordem 3 MAC.

## 8. STFT e janelas

`[fato]` STFT: X[m,k] = Σ_n x[n] w[n − mH] e^{−j2πkn/N}; reconstrução perfeita por overlap-add exige Σ_m w[n−mH] = const (COLA) — p.ex. Hann com H = N/2 ou N/4 (A3, capítulos "The Short-Time Fourier Transform" e "Overlap-Add (OLA) STFT Processing" — **[pendente]** confirmar títulos). `[fato]` Janelas: compromisso entre largura do lóbulo principal e nível dos lóbulos laterais; Hann (−31 dB primeiro lóbulo, lóbulo principal 4 bins), Hamming (−43 dB), Blackman (−58 dB), Kaiser (paramétrica por β) (A9, tabelas de figuras de mérito; A3, capítulo "Spectrum Analysis Windows" **[pendente]**).

Armadilhas:
- `[recomendação]` Pré-calcular janelas e twiddles em `prepare()`; FFT in-place com buffer pré-alocado; nunca alocar no callback (`20`, A1).
- `[recomendação]` Para processamento espectral com modificação de fase (vocoder, `11`), usar janela de análise e de síntese (raiz de Hann em ambas) para manter COLA após modificação.
- Latência: N − H amostras + bloco; reportar ao host (`16`, §5).
- Custo: FFT real de N pontos ≈ (N/2)·log2 N butterflies; com H = N/4, 4 FFTs por N amostras.

## 9. Constant-Q transform

`[fato]` A CQT usa bancos de filtros com Q constante (resolução logarítmica em frequência), com janela de comprimento N_k = Q·fs/f_k por bin; cálculo eficiente via kernel esparso no domínio da frequência (A10 — conteúdo conhecido; A11 generaliza com reamostragem por oitavas e kernel espectral, com toolbox MATLAB). Páginas e equações numeradas **[pendente]** até releitura.

`[recomendação]` Para MIR de groove e análise de pitch em BAQUE/Cantilena, a CQT serve à análise offline; em tempo real, preferir STFT com mapeamento de bins ou um banco de filtros IIR de meia-oitava. Justificativa: latência da CQT nas oitavas graves é de centenas de ms (N_k grande).

## 10. Wavelets (apontador)

Não coberto nesta rodada. **[pendente]**: Mallat, *A Wavelet Tour of Signal Processing* (paga); uso em áudio limitado a denoising e transientes.

## 11. Tabela de custo e aplicabilidade

| Algoritmo | Mult/amostra (aprox.) | Modulável com segurança? | Projeto |
|---|---|---|---|
| Biquad TDF-II | 5 | Não (recalcular coef. por bloco) | EQ estático, AutoRemix |
| 1-pole TPT | 2 | Sim (A5 §2.16) | smoothing, envelopes |
| SVF TPT | 6 | Sim | Grano, BAQUE |
| Ladder TPT 4-pole | ~12 + laço | Sim (linear); não linear exige iteração | BAQUE |
| Lagrange cúbica | 4 + coef | Sim | Grano, delays |
| STFT N=2048, H=512 | ~4·(N/2)log2N por N amostras | n/a | AutoRemix, pitch |

## 12. Lacunas desta versão (vão para `99`)
- Reler A2–A4 e fixar títulos de seção citados.
- Reler A6 e numerar equações do SVF.
- Obter A8, A9, A10 via CAPES e registrar páginas.
- Dattorro 1997 (JAES, aberto no site do autor) para SVF Chamberlin e armadilhas.
- Wavelets.
