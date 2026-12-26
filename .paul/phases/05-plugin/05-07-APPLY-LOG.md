# APPLY-LOG — 05-07 (LUPA ao vivo, Exportar revelação, LUPA sobre arquivo)

Skills: plugin-test-harness e rt-safety-reviewer carregadas nesta sessão (required); dsp-implementer e
aliasing-auditor não se aplicam (nada em `src/core/`, sem reamostragem).

## Task 1 — ADR-030, fluxo da LUPA, Revelacao e PainelLupa ao vivo · DONE → qualify PASS
- ADR-030 em DECISIONS; AC-L2 sem o [pendente] (recusa de fs ≠ 48 kHz); FONTES "LUPA (plano 05-07)".
- `AlimentoUi`: `PedacoLupa` (256 amostras da saída final + n0, p0, dp, loop) em `FifoSpsc<…, 512, DescartarMaisNovo>`;
  o processBlock empurra só com editor aberto, depois do ganho de saída e da guarda (`lupaMono_` pré-alocado).
- FUNDIÇÃO publica a ImageTable também para a UI (`ligarImagensUi`), leitor único = message thread; o triplo buffer é
  preparado uma vez no construtor do processor (o leitor pode existir antes do prepareToPlay, RT-02).
- `src/plugin/lupa/Revelacao` (C++ puro): anel com posição em float, STFT Hann periódica, hop N/4, só a faixa e a
  duração da vista, matriz em double, medianas por bin; `lupa/Lente.h` (ρ como o Medidor).
- `PainelLupa` novo: N (o N1 sempre na lista, marcado CHAVE), ↕ Enquadrar (só N ≥ N1; f_lo − δ … f_hi + δ × C/c,
  limitado a 64 s com aviso), leitura Δt/Δf, chip do canvas, Contraste (−120 … −12 dB), Normalizar por fileira,
  rótulos de frequência e tempo, faixa TINTA tracejada; espectro com foco, teclas (←/→, E, F, ↑/↓), roda do mouse e
  AccessibilityHandler; timer próprio 60/10/4 Hz; "nesta lente" a 2 Hz com "—" e motivo.
- Indicador CHAVE: clique viável → LUPA em N1 + Enquadrar; estado "ativo" quando a LUPA está assim (fecha a
  pendência do 05-06); inviável → N1 = 16384 (como planejado no 05-06; antes não havia handler).
- CPUI v2 com a vista (lê v1 → vista padrão); `FonteEditor` ganha vistaLupa/definirVistaLupa/imagensUi.
- Evidência: `ctest` 179/179 (172 + 7 novos em `test_plugin_lupa.cpp`, 250 asserções), build sem avisos nos
  nossos fontes.
  - [medido] matriz contra DFT direta: |Δ| máx. 8,6e-13 dB (N 1024), 2,0e-11 dB (N 4096) — AC-1 pede ≤ 1e-9.
  - [medido] nesta lente (N = 16384) na janela do Medidor: ρ 0,810163 = ρ₁ do Medidor 0,810163; N = 1024: ρ 0,349.
  - 600 blocos com a LUPA drenando: 0 alocação, saída bit a bit igual ao processor sem editor, 0 descartes.
  - FIFO cheia sem leitor: 800 − 512 = 288 descartes contados, 0 alocação; desligada não copia.

### Desvios da Task 1
- D1: `src/fundicao/Fundicao.h/.cpp` (`ligarImagensUi`) fora de `files_modified`: o I de "nesta lente" precisa ser
  a mesma ImageTable do Medidor sem um terceiro leitor no mesmo triplo buffer (RT-24); padrão do 05-05/05-06.
- D2: `comVirgula(v, 0)` não arredondava (`juce::String(double, 0)` escreve o número inteiro): corrigido em
  `ui/Tema.cpp`. Bug latente do 05-06 (só aparecia com 0 casas); nenhum teste do 05-06 mudou.
- D3: layout da LUPA difere do canvas: Contraste e Normalizar numa linha própria acima dos três medidores (o canvas
  tem dois medidores e põe os controles na mesma linha); o espectro tem 140 px em vez de 184 (ADR-029 pôs o 3.º
  medidor). Rótulo "Contraste" no lugar de "Piso" (ADR-022).
- D4: lista de N = {1024, 4096, N1 ou 16384, 32768}: com a CHAVE em 8192 o 8192 entra no lugar do 16384 (o canvas só
  previa N1 = 16384); `VistaLupa` aceita 8192.
- D5: chip para N > N1 sem Enquadrar: "ENQUADRE ↕" [recomendação] (o canvas não tem esse quadro).
- D6: matriz em double (o PLAN não dizia; float dava 3,8e-6 dB e reprovava o AC-1).

## Task 2 — Exportar revelação (PNG + tEXt) e LUPA sobre arquivo, com golden · DONE → qualify PASS
- `lupa/ExportarPng`: PNG 8 bits cinza próprio (assinatura, IHDR tipo 0, tEXt, IDAT zlib com filtro 0, IEND) e
  CRC-32 da PNG spec; `pixelDb` = round(255·clamp((dB − C)/(−C))).
- `PainelLupa::exportarPng/metadadosPng/pixelsPng`: um pixel por (bin, quadro), fileira 0 = frequência mais alta,
  com Normalizar; tEXt `CIPHRA:N`, `fs`, `contraste_db`, `normalizar`, `chave` (N1, m, f_lo, R, c, δ), `vista`
  (k_min, bins, hop, quadros), `rho1`/`rho2` (só com imagem e trecho ≥ N), `modo`, `Software`. Menu "Exportar
  revelação…" (FileChooser assíncrono) e "Abrir arquivo na LUPA…".
