# CIPHRA — Uso (manual do beta, v1.1 · CIPHRA 0.9.0)

**[English](USAGE.en.md)** · Português

> **Beta 0.9.0, pré-lançamento (ADR-020, ADR-035).** O CIPHRA 0.9.0 traz:
> - a cadeia inteira (QUEDA, GOLPE, TINTA) com os 42 parâmetros automatizáveis;
> - formatos VST3, AU (macOS), CLAP e Standalone (CLAP aprovado no clap-validator, plano 06-04);
> - MIDI out (no VST3, no AU e no CLAP), sidechain como portador e tempo da tinta;
> - estado salvo com a sessão;
> - o editor próprio, nos temas Fósforo e Caderno;
> - a LUPA, ao vivo e sobre arquivo, e a Exportar revelação;
> - a carga de imagem e de amostra e 7 presets de fábrica.
>
> Instalação e limites do beta: [`INSTALAR.md`](INSTALAR.md). IDs e faixas dos parâmetros: [`PARAMS.md`](PARAMS.md).
> Sem carga, o plugin usa a imagem `rosto64` e a amostra de teste embutidas.

## Em uma frase
Toque uma nota (ou deixe o transporte tocar): um corpo cai e quica, e cada quique vira um golpe. O som dos golpes carrega uma imagem que só aparece num espectrograma com janela de 16384 pontos.

## Primeiro som
1. **Numa DAW:** crie uma faixa de instrumento com o CIPHRA (ou ponha o CIPHRA-Q antes do seu sampler, veja "CIPHRA-Q").
   **Sem DAW:** abra o Standalone (`CIPHRA.exe`, `CIPHRA.app` ou `CIPHRA`); no botão **Options** → **Audio/MIDI
   Settings** escolha a saída de áudio e a entrada MIDI (um teclado MIDI). O Standalone toca com notas MIDI; sem teclado
   MIDI, use o plugin numa DAW.
2. Toque uma nota: um rolo começa (gatilho padrão = Nota). Com o gatilho em Transporte, o rolo começa sozinho a cada
   compasso quando a DAW toca.
3. Troque de preset no cabeçalho (ver "Presets").
4. Clique no indicador da CHAVE no cabeçalho: a LUPA vai para N = 16384 com Enquadrar, e a imagem padrão aparece em
   alguns segundos de rolo tocando (ver "A LUPA").

## Fluxo básico
1. **GOLPE:** carregue uma amostra curta de caixa ou hat (até 2,73 s a 48 kHz), ou desligue a voz e use o MIDI out com o seu sampler.
   - A amostra é preparada em níveis por oitava para tocar afinada sem aliasing audível.
   - Cada golpe varia um pouco em afinação (`golpe.var_cents`), início e corte, sempre igual para a mesma semente.
2. **QUEDA:** ajuste **Duração** (1 compasso) e **Restituição** (0,8 = rolo clássico; 0,95 = rolo longo e denso).
   - **Peso** muda a energia dos golpes (velocity e brilho), não o tempo (ADR-004).
3. **Quantização:** 0 = física pura; 0,7 = quase-swing; 1 = grade. Golpes que caem a menos de **Piso de intervalo** (3 ms) se fundem.
4. **Inverter:** o rolo acelera e termina no tempo do alvo.
5. **Superfície Caos** (a janela com Caos: [`img/editor_caos.png`](img/editor_caos.png)): a bola quica numa caixa cujo piso é a imagem (**MESA**).
   - Colunas claras são piso alto e quique vivo; escuras, piso baixo e golpe morto (`queda.mesa_amp`, `queda.mesa_beta`).
   - **Deriva** dá o empurrão lateral; **Zonas** dividem a largura para escolher variações.
   - O mesmo conjunto de semente e imagem dá sempre o mesmo rolo.
