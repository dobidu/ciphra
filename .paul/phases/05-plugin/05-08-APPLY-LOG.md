# APPLY-LOG — 05-08 (cargas F4/F5, presets de fábrica, fechamento da fase 05)

Skills: plugin-test-harness (testes `[cargas]`, `[presets]`) e rt-safety-reviewer (revisão da fase); dsp-implementer e
aliasing-auditor não se aplicam (nada em `src/core/`; a amostra não é reamostrada, ADR-031 (4)).

## Task 1 — ADR-031 e F4 (imagem) · DONE → qualify PASS
- ADR-031 em DECISIONS (8 itens). FONTES "Cargas e presets (plano 05-08)": APIs do JUCE 9.0.5 conferidas nos headers
  e BT.709-6 item 3.2 lido no PDF oficial da ITU.
- `cargas/CargaImagem`: `lerImagem` (só .png/.jpg/.jpeg), luminância BT.709 com alfa sobre preto, `propor()`,
  `reduzir` (média de área, `fundicao::reamostrarImagem`), `recortarColunas`.
- `cargas/TarefaFundo`: `juce::Thread` por painel, o último pedido vence.
- `Sobreposicao` (Componentes): título, linha, texto, pares, seletor 64/96/128, botões, Esc = Cancelar,
  AccessibilityHandler.
- PainelTinta: zona com arrastar (lê durante o arraste e mostra W × H antes de soltar), Escolher arquivo…, Recorte,
  Grande demais, Colunas demais, Erro; Escrever reduz na tarefa e chama `carregarImagemUsuario`, que põe `tinta.linhas`.
- Evidência: `[cargas]` casos F4 verdes (BT.709 em pixels conhecidos, os 3 casos do canvas, redução contra o cálculo
  direto, ImageTable R × C publicada com `amp(c, R−1−y) = lum` |Δ| ≤ 1e-6, Cancelar não muda o XML do APVTS nem a
  fonte, arquivo inválido mantém a imagem).

## Task 2 — F5 (amostra) e estado · DONE → qualify PASS
- `cargas/CargaAmostra`: WAV/AIFF/FLAC, mono = média, corte em 2^17, espectro e energia na banda.
- PainelGolpe: Longa demais ("Usar os 2,73 s iniciais"), Portador fraco (< 2 %, Manter / Trocar amostra), linha de
  energia ao vivo (recalcula quando a CHAVE ou as fileiras mudam).
- Processor: nomes das cargas, `versaoAmostra`, `amostraAtual`; CPUI v3 (nomes, preset); lê v1/v2.
- Evidência:
  - Leitura 16/24/float WAV, 16/24 AIFF, 16/24 FLAC: |Δ| ≤ 1e-4 (16 bits) / 1e-6 contra 0,75·x.
  - Energia contra DFT direta do mesmo tamanho (com zeros): |Δ| ≤ 1e-3 (ruído, seno dentro, seno fora).
  - Altura a 44,1 e 96 kHz: pico da FFT a ±1 cent de 1 kHz.
  - AC-F2 com imagem e amostra do usuário: dois processors do mesmo blob, 10 s, saída bit a bit igual; o editor novo
    mostra os nomes e a energia sem reabrir arquivo.
  - 0 alocação no processBlock com trocas de imagem e amostra.
- Commit 9be4074 (Tasks 1 e 2).

## Task 3 — presets, capturas E4, docs, TSan, RT da fase · DONE (TSan e veredito no RT-REPORT)
- `Presets` (7 programas), seletor no cabeçalho (PopupMenu), `setCurrentProgram` troca as cargas do usuário pelas
  padrão.
- `tests/test_plugin_presets.cpp`: por preset CHAVE válida, 10 s sem NaN/Inf, pico, AC-F2 bit a bit (e igual ao preset
  aplicado direto), 0 alocação; nome/índice/bypass/fora da faixa/estado. Grava `out/docs/presets.md`.
- `[medido]` pico 10 s (nota a cada 0,5 s, vel 127) e ρ (Medidor, últimos 8 s):

  | Preset | Pico (dBFS) | ρ₁ | ρ₂ |
  |---|---|---|---|
  | Padrão | −3,6 | 0,84 | 0,51 |
  | Positivo legível | −4,0 | 0,44 | 0,65 |
  | Entalhe | −3,9 | −0,55 | −0,31 |
  | Véu baixo | −3,9 | 0,04 | 0,10 |
  | Pincel | −3,9 | 0,37 | 0,57 |
  | Caos na mesa | −3,8 | 0,75 | 0,35 |
  | Rolo invertido | −6,2 | 0,85 | 0,53 |

- Capturas E4 (`ciphra_capturas`: 9 estados × 2 temas) e `docs/img/cargas.png` (figuras.py).
- Docs: USAGE (Carregar imagem, Carregar amostra, Presets com a tabela), SPEC §5 (linha das cargas, CPUI v3) e §6,
  ui/README, README, README-Plugin.
- ctest 199/199; `gen_golden --check` 45 arquivos, 0 divergências.

## Desvios
- D1: `src/plugin/cargas/TarefaFundo.h` não estava em `files_modified` (a thread de trabalho dos dois painéis; padrão do
  `LeitorArquivo` do 05-07). `Sobreposicao` foi para `ui/Componentes` (arquivo existente).
- D2: textos padrão "rosto64 (padrão)" (já aprovado no 05-06) em vez de "rosto (padrão)"; "amostra de teste (padrão)".
- D3: Colunas demais ganhou um terceiro botão Cancelar (o canvas tem dois).
- D4: a energia na banda não é salva no estado: é recalculada do espectro ao abrir o editor (é derivada).
- D5: "Recortar em 1024 colunas" guarda o começo (esquerda) da imagem `[recomendação]`.
- D6: grande demais = lado > 2048 px (ADR-031 (7), nova); colunas demais é julgado antes, com 64 fileiras.
- D7: nenhum preset precisou de `saida.ganho` ≠ 0: o pico mais alto é −3,6 dBFS (margem > 1 dB sem ajuste).
- D8: textos das sobreposições encurtados depois das capturas para caber nos painéis: Duração "42,5 s a 2 col/s"; linha
  "W × H px · nome" (corta o nome, não o tamanho); Longa demais com texto de uma linha e botões lado a lado.
- D9: o teste de Enter/Espaço chama o `onClick` do botão (o `triggerClick` do JUCE é assíncrono e o teste não tem
  message loop).

## Preocupações para o checkpoint
- C1: "Véu baixo" quase não se lê (ρ₁ 0,04): com VÉU −24 dB a escrita fica abaixo do portador GOLPE nesta janela.
  Trocar para −18 dB ou outro uso do VÉU? Decisão do Carlos.
- C2: "Positivo legível" tem ρ₂ (0,65) > ρ₁ (0,44): a imagem é mais visível sem a CHAVE (é o Positivo). O nome pode
  enganar; sugestão "Positivo visível" ou trocar o conteúdo.
- C3: "Entalhe" dá ρ negativo (imagem em negativo); está explicado no USAGE.
- C4: "Solte para escrever" e "arquivo ilegível" aparecem truncados na zona estreita do painel TINTA (fonte grande
  do nome da zona).
