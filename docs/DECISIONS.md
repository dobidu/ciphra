# CIPHRA — Registro de decisões (ADR)

Estados: `proposta` (aguarda Carlos), `aceita`, `substituída`. Toda ADR `proposta` aparece em `.paul/STATE.md` como decisão pendente. **Data.** 2026-11-04.

| ADR | Decisão | Estado | Justificativa (resumo) |
|---|---|---|---|
| 001 | Licença GPLv3; JUCE 9.0.5 sob AGPLv3 | proposta | `[recomendação]` mesma via de BAQUE (base 21 §3.1); permite reaproveitar QUEDA no BAQUE sem conflito; fechar o código exigiria licença comercial JUCE (base 21, nota JUCE). |
| 002 | Nome "CIPHRA" (ciphra = segredo codificado e notação de acordes) | proposta | Alternativas: QUIQUE, RICOCHETE. Busca de marca/colisão de nome **[pendente]**. |
| 003 | Dois alvos: CIPHRA (instrumento) e CIPHRA-Q (só MIDI) | proposta | AU separa instrumento e MIDI FX; semântica JUCE 9 **[pendente]** (fase 00). |
| 004 | "Gravidade" → "Peso" (energia, não tempo) | aceita | Análise dimensional (SPEC §3.3): com L fixo, g não altera instantes; parâmetro de tempo seria controle morto. |
| 005 | Variação de altura por reamostragem; sem deslocamento de formantes na v1 | aceita | Reamostrar move altura e formantes juntos; formante independente exige envelope espectral (custo, latência). Documento de origem misturava os dois conceitos. |
| 006 | Caminho RT da TINTA = banco de osciladores + banco de BP; sem iSTFT e sem PGHI no RT | aceita | Osciladores têm fase contínua por construção, latência zero e envelope sample-accurate; PGHI resolve outro problema (fase a partir de \|STFT\|, F1). Documento de origem combinava os dois. |
| 007 | GRAVURA otimiza o resíduo y com a música fixa (J(y), SPEC §4.8) | proposta | Objetivo original não garante que a música continue igual no comum; a forma com m fixa torna explícito o termo de ocultação. |
| 008 | Padrão N1 = 16384, m = 4 (δ = 11,72 Hz), N2 de teste = 1024 | aceita | Janela de viabilidade (SPEC §4.2); N1 = 8192 fica no limite, 5 Hz exige N1 ≥ 24000. |
| 009 | Modo padrão = Substituição, B = 4 Hz, c = 2 col/s | aceita (revisável no gate M2) | Melhor compromisso medido (SPEC §4.5): ρ₁ 0,815 / ρ₂ 0,459, ΔE −2,2 dB. |
| 010 | Moldes construídos fora do audio thread (FUNDIÇÃO) com triplo buffer | aceita | Remove rajadas de cálculo do callback (base 20 D4), torna Inverter trivial e o Caos com custo limitado. |
| 011 | Busca de raiz no Caos com custo fixo (32 amostras + 20 bissecções) | aceita | Pior caso determinístico (base 20 D3); Newton tem iterações variáveis. |
| 012 | CLAP via clap-juce-extensions condicionado a spike | proposta | Biblioteca MIT não oficial; README declara JUCE 6/7/8 (F8); JUCE 9 não verificado. Se o spike falhar, CLAP sai da v1. |
| 013 | Imagens de teste procedurais; nenhum rosto real no repositório | aceita | Evita questões de imagem de terceiros; `rosto()` é geométrico. |
| 014 | Fases iniciais pseudoaleatórias com semente | aceita (revisável) | Evita trem de pulsos a 1/δ; comparar com fases de Schroeder **[pendente]**. |
