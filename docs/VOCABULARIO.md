# CIPHRA — Vocabulário congelado (v1.2)

**Escopo.** Termos do domínio do plugin CIPHRA. Este arquivo é o ato inaugural do projeto: código, parâmetros, testes, commits e documentos usam **exatamente** estes nomes. Mudança só por ADR em `docs/DECISIONS.md` com versão nova deste arquivo.
**Data.** 2026-11-04 (v1.0); 2026-11-30 (v1.1, ADR-020: Margem de mascaramento); 2026-12-25 (v1.2, ADR-022 e ADR-029: termos de UI). **Estado.** Congelado.

| Termo | Definição operacional | Símbolo / ID no código | Não confundir com |
|---|---|---|---|
| **CIPHRA** | O plugin: rolos de bateria gerados por física (QUEDA) que escrevem uma imagem oculta (TINTA) legível apenas com a CHAVE. | `ciphra` | — |
| **QUEDA** | Motor que gera um rolo a partir de um corpo que quica. Herdeiro do conceito BUCEPHALUS. | `queda::` | "roll" de sampler por subdivisão de grade |
| **Golpe** | Um impacto do corpo: instante, energia, posição, zona. Vira nota MIDI e/ou dispara a voz. | `Golpe {t, v, x, zona}` | nota MIDI (o golpe é anterior à nota) |
| **Molde** | Lista normalizada de golpes (t∈[0,1], v∈(0,1]) produzida fora do audio thread; o audio thread só a escala. | `Molde`, `K_MAX = 256` | o rolo agendado |
| **Rolo** | Um molde instanciado no tempo do host (duração L, inversão, quantização aplicadas). | `Rolo` | — |
| **Superfície** | Geometria de contato: `Plana` (forma fechada) ou `Caos` (caixa 2D com piso h(x)). | `queda.modo` | — |
| **MESA** | Acoplamento em que o piso h(x) e a restituição local e(x) vêm da própria imagem. | `queda.mesa_amp`, `queda.mesa_beta` | a superfície plana |
| **Restituição** | Coeficiente e ∈ [0,05; 0,98]: razão entre velocidades normais depois/antes do contato. | `e` | amortecimento do som |
| **Peso** | Ex-"Gravidade". Com L fixado, g não muda tempos (SPEC §3.3); Peso escala energia → velocity e brilho. | `queda.peso` | gravidade física |
| **Deriva** | Velocidade horizontal inicial no modo Caos (adimensional). | `queda.deriva` | — |
| **Quantização morfável** | t_final = (1−q)·t_fís + q·t_grade. | `queda.quant` (q) | quantização de DAW |
| **Inverter** | Espelha o molde no tempo: o rolo acelera e termina no alvo. | `queda.inverter` | reverse de áudio |
| **Piso de intervalo** | Δt mínimo entre golpes após agendamento (3 ms por padrão). | `queda.dt_min` | — |
| **GOLPE (voz)** | Voz interna de amostra disparada por golpes, com variação contínua. | `golpe::Voz`, pool de 32 | sampler multi-amostra |
| **FUNDIÇÃO** | Thread de trabalho que constrói moldes, tabelas de imagem e coeficientes. Nunca toca o áudio. | `Fundicao` | thread de mensagens |
| **TINTA** | Motor que escreve a imagem em linhas espectrais finas. Herdeiro do conceito EQUATION. | `tinta::` | síntese aditiva genérica |
| **Linha** | Componente de banda estreita associado a uma fileira da imagem, centrado em bin da CHAVE. | `f_r = (k0 + m·r)·fs_ref/N1` | parcial harmônico |
| **δ (espaçamento)** | Distância entre linhas vizinhas, δ = m·fs_ref/N1. | `tinta.m` | — |
| **CHAVE** | Par (N1, fs_ref) — janela de análise que resolve as linhas — mais o eixo (linear). | `tinta.chave_n1` | criptografia (a CHAVE **não** é segredo criptográfico) |
| **Comum** | Resolução de espectrograma "de uso corrente", N2 = 1024 como referência de teste. | `N2` | — |
| **Coluna** | Fatia temporal da imagem; taxa c colunas/s com c ≤ δ/2. | `tinta.colunas_por_s` | quadro da STFT |
| **Modo de escrita** | `Positivo` (soma linhas), `Entalhe` (remove energia nas linhas), `Substituição` (troca o portador pelas linhas). | `tinta.modo` | — |
| **Portador** | O som que esconde a tinta: a saída do GOLPE e/ou o sidechain. | `portador` | carrier de AM/FM |
| **VÉU** | Nível da tinta relativo à energia do portador na banda (SMR alvo, dB); só no modo Positivo. | `tinta.veu` | máscara psicoacústica completa (não implementada) |
| **PINCEL** | Quanto o envelope do portador (densidade do rolo) modula a tinta: p = 0 constante, p = 1 segue o rolo. | `tinta.pincel` | — |
| **Legibilidade (ρ₁)** | Correlação de Pearson entre a imagem e a reconstrução por \|STFT_N1\| amostrada nas linhas, média por coluna. | `rho_chave` | SSIM (métrica futura) |
| **Ocultação (ρ₂)** | Mesma medida com N2; quanto menor, mais oculto. | `rho_comum` | inaudibilidade (medida por escuta, não por ρ) |
| **Margem de mascaramento** | Quanto (dB) a tinta fica abaixo do limiar de mascaramento do portador, por banda e por quadro, estimado por modelo psicoacústico; positivo = abaixo do limiar. Estimativa, não prova de inaudibilidade (ADR-020). | `margem_mascaramento` | Ocultação (ρ₂, é visual); inaudibilidade (medida por escuta, AC-E1) |
| **LUPA** | Espectrograma da UI com N selecionável e normalização por fileira — a "revelação". | `ui::Lupa` | analisador de espectro comum |
| **GRAVURA** | Modo offline (CLI primeiro) que otimiza o sinal por L-BFGS para maximizar ρ₁ e minimizar ρ₂. | `ciphra-gravura` | — |
| **Enquadrar** | Ação da LUPA que ajusta a vista à banda da imagem (f_lo − δ a f_hi + δ) e à duração da imagem. Estado de UI (ADR-022). | `ui::Lupa::enquadrar` | zoom livre |
| **Normalizar por fileira** | Opção da LUPA que normaliza cada fileira da revelação pelo seu máximo, para ler a imagem independente da energia do portador. Estado de UI. | `ui::Lupa` (`normalizar`) | normalização de áudio (ganho) |
| **Exportar revelação** | Grava em PNG a revelação que a LUPA mostra (N, vista e normalização atuais). | menu do editor | exportar áudio |
| **Avançado** | Painel do editor com os parâmetros que não estão na tela principal, por seção (QUEDA, GOLPE, TINTA, Saída). | `ui::Avancado` | "modo expert" com outros parâmetros |
| **Gatilho** | O que solta o corpo: uma nota MIDI (Nota) ou o transporte do host (Transporte). Nome de UI de `queda.gatilho`. | `queda.gatilho` | trigger de amostra (a voz do GOLPE) |
| **Relevo da mesa** | Nome de UI da amplitude do perfil da MESA no Caos: quanto a imagem levanta o chão. | `queda.mesa_amp` | Relevo da tinta (não existe) |
| **Mesa → restituição** | Nome de UI do quanto a altura da MESA no ponto do impacto muda a restituição no Caos. | `queda.mesa_beta` | Restituição (`queda.restituicao`) |
| **Contraste** | Piso em dB da vista da LUPA: o que fica abaixo dele aparece escuro. Estado de UI (ADR-022). | `ui::Lupa` (`contraste_db`) | Piso de intervalo (`queda.dt_min`) |
