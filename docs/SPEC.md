# CIPHRA — Especificação técnica v0.1

**Escopo.** Fusão dos conceitos BUCEPHALUS (rolos por física) e EQUATION (escrita oculta em múltiplas resoluções) num único instrumento VST3/AU/CLAP em C++20/JUCE. Define arquitetura, equações, threads, parâmetros (detalhe em `PARAMS.md`) e o que é medido (critérios em `ACCEPTANCE.md`).
**Data de verificação.** 2026-11-04. **Vocabulário.** `VOCABULARIO.md` (congelado).
**Convenções.** `[fato]` com fonte (códigos em `FONTES.md`; `base NN §x` = arquivo da base de conhecimento do projeto); `[recomendação]` opinião com justificativa; `[pendente]` não verificado; `[medido]` resultado dos scripts em `reference/` (reprodutível, números em `reference/out/*.json`).

---

## 1. A ideia da fusão (o que torna CIPHRA uma coisa só)

Os dois conceitos de origem exploram lados opostos do mesmo limite: o princípio da incerteza tempo-frequência da STFT (base 10 §8). O rolo é um fenômeno **temporal fino** (intervalos de 3 a 300 ms); o rosto oculto é um fenômeno **espectral fino** (linhas a ~12 Hz). Em CIPHRA:

1. **O rolo é o portador.** O som dos golpes (QUEDA → GOLPE) é a textura que esconde a tinta. Sem rolo, não há onde esconder.
2. **A imagem é a mesa.** No modo Caos, o piso em que o corpo quica e a restituição local vêm da imagem (MESA). A mesma imagem que será escondida decide o ritmo.
3. **O rolo é o pincel.** O envelope do portador modula a tinta (PINCEL): onde o rolo é denso, a tinta é forte; onde o rolo some, a imagem esmaece.
4. **A CHAVE separa os dois mundos.** Num espectrograma comum (N2 = 1024) vê-se o rolo e não se lê a imagem; com a CHAVE (N1 = 16384 a 48 kHz) as linhas se resolvem e a imagem aparece, enquanto os golpes se borram no tempo.

Contexto cultural `[fato]`: o B-side do single *Windowlicker* (1999), conhecido como "Equation", mostra um rosto num espectrograma logarítmico perto do fim da faixa (F9, verbete *Windowlicker*, seção sobre o B-side); a faixa teria sido feita com MetaSynth, programa que converte imagens em som (F9b, parágrafo sobre o B-side). "Bucephalus Bouncing Ball" é B-side do EP *Come to Daddy* (1997) (F10, tabela de faixas). Nenhuma amostra, imagem ou trecho dessas obras entra no produto.

## 2. Arquitetura

```
             MIDI in / transporte do host                       sidechain (opcional)
                        │                                               │
   ┌────────────────────▼───────────────────┐                           │
   │ QUEDA::Agendador (audio thread)        │──► MIDI out (golpes)      │
   │  molde × L, inversão, quantização,     │                           │
   │  piso Δt, conversão p/ offset amostra  │                           │
   └───────┬────────────────────────────────┘                           │
           │ golpes (offset, v, x, zona)                                │
   ┌───────▼──────────┐   portador   ┌──────────────────────────┐       │
   │ GOLPE::PoolVozes │─────────────►│ TINTA (audio thread)      │◄──────┘
   │ 32 vozes, Hermite│              │ Positivo | Entalhe | Subst│
   │ variação contínua│              │ banco de osciladores +    │──► saída estéreo
   └──────────────────┘              │ banco de BP (TPT, double) │
           ▲                         └──────────▲───────────────┘
           │ amostra (troca atômica)            │ ImageTable (troca atômica)
   ┌───────┴────────────────────────────────────┴───────────────┐
   │ FUNDIÇÃO (thread de trabalho): moldes Plana/Caos, MESA,     │
   │ decodificação/reamostragem de imagem e amostra, coeficientes│
   └─────────────────────────────────────────────────────────────┘
   UI (message thread): editor, LUPA (FFT fora do audio thread, FIFO SPSC), exportar revelação
   CLI `ciphra-gravura` (M4): otimização L-BFGS offline
```

Regras de arquitetura `[recomendação]` (base 16 §1; base 20):
- Cada motor é objeto DSP puro com `prepare(fs, maxBlock, ch) / reset() / setParam() / process()`; sem JUCE no núcleo (`src/core/`). O adaptador JUCE é casca fina (`src/plugin/`).
- Toda estrutura grande que muda (Molde, ImageTable, Amostra) é **imutável depois de publicada** e trocada por ponteiro atômico em **pool de 3 slots pré-alocados** (triplo buffer): o audio thread nunca aloca nem libera (base 20 C3, A1, A7).
- O audio thread nunca espera a FUNDIÇÃO: se o molde novo não chegou, usa o anterior (fallback, base 20 A3).

## 3. QUEDA — rolo por física

### 3.1 Superfície plana (forma fechada)

Com restituição e ∈ (0,1), o tempo de voo após o k-ésimo contato é proporcional à velocidade de saída, que decai por e a cada contato; logo os intervalos formam progressão geométrica Δt_k = Δt₀·e^k e a soma converge para Δt₀/(1−e) (derivação elementar de cinemática; série geométrica). Fixando a duração do rolo L [s]:

