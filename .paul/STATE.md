# STATE — CIPHRA

**Atualizado.** 2026-12-26 (**fase 05 concluída**: 05-08 fechado, cargas F4/F5 e presets; 199/199, TSan 0, RT da fase aprovado com S3); 2026-12-26 (05-07 fechado: LUPA ao vivo, PNG, arquivo; 186/186, TSan 0, RT aprovado; D11 aprovado); 2026-12-25 (05-06 fechado: editores E1/E6, temas, ROLO, medidores; 172/172, TSan 0, RT aprovado com S3; 05-05 fechado antes); antes, 2026-12-01: 05-01 a 05-04, 04-07 e gate M2.

## Posição no loop
- Milestone: **M3 — Beta fechado** · Fase: **05-plugin** (1 de 2 no M3), 8 planos (ADR-024): 05-01 a 05-06 ✅ (`PLAN ✓ → APPLY ✓ → UNIFY ✓`; SUMMARY do 05-06 em `phases/05-plugin/05-06-SUMMARY.md`; capturas aprovadas pelo Carlos em 2026-12-25). **05-07** (LUPA ao vivo, Exportar revelação PNG, LUPA sobre arquivo; AC-L1/L2) `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/05-plugin/05-07-SUMMARY.md`; capturas E2 e D11 aprovados pelo Carlos em 2026-12-26). **05-08** (cargas F4/F5 + presets de fábrica, AC-F3; ADR-031) `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/05-plugin/05-08-SUMMARY.md`; checkpoint aprovado pelo Carlos em 2026-12-26). **Fase 05 ✅ concluída em 2026-12-26** (8/8; RT da fase em `05-08-RT-REPORT.md`, aprovado com S3).
- Fase **06-qualidade** (2 de 2 no M3), 5 planos (4 aprovados pelo Carlos em 2026-12-26; o CLAP entrou no checkpoint do 06-01): 06-01 validadores e contratos → 06-02 benchmark AC-P1 → 06-03 AC-T6 e kit do beta → 06-04 CLAP + clap-validator → 06-05 hosts reais, validadores macOS/Windows e gate M3. **06-01** ✅ `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/06-qualidade/06-01-SUMMARY.md`): pluginval nível 10 e VST3 validator 4/4 no Linux; contratos de process; RT-21 (ADR-032 aceita), RT-26, RT-27 em parte. **06-02** ✅ `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/06-qualidade/06-02-SUMMARY.md`): CIPHRA_bench; AC-P1 aprovada pelo custo intrínseco (42,2–42,7 µs, 6,4 % do prazo; ADR-033, opção (c) do checkpoint); bruto 143,6–179,9 µs informativo, conferência em Linux nativo no 06-05. **06-03** ✅ `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/06-qualidade/06-03-SUMMARY.md`): AC-T6 normativo no plugin (quedas de ρ₁ 0,007 MP3 / 0,012 AAC 128k); presets C1/C2/C4 fechados ("Positivo lento", "Positivo"); kit do beta 0.9.0 (empacotar.sh, ZIP Linux com pluginval 10 SUCCESS, INSTALAR, licenças, USAGE v1.0). **06-04** ✅ `PLAN ✓ → APPLY ✓ → UNIFY ✓` (SUMMARY em `phases/06-qualidade/06-04-SUMMARY.md`): CLAP no CIPHRA e no CIPHRA-Q (cc.npiq.*, ADR-034); clap-validator 0.4.1 com 0 falhas nos dois, como alvo CTest (validadores 6/6); texto de parâmetro corrigido (teste `[clap]`); RT do wrapper aprovado com S3 (RT-33 S2 de terceiro → 06-05); ZIP com .clap; checkpoint aprovado pelo Carlos (CLAP fica no beta).
- **06-06** (distribuição pelo GitHub: CI 3 SOs, release por tag, docs EN/PT, issue forms, repositório público; ADR-035 proposta) `PLAN ✓ → APPLY ◐ → UNIFY ○` — Tasks 1–3 feitas (CI verde nos 3 SOs, run 52195015326; ensaio da Release verde; docs EN/PT; ADR-035 proposta); repositório público; `main` = `paul/06-06` (fast-forward a pedido do Carlos). Próximo: checkpoints human-verify e decisão da tag `v0.9.0-beta.1`.
- Loop do 06-05 (pausado até o 06-06 fechar): `PLAN ──▶ APPLY ──▶ UNIFY` `✓ ◐ ○` — APPLY do 06-05 em andamento: Task 1 ✓ (`aac91a4`: roteiro, hashes macOS/Windows, auval, analisador do AC-Q7; 214/214); parado no checkpoint humano (Carlos roda `docs/beta/ROTEIRO-06-05.md` no Mac, Windows e Linux nativo).
- Fase 04 (acoplamentos) ✅ concluída em 2026-12-01: 04-01 a 04-07 com `PLAN ✓ → APPLY ✓ → UNIFY ✓`. SUMMARYs em `phases/04-acoplamentos/04-0{1..7}-SUMMARY.md`; revisão RT da fase em `04-05-RT-REPORT.md` (aprovado com S3; o 04-07 não toca `process()`); Margem e escuta em `04-07-MARGEM.md`. Evidência só local (Linux 116/116, TSan local 116/116): CI parado. M1 e M2 completos.
- Fase 03 (golpe) ✅ concluída em 2026-11-06: 03-01, 03-02 e 03-03 com `PLAN ✓ → APPLY ✓ → UNIFY ✓`. SUMMARYs em `phases/03-golpe/03-0{1,2,3}-SUMMARY.md`; revisão RT da fase em `phases/03-golpe/03-03-RT-REPORT.md` (aprovado com S3). Evidência só local (Linux 80/80, TSan local 80/80): CI parado.
- Progresso: M2 [██████████] 100% (fases 03 e 04, 10 planos). **Gate M2 aprovado pelo Carlos em 2026-12-01 (ADR-021)**: AC-T4 ✓; AC-E1a reprova e AC-E1b detecta (16/16), e a tinta da Substituição padrão foi declarada audível; recalibração no M5. M3 [█████████░] 85% (fase 05 completa; fase 06: 4/5 planos).
- Fase 01 (queda) ✅ concluída em 2026-11-05: 01-01 e 01-02 com `PLAN ✓ → APPLY ✓ → UNIFY ✓`. SUMMARYs em `phases/01-queda/01-0{1,2}-SUMMARY.md`; revisão RT da fase em `phases/01-queda/01-02-RT-REPORT.md` (aprovado com S3).
- Fase 02 (tinta) ✅ concluída em 2026-11-06: 02-01 e 02-02 com `PLAN ✓ → APPLY ✓ → UNIFY ✓`. SUMMARYs em `phases/02-tinta/02-0{1,2}-SUMMARY.md`; revisão RT da fase em `phases/02-tinta/02-02-RT-REPORT.md` (aprovado com S3).
- Progresso: M1 [██████████] 100% (3/3 fases, 6/6 planos)
- Gate M1: AC-Q1–Q4, Q7, Q8 verdes em Linux/macOS (AC-Q7 contra host simulado); RT do QUEDA sem S1/S2. AC-T1, T2, T3 verdes (CI run 42167507080). Revisão RT da fase 02 aprovada com S3 (`02-02-RT-REPORT.md`, com o checklist do gate). **Gate M1 aprovado pelo Carlos em 2026-11-06**; issue 00-01 C2 fechada sem ADR.
- Próxima ação única: aprovar o PLAN do 06-06 e rodar `/paul:apply .paul/phases/06-qualidade/06-06-PLAN.md`. Depois, o roteiro do 06-05 usa os ZIPs da Release.

