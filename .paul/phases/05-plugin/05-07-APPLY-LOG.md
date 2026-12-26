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