6. **TINTA:** carregue a imagem (PNG ou JPG; vira tons de cinza com 64, 96 ou 128 fileiras e até 1024 colunas, ver "Carregar imagem"). O padrão é **Substituição**, a partir de 3000 Hz, a 2 colunas/s: uma imagem de 64 colunas leva 32 s.
7. **Onde a imagem fica no tempo:** veja "Tempo da tinta" abaixo.
8. **LUPA:** com N = 1024 vê-se o rolo; com N = 16384 (a CHAVE) e **↕ Enquadrar** aparece a imagem. Veja "A LUPA" abaixo; `docs/img/revelacao_lupa.png` mostra a sequência.

## Tempo da tinta (`tinta.inicio`, `tinta.loop`; ADR-026)
- **Com o transporte do host tocando,** a imagem fica presa à timeline. A coluna 0 começa no compasso `tinta.inicio`, pela fórmula de compasso do host. A mesma posição da timeline dá sempre a mesma coluna, então o render é igual à reprodução.
- **Fora da imagem** (antes de `tinta.inicio`, ou depois da última coluna com `tinta.loop` desligado), o som sai **sem tinta**, igual à entrada, com transição de 50 ms.
- **`tinta.loop`:** a imagem repete; a última coluna passa para a primeira em cosseno elevado.
- **Parado ou sem host:** relógio interno desde que o plugin foi preparado. Nesse caso, `tinta.inicio` não vale.
- **Mudar Colunas/s:**
  - com host, a imagem salta para a nova posição, com transição;
  - sem host, ela acelera ou desacelera sem saltar.
- **Saltos do host** (loop, reposicionar) e **troca de CHAVE ou de Banda B:** a tinta baixa em 25 ms, a troca acontece com ela zerada e ela volta em 25 ms, sem clique.
- **Limite:** se o BPM variar dentro do trecho da imagem, a posição usa o BPM de cada bloco. É exata com BPM constante.
- `docs/img/tempo.png` mostra a imagem começando no compasso 3 e repetindo.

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
- **Formato:** exporte em WAV ou FLAC, sem perdas. `[medido]` no plugin (AC-T6, plano 06-03; preset Padrão, 32 s): ρ₁ 0,86 no render; MP3 128k baixa para 0,85 e AAC 128k para 0,85 (quedas de 0,007 e 0,012; a meta é ≤ 0,05). A imagem sobrevive, mas FLAC continua sendo o meio canônico.
- **Sem reamostragem nem time-stretch depois:** as linhas são definidas em Hz e o espaçamento de 11,72 Hz é a CHAVE.
- **Compressor, limitador e EQ depois do CIPHRA:** efeito sobre a tinta **[pendente]**, a medir. Um notch estreito na banda remove as linhas que atingir.
- **Sem realimentação forte:** não ligue a saída do CIPHRA de volta na própria entrada com ganho acima de −3 dB (envio com feedback). A Substituição diverge nesse laço `[medido]` (05-02). Se isso acontecer, uma guarda de segurança silencia o bloco e reinicia a tinta quando a saída passa de +18 dBFS (ADR-025): você ouve cortes, não um estouro. Com o laço a −3 dB ou menos, fica estável.
- **Sidechain como portador:** ligue o barramento de entrada "Sidechain" no host e ponha `tinta.portador` em Sidechain. A imagem é escrita no áudio que chega pelo sidechain, e a voz interna fica muda (os golpes seguem no MIDI out). Em Ambos, voz e sidechain são somados (ADR-024). Com o sidechain desligado, o portador Sidechain fica em silêncio.
- **MIDI out:** cada golpe vira note-on e note-off na amostra seguinte ("one-shot"). Golpes do gatilho Transporte usam a nota 36 (C1); sem BPM do host, 120 (ADR-024). **O Standalone não tem MIDI out** (ADR-032): para mandar os golpes como notas, use o VST3, o AU ou o CLAP num host.
- **Estado:** a sessão guarda todos os parâmetros, a imagem e a amostra do usuário sem perda (float32 comprimido, ADR-023). Recarregar dá a mesma saída, amostra por amostra.

## A janela (plano 05-06)

![A janela do CIPHRA com as áreas numeradas](img/editor_anotado.png)

1 preset · 2 indicador da CHAVE · 3 Saída, MIDI out, CPU e Bypass · 4 menu ☰ · 5 QUEDA · 6 GOLPE · 7 ROLO ·
8 LUPA · 9 medidores · 10 TINTA