- Δt₀ = L·(1 − e)
- t_k = Σ_{i<k} Δt_i = L·(1 − e^k)     (instante do golpe k, k = 0, 1, …)
- v_k = e^k (energia normalizada pelo primeiro golpe)
- Truncamento: último k com Δt_k ≥ Δt_min, isto é, k_max = ⌊ln(Δt_min/Δt₀)/ln e⌋ + 1, limitado a K_MAX = 256.
- Em amostras: n_k = round(t_k · fs). **fs explícito; L vem em batidas quando sincronizado (§3.5).**

`[medido]` e = 0,8, L = 1 s → 20 golpes; t = 0; 0,2; 0,36; 0,488; 0,5904 s… (`reference/queda_ref.py`).

### 3.2 Superfície Caos (caixa 2D com gravidade e piso h(x))

Unidades adimensionais: g = 1, caixa x ∈ [0,1], queda inicial de y₀ = 1, velocidade horizontal inicial = Deriva. Integração **guiada por eventos** (sem passo fixo):

- Voo livre: x(s) = x₀ + v_x s, y(s) = y₀ + v_y s − s²/2.
- Parede lateral: s_w = (1−x₀)/v_x ou −x₀/v_x; reflexão v_x ← −0,9·v_x (restituição de parede fixa) — não gera golpe.
- Piso: raiz de f(s) = y(s) − h(x(s)) em (0, min(s_w, s_queda)]. Busca com **custo limitado**: 32 amostras de bracketing + 20 bissecções, sempre (pior caso determinístico; base 20 D3). Newton foi descartado por número variável de iterações.
- Contato: normal n = (−h′(x), 1)/‖·‖; só reflete se v·n < 0 (evita "entrar" no piso); v ← v − (1 + e_loc)(v·n)n.
- Energia do golpe: |v·n| normalizada pelo primeiro golpe; posição x → zona = ⌊x·Z⌋ (Z zonas escolhem amostra/filtro).
- Parada: |v·n|/v_ref < 0,02, contato persistente (rolando) ou K_MAX golpes.
- Normalização: t_norm = (t − t₀)/(t_último − t₀).

`[medido]` Com e_base = 0,97, β = 0,1, imagem-degrau suavizada: 33–58 golpes com intervalos não monotônicos (`reference/queda_ref.py`). Dois defeitos achados e corrigidos na referência — degraus da imagem produzem normal indefinida (agora: piso suavizado por gaussiana σ = 1,5 px e derivada por diferença finita da própria h) e reflexão com v·n > 0 empurrava a bola para dentro do piso — viram testes de regressão (AC-Q6).

`[medido]` (plano 04-04; `reference/queda_ref.py` e `src/core/queda/Caos.cpp`) A contagem de golpes **por semente** não é monotônica em e_base (golden β = 0,5: semente 3 dá 27, 14 e 11 golpes para e = 0,85, 0,95, 0,97). Não é defeito: todo molde para por |v·n|/v_ref < 0,02, e onde a bola cai (caos) decide a perda, porque a MESA com β = 0,5 reduz e_loc à metade nas colunas escuras. Em 200 sementes a estatística cresce com e_base (medianas 8/9/10 na referência; 9/9/10 em C++ com x0 de comum::Prng). Mínimo observado: 4 golpes (1 em 200), então o "≥ 5 golpes" do AC-Q6 vale nas sementes do golden.

### 3.3 Por que "Gravidade" virou "Peso"

Por análise dimensional, com geometria e velocidades adimensionais fixas, tempos escalam como √(h/g); como o molde é reescalado para durar L, o valor absoluto de g **não altera nenhum instante de golpe** (no modo Plana, Δt₀ = L(1−e) não contém g). Mantê-lo como parâmetro de tempo seria um controle morto. `[recomendação]` Peso escala a energia absoluta: velocity = f(v_k·Peso) e corte do passa-baixa da voz (§3.6). ADR-004.

### 3.4 MESA — a imagem como superfície (acoplamento 1)

- Perfil p(x) = média por coluna da luminância (0..1), suavizado (σ = 1,5 px), interpolado linearmente.
- Piso h(x) = A_mesa · p(x); restituição local e_loc(x) = e_base·(1 − β + β·p(x)), β = `queda.mesa_beta`.
- Colunas claras = piso alto e quique vivo; escuras = piso baixo e golpe morto.

### 3.5 Agendamento no tempo do host (audio thread)

`[fato]` `juce::AudioPlayHead::PositionInfo` descreve o tempo **no início do callback**; os campos (tempo em amostras, PPQ, BPM, compasso, loop, playing) são `Optional` e podem faltar (F7, "Detailed Description" e documentação dos membros). Consequências `[recomendação]`:

1. Ler `PositionInfo` uma vez por bloco; se `getTimeInSamples()` faltar, usar contador interno contínuo.
2. Rolos sincronizados guardam golpes em **PPQ**; a conversão para offset de amostra usa o BPM do início do bloco (precisão: mudança de tempo dentro de um bloco é aproximada pelo valor de início — limite documentado).
3. Descontinuidade de transporte (|t_esperado − t_host| > 1 amostra, loop, salto): descartar golpes futuros dos rolos ativos e reconstruí-los a partir do PPQ atual. Nunca disparar golpes "atrasados" em rajada.
4. Inverter: t′ = L − t_norm·L, v espelhado. Como o molde inteiro já existe (FUNDIÇÃO), a inversão é O(K) no gatilho e não exige geração antecipada — resolve a armadilha descrita no documento de origem.
5. Gatilho: `Nota` (rolo começa no note-on; invertido termina em note-on + L) ou `Transporte` (rolos em posições de compasso; invertido começa em alvo − L, calculado com antecedência porque a linha do tempo é conhecida durante a reprodução).
6. Quantização morfável: t_f = (1−q)·t + q·round(t/G)·G, G = resolução da grade em PPQ; depois, ordenar e **fundir** golpes a menos de Δt_min (fica o de maior v). Garante monotonia e piso (AC-Q5).
7. Pior caso por bloco: ≤ ⌈maxBlock/(Δt_min·fs)⌉ + 1 golpes por rolo, ≤ 4 rolos simultâneos → arrays fixos.
8. MIDI out: velocity = 1 + 126·u, u = max(0, 1 + 20·log₁₀(v·Peso)/D)^γ, D = faixa em dB (36 padrão), γ = curva. `MidiBuffer` com capacidade reservada em `prepareToPlay`. `[fato]` (spike S2, FONTES): `addEvent` não realoca dentro da capacidade, e os wrappers VST3/AU reservam 2048 B, daí o orçamento R3a de B = ⌊2048/18⌋ = 113 golpes por bloco, com descarte contado (plano 01-02).
9. Lacunas fechadas pela ADR-024 (2026-12-01): golpes do gatilho Transporte usam a nota MIDI 36 (C1, bumbo no General MIDI); sem BPM do host, 120. No adaptador (05-01), cada golpe vira note-on na amostra do golpe e note-off na amostra seguinte ("one-shot" de percussão) `[recomendação]`; o note-off que cai depois do fim do bloco sai na amostra 0 do bloco seguinte, então o MIDI out não depende do tamanho de bloco. O orçamento usa os 2048 B que os wrappers reservam, menos o MIDI in presente; o excesso é descartado e contado.

### 3.6 GOLPE — voz interna

- Pool de 32 vozes pré-alocadas; roubo da mais antiga com fade de 1 ms.
- Leitura da amostra com interpolação Hermite cúbica (base 10 §7: buffer potência de 2, nunca `vector::at`).
- Variação por golpe (semente determinística por golpe): afinação ±`golpe.var_cents` (padrão 30) **por reamostragem**, início ±`golpe.var_inicio_ms`, passa-baixa de 1 polo TPT (base 10 §4) com corte ligado a v_k·Peso.
- Correção ao documento de origem: reamostrar desloca altura **e** formantes juntos. Deslocamento de formantes independente exige envelope espectral (LPC/cepstro) e fica fora da v1 (ADR-005).
- Aliasing: ±30 cents → razão de leitura ≤ 1,0175; a contribuição de alias da Hermite deve ser medida pela `aliasing-auditor` antes do M2 (sem número inventado aqui).
  `[medido]` medida no plano 03-01 (`.paul/phases/03-golpe/03-01-ALIASING.md`) e mitigada no 03-02 com níveis por oitava da Amostra escolhidos no disparo (dobra ≤ −105,8 dBFS; perda de agudos em pitch-up pendente de escuta).
- Mapeamento golpe → voz (ADR-016, 2026-11-06): corte fc = lp_base·2^(lp_vel·4·(u − 1)) com u da curva de velocity (§3.5 item 8); ganho = v·Peso·10^(golpe.ganho/20); início = atraso causal U[0, var_inicio_ms]; troca de Amostra com fade de 1 ms de todas as vozes antes de `atualizar()`, descartando e contando os golpes que chegam durante a troca (emenda RT-12).

## 4. TINTA — escrita oculta

### 4.1 Linhas e chave

f_r = (k₀ + m·r)·fs_ref/N1, r = 0..R−1 (r = 0 é a fileira de baixo da imagem), δ = m·fs_ref/N1, fs_ref = 48 kHz. As linhas são definidas **em Hz**, não em bins do fs do host: a CHAVE é (N1, fs_ref, eixo linear). Um ouvinte com arquivo a 44,1 kHz e N = 16384 ainda resolve δ = 11,72 Hz (a tabela da §4.2 dá δ_min = 6,73 Hz nesse caso).

### 4.2 Janela de viabilidade de δ (derivação própria)

Para a janela de Hann o lóbulo principal tem 4 bins de largura (base 10 §8). Critérios:
- Resolver na CHAVE: δ ≥ κ·fs/N1, κ = 2,5 (meia-largura de 2 bins + 25 % de margem).
- Fundir no comum: (4·fs/N2)/δ ≥ 8 linhas dentro de um lóbulo de N2.

`[medido]` (`reference/viabilidade.py`, fs = 48 kHz, N2 = 1024): N1 = 8192 → δ ∈ [14,65; 23,44] Hz (m = 3 ou 4); N1 = 16384 → δ ∈ [7,32; 23,44] Hz; N1 = 32768 → δ ∈ [3,66; 23,44] Hz. Com N2 = 2048 e N1 = 8192 **não há δ viável**.

**Contradição com o documento de origem** (registrar em `99` §C): linhas a ~5 Hz não são resolvidas com N1 = 8192 a 48 kHz; o critério acima exige N1 ≥ 24000 (na prática 32768). Padrão adotado: N1 = 16384, m = 4, δ = 11,72 Hz.