## Git
- Último commit da fase em `main`: `0ac1bb9` feat(05-plugin) (fast-forward de `paul/05-08` em 2026-12-26; local, sem push; sem CI). Antes: `d93cd21` feat(04-acoplamentos). `main` e as branches `paul/04-01` a `paul/05-08` estão no remoto (push de 2026-12-26). A fase 05 fica em branches encadeadas (`paul/05-01` → … → `paul/05-05`) até ser integrada em `main` por fast-forward.
- Fases anteriores: `d80aa3a` feat(03-golpe), `9938bad` feat(02-tinta), `c46b4c5` feat(01-queda), `de0ae24` feat(00-fundacao).

## Continuidade
- Última sessão: 2026-12-27 — PLAN do 06-05; antes, 2026-12-26 — 06-04 (PLAN + APPLY + UNIFY); antes, 06-03 (PLAN + APPLY + UNIFY); antes, 06-02 (PLAN + APPLY + UNIFY, ADR-033); antes, 06-01 (PLAN + APPLY + UNIFY); antes, 05-08 (PLAN + APPLY + UNIFY) e fechamento da fase 05; antes, 05-07 (PLAN + APPLY + UNIFY). Antes, 2026-12-25 — 05-05 (APPLY + UNIFY) e 05-06 (PLAN + APPLY + UNIFY). Antes, 2026-12-01 — 04-07, gate M2 (ADR-021), ADR-022 a 026, planos 05-01, 05-02 e 05-03 fechados; documentação revista (README com capturas geradas pelo plugin, USAGE v0.3).
- Parou em: PLAN do 06-06 criado (branch `paul/06-06`, a partir de `paul/06-05`); 06-05 pausado no checkpoint humano depois da Task 1.
- Próxima ação: receber as saídas do roteiro (retorno-06-05/<maquina>/) e seguir para a Task 2.
- Arquivo de retomada: `.paul/phases/06-qualidade/06-06-PLAN.md`; para o 06-05, `06-05-APPLY-LOG.md`.
- Contexto: venv Python em `~/.venvs/ciphra` (fora do repo; numpy 1.26.4, scipy 1.17.1, pyloudnorm 0.2.0; Pillow pelo matplotlib); `out/` fora do git; golden: restaurar `queda_caos_seed*` de HEAD ao regenerar e juntar o MANIFEST **preservando as notas** (`nota_*`); imagens do README: `xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs && python3 tools/docs/figuras.py`.
- Branch atual: `paul/06-05` (fase 05 integrada em `main`). Estratégia de git: uma branch por plano, `paul/<fase>-<plano>`; fase integrada em `main` por fast-forward.

