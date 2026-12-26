# APPLY-LOG — 05-06 (editores E1 e E6, temas, ROLO, medidores)

Data: 2026-12-25. Branch `paul/05-06`. PLAN aprovado pelo Carlos ("1") na mesma sessão.
Skills: `plugin-test-harness` (testes de UI), `rt-safety-reviewer` (Task 3).

## Task 1 — ADR-029, VOCABULARIO v1.2, fontes, temas, componentes → DONE, qualify PASS
- **Fontes:** google/fonts no commit `ba5b6e57`, arquivos sem modificação, OFL.txt de cada família em `resources/fontes/`. A licença foi lida nos cinco OFL.txt: SIL OFL 1.1. Os avisos de copyright aparecem no "Sobre". Ficam embutidas como BinaryData (`CiphraFontes`, 1,3 MB).
- **ADR-029** registra as quatro escolhas do Carlos (2026-12-25). A VOCABULARIO v1.2 só acrescenta os 8 termos de UI. FONTES ganhou a seção "UI e fontes": licenças e APIs JUCE conferidas no header. O `docs/ui/README` fecha as duas pendências.
- **Tema:** `LookAndFeel_V4` com as paletas tiradas das variáveis CSS do canvas (`Main.dc.html`, objetos A e B). Fonte por papel (rótulo, título, número, nota) com `withPointHeight` (= font-size do CSS) e `wght` nas variáveis.
- **Componentes E5:**
  - knob, campo, barra, segmentado, interruptor, botão de alternar, lista, indicador CHAVE (viável/ativo/inviável), medidor, zona de soltar;
  - attachments por ID e `componentID` = ID de PARAMS;
  - teclado de E7: setas ±1, Page ±10, Home/End; duplo clique = padrão; clique no valor = digitar;
  - `AccessibilityHandler` próprio nos componentes de leitura.

## Task 2 — Editores, ROLO, medidores, estado → DONE, qualify PASS
- **Editores:**
  - `EditorCIPHRA` 960 × 600 com as medidas do canvas: cabeçalho 44, colunas 248 | 456 | resto, QUEDA 388, ROLO 196;
  - `EditorQ` 600 × 360;
  - ordem de Tab explícita por seção;
  - timers: ROLO a 30 Hz, o resto a 10 Hz.
- **ROLO:**
  - golpes chegam por `AlimentoUi`: FIFO SPSC 1024 com amostra absoluta, índice na agenda e slot do rolo; o Molde vem de um triplo buffer da UI publicado pela FUNDIÇÃO;
  - trajetória balística a partir do Molde; chão da Plana hachurado; no Caos, o chão é o perfil da imagem;
  - linha do tempo na grade; rolos anteriores vazados; aviso de transporte parado sobre o último rolo, esmaecido.
- **Medidores:**
  - Legibilidade, Ocultação e Margem lidos de `numerosMedidor()`;
  - "—" com motivo: medindo · janela de 8 s; medindo · CHAVE nova (até a janela publicada terminar 8 s depois da troca); sem coluna da imagem; só a 48 kHz; sem portador;
  - Margem com ⚠ e borda tracejada quando há quadro perturbado.
- **TINTA:** miniatura e perfil da imagem, Escrita 2 × 2, quatro knobs (VÉU desabilitado fora de Positivo, com nota), dl Banda/δ/Imagem. Com a CHAVE inviável: caixa de alerta, correção em um clique (N1 = 16384) e Abrir Avançado.
- **Estado:** tema no bloco `ui` do CPHS ("CPUI" v1); o esquema v1 não mudou.
- **Testes:** `test_plugin_ui.cpp` com 9 casos e 2 casos novos em `test_plugin_q.cpp`. `ctest` **172/172** (161 + 11). Também passam sem `DISPLAY`. Build com 0 avisos nos nossos fontes.
- Commit `dc5c859` (Tasks 1 e 2 juntas: os componentes e os painéis dependem um do outro).

