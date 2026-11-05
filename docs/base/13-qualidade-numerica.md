# 13 — Qualidade numérica (área D)

**Escopo.** Aliasing em não linearidades e osciladores; oversampling; famílias BLIT/BLEP/PolyBLEP/BLAMP; antiderivative antialiasing (ADAA) de 1.ª e 2.ª ordem; denormais; precisão (float/double); estabilidade sob modulação. Base da skill `aliasing-auditor`.

**Data de verificação.** 2026-11-04.

**Convenções.** `[fato]` com fonte; `[recomendação]` opinião minha com justificativa; `[pendente]` não verificado.

**Lista de fontes.**
- D1. J. D. Parker, V. Zavalishin, E. Le Bivic, "Reducing the aliasing of nonlinear waveshaping using continuous-time convolution", *Proc. DAFx-16*, Brno, 2016, pp. 137–144. PDF: http://dafx.de/paper-archive/2016/dafxpapers/20-DAFx-16_paper_41-PN.pdf; registro: https://dafx.de/paper-archive/details/vem_XXF5qBbfiWOH2RVVAA (verificado em 2026-11-04). Acesso: **aberta**. Resumo lido; corpo **[pendente]** para numeração de equações.
- D2. S. Bilbao, F. Esqueda, J. D. Parker, V. Välimäki, "Antiderivative antialiasing for memoryless nonlinearities", *IEEE Signal Processing Letters* 24(7):1049–1053, 2017. DOI 10.1109/LSP.2017.2675541. Acesso: **paga/institucional** (preprint na tese de Esqueda, Aalto, aberta). Não relido nesta rodada.
- D3. F. Esqueda, V. Välimäki, S. Bilbao, "Rounding corners with BLAMP", *Proc. DAFx-16*, pp. 121–128. PDF aberto (Edinburgh Research Explorer): https://core.ac.uk/download/77046163.pdf (resumo e §1–2 lidos em 2026-11-04). Acesso: **aberta**.
- D4. F. Esqueda, S. Bilbao, V. Välimäki, "Aliasing reduction in clipped signals", *IEEE Trans. Signal Processing* 64(20):5255–5267, 2016. DOI 10.1109/TSP.2016.2585091. Acesso: **paga/institucional**. Não relido.
- D5. T. Stilson, J. O. Smith, "Alias-free digital synthesis of classic analog waveforms", *Proc. ICMC 1996*. PDF: https://freeverb3-vst.sourceforge.io/doc/blit.pdf (espelho; original em CCRMA) e registro em https://quod.lib.umich.edu/i/icmc/bbp2372.1996.101 (verificado em 2026-11-04). Acesso: **aberta**.
- D6. V. Välimäki, J. Pekonen, J. Nam, "Perceptually informed synthesis of bandlimited classical waveforms using integrated polynomial interpolation", *JASA* 131(1):974–986, 2012 (PolyBLEP). PDF: https://mac.kaist.ac.kr/pubs/ValimakiPeknenNam-jasa2012.pdf (primeira página lida em 2026-11-04). Acesso: **aberta** (cópia do autor); versão JASA é paga.
- D7. V. Välimäki, A. Huovilainen, "Antialiasing oscillators in subtractive synthesis", *IEEE Signal Processing Magazine* 24(2):116–125, 2007 (introduz PolyBLEP). Acesso: **paga/institucional**. Não relido.
- D8. J. Nam, V. Välimäki, J. S. Abel, J. O. Smith, "Efficient antialiasing oscillator algorithms using low-order fractional delay filters", *IEEE TASLP* 18(4), 2010. PDF: https://mac.kaist.ac.kr/pubs/jnam-taslp2010.pdf (introdução lida em 2026-11-04). Acesso: **aberta** (cópia do autor).
- D9. E. Brandt, "Hard sync without aliasing", *Proc. ICMC 2001* (MinBLEP). **[pendente]** localizar PDF.
- D10. M. Vicanek, "Antialiased distortion" (nota técnica, 2021/22): https://www.vicanek.de/articles/AADistortion.pdf (lida em 2026-11-04). Acesso: aberta. Fonte secundária; útil pela comparação ADAA × oversampling.
- D11. L. Gabrielli et al., "PolyADAA" e trabalho anterior sobre ADAA numérica, *DAFx-25* (paper 30) e *DAFx-26* (paper 47): https://dafx25.dii.univpm.it/wp-content/uploads/2025/09/DAFx25_paper_30.pdf e https://www.dafx.de/paper-archive/2026/papers/DAFx26_paper_47.pdf (trechos lidos em 2026-11-04). Acesso: aberta. Estado da arte recente; ver `19`.
- D12. Zavalishin, *The Art of VA Filter Design* (A5 em `10`), §6.13 "Antialiasing of waveshaping", pp. 220–236; §3.13 "Instantaneously unstable feedback", pp. 83–90.
- D13. J. Kahles, F. Esqueda, V. Välimäki, "Oversampling for nonlinear waveshaping: choosing the right filters", *JAES* 67(6), 2019. Acesso: **paga/institucional** (AES E-Library). **[pendente]**.
- R8 (fórum JUCE sobre denormais) e R1 (Bencina), como em `20`.