## Métricas
| Plano | Duração | Tarefas |
|---|---|---|
| 00-01 | ~1h10 | 3/3 (2 com preocupações) |
| 00-02 | ~1h30 | 4/4 (1 com preocupações; 3 execuções de CI) |
| 01-01 | ~1h | 3/3 (1 checkpoint ADR-015) |
| 01-02 | ~45 min de APPLY + revisão do plano | 3/3 (RT-04 corrigido no APPLY; 2 execuções de CI) |
| 02-01 | ~2h (APPLY + CI) | 3/3 (2 desvios de limite do plano, D1/D2; 1 execução de CI) |
| 02-02 | ~1h30 | 3/3 (1 checkpoint: ADR-014 mantida; 1 execução de CI) |
| 03-01 | ~2h | 3/3 (1 checkpoint: aliasing = mitigar; 1 execução de CI) |
| 03-02 | ~1h30 | 2/2 (1 com preocupação: perda de agudos em pitch-up; CI não rodou) |
| 03-03 | ~2h | 3/3 (checkpoint ADR-016; emenda RT-12; TSan local; CI não rodou) |
| 04-01 | ~2h | 2/2 (desvios D1–D6 de critério e método; TSan local; CI não rodou) |
| 04-02 | ~1h30 | 2/2 (1 preocupação: realimentação externa; 2 decisões no UNIFY; CI não rodou) |
| 04-03 | ~2h | 3/3 (3 decisões no PLAN → ADR-018; RT-09 corrigido; CI não rodou) |
| 04-04 | ~1h30 | 2/2 (pendência de não monotonia fechada; 1 decisão no UNIFY; CI não rodou) |
| 04-05 | ~2h | 2/2 (2 correções de desenho na FUNDIÇÃO: coalescer e espera máxima; RT da fase aprovada com S3; CI não rodou) |
| 04-06 | ~2h | 3/3 (ADR-019; número de falsa reprovação corrigido no APPLY; reprodução real da página não verificada; CI não rodou) |
| 04-07 | ~2h de agente + escuta | 3/3 + checkpoint (AC-E1a reprova; AC-E1b 16/16; 2 correções no qualify; GstPEAQ compilado sem sudo; ADR-021 no UNIFY; CI não rodou) |
| 05-01 | ~3h | 3/3 (8 correções no qualify, 2 achadas por teste: UTF-8 e note-off; RT-18/19; TSan do plugin 0 avisos; CI não rodou) |
| 05-02 | ~3h | 3/3 + checkpoint (premissa do teto de Ē refutada pelo experimento → ADR-025; crossfade de abertura corrigido; TSan 0 avisos; CI não rodou) |
| 05-03 | ~4h (com documentação) | 3/3 (Task 2 junto da 1; avisarChaveNova acrescentado; 3 correções de teste; MANIFEST restaurado; README com capturas; CI não rodou) |
| 05-04 | ~3h | 3/3 (estado movido para o processor; errata "sem avisos" dos planos 05-01 a 05-03: 58 → 0; CI não rodou) |
| 05-05 | ~5h | 3/3 (8 desvios D1–D8; 3 correções de teste no qualify; janela 163 → 67 ms; RT-27/28 abertos, RT-29 corrigido; CI não rodou) |
| 05-06 | ~6h | 3/3 + checkpoint (13 desvios D1–D13; segfault de estáticos do JUCE no harness; valor do leitor de tela corrigido no UNIFY; RT-30 aberto, RT-31 corrigido; CI não rodou) |
| 05-07 | ~6h | 3/3 + checkpoint (13 desvios D1–D13; matriz em double; PNG próprio; D11 Contraste do topo aprovado; SIGSEGV único sob TSan não reproduzido; RT 0 achados; CI não rodou) |
| 05-08 | ~5h | 3/3 + checkpoint (9 desvios D1–D9; grande demais em 2048 px; presets sem ajuste de ganho; RT-32 corrigido; RT da fase aprovado com S3; CI não rodou) |
| 06-01 | ~5h | 3/3 + checkpoint (2 defeitos achados pelos validadores: estado VST3 e nome do programa; 6 desvios D1–D6; ADR-032; CLAP entra; RT aprovado com S3; CI não rodou) |
| 06-02 | ~1h | 3/3 + checkpoint (1 DONE_WITH_CONCERNS: bruto instável no WSL2, classificado spec; custo intrínseco; ADR-033) |
| 06-03 | ~3h | 3/3 + checkpoint (1 DONE_WITH_CONCERNS: Véu −12 dB = padrão, resolvido no checkpoint; 6 desvios D1–D6; pluginval 10 no ZIP; CI não rodou) |
| 06-04 | ~3h | 3/3 + checkpoint (param-conversions achado pelo validador e Duração L pelo teste, ambos code; 5 desvios D1–D5; RT-33 S2 de terceiro; CI não rodou) |

## Decisões acumuladas
Ver `docs/DECISIONS.md`. Propostas: 007. Aceitas: 001, 002, 003, 004, 005, 006, 008, 009, 010, 011, 012 (condicionada; clap-validator passa no Linux, 06-04), 013, 014 (no Positivo), 015, 016, 017, 018, 019, 020 (com emenda do 04-07), 021, 022, 023, 024, 025, 026, 027, 028, 029, 030, 031, 032, 033, 034.