- `lupa/ArquivoLupa`: `lerArquivo` (WAV/FLAC, mono = média, recusa fs ≠ 48 kHz com a mensagem da ADR-030,
  lixo/truncado/extensão com motivo), `lerLinhas` (p(n) = n·c/fs desde 0), `LeitorArquivo` (juce::Thread; o último
  pedido vence; cancelamento entre blocos de 65 536 amostras; resultado buscado no timer da LUPA). Modo arquivo:
  revelação do arquivo inteiro, troca de N refeita na thread, "◂ ao vivo", soltar WAV/FLAC sobre a LUPA.
- Golden `lupa_arquivo.wav/.json` gerados por `gen_golden.gerar()` (rosto(16), c = 4, 4 s, int16) e acrescentados
  ao MANIFEST sem regenerar os demais (`nota_05_07`); `--check`: 45 arquivos, 0 divergências.
- Evidência: `ctest` 186/186 (+6 casos Catch2 e `plugin.lupa_png_leitor_independente`).
  - [medido] arquivo do golden: |ΔL|/max|L| = 1,5e-15 (AC pede ≤ 1e-6); ρ₁ 0,959892 = golden 0,959892.
  - WAV 24, WAV float32, FLAC 16, FLAC 24 regravados: amostras idênticas (memcmp) e mesma leitura.
  - [medido] PNG 197 × 2049 (N 4096, Normalizar, −48 dB): pior pixel 0 LSB pelo libpng do JUCE e pelo zlib do
    Python; CRC de todos os chunks válido nos dois.
  - [medido] tEXt ao vivo (12 s da Substituição padrão, N1 + Enquadrar): ρ₁ 0,819, ρ₂ 0,399.
  - [medido] `abrirArquivo` volta em 0,1 ms; o resultado chega em 66 ms (4 s de arquivo).

### Desvios da Task 2
- D7: PNG sem o `PNGImageFormat` do JUCE (só escreve RGB/RGBA, sem tEXt): escritor próprio de ~150 linhas, lido de
  volta por dois leitores independentes. O PLAN previa o escritor do JUCE + chunks inseridos.
- D8: arquivo limitado aos primeiros 64 s (vista e leitura), com aviso — o mesmo limite do anel ao vivo (ADR-030 (4));
  a vista em N = 1024 de um arquivo longo custaria ~50 MB em double. [recomendação]
- D9: regravação sem perda nos testes por `AudioFormatWriter::write(const int**)`; `writeFromFloatArrays` do JUCE
  não é sem perda em inteiro (escala 2^(b−1) − 1 na escrita e 2^(b−1) na leitura).
- D10: a lente e os ρ do modo arquivo usam a ImageTable atual do plugin (copiada na message thread para o pedido);
  o teste do golden chama `lerLinhas` com as linhas e o I do golden (rosto(16)).

## Task 3 — Capturas E2, documentação, TSan e revisão RT · DONE_WITH_CONCERNS → qualify PASS (com D11 a confirmar)
- Capturas (`ciphra_capturas`): `revelacao_lupa_{1..5}_fosforo.png`, `revelacao_lupa_5_caderno.png` (painel da LUPA,
  456 × 324) e o E1 refeito com a LUPA; `figuras.py` copia e monta `docs/img/revelacao_lupa.png` (tira dos 5).
- Docs: SPEC §4.7 (LUPA ao vivo, nesta lente, PNG, arquivo) e §5 (3 linhas); USAGE ("A LUPA", "Exportar revelação
  e abrir arquivo", Tab sem ROLO); ui/README (itens fechados + D11); README (status 05-07, imagem E2);
  README-Plugin (arquivos de `lupa/`).
- TSan `[lupa],[ui],[medidor]`: 25 casos, 696 asserções, 0 avisos em 5 rodadas (3 sob gdb). Uma 1.ª rodada (código da
  Task 2) teve um SIGSEGV no teste de recusas, sem aviso de corrida; não reproduziu (ver RT-REPORT, Pendências).
- Revisão RT (`05-07-RT-REPORT.md`): aprovado, 0 S1/S2/S3; acrescentado `static_assert(is_always_lock_free)` aos
  atômicos da vista.
- Evidência final: `ctest` 186/186; `gen_golden --check` 45 arquivos, 0 divergências.

### Desvios da Task 3
- D11 (**a confirmar no checkpoint**): Contraste conta do **topo da vista** (máximo da matriz mostrada), não de 0 dB
  absoluto. Motivo `[medido]`: com o patch padrão a banda da TINTA fica em −72 … −56 dBFS (p50/max, N1) e tem ~30 dB
  de faixa (p5 −29 dB abaixo do topo); com piso absoluto o quadro 4 do canvas (−84 dB) sai quase preto e o 5
  (Normalizar, −60 dB) sai todo claro. VOCABULARIO ("piso em dB da vista") comporta a leitura; o AC-3 passa a usar
  dB − topo na fórmula do pixel, e o PNG ganha `CIPHRA:topo_db` para recuperar o dB absoluto. Padrão de Contraste
  continua −60 dB.
- D12: quadros 4 e 5 das capturas em −24 e −18 dB (o canvas diz −84 e −60), porque com D11 os valores do canvas
  espremem a banda no claro; o rosto (anel e sorriso) aparece, mas as faixas verticais dos golpes ainda pesam.
- D13: capturas drenam a FIFO da LUPA no laço (sem message loop o timer de 60 Hz não roda; a FIFO de 512 pedaços
  guarda só 2,7 s) e tocam notas até o fim (sem cauda preta).

## Status
| Task | Status | AC |
|---|---|---|
| 1 | DONE | AC-1, AC-2, AC-5, AC-6 (áudio) |
| 2 | DONE | AC-3, AC-4 |
| 3 | DONE_WITH_CONCERNS (D11) | AC-6 (TSan, RT) |
