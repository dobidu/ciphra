# CIPHRA — Uso (rascunho de manual, v0.2)

> **Estado (2026-11-07):** descreve o comportamento dos núcleos já implementados e testados (fases 01–04). O plugin ainda não expõe esses controles: o adaptador JUCE, a UI e a LUPA são da fase 05. A versão final deste manual é da fase 06. IDs e faixas dos parâmetros em [`PARAMS.md`](PARAMS.md).

## Em uma frase
Toque uma nota (ou deixe o transporte tocar): um corpo cai e quica, e cada quique vira um golpe. O som dos golpes carrega uma imagem que só aparece num espectrograma com janela de 16384 pontos.

## Fluxo básico
1. **GOLPE:** carregue uma amostra curta de caixa ou hat (até 2,73 s a 48 kHz), ou desligue a voz e use o MIDI out com o seu sampler.
   - A amostra é preparada em níveis por oitava para tocar afinada sem aliasing audível.
   - Cada golpe varia um pouco em afinação (`golpe.var_cents`), início e corte, sempre igual para a mesma semente.
2. **QUEDA:** ajuste **Duração** (1 compasso) e **Restituição** (0,8 = rolo clássico; 0,95 = rolo longo e denso).
   - **Peso** muda a energia dos golpes (velocity e brilho), não o tempo (ADR-004).
3. **Quantização:** 0 = física pura; 0,7 = quase-swing; 1 = grade. Golpes que caem a menos de **Piso de intervalo** (3 ms) se fundem.
4. **Inverter:** o rolo acelera e termina no tempo do alvo.
5. **Superfície Caos:** a bola quica numa caixa cujo piso é a imagem (**MESA**).
   - Colunas claras são piso alto e quique vivo; escuras, piso baixo e golpe morto (`queda.mesa_amp`, `queda.mesa_beta`).
   - **Deriva** dá o empurrão lateral; **Zonas** dividem a largura para escolher variações.
   - O mesmo conjunto de semente e imagem dá sempre o mesmo rolo.
6. **TINTA:** carregue a imagem (até 128 linhas × 1024 colunas, tons de cinza). O padrão é **Substituição**, a partir de 3000 Hz, a 2 colunas/s: uma imagem de 64 colunas leva 32 s.
7. **LUPA** (fase 05): com N = 1024 vê-se o rolo; com N = 16384 aparece a imagem.

## Modos de escrita (`tinta.modo`)

| Modo | O que faz | Quando usar |
|---|---|---|
| **Substituição** (padrão) | Retira do portador as linhas da CHAVE (passa-bandas de B = 4 Hz) e as repõe com a tinta, na mesma energia | Melhor compromisso visual medido: legível com a CHAVE (ρ₁ ≈ 0,81) e oculta no espectrograma comum (ρ₂ ≈ 0,37). **É audível** `[medido]` (04-07): a banda de ~3,0–3,8 kHz perde os ataques dos golpes; modelo de mascaramento e escuta cega (16/16) concordam (ADR-021) |
| **Entalhe** | Só retira energia nas linhas: a imagem aparece escura sobre o rolo | Quando nada pode ser somado; pouco legível (ρ₁ ≈ 0,54 em 16 s, c = 2) |
| **Positivo** | Soma a tinta; o nível segue o portador na banda (**VÉU**, SMR em dB) | Para mostrar a imagem com clareza; com SMR alto ela fica audível |
| **Desligada** | Sem tinta | — |

- **Troca de modo:** crossfade de 50 ms, sem clique. Entre Entalhe e Substituição a troca é contínua. Vindo de Positivo ou Desligada, os filtros levam ~200 ms para assentar.
- **PINCEL** (só Positivo): com p = 0 a tinta segue o nível médio lento do rolo (0,1 Hz); com p = 1 acompanha cada rolo.
  - Depois de silêncio, p = 0 leva alguns segundos para chegar ao nível.

## Para a obra sobreviver
- **Formato:** exporte em WAV ou FLAC, sem perdas. `[medido]` (oráculo, Substituição padrão): MP3 e AAC a 128 kbit/s baixam ρ₁ em ~0,01; a imagem sobrevive, mas FLAC continua sendo o meio canônico.
- **Sem reamostragem nem time-stretch depois:** as linhas são definidas em Hz e o espaçamento de 11,72 Hz é a CHAVE.
- **Compressor, limitador e EQ depois do CIPHRA:** efeito sobre a tinta **[pendente]**, a medir. Um notch estreito na banda remove as linhas que atingir.
- **Sem realimentação forte:** não ligue a saída do CIPHRA de volta na própria entrada com ganho acima de −3 dB (envio com feedback). A Substituição diverge nesse laço `[medido]` (05-02). Se isso acontecer, uma guarda de segurança silencia o bloco e reinicia a tinta quando a saída passa de +18 dBFS (ADR-025): você ouve cortes, não um estouro. Com o laço a −3 dB ou menos, fica estável.
- **Sidechain como portador:** com `tinta.portador` em Sidechain, a imagem é escrita no áudio que chega pelo sidechain, e a voz interna fica muda (os golpes seguem no MIDI out). Em Ambos, voz e sidechain são somados (ADR-024).

## Oculta para os olhos, não para os ouvidos
A Ocultação (ρ₂) mede só o espectrograma comum. No modo padrão, a tinta muda o timbre da banda que ocupa, e um ouvinte atento distingue o resultado do portador original (ADR-021). Recalibrar para reduzir isso está previsto para depois do beta (M5).

## O que a CHAVE não é
Não é criptografia: qualquer pessoa que tente janelas longas encontra a imagem. É um segredo de ofício, no espírito do B-side "Equation".