| Decisão | Fase | Impacto |
|---|---|---|
| 2026-11-05: ADR-001 GPLv3 (LICENSE com o texto oficial) | 00-02 | Fontes e dependências precisam ser compatíveis com a GPLv3 |
| 2026-11-05: ADR-002 nome CIPHRA, códigos Lavd/Cphr | 00-02 | Busca formal de marca antes do release público |
| 2026-11-05: ADR-003 dois alvos (CIPHRA + CIPHRA-Q) | 00-02 | 2º `juce_add_plugin` com `IS_MIDI_EFFECT` na fase 01/05 |
| 2026-11-05: ADR-012 CLAP condicionado ao clap-validator na fase 06 | 00-02 | CLAP entra no build na fase 05 |
| 2026-11-05: ADR-015 AC-Q1 = k_max + 1 golpes | 01-01 | Testes de contagem usam ⌊x⌋ + 2 |
| 2026-11-05: AC-Q2 sem descarte e com BPM constante | 01-02 | Degrau de BPM e descarte testados no AC-Q7/R3a |
| 2026-11-05: fasor da TINTA em double, renormalizado por bloco (float −46,9 dB) | 02-01 | Custo 0,7 ns/linha/amostra |
| 2026-11-05: Nyquist da CHAVE = f_{R−1} + δ/2 < fs/2 | 02-01 | UI recusa CHAVE com código AcimaDeNyquist |
| 2026-11-06: gate M1 aprovado (Carlos) | 02 | M2 liberado |
| 2026-11-06: issue 00-01 C2 fechada sem ADR: triplo buffer "o mais novo vence" vale para estado (Molde, ImageTable); fluxos usam FIFO SPSC | 02 | Sem mudança no AC |
| 2026-11-06: aliasing do GOLPE — mitigar (Carlos): níveis por oitava pré-filtrados, escolhidos no disparo; fonte 2× se a memória permitir | 03-01 | Amostra vira estrutura de níveis no 03-02; limiar proposto: dobra ≤ −60 dBFS, SAR ≥ 40 dB até 10 kHz |
| 2026-11-06: níveis por oitava a 8 × o corte, escolha pela dobra audível, AMOSTRA_MAX = 2^17 | 03-02 | Amostra ≈ 2,9 MB por slot; perda de agudos em pitch-up a escutar na fase 04 |
| 2026-11-06: ADR-016 (Carlos): corte por oitavas na curva da velocity; ganho linear em v·Peso; início = atraso causal U[0, var]; troca de Amostra com fade de 1 ms e atualizar() com pool vazio | 03-03 | `TriploBuffer::temNovo()` em comum/; SPEC §3.6 atualizada |
| 2026-11-06: emenda da ADR-016 (Carlos, RT-12): golpes durante a troca de Amostra são descartados e contados | 03-03 | Troca em ≤ 1 ms + 1 bloco |
| 2026-11-06: ADR-014 mantida (fases pseudoaleatórias; Schroeder sem ganho de pico com imagem real) | 02-02 | ρ₂ com Schroeder (−0,05) a remedir com portador na fase 04 |
| 2026-11-06: BP com Q = f_r/B (banda do protótipo analógico; a bilinear alarga até 4,7 %); anti-denormal por limiar 1e-30 por bloco; AC-RT4 julgado por contagem de subnormais | 04-01 | Substituição (04-02) herda o banco; tempo de bloco só no AC-P1 |
| 2026-11-06: Ē da Substituição causal (sosfilt de butter(2, δ/4)); filtfilt da referência não é realizável. [medido] causal ρ₁ 0,807 / ρ₂ 0,442 / ΔE −2,11 dB × filtfilt 0,810 / 0,452 / −2,12 | 04-02 (plano) | Oráculo causal novo; AC-T4 julgado no C++ |
| 2026-11-06: ADR-017 (Carlos): fases de Schroeder φ_r = −π·r(r−1)/R no modo Substituição (ρ₂ 0,442 → 0,369 sob portador, ρ₁ igual); ADR-014 segue no Positivo | 04-02 | Fases da ImageTable por modo; golden da Substituição regenerado no 04-03 |
| 2026-11-06: realimentação externa da Substituição diverge → teto de Ē relativo à energia de entrada na banda (Carlos) | 04-02 | Plano na fase 05 |
| 2026-11-06: VÉU causal (butter(4, banda) + LP δ/4; RMS_tinta global analítico na ImageTable); PINCEL = (1 − p)·E_lento(0,1 Hz) + p·E_rápido(δ/4), só no Positivo; troca de modo por crossfade de 50 ms com banco BP compartilhado e aquecido entre Entalhe e Substituição (Carlos, PLAN do 04-03) | 04-03 | ADR-018 no APPLY; [medido] VÉU causal p = 1 a ≤ 0,04 da SPEC §4.5 |
| 2026-11-06: AC-Q6 "≥ 5 golpes" vale nas sementes do golden; sem ADR de parada (Carlos, UNIFY do 04-04) | 04-04 | Golpes curtos em sementes quaisquer são físicos (1/200 com β = 0,5) |
| 2026-11-07: FUNDIÇÃO com FIFO coalescer + bombear() por bloco e espera máxima de 200 ms além do debounce de 50 ms [recomendação] | 04-05 | Adaptador (fase 05) chama bombear() por bloco (RT-17) |
| 2026-11-07: AC-E1 por ADR-019 (Carlos): binomial por ouvinte a α = 0,01 (14/16, Bonferroni) + agregado de 80 a 0,05 (48/80). Falsa reprovação: 17,8 % → 5,3 % (exato; o ~1 % citado no PLAN era só a parte por ouvinte) | 04-06 | ACCEPTANCE AC-E1 muda pela ADR |
| 2026-11-07: escuta por página ABX local (HTML autocontido, Web Audio, JSON) (Carlos) | 04-06 | tools/escuta |
| 2026-11-30: ADR-020 (Carlos): beta fechado por convite sem avaliação por terceiros; gate M2 = AC-T4 + AC-E1a (Margem de mascaramento) + AC-E1b (escuta cega do Carlos, informativa); AC-E1 com ≥ 5 ouvintes → gate M5 (release público); sem notarização no beta (sem conta Apple Developer); funções do beta: LUPA sobre arquivo, PNG da LUPA, medidor ao vivo, presets | replanejamento | Plano 04-07; M3 renomeado; M5 novo; VOCABULARIO v1.1 |
| 2026-11-30: PLAN do 04-07 (Carlos): só oráculo Python (C++ na fase 05); NMR do PEAQ básico (Kabal 2003) com variantes M (magnitude) e C (complexa); AC-E1a = 0 quadros com NMR > 1,5 dB na pior variante (único limiar com fonte, Kabal eq. 118), fixado antes de medir; calibração 92 dB SPL ±10 dB; controles negativo e positivo; escuta cega como checkpoint no fim do APPLY | 04-07 | Emenda da ADR-020 no APPLY |
| 2026-12-01: ADR-021 (Carlos, UNIFY do 04-07): gate M2 aprovado com a Substituição padrão audível (AC-E1a reprova; AC-E1b 16/16); "oculta" vale para a imagem (ρ₂), não para o som; recalibração e AC-E1 com testers no M5 | 04-07 | USAGE declara; medidor mostra a Margem; M3 liberado |
| 2026-12-01: ADR-022 (Carlos): tema B (Fósforo) padrão + A (Caderno); "Contraste" no lugar de "Piso" na LUPA; vista da LUPA e tema como estado de UI (fora do APVTS); fase 05 com o áudio primeiro (05-01 a 05-06) | 05 | VOCABULARIO v1.2 no 05-04; PARAMS sem mudança |
| 2026-12-01: ADR-023 (Carlos, PLAN do 05-01): estado v1 "CPHS" com fontes em float32 gzip (bit-exato, AC-F2) e padrões embutidos (rosto64, amostra de teste); note-off em off+1 absoluto e orçamento MIDI de 2048 B fixos [recomendação] | 05-01 | SPEC §6; RT-21 (Standalone) na fase 06 |
| 2026-12-01: ADR-024 (Carlos): fase 05 em 8 planos (portador; tempo da tinta; CIPHRA-Q+MIDI; Margem; UI; LUPA; presets); sidechain ouvido como portador (Ambos = soma); coluna no compasso do host com relógio interno sem host; NOTA_TRANSPORTE = 36, BPM sem host = 120 | 05 | Lacunas da SPEC §3.5 fechadas (aplicar no 05-04) |
| 2026-12-01: ADR-025 (Carlos, checkpoint do 05-02): sem teto de Ē; guarda de segurança (+18 dBFS ou não finito → silêncio + reset da TINTA); realimentação acima de −3 dB documentada como divergente; correção do banco (|1 − ΣH| ≤ 0 dB) no M5 | 05-02 | USAGE; SPEC §4.4; M5 |
| 2026-12-01: ADR-026 (Carlos): fora da imagem sem tinta (fade de 50 ms); com host, posição presa à timeline (mudar c salta com rampa); sem host, relógio interno que integra c; saltos e troca de CHAVE pela rampa do ganho de tinta (25 ms + 25 ms) | 05-03 | SPEC §4.3; golden antigos inalterados |
| 2026-12-01: ADR-027 (Carlos): CIPHRA-Q com código CphQ e produto "CIPHRA-Q", 21 parâmetros (QUEDA + saida.midi + saida.bypass + tinta.linhas); avisos dos headers do núcleo corrigidos no núcleo (sem SYSTEM) | 05-04 | Segundo juce_add_plugin; código fixo daqui em diante |
| 2026-12-01: ADR-028 (Carlos): medidor ao vivo com janela deslizante de 8 s (a cada 0,5 s); Margem como p5 + % perturbado (pior variante); thread própria ligada com o editor | 05-05 | AC-L3 |
| 2026-12-25: ADR-029 (Carlos, PLAN do 05-06): ROLO no 05-06; fontes embutidas após verificar a OFL (5 famílias OFL 1.1); Margem como 3.º medidor ao lado de ρ₁/ρ₂; editor do Q no 05-06; VOCABULARIO v1.2 | 05-06 | Capturas aprovadas no checkpoint (2026-12-25) |
| 2026-12-25: PLAN do 05-07 (Carlos): cargas F4/F5 → 05-08 com presets; LUPA sobre arquivo recusa fs ≠ 48 kHz; PNG 8 bits cinza + tEXt; anel da LUPA de 64 s | 05-07 | ADR-030 no APPLY; AC-L2 sem [pendente] |
| 2026-12-26: D11 (Carlos, checkpoint do 05-07): Contraste da LUPA contado do topo da vista; PNG com `CIPHRA:topo_db`; padrão −60 dB | 05-07 | SPEC §4.7; AC-L1 inalterado |
| 2026-12-26: checkpoint do 05-08 aprovado (Carlos) com os presets como estão; Véu baixo (ρ₁ 0,04) e o nome "Positivo legível" (ρ₂ > ρ₁) ficam pendentes | 05-08 | Pendências C1/C2 |
| 2026-12-26: checkpoint do 06-02 (Carlos): opção (c), ADR-033 — AC-P1 julgada pelo custo intrínseco (mínimo por bloco em ≥ 5 repetições); bruto informativo, conferido em Linux nativo no 06-05; núcleo de referência = Ryzen 9 9900X3D em WSL2 | 06-02 | AC-P1 aprovada (42,2–42,7 µs); ACCEPTANCE emendada |
| 2026-12-28: checkpoint de decisão do 06-06 (Carlos): **publicar** — ADR-035 aceita; tag `v0.9.0-beta.1` → Release prerelease com os 3 ZIPs | 06-06 | Beta aberto a quem tiver o link (emenda da ADR-020) |
| 2026-12-27: durante o APPLY do 06-06 (Carlos): repositório tornado público por ele; autorizou as configurações (rótulos beta/host/impressao, Wiki desligada, aprovação de workflows de fork para todos os externos, ruleset em `main`) e o fast-forward de `main` para `paul/06-06` antes do fim do plano, para a documentação nova (README com capturas) valer na página pública | 06-06 | Desvio: `main` recebe a fase 06 (06-01…06-06 parcial) antes do gate M3 e do CI verde nos 3 SOs |
| 2026-12-27: PLAN do 06-06 (Carlos): repositório público; sem assinatura; docs do tester em EN e PT; plano novo 06-06 com o 06-05 pausado; CI volta a rodar (run 52059850309: Linux 213/214, macOS 212/214) | 06-06 | ADR-035 proposta (emenda ADR-020); CI e Release no gate M3 |
| 2026-12-27: PLAN do 06-05 (Carlos): máquinas Mac Apple Silicon, PC Windows e Linux nativo; AC-Q7 em Ableton Live + Reaper (avaliação) + GarageBand; builds locais pelo roteiro (CI não é pré-requisito) | 06-05 | Roteiro + analisador do AC-Q7; gate M3 no fim |
| 2026-12-26: checkpoint do 06-04 (Carlos): aprovado — CLAP fica no beta (clap-validator 0 falhas no Linux; ADR-012 cumprida), RT-33 do wrapper como pendência do 06-05 | 06-04 | CLAP no ZIP; macOS/Windows e host real no 06-05 |
| 2026-12-26: PLAN do 06-04 (Carlos): IDs CLAP cc.npiq.ciphra / cc.npiq.ciphra-q; features CIPHRA = instrument, drum-machine, stereo; CIPHRA-Q = note-effect | 06-04 | ADR-034 no APPLY |
| 2026-12-26: checkpoint do 06-03 (Carlos): C1 opção (a), "Véu baixo" vira o preset "Positivo" (VÉU −12 dB = padrão de PARAMS) | 06-03 | Tabela de presets no USAGE |
| 2026-12-26: PLAN do 06-03 (Carlos): beta 0.9.0; presets C1/C2 ajustados no 06-03 (Véu baixo ρ₁ ≥ 0,3, "Positivo lento"); kit = script + ZIP Linux, macOS/Windows no 06-05 | 06-03 | Versão no CMake; tabela de presets remedida |
| 2026-12-26: checkpoint do 06-01 aprovado (Carlos): ADR-032 aceita (Standalone sem MIDI out); CLAP entra no beta, em plano próprio com clap-validator (06-04; hosts reais e gate viram 06-05; ADR-012: se não passar, sai da v1) | 06-01 | ROADMAP com 5 planos |
| 2026-12-26: PLAN do 05-08 (Carlos): amostra até 2^17 amostras (2,73 s a 48 kHz; canvas diz 10 s); aviso de portador fraco < 2 % [recomendação]; presets só de fábrica como programas do JUCE; amostra em qualquer fs sem reamostrar; luminância BT.709; recorte define tinta.linhas | 05-08 | ADR-031 no APPLY |
| 2026-11-05: R3a B = ⌊2048/18⌋ = 113 golpes/bloco, descarta o mais novo e conta | 01-02 | Adaptador deriva B dos bytes e desconta o MIDI de entrada |