### 4.3 Colunas e banda do envelope

Modular a amplitude de uma linha cria bandas laterais a ±(frequência de modulação). Para não criar linhas fantasmas entre fileiras vizinhas na CHAVE, a banda de todo envelope que multiplica a tinta deve ficar abaixo de δ/2:
- taxa de colunas c ≤ δ/2 (padrão c = 2 col/s com δ = 11,72 Hz);
- transição entre colunas em cosseno elevado;
- envelope do PINCEL/VÉU passa por passa-baixa de 2.ª ordem com corte ≤ δ/4. Em tempo real (ADR-018): E_rápido = √LP_{δ/4}{BP_banda(x)²}, E_lento = √LP_{0,1 Hz}{·}, env do VÉU = (1 − p)·E_lento + p·E_rápido (PINCEL p), detector Butterworth de 4.ª ordem causal sobre [f_0, f_{R−1}].

Custo de projeto: uma imagem de 64 colunas a 2 col/s dura 32 s.

**Tempo da tinta (ADR-026, plano 05-03).** A coluna vem de um relógio da imagem: a posição p (em colunas) na amostra g é p(g) = p_A + (g − n_A)·c/fs.
- **Relógio interno** (sem host ou parado): integra c desde o reset. Mudar c reancora em g, então p é contínua.
- **Relógio externo** (host tocando): p do início de cada bloco vem do compasso `tinta.inicio` (o plugin calcula). Diferença > ½ coluna em relação ao esperado é **salto**.
- **Envelope:** pos = p − 0,5, cosseno elevado; dentro da imagem 0 ≤ p < C. Com `tinta.loop`, p ≥ 0 é tomada mod C e a transição C−1 → 0 é em cosseno elevado. Sem loop, as bordas ficam presas (tinta_ref).
- **Ganho de tinta w:** y = x + w·(molhado − x), rampa linear. Vai a 0 fora da imagem, em 50 ms. Também desce a 0, em 25 ms, para adotar saltos, CHAVE nova (avisada por quem pede a ImageTable) ou B novo com o banco BP rodando (RT-08, RT-15), e depois sobe em 25 ms. w = 1 deixa o molhado intocado.
- **Padrão:** relógio interno com c constante dá p = n·c/fs, a conta anterior; os golden dentro da imagem não mudam (`[medido]` 05-03).

### 4.4 Modos de escrita

**Positivo** (proposta original): y[n] = x[n] + G[n]·Σ_r a_r[n]·sin(2π·f_r·n/fs + φ_r), banco de osciladores em quadratura (rotação de fasor, renormalização por bloco). G(t) do VÉU: G = E_banda(portador)·10^(SMR/20)/RMS_tinta, com E_banda = env do PINCEL (§4.3) e RMS_tinta global, calculado na construção da ImageTable (ADR-018). Fases φ_r pseudoaleatórias com semente, para evitar que R linhas igualmente espaçadas em fase somem um trem de pulsos de período 1/δ. Comparação com fases de Schroeder feita: no Positivo vale a ADR-014 (sem ganho de fator de crista com imagem real); na Substituição vale a ADR-017 (Schroeder φ_r = −π·r(r−1)/R; ρ₂ −0,073 sob portador, plano 04-02). As fases são **por modo**: a ImageTable leva as fases de semente (Positivo); a Substituição calcula as de Schroeder a partir de R (plano 04-03).

**Entalhe:** y[n] = x[n] − Σ_r E_r[n]·BP_r(x)[n]. Nenhuma energia somada; a imagem aparece escura sobre o ruído.

**Substituição:** y[n] = x[n] − Σ_r BP_r(x)[n] + √2·Ē[n]·Σ_r E_r[n]·sin(2π·f_r·n/fs + φ_r), com Ē(t) = envelope RMS médio das saídas BP_r (passa-baixa ≤ δ/4). Em tempo real a LP é **causal** (Butterworth de 2.ª ordem em δ/4, SVF TPT; plano 04-02); a referência usava filtfilt, irrealizável no audio thread (custo medido: ρ₁ −0,002, ρ₂ −0,010). A tinta ocupa o lugar do portador nas próprias faixas estreitas.

`[medido]` **Limite de realimentação** (05-02, ADR-025): o banco de BP sobrepostos tem |1 − Σ_r H_r(f)| de até +2,71 dB perto da borda da banda; com a saída de volta na entrada, a Substituição diverge para ganho de laço ≥ −1,5 dB (estável a ≤ −2,5 dB). O adaptador tem guarda de segurança (|y| > +18 dBFS ou não finito → silêncio e reinício da TINTA); a correção estrutural fica para o M5.

BP_r: passa-banda de 2.ª ordem centrado em f_r com banda B (padrão 4 Hz; B ≥ fs/N1 e B ≤ δ/2). Em produção: SVF TPT (base 10 §5) em **double** — Q = f_r/B chega a ~930 na banda padrão (base 13 §6 sobre precisão; base 20 D2 sobre denormais).

### 4.5 Resultados da referência (o que já se sabe)

`[medido]` fs = 48 kHz, N1 = 16384, N2 = 1024, R = 64, banda 3000–3738 Hz, imagem procedural (anel, olhos, sorriso), portador = rolos planos e = 0,8 com golpes de ruído (`reference/tinta_ref.py`, `gravura_ref.py`, `varredura_ref.py`):

