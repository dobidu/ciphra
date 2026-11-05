# CIFRA — Handoff para Claude Design (UI/UX)

Nov 4, 2026 · @Carlos Eduardo Batista

## Como usar este handoff

Cole o prompt abaixo na primeira mensagem do Claude Design e anexe este documento (exportado em Markdown ou PDF) junto com a figura `substituicao_chave_vs_comum.png` do repositório. As seções seguintes são a especificação; o prompt só aponta para elas.

```markdown
Você vai propor a UI/UX do CIFRA, um plugin de áudio (VST3/AU, JUCE 9) em que rolos de bateria gerados por um corpo que quica (QUEDA) escrevem uma imagem escondida no som (TINTA). A imagem só aparece num espectrograma com janela de 16384 pontos; com 1024 ela não se lê. O momento-assinatura da interface é a LUPA: trocar a resolução e ver o rosto surgir.

Use o documento anexo como especificação. Respeite o vocabulário congelado (seção 3) nos rótulos. Entregue o que a seção 8 pede, em duas direções estéticas (seção 6), começando pela tela principal a 960 × 600 px.

Antes de desenhar, devolva em 5 linhas: sua leitura da hierarquia da tela e qual interação você considera central. Depois desenhe.
```

## O produto em uma página

CIFRA é um instrumento em que o ritmo é uma trajetória física e o som desse ritmo carrega uma imagem oculta. A interface precisa tornar visível essa dupla natureza: tempo fino (o rolo) e frequência fina (a imagem).

- **QUEDA** gera os golpes: um corpo cai e quica; a restituição define quanto cada quique perde. Modo Plana é previsível; modo Caos usa a própria imagem como chão irregular.
- **GOLPE** é a voz interna que soa cada golpe (amostra curta de caixa ou hi-hat), com variação contínua por golpe.
- **TINTA** escreve a imagem em 64 a 128 linhas espectrais estreitas, espaçadas de 11,72 Hz, dentro do som dos golpes.
- **LUPA** é o espectrograma da UI: em N = 1024 mostra o rolo; em N = 16384 (a CHAVE) mostra a imagem.

Metáforas que a UI deve sustentar, nesta ordem de importância:

1. **A CHAVE revela.** Mudar a resolução da LUPA é o gesto central, como girar o foco de um microscópio.
2. **A imagem é a mesa.** No modo Caos, o perfil da imagem é o chão em que o corpo quica.
3. **O rolo é o pincel.** Onde o rolo é denso, a tinta é forte.

Público: produtores de IDM e eletrônica experimental, performance ao vivo e uso didático em sala (incerteza tempo-frequência tornada visível). O usuário é tecnicamente curioso; a UI pode expor Hz, N e δ, mas os controles primários devem funcionar sem entender STFT.

## Vocabulário congelado da UI

Os rótulos da interface usam exatamente estes termos (fonte: `docs/VOCABULARIO.md` do repositório). Nenhum sinônimo, nenhuma tradução para o inglês nos rótulos principais.

| Termo na UI | Significado para o usuário | Onde aparece |
| --- | --- | --- |
| QUEDA | O gerador de rolos | Título de painel |
| Golpe | Um impacto do corpo, vira uma nota | Marcas na trajetória e na linha do tempo |
| Rolo | Uma sequência de golpes no tempo | Visualização da trajetória |
| Superfície: Plana / Caos | Chão liso ou chão feito da imagem | Seletor segmentado |
| Restituição | Quanto o corpo quica de volta (0,05–0,98) | Controle primário |
| Duração | Tempo total do rolo (compassos ou ms) | Controle primário |
| Peso | Força dos golpes (velocity e brilho) | Controle secundário |
| Deriva | Empurrão lateral no modo Caos | Só visível em Caos |
| Quantização | De física (0) a grade (1) | Controle primário |
| Inverter | O rolo acelera e termina no alvo | Toggle |
| GOLPE | A voz interna | Faixa compacta |
| TINTA | O escritor da imagem | Título de painel |
| Escrita: Positivo / Entalhe / Substituição | Como a imagem entra no som | Seletor segmentado |
| CHAVE | A resolução que revela (N1) | Indicador e seletor |
| δ | Espaçamento entre linhas, em Hz | Leitura numérica ao lado da CHAVE |
| VÉU | Quanto a tinta se destaca do portador (dB) | Só no modo Positivo |
| PINCEL | Quanto o rolo modula a tinta | Controle secundário |
| LUPA | O espectrograma que revela | Painel inferior ou central |
| Legibilidade / Ocultação | ρ com a CHAVE / ρ no comum | Medidores na LUPA |

