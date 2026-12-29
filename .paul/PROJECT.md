# PROJECT — CIPHRA

**Tipo.** Software (plugin de áudio C++20/JUCE 9.0.5; VST3, AU, CLAP condicionado (ADR-012), Standalone). **Licença.** GPLv3 (ADR-001). **Repositório.** github.com/dobidu/ciphra (público desde 2026-12-27, ADR-035; Releases em /releases).
**Dono.** Carlos Eduardo Batista (CI/UFPB, LAViD). **Criado em.** 2026-11-04.
**Documentos normativos.** `docs/VOCABULARIO.md` (congelado) · `docs/SPEC.md` · `docs/PARAMS.md` · `docs/ACCEPTANCE.md` · `docs/DECISIONS.md` · `docs/FONTES.md`. UI/UX: `docs/ui/README.md` (proposta Claude Design, snapshot em `docs/ui/canvas/`).

## Problema
Rolos de "drill" costumam ser programados nota a nota e soam como metralhadora quando vêm de subdivisão de grade. Imagens em espectrograma são um truque conhecido, mas aparecem para qualquer um que abra um analisador. Não há ferramenta que una as duas coisas numa obra: ritmo com gravidade **e** uma camada visual que só existe para quem usa a chave certa.

## Visão
Um instrumento em que um corpo que quica gera os rolos (QUEDA), o som desses golpes (GOLPE) é o portador, e uma imagem é escrita nas faixas estreitas desse portador (TINTA), legível só com a CHAVE (N1 = 16384 a 48 kHz). A imagem também é a mesa em que o corpo quica (MESA) e o rolo é o pincel que a pinta (PINCEL).

## Usuários
Carlos (dobidu) em produção e live; produtores de IDM/eletrônica experimental; uso didático no LAViD (incerteza tempo-frequência tornada audível e visível).

## Requisitos
| ID | Requisito | Critério |
|---|---|---|
| R1 | Rolos por física com superfície Plana (forma fechada) e Caos (eventos), duração L sincronizada ao host | AC-Q1, AC-Q5 |
| R2 | Agendamento sample-accurate, independente de tamanho de bloco, com inversão e quantização morfável | AC-Q2–Q4, AC-Q7 |
| R3 | MIDI out dos golpes e voz interna com variação contínua por golpe | AC-Q8, AC-RT1 |
| R4 | Escrita da imagem nos modos Positivo, Entalhe, Substituição, com CHAVE validada | AC-T1–T4 |
| R5 | MESA (imagem → piso e restituição) e PINCEL (rolo → tinta) | AC-Q6, AC-T4 |
| R6 | LUPA: revelação na UI com N selecionável e exportação PNG; UI conforme `docs/ui/` (E1–E7) | manual (fase 05) |
| R7 | Real-time safety completa no caminho de áudio | AC-RT1–RT4 |
| R8 | Validadores de formato e estado versionado | AC-F1, AC-F2 |
| R9 | Desempenho de pior caso dentro do orçamento | AC-P1 |
| R10 | GRAVURA offline (CLI) para maximizar legibilidade e ocultação | AC-T7 (M4) |
| R12 | LUPA sobre arquivo (WAV/FLAC) e exportação PNG da revelação (ADR-020) | AC-L1, AC-L2 |
| R13 | Medidor ao vivo de Legibilidade (ρ₁), Ocultação (ρ₂) e Margem de mascaramento (ADR-020) | AC-L3, AC-E1a |
| R14 | Presets de fábrica (ADR-020) | AC-F3 |