| Caso | ρ₁ (CHAVE) | ρ₂ (comum) | ΔE na banda | Leitura |
|---|---|---|---|---|
| Tinta sozinha | 0,994 | 0,783 | — | sem portador, a imagem **também** aparece no comum (borrada) |
| Positivo, SMR −24 dB | 0,058 | 0,126 | — | oculta e ilegível |
| Positivo, SMR −12 dB | 0,284 | 0,324 | — | ilegível |
| Positivo, SMR 0 dB | 0,868 | 0,664 | — | legível, mas visível no comum e provavelmente audível |
| Entalhe, B = 4 Hz | 0,338 | −0,055 | −0,52 dB | muito oculto, pouco legível |
| Substituição, B = 4 Hz, c = 4 | 0,741 | 0,410 | −2,17 dB | melhor compromisso testado |
| Substituição, B = 4 Hz, c = 2 | 0,815 | 0,459 | — | menos speckle por coluna |
| Positivo −12 dB → MP3 128k / AAC 128k | 0,276 / 0,276 | — | — | perda pequena **neste** nível |

Conclusões:
1. **A afirmação do documento de origem de que a imagem "se dissolve" com N = 1024 é falsa para tinta isolada** (ρ₂ = 0,78). Quem esconde é o portador; a CHAVE dá vantagem, não invisibilidade.
2. O ganho da CHAVE é estatístico: linhas concentram energia num bin, o ruído do portador se espalha; mais quadros independentes por coluna (c menor) reduzem o speckle e sobem ρ₁.
3. Substituição é o padrão da v1. Metas de pesquisa do M4 (GRAVURA): ρ₁ ≥ 0,85 com ρ₂ ≤ 0,30.
4. Robustez a codecs: `[medido]` na fase 04 (plano 04-03, `reference/out/metricas_substituicao.json`). Na Substituição padrão com fases de Schroeder, MP3 e AAC a 128k baixam ρ₁ em 0,013 e 0,011 (AC-T6, informativo no M2). `[medido]` no plugin (plano 06-03, AC-T6 normativo; `ciphra.t6.codec`): preset Padrão, rosto64, 32 s, ρ₁ 0,860 no render; MP3 128k (libmp3lame) baixa para 0,853 (queda 0,007) e AAC 128k (aac do ffmpeg 6.1.1) para 0,848 (queda 0,012), contra a meta de ≤ 0,05.
5. `[medido]` Valores atuais do C++ (fase 04: Ē causal, ADR-017): Substituição B = 4 Hz, c = 2 → ρ₁ 0,8096, ρ₂ 0,3691, ΔE −1,92 dB (AC-T4). A tabela acima é da referência não causal original.

### 4.6 Custo estimado (a medir — AC-P1)

`[recomendação]` estimativas de ordem de grandeza: oscilador em quadratura ≈ 4 mult + 2 add por linha por amostra (R = 128 → ~770 flop/amostra); SVF TPT ≈ 6 mult por linha (base 10 §11) → ~770 mult/amostra em double; 32 vozes Hermite + 1 polo ≈ 450 flop/amostra. Total ≈ 2 kflop/amostra mono → ~100 Mflop/s a 48 kHz. Envelopes de coluna em taxa de controle (a cada 32 amostras, rampa linear).

`[medido]` (fase 04, WSL2 x86_64, gcc 13.3; média por amostra, 2 canais, a 48 kHz). O pior caso p99,9 por bloco continua no AC-P1 (fase 06):

| Caso | R = 64 | R = 128 |
|---|---|---|
| Substituição | 202 ns (0,97 % de um núcleo) | 394 ns (1,89 %) |
| Positivo com VÉU | 51 ns | 96 ns |
| Troca Entalhe ↔ Substituição contínua (pior caso) | 236 ns | 492 ns (2,4 %) |

GOLPE: 6–8 ns por voz por amostra (03-02). O molde Caos leva ≤ 149 µs e roda na FUNDIÇÃO.

`[medido]` (06-02, `CIPHRA_bench`, Ryzen 9 9900X3D em WSL2, gcc 13.3, RelWithDebInfo): pior caso por bloco do
plugin inteiro na configuração máxima do AC-P1 (R = 128, Substituição, portador Ambos, 4 rolos a Δt_min = 1 ms, ≥ 32
vozes em 60 % dos blocos), a 96 kHz com bloco de 64 (prazo de 666,7 µs):
- custo intrínseco (mínimo por bloco em 5 repetições determinísticas): p50 de 40,5 µs e p99,9 de 42,2–42,7 µs (6,4 %);
- tempo de parede bruto: p99,9 de 143,6–179,9 µs (21,5–27,0 %), com a cauda dominada pelo ruído do ambiente.
O custo por bloco é quase constante: o banco BP e os osciladores dominam. A AC-P1 é julgada pelo custo intrínseco
(ADR-033) e passa com folga de ~4 ×. Detalhe em `.paul/phases/06-qualidade/06-02-BENCH.md`.

### 4.7 LUPA (revelação na UI)

FIFO SPSC de blocos de saída → FFT na message thread (base 18 §4) com N ∈ {1024, 4096, 16384, 32768}, magnitude em dB e **normalização por fileira** (subtrai a mediana temporal de cada bin) para tirar o "chão" do portador. Exporta PNG da revelação. Visualizadores externos (Sonic Visualiser, Audacity, iZotope RX): tamanhos máximos de janela **[pendente]**.