## Arquitetura de informação

A tela principal tem cinco zonas; a proposta pode reorganizá-las, desde que a LUPA e a trajetória do rolo continuem visíveis ao mesmo tempo que os controles primários.

1. **Cabeçalho**: nome, preset, estado da CHAVE (N1 e δ), indicador de CPU, bypass, menu (exportar revelação PNG, sobre).
2. **QUEDA**: controles do rolo e a visualização da trajetória (corpo, chão, golpes marcados).
3. **GOLPE**: faixa compacta com a amostra carregada e a variação.
4. **TINTA**: miniatura da imagem, escrita, banda de frequência e colunas.
5. **LUPA**: espectrograma com seletor de N e medidores de Legibilidade e Ocultação.

Níveis de prioridade: **P** = sempre visível; **S** = visível, menor; **A** = avançado, atrás de um painel ou gaveta.

| Zona | Parâmetro | Faixa | Padrão | Prioridade |
| --- | --- | --- | --- | --- |
| QUEDA | Superfície | Plana, Caos | Plana | P |
| QUEDA | Duração | 1/16–4 compassos ou 20–4000 ms | 1 compasso | P |
| QUEDA | Restituição | 0,05–0,98 | 0,80 | P |
| QUEDA | Quantização | 0–1 | 0 | P |
| QUEDA | Inverter | on/off | off | P |
| QUEDA | Peso | 0,25–4 × | 1 | S |
| QUEDA | Grade | 1/8 … 1/64, tercinas | 1/32 | S |
| QUEDA | Gatilho | Nota, Transporte (+ 16 passos) | Nota | S |
| QUEDA | Deriva, Relevo da mesa, Mesa → restituição | 0–1, 0–0,5, 0–1 | 0,35, 0,15, 0,2 | S (só em Caos) |
| QUEDA | Curva de velocity, Faixa dinâmica, Piso de intervalo, Semente, Zonas | ver PARAMS.md | — | A |
| GOLPE | Amostra (arrastar e soltar), Ganho | −60–+6 dB | 0 dB | P |
| GOLPE | Afinação, Variação de altura, Variação de início | ±24 st, 0–100 cents, 0–10 ms | 0, 30, 2 | S |
| GOLPE | Corte base, Corte × energia | 200–20000 Hz, 0–1 | 12000, 0,5 | A |
| TINTA | Imagem (arrastar e soltar) | até 128 × 1024 px, tons de cinza | — | P |
| TINTA | Escrita | Desligada, Positivo, Entalhe, Substituição | Substituição | P |
| TINTA | Linha mais grave | 500–12000 Hz | 3000 Hz | P |
| TINTA | Colunas/s | 0,25 até δ/2 | 2 | S |
| TINTA | PINCEL | 0–1 | 0 | S |
| TINTA | VÉU | −36–+6 dB | −12 dB | S (só em Positivo) |
| TINTA | CHAVE N1, Espaçamento m, Fileiras, Banda B, Mapeamento, Portador, Início, Repetir, Semente de fase | ver PARAMS.md | 16384, 4, 64, 4 Hz… | A |
| Saída | Ganho de saída, MIDI out | −60–+6 dB, on/off | 0 dB, on | S |

Dependências que a UI precisa mostrar:

- Deriva e os dois controles de mesa só fazem sentido em Caos; em Plana, esconder ou desabilitar com explicação curta.
- VÉU só vale em Positivo; Banda B só em Entalhe e Substituição.
- CHAVE N1 e Espaçamento m formam um par com janela viável: a UI mostra δ em Hz e bloqueia combinações inviáveis (com N1 = 8192 e N2 = 2048, por exemplo, não há δ viável).
- Colunas/s tem teto que depende de δ; a duração da imagem resultante (colunas ÷ colunas/s, ex.: 64 ÷ 2 = 32 s) deve aparecer como leitura.