## Estado dos requisitos
| Fase | Validado |
|---|---|
| 00 (2026-11-05) | Infraestrutura de AC-RT1: guarda de alocação, TSan, primitivas RT com 0 alocações e 0 data races; CI Linux/macOS (VST3/AU/Standalone); golden files com tolerância. Nenhum R1–R10 completo ainda, porque a fase 00 é fundação. |
| 01 (2026-11-05) | **R2 ✓** (AC-Q2–Q4, Q7 contra host simulado; AC-Q7 em ≥ 3 hosts reais fica para as fases 05/06). **R1 parcial:** superfície Plana ✓ (AC-Q1); Caos e AC-Q5 na fase 04. **R3 parcial:** AC-Q8 ✓ e `EventoGolpe` pronto; bytes MIDI no adaptador (fase 05) e voz interna (fase 03). **R3a ✓** no núcleo (B = 113, descarte contado). Revisão RT do QUEDA: aprovado com S3. |
| 02 (2026-11-06) | **R4 parcial:** CHAVE validada (AC-T1 ✓) e modo Positivo sem portador igual ao oráculo (AC-T3 ✓, −130,1 dB) e legível com a CHAVE (AC-T2 ✓, ρ₁ = 0,9964 em C++); Entalhe, Substituição, VÉU e AC-T4 na fase 04. **R7 parcial:** AC-RT1/RT2 do Positivo ✓; revisão RT da fase 02 aprovada com S3 (QUEDA e TINTA sem S1/S2). **Todos os ACs do gate M1 verdes em Linux e macOS.** |
| 03 (2026-11-06) | **R3 parcial → voz interna ✓:** GOLPE com Hermite de 4 pontos (= oráculo golpe_ref), 1 polo TPT, níveis por oitava contra aliasing (dobra ≤ −105,8 dBFS), pool de 32 vozes com roubo e variação determinística por golpe (ADR-016), ligado ao Agendador com saída idêntica em qualquer bloco; bytes MIDI no adaptador (fase 05). **R7 parcial:** 0 alocações no pool; troca de Amostra sem data race (TSan local); revisão RT da fase 03 aprovada com S3. CI do GitHub parado desde `b4db33c` (evidência só local). |
| 04 (2026-11-07) | **R1 ✓** (Caos com MESA igual a queda_ref, AC-Q5; regressões de física, AC-Q6). **R4 ✓ no núcleo** (Entalhe, Substituição com Ē causal e fases de Schroeder pela ADR-017; AC-T4 ρ₁ 0,8096 / ρ₂ 0,3691 / ΔE −1,92 dB; AC-T6 queda de ρ₁ ≤ 0,013; `tinta::Escrita` com os 4 modos e troca de 50 ms). **R5 ✓ no núcleo** (MESA; VÉU causal e PINCEL pela ADR-018). **R7 parcial:** AC-RT4 ✓ (0 subnormais com FTZ off); revisão RT da fase 04 aprovada com S3 (11 S3 abertos, quase todos contratos do adaptador). FUNDIÇÃO (ADR-010) pronta. **AC-E1 (gate M2): kit pronto (ADR-019, protocolo, render, página ABX, análise); escuta humana pendente.** Evidência só local; CI parado. |
| 04-07 (2026-12-01) | **Margem de mascaramento** (R13, parte do oráculo): `reference/mascaramento_ref.py`, NMR do PEAQ básico (Kabal 2003), igual ao GstPEAQ a ≤ 0,001 dB. **AC-E1a reprova** (185–215 de 281 quadros perturbados por par, ≥ 92 % na banda da tinta) e **AC-E1b detecta** (16/16). **Gate M2 aprovado com a tinta audível pela ADR-021**; recalibração no M5. "Oculta" vale para a imagem (ρ₂), não para o som. |
| 05-01 (2026-12-01) | **R8 parcial:** estado versionado bit-exato com imagem e amostra (AC-F2 ✓, ADR-023). **R2/R3 no plugin:** cadeia igual ao núcleo (≤ 1e-6), MIDI out independente de bloco com orçamento R3a. **R7:** contratos do adaptador fechados (RT-02/05/06/07/10/13/14/16/17), 0 alocações, TSan 0 avisos, RT aprovado com S3. Editor genérico até o 05-04. |
| 05-02 (2026-12-01) | **R4/R5 no plugin:** `tinta.portador` completo — sidechain ouvido como portador (Sidechain, Ambos; ADR-024). **R7:** guarda de segurança contra realimentação (ADR-025); a causa medida é estrutural (banco com +2,71 dB na borda da banda), correção no M5. |
| 05-03 (2026-12-01) | **R4 no host:** a imagem fica presa ao compasso do host (`tinta.inicio`, `tinta.loop`), sem tinta fora dela, sem cliques em saltos e troca de CHAVE/B (RT-08, RT-15; ADR-026); sem host, comportamento bit a bit anterior. Documentação revista; README com capturas geradas pelo plugin (`tools/docs`). |
| 05-04 (2026-12-01) | **R11 ✓:** CIPHRA-Q (MIDI FX) com MIDI out idêntico ao QUEDA do núcleo. **R3:** saída MIDI comum aos dois alvos; nenhuma nota presa em bypass (RT-20). Build sem avisos (58 → 0; errata dos planos 05-01 a 05-03). |
| 05-05 (2026-12-25) | **R13 ✓ no plugin (sem UI):** Margem (NMR do PEAQ básico) e ρ₁/ρ₂ em C++ iguais aos oráculos (|Δ| ~1e-13 dB / ~1e-8); Medidor ao vivo em thread própria, janela de 8 s a cada 0,5 s (ADR-028), igual ao offline (AC-L3 ✓). **R7:** 0 alocações, saída bit a bit igual com o Medidor ligado, TSan 0, RT aprovado com S3. Margem só a 48 kHz [pendente]. |
| 05-06 (2026-12-25) | **R6 parcial:** editores próprios E1 (CIPHRA) e E6 (CIPHRA-Q) conforme o canvas, temas Fósforo/Caderno com fontes OFL 1.1 embutidas (ADR-029), ROLO ao vivo, teclado e acessibilidade de E7; LUPA reservada para o 05-07. **R13 ✓ com UI:** os três medidores na janela, com "—" e motivo. **R7:** 0 alocação e saída/MIDI bit a bit iguais com o editor aberto, TSan 0, RT aprovado com S3. |
| 05-07 (2026-12-26) | **R12 ✓ (beta):** LUPA ao vivo no E1 (STFT igual à DFT direta a ≤ 2e-11 dB; "nesta lente" = ρ₁ do Medidor), Exportar revelação em PNG 8 bits cinza com tEXt (AC-L1 ✓) e LUPA sobre WAV/FLAC a 48 kHz (AC-L2 ✓; fs ≠ 48 kHz recusado, ADR-030). Contraste contado do topo da vista (D11). **R7:** 0 alocação e saída bit a bit igual com a LUPA, TSan 0, RT sem achados. |
| 05-08 (2026-12-26) | **R14 ✓:** 7 presets de fábrica como programas (AC-F3 ✓: CHAVE válida, pico −6,2 a −3,6 dBFS, AC-F2 bit a bit; ρ no USAGE). **R6 ✓ (beta):** cargas F4/F5 no E1 (PNG/JPG com recorte e saídas propostas; WAV/AIFF/FLAC em qualquer fs com energia na banda; ADR-031). **R8:** estado com cargas do usuário bit a bit (AC-F2), CPUI v3. **R7:** revisão RT da fase 05 inteira aprovada com S3 (0 S1/S2; 6 S3 abertos → fase 06), TSan 0. **Fase 05 completa.** |