## Task 3 — TSan, revisão RT, capturas, documentos → DONE, qualify PASS
- **Capturas** (`tools/docs/capturas.cpp` reescrito; novo `capturas_q.cpp`, executável próprio como `ciphra_tests_q`):
  - E1 Fósforo, Caderno, Caos, parado e inviável; E6 Fósforo e Caderno;
  - `figuras.py` copia para `docs/img/` e `editor.png` passa a ser o E1 Fósforo.
- **Revisão RT:** `05-06-RT-REPORT.md`, aprovado com S3. RT-30 fica aberto (custo de `getHighResolutionTicks` fora do Linux); RT-31 foi corrigido (o editor drena a FIFO velha ao abrir).
- **TSan** `[medido]`: plugin `[ui],[medidor]` 12 casos e CIPHRA-Q 6 casos, **0 avisos**.
- **Documentos:** SPEC §5 (golpes → UI detalhado, Molde → UI, atômicos de carga e transporte, tema); USAGE (seção "A janela" e a janela do Q); README-Plugin (arquivos novos); README (estado, imagens, comandos).

## Desvios
| # | Desvio | Classificação | Por quê |
|---|---|---|---|
| D1 | `EventoGolpe` ganhou `indice` e `rolo` (`src/core/queda/Agendador.*`, fora de `files_modified`) | code, aceito | O ROLO agrupa golpes por rolo com rolos sobrepostos; sem isso a UI teria de adivinhar. Duas atribuições no `emitir`; golden e testes do núcleo iguais |
| D2 | Carga do bloco por EMA atômica própria, não `AudioProcessLoadMeasurer` | code | O do JUCE trava `SpinLock` (try-lock no callback, lock no `reset`) |
| D3 | `FonteEditor.h`, `AlimentoUi.h`, `EstadoUi.h` em `src/plugin/`, não em `ui/` | estrutura | São contrato processor ↔ editor, usados pelos dois processors |
| D4 | Temas como funções de paleta num `Tema` só, não arquivos `TemaFosforo`/`TemaCaderno`; painéis em `Paineis.*` e editores em `Editores.cpp` | estrutura | Mesmo LookAndFeel, só a paleta e as fontes mudam |
| D5 | Legibilidade sem o valor "nesta lente" e sem o traço da CHAVE | escopo | A lente é da LUPA (05-07); no 05-06 a barra é ρ₁ |
| D6 | Conteúdo do "Avançado ▸" não está no canvas: painel sobreposto com todos os parâmetros que não estão na tela, por seção | `[recomendação]` | Assim os 42 (CIPHRA) e os 21 (Q) têm exatamente um controle cada (teste) |
| D7 | Medidores de 124 px (canvas: dois de 112) | layout | Três medidores e o valor da Margem "⚠ −54,3 dB" não cabem em 112 |
| D8 | Chip "Transporte parado" do cabeçalho vira só "❙❙" quando falta espaço; o texto vai para o aviso no ROLO | layout | Em 960 px o cabeçalho com CHAVE de 286 px não deixa 132 px para o chip |
| D9 | Cabeçalho do Q sem CPU | canvas | `Q.dc.html` não tem CPU no E6 |
| D10 | Texto dos valores formatado na UI (casas pela faixa, inteiros, Duração por sync), sem mudar os parâmetros | code | O texto padrão do JUCE para `AudioParameterFloat` sem função dá 7 casas; mudar o parâmetro mudaria o texto no host (fora do escopo) |
| D11 | `tests/plugin_teste.h`: fonte embutida e texto desenhados antes do `ScopedJuceInitialiser_GUI` estático | teste | Mesma causa do 05-05: caches estáticos do JUCE (`StoredMemoryFonts`, `GlyphCacheRegistry`) morriam antes do `deleteAll()` (segfault na saída). Num host não ocorre |
| D12 | Limiar de CPU alta = 70 % do orçamento do bloco | `[recomendação]` | O canvas mostra 87 % como exemplo de alto, sem limiar |
| D13 | Ocultação nunca entra em alerta | `[pendente]` | Não há limiar com fonte para "visível no comum" |

## Pendências novas
- Limiar de alerta da Ocultação `[pendente]` (D13).
- Custo de `getHighResolutionTicks` no Windows/macOS (RT-30), a medir no benchmark da fase 06.