## Fluxos e interações-chave

A revelação pela LUPA é a interação que define o produto; as outras cinco a sustentam.

**F1. Revelar (assinatura).** O usuário toca, abre a LUPA em N = 1024 e vê os golpes como faixas verticais. Ao trocar para a CHAVE (16384), a imagem aparece fraca sobre o ruído. Pedimos: o gesto de troca (seletor, botão de foco, arrasto), a transição visual entre resoluções (as duas são calculadas; não há morph contínuo real, só troca de N entre 1024, 4096, 16384 e 32768), e como os medidores de Legibilidade e Ocultação reagem. A imagem é fraca por projeto: a LUPA precisa de controle de contraste (piso em dB) e de um modo "normalizar por fileira".

**F2. Ver o rolo nascer.** A cada gatilho, a trajetória mostra o corpo caindo, os golpes como pontos no chão e, abaixo, a linha do tempo com os golpes antes e depois da quantização (q de 0 a 1 desloca os pontos até a grade). Inverter espelha a linha do tempo. Até 4 rolos simultâneos.

**F3. A imagem como mesa.** Em Caos, o chão da trajetória é o perfil da imagem (luminância média por coluna); colunas claras quicam mais. A miniatura da TINTA e o chão da QUEDA devem parecer a mesma coisa.

**F4. Carregar imagem.** Arrastar PNG/JPG para a TINTA, recorte e conversão para tons de cinza, pré-visualização em R fileiras × C colunas, leitura da duração resultante e da banda em Hz que a imagem ocupa. Erros: imagem grande demais, proporção que gera mais de 1024 colunas.

**F5. Carregar amostra.** Arrastar WAV/AIFF/FLAC curto (até 10 s) para o GOLPE; forma de onda mínima; aviso se a amostra tiver pouca energia na banda da TINTA (o portador precisa cobrir a faixa das linhas).

**F6. Exportar a revelação.** Menu → PNG da LUPA na CHAVE, para mostrar a obra.

Estados que a proposta deve desenhar: sem imagem carregada; sem amostra (só MIDI out); transporte parado; combinação CHAVE/espaçamento inviável; CPU alta.

## Direção estética

Pedimos duas direções distintas, ambas sóbrias e instrumentais, nenhuma "gamer" ou skeuomórfica de hardware vintage.

- **A — Caderno de laboratório.** Claro: papel milimetrado, traço de grafite, anotações à margem, a trajetória desenhada como diagrama de física. A LUPA vira uma lâmina de microscópio. Tom: pesquisa, segredo de ofício.
- **B — Fósforo.** Escuro: osciloscópio e tela de fósforo, um acento de cor, persistência luminosa nos golpes. A LUPA brilha quando a CHAVE é encontrada. Tom: palco, performance.

Princípios para as duas:

- Dados antes de ornamento: trajetória, linha do tempo e LUPA são a decoração.
- Números com unidade sempre que houver unidade (Hz, ms, dB, col/s).
- Humor técnico discreto é bem-vindo (a CHAVE como "foco"), sem piada visual explícita.
- **Proibido:** logotipo, rosto, capas ou qualquer imagem de Aphex Twin ou da Warp; a referência é conceitual. Imagens de exemplo devem ser procedurais (anel, olhos, sorriso geométricos), como a do repositório.

Referência anexa: `substituicao_chave_vs_comum.png` mostra como o mesmo som aparece em N = 1024 e em N = 16384.

## Restrições técnicas de plugin

A proposta será implementada em `juce::Graphics` (sem WebView na v1), então tudo deve ser desenhável com vetores, texto e imagens rasterizadas simples.

