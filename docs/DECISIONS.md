# CIPHRA — Registro de decisões (ADR)

Estados: `proposta` (aguarda Carlos), `aceita`, `substituída`. Toda ADR `proposta` aparece em `.paul/STATE.md` como decisão pendente. **Data.** 2026-11-04.

| ADR | Decisão | Estado | Justificativa (resumo) |
|---|---|---|---|
| 001 | Licença GPLv3; JUCE 9.0.5 sob AGPLv3 | **aceita** (Carlos, 2026-11-05, plano 00-02) | LICENSE = texto oficial da GPLv3 (gnu.org, SHA-256 `3972dc97…`). Fontes, ícones e dependências precisam ser compatíveis com a GPLv3. |
| 002 | Nome "CIPHRA" (ciphra = segredo codificado e notação de acordes) | **aceita** (Carlos, 2026-11-05, plano 00-02) | Códigos de plugin `Lavd` (fabricante) / `Cphr` (CIPHRA), fixos daqui em diante. Busca de nome em 2026-11-05 (FONTES F18): KVR sem resultado para "ciphra"; o único homônimo é um app de notas cifradas sem relação com áudio (github.com/miangee21/Ciphra, MIT). Busca formal de marca (USPTO/EUIPO/INPI) **[pendente]** antes de qualquer release público. |
| 003 | Dois alvos: CIPHRA (instrumento) e CIPHRA-Q (só MIDI) | **aceita** (Carlos, 2026-11-05, plano 00-02) | Spike S3 (FONTES): `IS_MIDI_EFFECT` → AU `aumi`; o `aumu` com MIDI out é suportado pelo wrapper. No VST3 não há categoria de MIDI FX: o CIPHRA-Q aparece como "Fx" com MIDI out. O segundo `juce_add_plugin` entra quando houver QUEDA (fase 01/05). Aceitação de MIDI out do `aumu` por host: testar no Logic (fase 05/06). |
| 004 | "Gravidade" → "Peso" (energia, não tempo) | aceita | Análise dimensional (SPEC §3.3): com L fixo, g não altera instantes; parâmetro de tempo seria controle morto. |
| 005 | Variação de altura por reamostragem; sem deslocamento de formantes na v1 | aceita | Reamostrar move altura e formantes juntos; formante independente exige envelope espectral (custo, latência). Documento de origem misturava os dois conceitos. |
| 006 | Caminho RT da TINTA = banco de osciladores + banco de BP; sem iSTFT e sem PGHI no RT | aceita | Osciladores têm fase contínua por construção, latência zero e envelope sample-accurate; PGHI resolve outro problema (fase a partir de \|STFT\|, F1). Documento de origem combinava os dois. |
| 007 | GRAVURA otimiza o resíduo y com a música fixa (J(y), SPEC §4.8) | proposta | Objetivo original não garante que a música continue igual no comum; a forma com m fixa torna explícito o termo de ocultação. |
| 008 | Padrão N1 = 16384, m = 4 (δ = 11,72 Hz), N2 de teste = 1024 | aceita | Janela de viabilidade (SPEC §4.2); N1 = 8192 fica no limite, 5 Hz exige N1 ≥ 24000. |
| 009 | Modo padrão = Substituição, B = 4 Hz, c = 2 col/s | aceita (revisável no gate M2) | Melhor compromisso medido (SPEC §4.5): ρ₁ 0,815 / ρ₂ 0,459, ΔE −2,2 dB. |
| 010 | Moldes construídos fora do audio thread (FUNDIÇÃO) com triplo buffer | aceita | Remove rajadas de cálculo do callback (base 20 D4), torna Inverter trivial e o Caos com custo limitado. |
| 011 | Busca de raiz no Caos com custo fixo (32 amostras + 20 bissecções) | aceita | Pior caso determinístico (base 20 D3); Newton tem iterações variáveis. |
| 012 | CLAP via clap-juce-extensions condicionado a spike | **aceita, condicionada** (Carlos, 2026-11-05, plano 00-02) | Spike S1 (FONTES): compila com JUCE 9.0.5 em Linux e macOS; clap-validator 0.4.1 deu 27/44, com as 4 falhas ligadas a estado e parâmetros. O CLAP entra no build principal na fase 05; se o clap-validator não passar na fase 06 (AC-F1), o CLAP sai da v1. |
| 013 | Imagens de teste procedurais; nenhum rosto real no repositório | aceita | Evita questões de imagem de terceiros; `rosto()` é geométrico. |
| 014 | Fases iniciais pseudoaleatórias com semente | aceita (revisável) | Evita trem de pulsos a 1/δ; comparar com fases de Schroeder **[pendente]**. |
| 015 | AC-Q1: número de golpes = k_max + 1 = ⌊x⌋ + 2 (x = ln(Δt_min/(L(1−e)))/ln e), limitado a [1, 256] | **aceita** (Carlos, 2026-11-05, plano 01-01) | `[medido]` a fórmula antiga (⌊x⌋ + 1) dava 1 golpe a menos que `queda_ref.molde_plano`, os 9 golden e a SPEC §3.1 (e = 0,8, L = 1 s → 20). A SPEC define k_max como **índice** do último golpe (k a partir de 0), e o AC o tratava como contagem. Só o AC-Q1 mudou. |