**Requisitos emergentes (fase 00):**
- [x] R3a: orçamento de bytes de MIDI out por bloco, com descarte contado (S2; base 20 C5). Núcleo na fase 01 (B = ⌊2048/18⌋ = 113); o adaptador desconta o MIDI de entrada repassado (fase 05).
- [x] R11: segundo alvo CIPHRA-Q, só MIDI, com `IS_MIDI_EFFECT` (ADR-003; implementado no 05-04, ADR-027: Lavd/CphQ, 21 parâmetros; validação em host e auval na fase 06).

## Decisões-chave
Registro completo em `docs/DECISIONS.md`. Fase 00: ADR-001 GPLv3, ADR-002 nome CIPHRA (códigos Lavd/Cphr), ADR-003 dois alvos, ADR-012 CLAP condicionado (todas em 2026-11-05). Fase 01: ADR-015 AC-Q1 = k_max + 1 golpes; AC-Q2 sem descarte e com BPM constante (revisão do plano 01-02); `NOTA_TRANSPORTE` e BPM sem host como `[pendente]` até a fase 05. Fase 02: fasor da TINTA em double renormalizado por bloco; Nyquist da CHAVE = f_{R−1} + δ/2 < fs/2; ADR-014 mantida (fases pseudoaleatórias; Schroeder sem ganho de pico com imagem real, 2026-11-06). Fase 03: aliasing da leitura mitigado com níveis por oitava (AMOSTRA_MAX = 2^17); ADR-016 (mapeamento golpe → voz e troca de Amostra, com a emenda RT-12). Fase 04: BP com Q = f_r/B e anti-denormal por limiar; Ē causal; ADR-017 (Schroeder na Substituição); ADR-018 (VÉU causal e PINCEL); crossfade de ganho igual; AC-Q6 ≥ 5 só nas sementes do golden; FUNDIÇÃO com coalescer e espera máxima de 200 ms; ADR-019 (critério estatístico do AC-E1). Replanejamento e 04-07: ADR-020 (beta sem terceiros; gate M2 por AC-E1a + AC-E1b; emenda com o critério da NMR) e ADR-021 (gate M2 aprovado com a tinta audível; recalibração no M5). Fase 05: ADR-022 (temas, estado de UI), ADR-023 (estado CPHS), ADR-024 (8 planos, sidechain, tempo da tinta), ADR-025 (guarda de segurança), ADR-026 (tempo da tinta), ADR-027 (CIPHRA-Q), ADR-028 (medidor ao vivo), ADR-029 (UI, fontes OFL), ADR-030 (LUPA sobre arquivo, PNG), ADR-031 (cargas e presets).