- **Cabeçalho:** indicador da CHAVE (N1 e δ; tracejado com ⚠ quando a combinação é inviável), ganho de Saída, MIDI out, CPU (proporção do tempo do bloco; ⚠ acima de 70 %), Bypass, o seletor de **preset** de fábrica (ver "Presets") e o menu (tema Fósforo/Caderno, Sobre).
- **QUEDA, GOLPE, TINTA:** os controles principais; **Avançado ▸** abre os outros parâmetros da seção (os 42 ficam a um clique). Na superfície Caos aparecem Deriva, Relevo da mesa e Mesa → restituição.
- **ROLO:** a trajetória do corpo no rolo atual, os golpes e a linha do tempo na grade; os quatro quadrados mostram quantos rolos estão soando. Com o transporte parado, o último rolo fica esmaecido sob o aviso.
- **Medidores** (embaixo da LUPA): Legibilidade (ρ com a CHAVE), Ocultação (ρ no comum) e Margem (p5 em dB e % de quadros perturbados; ⚠ se houver algum). Mostram "—" com o motivo: "medindo" nos primeiros 8 s e depois de trocar a CHAVE, "sem coluna da imagem" fora da imagem, "só a 48 kHz" para a Margem.
- **CHAVE inviável:** a TINTA fica suspensa, e o painel oferece corrigir em um clique (N1 = 16384) ou abrir o Avançado.
- **Teclado:** Tab percorre cabeçalho → QUEDA → GOLPE → LUPA → TINTA (o ROLO não recebe foco); nos knobs, setas ±1 passo, Page Up/Down ±10, Home/End nos limites; duplo clique volta ao padrão; clique no valor de um campo digita o número. Shift no arrasto = ajuste fino.
- **Tema:** salvo com a sessão; não é automatizável.

## A LUPA (plano 05-07)

![LUPA: 1024, 4096, a CHAVE, Enquadrar, Normalizar por fileira](img/revelacao_lupa.png)

*Da esquerda para a direita: N = 1024 e 4096 (só o rolo), a CHAVE (a banda da TINTA acende), Enquadrar e Normalizar
por fileira (a imagem aparece).*

- **N:** 1024, 4096, a CHAVE (N1; marcada "CHAVE") e 32768. Com N comum o rolo fica na frente e a imagem some ("FORA DE FOCO"); na CHAVE ela aparece. Clicar no indicador da CHAVE no cabeçalho vai direto para N1 com Enquadrar, e o indicador fica "ativo".
- **↕ Enquadrar** (só com N ≥ N1): mostra só a banda da TINTA (f_lo − δ até f_hi + δ) pela duração da imagem (colunas ÷ colunas/s), até 64 s; acima disso aparece o aviso e a vista mostra os últimos 64 s.
- **Contraste:** quantos dB abaixo do ponto mais forte da vista ainda aparecem (−120 a −12 dB); o resto fica escuro. Para ler a imagem enquadrada, −18 a −30 dB costumam bastar.
- **Normalizar por fileira:** tira de cada frequência a sua mediana no tempo, apagando o "chão" do portador.
- **Leitura:** Δt e Δf da janela; **nesta lente** é a Legibilidade com o N que você está vendo (nos últimos 8 s); com N = N1 é o mesmo número do medidor Legibilidade.
- **Teclado** (com o foco no espectro): ←/→ trocam o N, E liga o Enquadrar, F o Normalizar, ↑/↓ mudam o Contraste em 6 dB. A roda do mouse também percorre os N.
- A vista (N, Enquadrar, Contraste, Normalizar) é salva com a sessão, fora da automação.
- O áudio e o MIDI out não mudam com a LUPA aberta: ela só lê uma cópia da saída.

