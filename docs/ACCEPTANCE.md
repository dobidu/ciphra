# CIPHRA — Critérios de aceitação

**Escopo.** Definição de "pronto" para todo o projeto, em formato Given/When/Then (padrão PAUL). Cada PLAN.md referencia estes IDs. Números marcados `[ref]` vêm da referência Python (`reference/out/*.json`, 2026-11-04); os marcados `[meta]` são hipóteses de pesquisa e podem ser revistos por ADR no gate do milestone.
**Tolerâncias** seguem base 17 §2: nunca bit-exato entre plataformas; bit-exato só na mesma plataforma/flags.

## QUEDA
- **AC-Q1 Forma fechada.** Given modo Plana, e ∈ {0,3; 0,8; 0,95}, L ∈ {0,25; 1; 2} s, fs ∈ {44,1; 48; 96} kHz, When o molde é agendado, Then cada golpe k ocorre em round(L(1−e^k)·fs) ± 1 amostra e o número de golpes é k_max + 1 = ⌊ln(Δt_min/(L(1−e)))/ln e⌋ + 2, limitado a [1, 256] (k_max = índice do último golpe, SPEC §3.1; corrigido pela ADR-015).
- **AC-Q2 Independência de bloco.** Given qualquer configuração, When o mesmo trecho é processado em blocos de 1, 7, 64, 512 e 4096 amostras, Then a lista (offset absoluto, nota, velocity) do MIDI out é idêntica (base 17 §3, item 5).
- **AC-Q3 Inversão.** Given Inverter = on e gatilho por nota em T, When o rolo toca, Then o último golpe cai em T + L ± 1 amostra e os intervalos são o espelho dos do rolo direto.
- **AC-Q4 Quantização.** Given q = 1, Then todo golpe está numa posição de grade; Given q ∈ [0,1] qualquer, Then os golpes são estritamente crescentes e nenhum par dista menos que Δt_min.
- **AC-Q5 Caos vs referência.** Given semente, imagem e parâmetros fixos, When o molde Caos é gerado em C++ (double), Then o número de golpes é igual ao de `queda_ref.py` e |t_norm,C++ − t_norm,ref| ≤ 1e-6 para todo golpe.
- **AC-Q6 Regressões de física.** Given imagem-degrau (colunas 8–23 de 32 acesas), When o molde Caos é gerado com e_base ∈ {0,85; 0,95; 0,97}, Then nenhum golpe tem velocidade de saída apontando para dentro do piso e o molde não termina antes de 5 golpes [ref: 7–58 golpes].
- **AC-Q7 Transporte.** Given loop do host de 1 compasso e rolo atravessando o ponto de loop, When o host volta ao início, Then não há golpe duplicado, preso ou disparado em rajada; os golpes do rolo seguinte começam no PPQ correto.
- **AC-Q8 Velocity.** Then o mapeamento é monotônico não crescente em k e fica em [1, 127].

## TINTA
- **AC-T1 Linhas em bins.** Then |f_r − (k₀+m·r)·48000/N1| < 1e-9 Hz (double) e δ está na janela viável da SPEC §4.2; a UI recusa (m, N1) fora dela.
- **AC-T2 Legibilidade isolada.** Given imagem de teste `rosto(64)`, modo Positivo sem portador, When a saída é analisada com a CHAVE, Then ρ₁ ≥ 0,98 [ref 0,994].
- **AC-T3 Fidelidade C++ ↔ referência.** Given o mesmo cenário de AC-T2, Then o erro RMS entre a saída C++ (float) e `tinta_ref.py` ≤ −80 dB relativo ao RMS da tinta, em 16 s.
- **AC-T4 Substituição (padrão).** Given portador de rolos planos e = 0,8, B = 4 Hz, c = 2 col/s, Then ρ₁ ≥ 0,78, ρ₂ ≤ 0,50 e |ΔE banda| ≤ 3 dB [ref 0,815 / 0,459 / −2,17 dB].
- **AC-T5 Lossless.** Given exportação FLAC, Then ρ₁ do arquivo decodificado = ρ₁ do render ± 0,001.
- **AC-T6 Lossy (informativo no M2, normativo no M3).** Given Substituição padrão codificada em MP3 128k e AAC 128k, Then a queda de ρ₁ é registrada; meta ≤ 0,05 [meta].
- **AC-T7 Meta de pesquisa (gate M4).** ρ₁ ≥ 0,85 com ρ₂ ≤ 0,30 e |ΔE banda| ≤ 3 dB [meta].

## Escuta (T6, base 17 §1)
- **AC-E1 Inaudibilidade da tinta (gate M2).** Given pares (portador puro, portador + Substituição padrão) nivelados por loudness, When ≥ 5 ouvintes fazem ABX com ≥ 16 tentativas cada, Then nenhum ouvinte distingue com p < 0,01 (teste binomial unilateral exato; 14/16 acertos; Bonferroni α = 0,05/5) **e** o teste agregado sobre todas as tentativas não rejeita com p < 0,05; o poder contra taxas reais de 0,7 e 0,8 é registrado (ADR-019, 2026-11-07). Resultado negativo não reprova o projeto: aciona ADR para recalibrar B, R ou banda. Protocolo: `docs/escuta/PROTOCOLO-AC-E1.md` (ABX de Clark 1982; condições de ITU-R BS.1116-3; loudness ITU-R BS.1770).

## Real-time safety e formato
- **AC-RT1** Zero alocações em `process` em todos os modos (contador de `operator new`, base 17 §4).
- **AC-RT2** `process` com 0 amostras e buffers nulos não quebra; in-place = out-of-place (base 20 B3, B4).
- **AC-RT3** Nenhum lock, I/O ou chamada bloqueante no call graph do `process` (relatório `rt-safety-reviewer` com veredito "aprovado" ou "aprovado com S3").
- **AC-RT4** Silêncio por 60 s após impulso: tempo por bloco estável com FTZ ligado e desligado (base 20 D2; denormais nos BP de alto Q).
- **AC-F1** pluginval nível 10 passa em VST3 e AU (macOS) e VST3 (Windows/Linux); auval passa; VST3 validator passa; clap-validator passa se CLAP for habilitado (base 17 §5).
- **AC-F2** Estado: salvar → recarregar → saída idêntica (bit-exata na mesma plataforma), inclusive imagem e amostra; estado de versão anterior migra.

## Desempenho
- **AC-P1** Pior caso p99,9 do tempo por bloco ≤ 25 % do prazo do bloco a 96 kHz, bloco de 64, configuração máxima (R = 128, 4 rolos a Δt_min, 32 vozes, Substituição), num núcleo de referência a declarar em `TESTING.md`.