**LUPA ao vivo** (plano 05-07, `src/plugin/lupa/`, `PainelLupa`; ADR-030):
- Fluxo: com o editor aberto, o audio thread copia a média dos canais da **saída final** (depois do ganho e da guarda) em pedaços de 256 amostras (`PedacoLupa`: amostras, n₀ absoluto, posição da imagem p₀ e dp = c/fs, loop) para uma FIFO SPSC de 512 pedaços (2,7 s), com descarte e contagem quando cheia. Lacuna em n₀ (bypass, FIFO cheia) limpa a revelação.
- Revelação (`lupa::Revelacao`, C++ puro): anel de 64 s com a posição da imagem por amostra; STFT com Hann periódica, hop N/4 `[recomendação]`, |X_k|/Σw, dB = 20·log10(|X_k|/Σw + 10⁻¹²) (as convenções da `analise::Legibilidade`), só nos bins da faixa e nos quadros da duração da vista. `[medido]` contra uma DFT direta em double: ≤ 2·10⁻¹¹ dB.
- Vista: N (o N1 da CHAVE sempre entre os quatro; com N1 = 8192 ele entra no lugar do 16384); sem Enquadrar, faixa cheia e 8 s; **Enquadrar** (só com N ≥ N1): f_lo − δ … f_hi + δ × a duração da imagem C/c, limitada a 64 s com aviso. **Contraste** = piso em dB abaixo do **topo da vista** (o máximo da matriz mostrada, depois da normalização): de topo + Contraste (escuro) a topo (cheio) `[recomendação, desvio D11 do 05-07]`. Normalizar por fileira subtrai a mediana temporal de cada bin (numpy.median). Ritmo: 60 Hz; 10 Hz com carga do bloco > 70 %; 4 Hz em N = 32768.
- **Legibilidade nesta lente**: ρ com o N atual (hop N/8) nos últimos 8 s (a janela do Medidor), I e linhas da ImageTable que a FUNDIÇÃO publica para a UI (terceiro triplo buffer da ImageTable). Com N = N1 é o ρ₁ do Medidor (`[medido]` 0,810163 = 0,810163 na mesma janela). "—" com motivo (medindo, CHAVE inviável, sem imagem, sem coluna).
- **Exportar revelação** (AC-L1): PNG de 8 bits em cinza (escritor próprio: o do JUCE só escreve RGB/RGBA), um pixel por (bin, quadro) da vista, fileira 0 = frequência mais alta, pixel = round(255·clamp((dB − topo − Contraste)/(−Contraste))). Chunks tEXt: `CIPHRA:N`, `fs`, `contraste_db`, `normalizar`, `topo_db`, `chave` (N1, m, f_lo, R, c, δ), `vista` (k_min, bins, hop, quadros), `rho1`/`rho2` (N1 hop N1/8 e 1024 hop 256 sobre o trecho da vista, só com imagem), `modo`, `Software`. CRC-32 da PNG spec §5.5.
- **LUPA sobre arquivo** (AC-L2): WAV ou FLAC (16/24 bits inteiro ou float32), mono = média dos canais, **só a 48 kHz** (a CHAVE vale a 48 kHz; outra fs é recusada com "A CHAVE vale a 48 kHz: reamostre o arquivo", ADR-030); primeiros 64 s. Leitura, STFT e ρ numa thread de trabalho (`lupa::LeitorArquivo`); relógio p(n) = n·c/fs desde a amostra 0, como `tinta_ref.legivel`. `[medido]` no golden `lupa_arquivo.wav`: leitura nas linhas com erro relativo 1,5·10⁻¹⁵ e ρ₁ igual ao do golden.

**Medidor ao vivo** (ADR-028, AC-L3; plano 05-05, `src/medidor/`, `src/core/analise/`):
- O audio thread entrega, por FIFO SPSC de pedaços de 256 amostras, a média dos canais do **portador antes da TINTA** (referência) e da **saída da TINTA antes do ganho de saída**, mais a posição da imagem no início do bloco e c/fs. Com o Medidor desligado nada é copiado.
- A thread "Medidor" guarda um anel de 8 s. Com o Medidor ligado (editor aberto, ou por API), a cada 0,5 s de áudio calcula a janela mais nova. Se a thread se atrasar, os passos se juntam e o cálculo nunca enfileira.
- Legibilidade ρ₁ (N1 da CHAVE, hop N1/8) e Ocultação ρ₂ (N = 1024, hop 256, como o AC-T4): coluna de cada quadro STFT = ⌊posição da imagem⌋ no centro do quadro (relógio do 05-03, ADR-026); ρ só nas colunas que passaram na janela (`reference/analise_ref.py`).
- Margem de mascaramento: NMR do PEAQ básico (`reference/mascaramento_ref.py`, Kabal 2003), referência = portador. Publica a margem do pior 5 % dos quadros (p5, dB) e a fração perturbada (NMR > 1,5 dB), na pior das variantes M e C. Só a 48 kHz (Kabal §2.1); noutra fs a Margem fica inválida **[pendente: reamostrar]** e ρ usa a janela de mesma duração arredondada à potência de 2 `[recomendação]`.
- `[medido]` custo de uma janela de 8 s: 67 ms (Linux/WSL2, RelWithDebInfo), contra a meta de < 100 ms.