## Restrições
- Toda regra de `CLAUDE.md` §Regras inegociáveis (fontes, RT safety, vocabulário).
- JUCE 9.0.5 fixado; C++20; CMake + CPM; Catch2.
- Núcleo DSP sem JUCE (`src/core/`); adaptador fino (`src/plugin/`).
- Sem alocação, lock, I/O ou exceção no audio thread (base 20).
- Licença: GPLv3 (ADR-001, aceita em 2026-11-05); toda dependência nova passa por verificação de licença registrada em `docs/FONTES.md`.
- MIDI out: os bytes por bloco precisam caber nos 2048 B que os wrappers VST3/AU reservam (FONTES S2). Senão `MidiBuffer::addEvent` realoca no audio thread.

## Fora do escopo da v1
Deslocamento de formantes independente (ADR-005); modelo psicoacústico completo no VÉU; GRAVURA dentro do plugin; webcam ao vivo como fonte de imagem; eixo de frequência logarítmico na CHAVE; AAX.

## Riscos
| Risco | Prob. | Impacto | Mitigação |
|---|---|---|---|
| Tinta audível no modo padrão | **confirmada** (04-07: modelo e escuta cega 16/16) | alto | ADR-021: aceita no beta e declarada no USAGE; medidor ao vivo mostra a Margem (AC-L3); recalibração no M5 (B, R, banda, Entalhe, Positivo com VÉU baixo, Substituição parcial), medida pelo oráculo `mascaramento_ref.py` e pelo AC-E1 com testers |
| Legibilidade insuficiente sob portador denso | alta | médio | c menor; LUPA com normalização por fileira; GRAVURA (M4) |
| clap-juce-extensions incompatível com JUCE 9 | baixa (S1: compila em Linux e macOS) | baixo | clap-validator obrigatório na fase 06; se falhar, CLAP sai da v1 (ADR-012) |
| Colisão de nome/marca CIPHRA | baixa (F18) | médio | Busca formal USPTO/EUIPO/INPI antes do release público |
| Perda de agudos em pitch-up pelos níveis de oitava | média | baixo | escuta exploratória no AC-E1 (`explora_pitch12.wav`); níveis de meia oitava se incomodar |
| CI do GitHub Actions parado (conta) | resolvido (06-06) | médio | CI verde em Linux/macOS/Windows com validadores e Release por tag (run 52195015326) |
| Precisão dos BP de alto Q (Q ≈ 930) | baixa (04-01: −218,9 dB contra o oráculo; 0 subnormais) | médio | double; anti-denormal por limiar; AC-RT4 ✓ |
| Realimentação externa diverge (banco +2,71 dB na borda) | confirmada (05-02) | médio | Guarda de segurança (ADR-025); USAGE avisa; correção do banco no M5 |
| Codecs com perdas apagam a tinta | baixa (AC-T6: queda de ρ₁ ≤ 0,013 em MP3/AAC 128k) | médio | documentar FLAC como meio canônico; AC-T6 normativo no M3 |
| Modelo de mascaramento não representa a escuta real | baixa neste caso (04-07: modelo e escuta concordam) | médio | Validado contra o GstPEAQ; AC-E1b como sanidade; AC-E1 no M5 decide |
| Transporte de hosts com PPQ/tempo ausente | baixa | médio | contador interno e validação do host (RT-04, fase 01); AC-Q7 provado em host simulado, falta ≥ 3 hosts reais |

---
*Última atualização: 2026-12-26, após a fase 05 (plano 05-08)*