## Exportar revelação e abrir arquivo (plano 05-07)
- **Exportar revelação…** (menu ☰): grava a vista atual como PNG de 8 bits em tons de cinza, um pixel por bin e quadro, com N, fs, Contraste, normalização, a CHAVE e os ρ₁/ρ₂ do trecho nos metadados (chunks tEXt; leia com `exiftool` ou `pngcheck -t`).
- **Abrir arquivo na LUPA…** (menu ☰) ou **soltar** um WAV/FLAC sobre a LUPA: mostra o arquivo inteiro (até 64 s) na vista, com a Legibilidade calculada nele. A leitura roda em segundo plano; **◂ ao vivo** volta.
- **Só 48 kHz:** a CHAVE vale a 48 kHz, então arquivos em outra taxa são recusados com "A CHAVE vale a 48 kHz: reamostre o arquivo" (ADR-030). WAV e FLAC de 16 ou 24 bits inteiros ou float32; estéreo vira a média dos canais.

## Carregar imagem (TINTA; plano 05-08, ADR-031)

![Cargas: recorte, imagem grande, colunas demais, portador fraco, amostra carregada](img/cargas.png)

- **Arraste** um PNG ou JPG para a zona da imagem no painel TINTA, ou use **Escolher arquivo…**. Durante o arraste a zona mostra "Solte para escrever" com o nome e o tamanho.
- A imagem vira tons de cinza pela luminância Rec. 709 (Y = 0,2126 R + 0,7152 G + 0,0722 B, sobre os valores do arquivo; transparência = preto). A fileira de baixo da imagem vai para a frequência mais grave.
- **Recorte:** escolha 64, 96 ou 128 fileiras; as colunas seguem a proporção (C = largura × fileiras ÷ altura, até 1024). O quadro mostra as colunas, a banda (f₀–f_{R−1}) e a duração (C ÷ colunas/s). **Escrever** troca a imagem e põe `tinta.linhas` nas fileiras escolhidas; **Cancelar** (ou Esc) não muda nada.
- **Imagem grande demais** (lado maior que 2048 px): **Reduzir para 128 × C** ou Cancelar.
- **Colunas demais** (com 64 fileiras passaria de 1024 colunas, ex.: panoramas): **Recortar em 1024 colunas** (o começo da imagem), **Usar R fileiras** (menos fileiras, se ainda couberem 16 ou mais) ou Cancelar.
- Arquivo que não abre: o motivo aparece na zona, e a imagem atual continua.
- A imagem carregada (já reduzida) e o nome do arquivo são salvos com a sessão; o arquivo original não é mais lido.

## Carregar amostra (GOLPE; plano 05-08, ADR-031)
- **Arraste** um WAV, AIFF ou FLAC para a zona da amostra no painel GOLPE, ou use **Escolher…**. Estéreo vira a média dos canais; qualquer taxa de amostragem serve (a amostra toca na altura original; conferido a 44,1 e 96 kHz).
- **Até 2,73 s** (2¹⁷ amostras na taxa do arquivo; 2,97 s a 44,1 kHz). Mais longa: **Usar os X s iniciais** ou Cancelar.
- **Energia na banda da TINTA:** a linha sob a zona diz quanto da energia da amostra cai na banda da imagem (f_lo − δ/2 a f_{R−1} + δ/2). Abaixo de 2 % aparece o aviso "imagem fraca": a TINTA só escreve onde o portador tem energia. **Manter** carrega assim mesmo (o ⚠ fica na linha até trocar); **Trocar amostra** abre outro arquivo. O valor é recalculado quando a CHAVE ou as fileiras mudam.
- A amostra e o nome são salvos com a sessão.

## Presets (plano 05-08, ADR-031)
- O seletor no cabeçalho (e a lista de programas do host) tem 7 presets de fábrica. Um preset leva os parâmetros que não lista ao padrão (o Bypass fica como está) e volta à imagem e à amostra padrão. Para guardar o seu ajuste, salve a sessão ou use os presets do próprio host: não há arquivo de preset do CIPHRA.
- Pico e ρ medidos em 10 s de render (uma nota a cada 0,5 s, vel 127, portador GOLPE interno, imagem `rosto64`), Medidor na janela dos últimos 8 s (`tests/test_plugin_presets.cpp`, que grava `out/docs/presets.md`). ρ₁ = Legibilidade (com a CHAVE), ρ₂ = Ocultação (N comum). `[medido]`