### 4.8 GRAVURA (M4, offline)

Reformulação `[recomendação]` do objetivo do documento de origem, mantendo a música m fixa e otimizando só o resíduo y (ADR-007):

J(y) = Σ_{(k,τ)∈Ω₁} (|S₁(m+y)|_{k,τ} − T_{k,τ})² + λ·Σ_{b,τ} (log(ε+Mel(|S₂(m+y)|)) − log(ε+Mel(|S₂ m|)))² + μ‖y‖²

- Ω₁: bins das linhas na banda da imagem; T: alvo = |S₁ m| com as linhas trocadas pela imagem.
- Gradiente do termo de magnitude: ∂/∂x Σ(|X|−T)² = 2·Re{S₁ᴴ[(|X|−T)·X/|X|]}, onde S₁ᴴ é o adjunto da STFT (overlap-add com a janela de análise). O arcabouço de otimização no domínio do tempo de representações de envelope é o de Decorsière et al. (F5, TASLP 23(1):46–56) — **[pendente]** citar seção ao ler o texto completo (fonte institucional).
- Inicialização: saída do modo Substituição. O resumo de Průša et al. afirma que soluções iterativas melhoram muito quando iniciadas pela fase do PGHI (F1, Abstract); PGHI fica como inicialização alternativa.
- Solver: LBFGS++ (MIT, header-only, depende de Eigen) (F6). Eigen: MPL-2.0 **[pendente]** confirmar compatibilidade com GPLv3 no texto da licença.
- Memória: histórico m = 5 em float para 30 s a 48 kHz ≈ 2·5·1,44 M·4 B ≈ 58 MB — CLI, nunca dentro do plugin na v1.
- **Correção conceitual ao documento de origem:** um banco de osciladores tem fase contínua por construção; PGHI (reconstrução de fase a partir de |STFT|, F1) não se aplica a ele. PGHI/RTPGHI (F2) só faz sentido se a síntese for por iSTFT, que CIPHRA não usa no caminho em tempo real (ADR-006).

## 5. Threads e comunicação

| Dado | Produtor → consumidor | Mecanismo | Regra |
|---|---|---|---|
| Parâmetros escalares | host/UI → audio | `std::atomic<float>` via APVTS, `is_always_lock_free` | base 20 C1 |
| Molde | FUNDIÇÃO → audio | triplo buffer de slots fixos (K_MAX golpes) | base 20 C3 |
| ImageTable (R ≤ 128, C ≤ 1024) | FUNDIÇÃO → audio | triplo buffer de slots fixos (512 KB cada) | base 20 C3 |
| Amostra do GOLPE | FUNDIÇÃO → audio | triplo buffer; tamanho máx. fixado em `prepare` | base 20 C3, A1 |
| Pedidos de reconstrução | audio/UI → FUNDIÇÃO | FIFO SPSC, coalescer (só o último pedido vale) | base 20 C2, C5 |
| Blocos para a LUPA | audio → UI | FIFO SPSC de 512 `PedacoLupa` (256 amostras da saída final, n₀, p₀, dp, loop), descarte e contagem quando cheia; nada é copiado com o editor fechado (`AlimentoUi`, plano 05-07) | base 18 §4; base 20 C5, C6 |
| ImageTable para a UI (LUPA) | FUNDIÇÃO → UI | terceiro triplo buffer da ImageTable, leitor único = message thread (plano 05-07) | base 20 C3; RT-24 |
| Arquivo da LUPA | thread de leitura → UI | pedido e resultado sob `CriticalSection` entre a message thread e a thread de leitura (nunca no audio thread); o último pedido vence | base 20 C1 (fora da RT) |
| Cargas de imagem e amostra (F4/F5) | thread de trabalho do painel → UI → FUNDIÇÃO | decodificação, redução e espectro numa `TarefaFundo` por painel (o último pedido vence; resultado sob mutex entre a message thread e a de trabalho); a message thread entrega à FUNDIÇÃO pela área de preparo (`carregarImagem`/`carregarAmostra`), nunca pelo audio thread; `tinta.linhas` pelo APVTS (plano 05-08, ADR-031) | base 20 C1, C3 (fora da RT) |
| Golpes para a UI (ROLO) | audio → UI | FIFO SPSC de 1024 `GolpeUi` (amostra absoluta, v, velocity, índice na agenda, slot do rolo), descarte e contagem quando cheia; nada é enviado com o editor fechado (`AlimentoUi`, plano 05-06) | base 20 C5, C6 |
| Molde para a UI (trajetória do ROLO) | FUNDIÇÃO → UI | terceiro triplo buffer do Molde (a FUNDIÇÃO publica a mesma construção no do Agendador e no da UI; um leitor por buffer) | base 20 C3 |
| Carga do bloco, rolos ativos, duração do rolo, transporte | audio → UI | atômicos lock-free (escritor único, `is_always_lock_free`); carga = EMA de (tempo do bloco / n/fs), só medida com o editor aberto | base 20 C1 |
| Tema (Fósforo/Caderno) | UI ↔ estado | atômico no processor, salvo no bloco `ui` do CPHS ("CPUI", v3 desde o 05-08); não é parâmetro (ADR-022) | ADR-022, ADR-023 |
| Blocos para o Medidor (portador, saída, posição da imagem) | audio → Medidor | FIFO SPSC de pedaços de 256 amostras, descarte e contagem quando cheia; nada é enviado com o Medidor desligado | base 20 C5, C6; ADR-028 |
| ImageTable para o Medidor | FUNDIÇÃO → Medidor | segundo triplo buffer (a mesma construção publicada nos dois; um leitor por buffer) | base 20 C3; RT-24 |
| Números do Medidor (ρ₁, ρ₂, Margem p5, fração) | Medidor → UI | atômicos com seqlock (escritor único; leitor não RT repete se rasgar) | base 20 C1 |

