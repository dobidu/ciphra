# CIPHRA — Uso (rascunho de manual, v0.1)

> Descreve o comportamento planejado. Atualizar na fase 06 com o que foi de fato implementado.

## Em uma frase
Toque uma nota (ou deixe o transporte tocar): um corpo cai e quica, cada quique vira um golpe; o som dos golpes carrega uma imagem que só aparece num espectrograma com janela de 16384 pontos.

## Fluxo básico
1. Carregue uma amostra curta de caixa/hat em **GOLPE** (ou desligue a voz e use o MIDI out com seu sampler).
2. Ajuste **Duração** (1 compasso) e **Restituição** (0,8 = rolo clássico; 0,95 = rolo longo e denso).
3. **Quantização** 0 = física pura; 0,7 = quase-swing; 1 = grade.
4. **Inverter** faz o rolo acelerar e terminar no tempo do alvo.
5. Em **Caos**, a imagem vira a mesa: colunas claras quicam mais.
6. Carregue a imagem em **TINTA** (até 128 × 1024; tons de cinza). O padrão é **Substituição**, a 3000 Hz, 2 colunas/s.
7. Abra a **LUPA**: com N = 1024 vê-se o rolo; com N = 16384 aparece a imagem.

## Para a obra sobreviver
- Exporte em WAV/FLAC (sem perdas). MP3/AAC podem apagar parte da tinta (medição em andamento, AC-T6).
- Não reamostre nem aplique time-stretch depois: as linhas são definidas em Hz e o espaçamento de 11,72 Hz é a CHAVE.
- Efeito de compressor, limitador e EQ depois do CIPHRA sobre a tinta: **[pendente]**, a medir na fase 04. Um notch estreito na banda certamente remove as linhas que atingir.

## O que a CHAVE não é
Não é criptografia: qualquer um que tente janelas longas encontra a imagem. É um segredo de ofício, no espírito do B-side "Equation".