---

## 1. Diagnóstico: de onde vem o aliasing

`[fato]` Duas fontes: (a) osciladores com descontinuidades no sinal (saw, pulse) ou na derivada (triângulo), cujo espectro é infinito (D5, §1; D3, §1); (b) não linearidades sem memória aplicadas a sinal amostrado, que geram harmônicos acima de fs/2 (D1, resumo; D12 §6.13). `[fato]` Descontinuidade no sinal ⇒ aliasing decai a −6 dB/oct; na primeira derivada ⇒ −12 dB/oct (D3, §1–2: "sharp corners" como descontinuidade de 1.ª derivada).

`[recomendação]` Medir antes de tratar: varredura de seno (ou tom fixo em ~0,45 fs) → FFT → separar componentes harmônicas das não harmônicas; relatar **razão sinal/alias (SAR)** em dB e o maior alias abaixo de 2 kHz (onde é mais audível). A skill `aliasing-auditor` automatiza isso.

## 2. Oversampling

`[fato]` Método tradicional: upsample por L, aplicar a não linearidade, filtrar passa-baixas, decimar (D1, resumo; D10, §4). Custo cresce ~L× no bloco não linear mais filtros. `[fato]` A qualidade depende dos filtros de reamostragem (FIR linear vs IIR half-band/elíptico, latência, ripple) — tema de D13 **[pendente]**.

`[recomendação]` 2× com half-band IIR polifásico para saturação leve; 4–8× só para hard-clip/wavefolding ou para fechar laços não lineares (D12 §6.3) onde ADAA é difícil. Justificativa: D1 e D10 mostram que ADAA de 1.ª ordem combinada com 2× supera 4–8× puro em custo/benefício (D1, resumo: "especially in combination with low order oversampling").

Armadilhas RT: filtros polifásicos pré-alocados; reportar latência do FIR ao host (`16` §5); reconfigurar `L` só em `prepare()`.

## 3. Osciladores: BLIT → BLEP → PolyBLEP → BLAMP

`[fato]` BLIT (D5): sintetizar o trem de impulsos limitado em banda (sinc janelado/tabelado) e integrar para obter saw/pulse; precisão de fase exige tabela com oversampling do sinc (D5, §2–3). `[fato]` BLEP: substituir cada descontinuidade pelo degrau limitado em banda (integral do sinc); MinBLEP (D9) usa versão de fase mínima para evitar pré-eco — **[pendente]** fonte. `[fato]` PolyBLEP (D7; D6): aproximar o resíduo do BLEP por polinômio de baixa ordem avaliado em forma fechada, sem tabela; D6 otimiza os coeficientes perceptualmente e mostra saw/impulse sem alias audível até f0 > 10 kHz a 44,1 kHz (resumo de D6 via D8/KAIST). `[fato]` BLAMP (D3): o mesmo para descontinuidades de **derivada** (triângulo, hard-clip, retificação), com correção polinomial; D3 afirma ser mais eficiente que oversampling para esses casos (resumo).

Equações (PolyBLEP de 2 pontos, forma padrão; D6/D7 — numeração **[pendente]**): seja t = fração de fase desde a descontinuidade em unidades de amostra, dt = f0/fs:
- se 0 ≤ t < dt: τ = t/dt; resíduo = τ + τ − τ² − 1;
- se t > 1 − dt: τ = (t − 1)/dt; resíduo = τ² + τ + τ + 1;
- saw_naive += resíduo (sinal conforme direção do salto).

Custo: 2 comparações + poucas multiplicações por amostra; PolyBLAMP análogo com polinômio de ordem superior (D3, §3).

`[recomendação]` BAQUE/Grano: PolyBLEP para osciladores clássicos; para wavetable, mip-mapping por oitava (ver `12`); para hard sync, MinBLEP ou DPW **[pendente]**.

## 4. ADAA — antiderivative antialiasing

`[fato]` Ideia (D1): reconstruir o sinal em tempo contínuo por interpolação linear entre amostras, aplicar a não linearidade f ao sinal contínuo, convolver analiticamente com um kernel passa-baixas (retangular de 1 amostra na 1.ª ordem; triangular na 2.ª) e reamostrar; o resultado só exige a antiderivada F0 = ∫f (e F1 = ∫F0 na 2.ª ordem) (D1, resumo; D11, §2 "ADAA can be conceptually divided in three steps"). `[fato]` D2 formaliza e estende a ordens superiores (D2, título/resumo; tese Esqueda, publicação 5).