`[medido]` FUNDIÇÃO implementada no plano 04-05 (`src/fundicao/README-Fundicao.md`):
- Os pedidos do audio thread vão por FIFO SPSC com política Coalescer e `bombear()` por bloco.
- Imagem e amostra fonte chegam por uma área de preparo com mutex disputada **só** por threads não RT (UI/estado ↔ FUNDIÇÃO).
- A thread acorda por polling de 5 ms, sem condition variable notificada do audio thread.
- Constrói depois de 50 ms sem pedido novo ou quando o pedido mais antigo espera 200 ms (mudança contínua).
- O molde Caos sai com t crescente (AC-Q6), então o Agendador não precisa ordenar.

`setStateInformation` pode concorrer com o `process` em alguns hosts (base 16 §4): desserializar em objeto imutável e publicar por ponteiro atômico; imagem e amostra vão para a FUNDIÇÃO.

## 6. Estado e versão

Blob com mágico "CPHS" e inteiro de esquema no início, e migradores encadeados (v0 = XML do APVTS por `copyXmlToBinary`); IDs de parâmetro estáveis (strings de `PARAMS.md`), nunca índices (base 16 §4). Imagem e amostra do usuário salvas como **float32 comprimido (gzip)**, a fonte inteira, para recarregar bit-exato (AC-F2); sem carga do usuário, só a marca "padrão" (`rosto64` e a amostra de teste embutidas) — ADR-023, formato em `src/plugin/Estado.h`. Limites: imagem fonte ≤ 4096² (FUNDIÇÃO), amostra ≤ 2^17 amostras (AMOSTRA_MAX). **[pendente]** limite prático de tamanho de estado por host.

`[medido]` (05-08, ADR-031): a imagem carregada pela UI chega à FUNDIÇÃO **já reduzida** a C × R (C ≤ 1024, R ∈ {64, 96, 128} ou R' das colunas demais), e é essa a "fonte" salva; a amostra, até 2^17 amostras na fs do arquivo (sem reamostrar). O bloco `ui` ("CPUI" v3) guarda também os nomes dos arquivos carregados (≤ 256 caracteres; só para mostrar) e o índice do **preset de fábrica** atual; v1 e v2 continuam legíveis. Presets = programas do `AudioProcessor` (7, `src/plugin/Presets.cpp`): aplicar leva cada parâmetro (menos `saida.bypass`) ao valor do preset ou ao padrão de PARAMS por `setValueNotifyingHost` na message thread e volta às fontes padrão; não há esquema novo do CPHS.

## 7. Formatos e licença

- `[fato]` JUCE 9.0.5 é a versão corrente (2026-11-02), dual AGPLv3/comercial; VST3 SDK é MIT desde 3.8.0 (base 21 §1–2, verificado em 2026-11-04).
- CLAP: `[fato]` não há suporte nativo do JUCE documentado na base; `clap-juce-extensions` é a via não oficial, MIT, com README declarando JUCE 6/7/8 (F8). Compatibilidade com JUCE 9 `[fato]` (spike S1, FONTES): compila em Linux e macOS; clap-validator 0.4.1 deu 27/44, com as 4 falhas ligadas a estado e parâmetros (fase 05). O CLAP segue condicionado à fase 06 (ADR-012).
- `[recomendação]` licença GPLv3, alinhada a BAQUE e à via JUCE AGPLv3 (base 21 §3.1); distribuição fechada exigiria licença comercial JUCE (base 21, nota JUCE). Decisão de Carlos (ADR-001).
- Dois alvos `[recomendação]`: **CIPHRA** (instrumento: áudio estéreo + MIDI out + sidechain opcional) e **CIPHRA-Q** (só MIDI: QUEDA sem áudio, para usar com samplers externos; AU tipo MIDI FX). `[fato]` (spike S3, FONTES): `IS_MIDI_EFFECT` vira AU `aumi`; o `aumu` com MIDI out é suportado pelo wrapper. A aceitação por host fica para teste em host (fases 05/06; ADR-003).
  `[medido]` (05-04, ADR-027): **CIPHRA-Q implementado**, segundo `juce_add_plugin` (Lavd/**CphQ**, `IS_MIDI_EFFECT`, VST3; AU no macOS). Roda só o QUEDA (Agendador + FUNDIÇÃO para o molde e a MESA), com 21 parâmetros (QUEDA, `saida.midi`, `saida.bypass`, `tinta.linhas`). O MIDI out é idêntico ao do Agendador do núcleo em qualquer tamanho de bloco e usa a mesma `SaidaMidi` do CIPHRA (orçamento de 2048 B, note-off em off + 1, pendentes liberados também em bypass). Mesmo formato de estado (ADR-023), sem amostra.