| Preset | O que muda | Pico (dBFS) | ρ₁ | ρ₂ |
|---|---|---|---|---|
| Padrão | tudo no padrão (Substituição) | −3,6 | 0,84 | 0,51 |
| Positivo lento | Positivo, 1 coluna/s | −4,0 | 0,44 | 0,65 |
| Entalhe | Entalhe | −3,9 | −0,55 | −0,31 |
| Positivo | Positivo, o resto no padrão (VÉU −12 dB) | −3,9 | 0,37 | 0,52 |
| Pincel | Positivo, PINCEL 0,7 | −3,9 | 0,37 | 0,57 |
| Caos na mesa | Caos, Relevo da mesa 0,3, Mesa → restituição 0,5 | −3,8 | 0,75 | 0,35 |
| Rolo invertido | Inverter, quantização 0,7, grade 1/16 | −6,2 | 0,85 | 0,53 |

- Leitura: no Entalhe a imagem sai em negativo (ρ < 0 contra a imagem positiva). No Positivo a imagem também aparece sem a CHAVE (ρ₂ alto); a ocultação é da Substituição. O VÉU abaixo do padrão (−12 dB) põe a escrita sob o portador: a −18 dB ρ₁ cai para 0,12 e a −24 dB para 0,04 nesta janela `[medido]` (plano 06-03).

## CIPHRA-Q (só MIDI)
O CIPHRA-Q é o QUEDA sem som: o rolo físico vira notas MIDI para tocar qualquer bateria ou sampler.
- **Instalação:** VST3 (aparece como efeito com MIDI out) e CLAP (categoria note-effect); no macOS, também AU MIDI FX.
- **Ligação:** ponha o CIPHRA-Q antes do sampler e mande notas para ele (gatilho Nota) ou deixe o transporte tocar (gatilho Transporte, nota 36).
- **Parâmetros:** os mesmos de QUEDA, mais MIDI out, Bypass e Fileiras R. Fileiras R controla a resolução vertical da MESA na superfície Caos; a MESA usa a imagem padrão até a carga de imagem.
- **Bypass:** as notas que estavam soando recebem note-off; nenhuma fica presa.
- **Igual ao CIPHRA:** com os mesmos parâmetros, o CIPHRA-Q emite as mesmas notas que o MIDI out do CIPHRA.
- **Janela:** QUEDA e ROLO (com as velocities MIDI de cada golpe); os outros parâmetros, inclusive Fileiras R, ficam no Avançado.

## Oculta para os olhos, não para os ouvidos
A Ocultação (ρ₂) mede só o espectrograma comum. No modo padrão, a tinta muda o timbre da banda que ocupa, e um ouvinte atento distingue o resultado do portador original (ADR-021). Recalibrar para reduzir isso está previsto para depois do beta (M5).

## O que a CHAVE não é
Não é criptografia: qualquer pessoa que tente janelas longas encontra a imagem. É um segredo de ofício, no espírito do B-side "Equation".

## Glossário
Os nomes abaixo aparecem na interface e ficam iguais em todos os idiomas (`docs/VOCABULARIO.md`).

| Nome | O que é |
|---|---|
| QUEDA | O corpo que cai e quica; gera o rolo (tempos e intensidades dos golpes) |
| GOLPE | O som de cada quique: a voz interna que toca a amostra |
| TINTA | A imagem escrita em linhas espectrais finas no som |
| CHAVE | A janela de análise (N1 = 16384 a 48 kHz) que resolve as linhas e revela a imagem |
| LUPA | O espectrograma da janela, ao vivo ou sobre arquivo |
| MESA | A imagem usada como piso em que o corpo quica (superfície Caos) |
| PINCEL | O rolo controlando o nível da tinta (modo Positivo) |
| VÉU | O nível da tinta relativo ao portador (modo Positivo) |
| FUNDIÇÃO | A thread que prepara moldes, imagens e amostras fora do áudio |
| Legibilidade / Ocultação | ρ₁ (imagem com a CHAVE) e ρ₂ (imagem no espectrograma comum) |
| Margem | Margem de mascaramento: quanto a tinta passa do limiar de audibilidade |