Equações:
- 1.ª ordem (D1; D10 §3): y[n] = (F0(x[n]) − F0(x[n−1])) / (x[n] − x[n−1]); quando |x[n] − x[n−1]| < ε, usar y[n] = f((x[n] + x[n−1])/2) para evitar cancelamento numérico.
- 2.ª ordem (kernel triangular; forma transcrita de D11, eq. 8): y[n] = [x_n(F0(x_n) − F0(x_{n−1})) − (F1(x_n) − F1(x_{n−1}))]/(x_n − x_{n−1})² + [x_{n−2}(F0(x_{n−2}) − F0(x_{n−1})) − (F1(x_{n−2}) − F1(x_{n−1}))]/(x_{n−2} − x_{n−1})², com caso-limite por série de Taylor quando denominadores → 0.

Propriedades: `[fato]` latência de meia amostra na 1.ª ordem (D1; nota de Le Bivic na Reaktor UL); custo próximo a 2× oversampling linear; em laços de realimentação, D1 propõe extensão (D1, resumo "extended to allow it to be used within a feedback system").

Armadilhas:
- `[fato]` Antiderivadas analíticas podem ser caras (tanh → log cosh, duas transcendentais) ou inexistentes quando f vem de medição; D11 (DAFx-25/26) propõe ADAA numérica/polinomial (Chebyshev) para esses casos — linha de pesquisa aberta relevante para a **clonagem caixa-preta** (`14`, `19`).
- `[recomendação]` Guardar F0/F1 pré-tabuladas com interpolação quando f for medida; verificar a condição ε com `std::abs` e nunca dividir por zero (viola determinismo de tempo por exceções de FP em alguns alvos).
- `[fato]` D12 §6.13 discute o mesmo problema no contexto de filtros ZDF não lineares; combinar ADAA com iteração de Newton no laço é tema aberto.

## 5. Denormais

Ver `20`, D1–D2: FTZ/DAZ por thread (R8); IIRs convergindo a zero são a fonte típica. `[recomendação]` Nos testes, rodar o plugin com FTZ **desligado** para medir se o DSP depende do flag (hosts que não o setam); se o tempo por bloco subir > 2×, adicionar proteção algorítmica (DC de −200 dB nos integradores).

## 6. Precisão numérica

`[recomendação]` Estado de filtros IIR de alto Q ou cutoff muito baixo (< 20 Hz a 96 kHz) em `double`; caminho de áudio em `float`. Justificativa: a sensibilidade dos coeficientes de direct forms cresce com polos perto de z = 1 (A1 em `10`, "Implementation Structures"); TPT/SVF (`10` §4–5) são menos sensíveis e podem ficar em `float`. **[pendente]** referência quantitativa (A1, seção sobre "numerical sensitivity"; A12).

`[recomendação]` Acumuladores de fase de osciladores em `double` ou inteiro de 32/64 bits com wrap; em `float`, a resolução de fase a 20 Hz/96 kHz é insuficiente para afinação estável.

## 7. Estabilidade sob modulação

`[fato]` Modulação de cutoff com ganho antes do integrador preserva estabilidade no contínuo (A5 §2.16); no discreto, a garantia precisa ser reverificada, mas espera-se que discretizações que preservam estabilidade LTI (TPT) a preservem aproximadamente (A5 §2.16, nota de rodapé 29). `[fato]` Realimentação instantaneamente instável em laços ZDF: A5 §3.13, pp. 83–90. `[fato]` Modulação de **resonance/damping** não tem garantia geral (A5 §2.16, "Time-varying stability").

`[recomendação]` Testes: varrer cutoff de 20 Hz a 0,49 fs em 1 ms e de volta, com resonance máxima, por 10 s; verificar ausência de NaN/Inf e de crescimento de energia. Limitar g = tan(π fc/fs) a fc ≤ 0,49 fs e k ≥ ε.

## 8. Tabela de decisão (para a skill `aliasing-auditor`)

| Situação | Técnica | Custo relativo | Fonte |
|---|---|---|---|
| Saw/pulse clássico | PolyBLEP | ~1× | D6, D7 |
| Triângulo, hard-clip, retificador | PolyBLAMP | ~1× | D3 |
| Saturação suave (tanh, atan) | ADAA 1.ª ordem (+2× OS se necessário) | ~2× | D1, D10 |
| Wavefolder, hard-clip forte | ADAA 2.ª ordem ou BLAMP + 2× | ~3–4× | D11, D3 |
| Não linearidade medida (clonagem) | ADAA numérica/Chebyshev ou oversampling 4× | 4× | D11 |
| Laço não linear (ladder saturado) | Oversampling 2–4× + Newton | 4–8× | D12 §6.3–6.5 |

## 9. Lacunas (vão para `99`)
- Ler corpo de D1 e D2 para numerar equações; obter D4, D7, D13 via CAPES/AES.
- Localizar D9 (Brandt 2001).
- Referência quantitativa para precisão de coeficientes (§6).