| Tema | Restrição | Origem |
| --- | --- | --- |
| Tamanho | Janela padrão 960 × 600 px lógicos, redimensionável com proporção fixa; mínimo 720 × 450; variante CIFRA-Q (só MIDI) cerca de 600 × 360 | decisão de projeto \[recomendação\] |
| Escala | Coordenadas lógicas, desenho vetorial; testar 100/150/200 % | base 18 §2.3 |
| Renderização | Visualizações repintam só a região suja, a 30–60 Hz; a LUPA calcula a FFT na thread da UI, nunca na de áudio | base 18 §2.1 e §4; base 20 C6 |
| Custo da LUPA | Em N = 32768 cada quadro custa caro e chega a \~0,7 s de janela a 48 kHz; a UI deve aceitar atualização mais lenta nesse modo | SPEC §4.7 \[recomendação\] |
| Dados da UI | Golpes e blocos chegam por fila que descarta quando cheia; a UI pode perder quadros, nunca travar | base 20 C6 |
| Teclado | Hosts capturam teclado; não depender de atalhos para funções primárias | base 18 §3 |
| Acessibilidade | Todo controle com nome, valor em texto com unidade e incremento por teclado; nada comunicado só por cor; contraste alto nas duas direções | base 18 §3 \[recomendação\] |
| Fontes | Só fontes com licença que permita embutir em software GPLv3 (ex.: SIL OFL); citar a licença no entregável | ADR-001 (proposta) |
| Ícones/arte | Desenhados para o projeto ou com licença livre declarada | ADR-013 |

Controles disponíveis sem custo extra no JUCE: knob rotativo, slider, botão/toggle, combo, campo numérico, arrastar e soltar de arquivos. Controle novo é possível, mas cada um deve ser justificado na proposta.

## Entregáveis e critérios de avaliação

A proposta deve entregar sete peças, em ordem; a tela principal vem primeiro e sozinha, para revisão, antes das demais.

- [ ] **E1. Tela principal** a 960 × 600, nas direções A e B, modo Plana, TINTA em Substituição, LUPA em N = 1024.
- [ ] **E2. Sequência da revelação** (3–5 quadros): N = 1024 → CHAVE, com os medidores mudando.
- [ ] **E3. Modo Caos**: a mesma tela com o chão vindo da imagem e os controles de Caos visíveis.
- [ ] **E4. Fluxos de carga** de imagem (F4) e amostra (F5), incluindo os estados de erro.
- [ ] **E5. Folha de componentes**: knob, segmentado, toggle, campo numérico com unidade, indicador CHAVE/δ com estado inviável, medidor de Legibilidade/Ocultação, marca de golpe.
- [ ] **E6. CIFRA-Q**, a variante só MIDI (sem TINTA nem GOLPE).
- [ ] **E7. Notas de interação**: o que cada gesto faz, estados vazios, o que acontece com o transporte parado.

Como avaliaremos (0–3 cada, nota visível por item; o total orienta, não decide sozinho):

| Critério | 3 significa |
| --- | --- |
| Revelação | A troca de N é o gesto mais memorável da tela e funciona sem explicação |
| Hierarquia | Os 5 controles P da QUEDA e os 3 da TINTA se encontram em menos de 3 s |
| Fidelidade | Todos os rótulos batem com o vocabulário; dependências da seção 4 estão representadas |
| Viabilidade em JUCE | Nada exige WebView, shader customizado ou controle sem justificativa |
| Acessibilidade | Valores legíveis em texto, nada só por cor, contraste alto nas duas direções |

## Fora do escopo e perguntas abertas

Fica fora desta proposta: a UI do modo GRAVURA (offline, M4; no máximo um item de menu desabilitado), webcam como fonte de imagem, eixo logarítmico na CHAVE, AAX e qualquer WebView.

Perguntas que a proposta pode responder com opinião justificada:

- [ ] A LUPA deve ocupar o centro da tela ou uma faixa inferior expansível?
- [ ] Direção padrão: clara (A) ou escura (B)? Vale oferecer as duas como tema?
- [ ] A trajetória da QUEDA e a LUPA podem compartilhar o mesmo eixo de tempo?
- [ ] Onde mostrar os 4 rolos simultâneos sem poluir a trajetória?

Decisões ainda abertas no projeto, que a proposta não deve fixar: o nome definitivo (CIFRA é provisório; alternativas QUIQUE e RICOCHETE) e a licença (GPLv3 proposta), que restringe as fontes utilizáveis.