## Decisões pendentes (Carlos)
- ADR-007 objetivo da GRAVURA.
- Busca formal de marca CIPHRA (USPTO/EUIPO/INPI) antes do release público (gate M5, ADR-020).

## Bloqueios
- ✓ **Resolvido no 06-06 [medido 2026-12-27]:** CI verde em ubuntu-22.04, macos-15 e windows-2022 com validadores (run 52195015326) e ensaio da Release verde nos 3 SOs (run 52185807677); rodadas em `06-06-RESULTADOS.md`. Histórico: o CI voltou a rodar em 2026-12-27 (run 52059850309). Histórico: **CI do GitHub Actions em `startup_failure` desde 2026-11-06 (`b4db33c`)**, em qualquer ref e com o workflow sem mudança. Hipótese: limite de minutos/gasto da conta (não verificado; a API de billing pede o escopo `user`). Até resolver, macOS e o TSan do CI ficam sem evidência para a fase 03 inteira (TSan local 80/80); o `main` recebeu a fase 03 sem CI.

## Pendências de verificação (resolver na fase indicada; nunca afirmar antes)
| Pendência | Fase |
|---|---|
| ✓ S1: clap-juce-extensions compila com JUCE 9.0.5; no 06-04 (commit b37119e) clap-validator 0 falhas nos dois alvos no Linux | 06-04 |
| ✓ S2: `addEvent` não realoca dentro da capacidade; o wrapper reserva 2048 B → orçamento de bytes de MIDI out por bloco na fase 01 | 01 |
| ✓ S3: `IS_MIDI_EFFECT` → AU `aumi`; `aumu` com MIDI out é suportado pelo wrapper. Aceitação de cada host: teste em host | 05/06 |
| ✓ S4: `PositionInfo` bate com F7, exceto `getIsPlaying/Recording/Looping`, que devolvem `bool` | — |
| ✓ Termos de UI fora do vocabulário → VOCABULARIO v1.2 (ADR-029, 2026-12-25) | 05-06 |
| ✓ Licenças das fontes da UI: SIL OFL 1.1 nas cinco (FONTES, ADR-029) | 05-06 |
| Limiar de alerta da Ocultação no medidor (sem fonte) [pendente]; custo de `getHighResolutionTicks` no Windows/macOS (RT-30); leitor de tela real (NVDA/VoiceOver) e pluginval com o editor | 06 |
| ✓ Indicador CHAVE "ativo" sem uso no cabeçalho; Legibilidade "nesta lente" (05-07 Task 1) | — |
| ✓ Moldes Caos não monotônicos em e_base: caos + MESA (β = 0,5); estatística monotônica; nota na SPEC §3.2 (04-04). ≥ 5 golpes só nas sementes do golden (Carlos) | 04 |
| Licenças Eigen, pocketfft, LTFAT/PHASERET | 07 |
| ✓ Fases de Schroeder: fórmula por fontes secundárias (FONTES); texto integral de Schroeder 1970 não lido (paywall). ADR-014 mantida | 02 |
| ✓ ρ₂ com fases de Schroeder sob portador: 0,369 contra 0,442 (−0,073), ρ₁ igual (04-02) → ADR-017 aceita; implementar no 04-03 | 04 |
| ✓ Protocolo ABX (fonte): `docs/escuta/PROTOCOLO-AC-E1.md` (BS.1116-3 lida; Clark 1982 e Leventhal 1986 só resumo) | 04 |
| ✓ Página ABX: reprodução real verificada pelo Carlos em 2026-12-01 (navegador no Windows, VOLT 2, DT 990 PRO); Safari não testado | 04-07 |
| AC-E1: escuta com ≥ 5 beta testers e registro do resultado (ADR-020) | gate M5 |
| ✓ AC-E1a medido (04-07): REPROVA; AC-E1b 16/16 → ADR-021: gate M2 aprovado com a tinta audível | 04-07 |
| Recalibração da tinta para reduzir a audibilidade (B, R, banda, modo, Substituição parcial), medida pelo `mascaramento_ref.py` (ADR-021), junto da correção do banco (+2,71 dB na borda, ADR-025; medir com `realimentacao_ref.py`) | M5 |
| ✓ Porta da Margem de mascaramento para C++ (05-05: `src/core/analise/Margem`, |Δ| ~1e-13 dB contra o oráculo; Medidor ao vivo, AC-L3) | 05 |
| Margem do Medidor só a 48 kHz (Kabal §2.1): reamostrar noutra fs [pendente] (a UI mostra "só a 48 kHz"); ✓ troca de CHAVE: a UI mostra "medindo" até a janela publicada terminar 8 s depois (05-06) | 06 |
| ✓ RT-27 fechado em parte no 06-01 (zeramento saiu; cópia de 2 KB para o anel da FIFO fica: API no núcleo); RT-28 (numeros() com seqlock: nunca no audio thread; S3) aberto | 06 |
| ✓ DAWs para o AC-Q7: Ableton Live, Reaper (avaliação), GarageBand (Carlos, PLAN do 06-05) | 06-05 |
| ✓ AC-L2: arquivo com fs ≠ 48 kHz → recusa (ADR-030; ACCEPTANCE emendado no 05-07) | — |
| ✓ Contraste da LUPA contado do topo da vista (D11): aprovado pelo Carlos em 2026-12-26 | — |
| Rosto pouco legível na LUPA sob o patch padrão (faixas dos golpes dominam; D12 do 05-07) → recalibração | M5 |
| SIGSEGV único sob TSan no teste de recusas do 05-07 (sem reprodução em 5 rodadas) | 06 |
| Tamanho máximo de janela em Sonic Visualiser/Audacity | 06 |
| ✓ Presets C1/C2/C4 fechados no 06-03 ("Positivo" com VÉU padrão, ρ₁ 0,37; "Positivo lento"; zona da TINTA quebra o nome em linhas) | 06-03 |
| RT-32 (atômico de 64 bits sem static_assert) corrigido no 05-08 | ✓ |
| ✓ Nota dos golpes do gatilho Transporte = 36 e BPM sem host = 120 (ADR-024), aplicados no código e nos documentos (05-04) | 05-04 |
| ✓ RT-02, RT-05, RT-06, RT-07, RT-10, RT-13, RT-14, RT-16, RT-17 fechados no adaptador (05-01-RT-REPORT) | 05-01 |
| ✓ RT-20 (05-04: note-offs liberados em bypass) e avisos de compilação (05-04: 0 avisos; errata dos planos 05-01 a 05-03) | 05-04 |
| ✓ RT-26 fechado no 06-01 (CIPHRA-Q 14,87 → 3,34 MB) | 06 |
| ✓ RT-21 (Standalone: MidiBuffer não reservado pelo JUCE): MIDI out desligado no Standalone (ADR-032, aceita no checkpoint do 06-01) | 06 |
| RT-33 (S2, wrapper CLAP): sysex de entrada e entrada acima de 2048 B alocam no clap-juce-extensions; conferir em host real e relatar ao projeto [pendente] | 06-05 |
| CLAP no macOS/Windows (build, clap-validator com hash fixado) e num host CLAP real (Bitwig/Reaper) | 06-05 |
| Sidechain com ponteiro nulo de verdade (base 20 B5): inalcançável no processBlock (D3 do 06-01); conferir em host real [pendente] | 06-05 |
| Conferência da ADR-033: p99,9 bruto do caso AC-P1 num Linux sem hipervisor; se reprovar com o intrínseco aprovando, volta ao Carlos antes do gate M3 | 06-05 |
| Kit do beta macOS/Windows: pacotes, AU, `xattr` de quarentena, aviso do Windows, modo 777 no ZIP (06-03 D5) [pendente] | 06-05 |
| Licenças libpng-2.0, MIT-Modern-Variant (HarfBuzz) e OFL 1.1 na lista da FSF (página lida truncada no 06-03) [pendente] | M5 |
| RT-10 (estado do 1 polo subnormal em cauda longa: FTZ no adaptador); RT-11 fechado (ADR-016); RT-12 fechado (emenda da ADR-016: descarta golpes durante a troca); RT-13 (setParametros/ligarAmostras do pool no audio thread) | 03/05 |
| ✓ RT-07 (05-01), RT-08 (05-03: rampa de tinta); ✓ RT-09 corrigido no 04-03 | 05 |
| ✓ RT-14 (05-01), RT-15 (05-03: troca com o ganho de tinta em 0); RT-25 aberto (CHAVE nova sem aviso cai no caminho antigo) | 05 |
| RT-16 (setters da tinta::Escrita no audio thread, como RT-07/RT-14) | 05 |
| RT-17 (Fundicao::pedir*/bombear: produtor único = audio thread; bombear() uma vez por bloco no adaptador) | 05 |
| Espera máxima de 200 ms da FUNDIÇÃO sob mudança contínua [recomendação] | 05 |
| E_lento do PINCEL em 0,1 Hz [recomendação] e partida fria Positivo → BP (~200 ms até −45 dB): escuta exploratória do Carlos (notas não fornecidas no 04-07) | 05 |
| ✓ Realimentação externa (04-02 C1): causa estrutural medida (+2,71 dB na borda); guarda de segurança no adaptador (ADR-025); correção do banco no M5 | 05-02 → M5 |
| ✓ Mudança de c: relógio interno contínuo; com host, salto com rampa; âncora `tinta.inicio`/`tinta.loop` (05-03, ADR-026); BPM variável dentro do trecho usa o BPM do bloco [pendente] | 05-03 |
| ✓ Fonte da Hermite de 4 pontos: Niemitalo 2001 §6.4, lida (FONTES) | 03 |
| ✓ Lacunas da SPEC §3.6 fechadas pela ADR-016 (Carlos, 2026-11-06) | 03 |
| Perda de agudos em pitch-up pelos níveis de oitava (+12 st: −6 dB em 12 kHz): escuta exploratória do Carlos (`explora_pitch12.wav`; notas não fornecidas no 04-07); meia oitava se incomodar | 05 |
| Fade final da Amostra sem decaimento (README-Golpe): a FUNDIÇÃO ainda não aplica | 05 |
| ✓ Molde Caos ordenado por t: moldeCaos produz t crescente (AC-Q6); FUNDIÇÃO publica direto (04-05) | 04 |

## Issues adiadas
| Issue | Origem | Esforço | Revisitar |
|---|---|---|---|
| Contagem de alocações em builds com sanitizer | 00-01 C1 | S | Fase 06 |
| `TriploBuffer::prepare` como contrato (RT-02; RT-03 fechado na fase 01) | 00-01 revisão RT | S | Fase 05 (adaptador) |
