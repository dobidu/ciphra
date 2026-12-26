---
phase: 05-plugin
plan: 07
subsystem: ui
tags: [juce, lupa, stft, png, wav, flac, fifo-spsc, triplo-buffer]
requires:
  - phase: 05-06
    provides: editor E1, temas, área reservada da LUPA, três medidores, FonteEditor
  - phase: 05-05
    provides: Medidor ao vivo (ρ₁/ρ₂, janela de 8 s), analise::legivel/rho
provides:
  - LUPA ao vivo (N selecionável, Enquadrar, Contraste, Normalizar por fileira, "nesta lente")
  - Exportar revelação em PNG 8 bits cinza com tEXt (AC-L1)
  - LUPA sobre arquivo WAV/FLAC a 48 kHz em thread própria (AC-L2)
  - golden lupa_arquivo.wav/.json
affects: [05-08 (cargas F4/F5 e presets), 06 (pluginval com editor, leitor de tela, SIGSEGV do TSan)]
tech-stack:
  added: []
  patterns: ["escritor PNG próprio (JUCE só grava RGB/RGBA)", "FIFO SPSC de pedaços de saída para a UI, só com editor aberto", "Contraste contado do topo da vista"]
key-files:
  created: [src/plugin/lupa/Revelacao.h, src/plugin/lupa/Revelacao.cpp, src/plugin/lupa/Lente.h, src/plugin/lupa/ExportarPng.h, src/plugin/lupa/ExportarPng.cpp, src/plugin/lupa/ArquivoLupa.h, src/plugin/lupa/ArquivoLupa.cpp, tests/test_plugin_lupa.cpp, tests/png_check.py, tests/golden/lupa_arquivo.wav, tests/golden/lupa_arquivo.json, .paul/phases/05-plugin/05-07-RT-REPORT.md, .paul/phases/05-plugin/05-07-APPLY-LOG.md]
  modified: [src/plugin/AlimentoUi.h, src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/EstadoUi.h, src/plugin/FonteEditor.h, src/plugin/ui/Paineis.h, src/plugin/ui/Paineis.cpp, src/plugin/ui/Tema.cpp, src/plugin/ui/EditorCIPHRA.h, src/plugin/ui/Editores.cpp, src/plugin/CMakeLists.txt, src/fundicao/Fundicao.h, src/fundicao/Fundicao.cpp, reference/gen_golden.py, tests/golden/MANIFEST.json, tests/CMakeLists.txt, tests/test_plugin_ui.cpp, tools/docs/capturas.cpp, tools/docs/figuras.py, docs/DECISIONS.md, docs/ACCEPTANCE.md, docs/FONTES.md, docs/SPEC.md, docs/USAGE.md, docs/ui/README.md, docs/img/, README.md]
key-decisions:
  - "ADR-030: cargas F4/F5 no 05-08; arquivo com fs ≠ 48 kHz recusado; PNG 8 bits cinza + tEXt; anel de 64 s"
  - "D11 (Carlos, checkpoint 2026-12-26): Contraste contado do topo da vista; PNG leva CIPHRA:topo_db"
  - "Matriz da Revelacao em double (float reprovava o AC-1)"
patterns-established:
  - "Golden novo acrescentado ao MANIFEST sem regenerar os demais (nota_05_07)"
  - "Leitor independente (Python zlib/struct) para formato binário escrito por nós"
duration: "~6h"
started: 2026-12-25
completed: 2026-12-26
description: "LUPA ao vivo no E1 (STFT em double igual à DFT direta, 'nesta lente' = ρ₁ do Medidor), Exportar revelação em PNG cinza com tEXt e LUPA sobre WAV/FLAC a 48 kHz em thread própria, sem alocação nem mudança de saída no audio thread"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 07: LUPA ao vivo, Exportar revelação e LUPA sobre arquivo

**A área reservada do E1 virou a LUPA do canvas E2.**
- **Ao vivo:** N ∈ {1024, 4096, N1, 32768}, Enquadrar, Contraste, Normalizar por fileira, teclado e acessibilidade.
- **"Nesta lente":** com N = N1 dá o mesmo ρ₁ do Medidor.
- **Exportar revelação:** PNG 8 bits cinza com metadados em tEXt.
- **Arquivo:** abre WAV/FLAC a 48 kHz numa thread própria e recusa outra fs com mensagem.

## Desempenho
| Métrica | Valor |
|---|---|
| Tarefas | 3/3 + checkpoint human-verify (aprovado pelo Carlos, 2026-12-26, com D11) |
| Commits | `39eeac3` (PLAN), `763a47b` (T1), `59ed3ff` (T2), `64158cc` (T3), UNIFY (este) |
| Testes | ctest **186/186** (172 + 13 casos Catch2 + `plugin.lupa_png_leitor_independente`); `gen_golden --check` 45 arquivos, 0 divergências; TSan `[lupa],[ui],[medidor]` 25 casos, **0 avisos** em 5 rodadas |
| Arquivos | 55 alterados (+4224/−82) |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 LUPA ao vivo conforme E2 | **Pass** | [medido] matriz contra DFT direta: \|Δ\| máx. 8,6e-13 dB (N 1024) e 2,0e-11 dB (N 4096); o AC pede ≤ 1e-9. Clique na CHAVE → N1 + Enquadrar, indicador "ativo". Vista salva no CPUI v2. Layout difere do canvas (D3) |
| AC-2 Legibilidade nesta lente | **Pass** | [medido] ρ 0,810163 = ρ₁ do Medidor 0,810163 na mesma janela; N 1024 → 0,349. "—" com motivo |
| AC-3 Exportar revelação (AC-L1) | **Pass** | [medido] PNG 197 × 2049: pior pixel 0 LSB pelo libpng do JUCE e pelo zlib do Python, CRC válido em todos os chunks; tEXt com N, fs, contraste, normalizar, CHAVE, vista, ρ₁/ρ₂ (ao vivo 0,819/0,399), topo_db. Pixel = dB − topo (D11, aprovado) |
| AC-4 LUPA sobre arquivo (AC-L2) | **Pass** | [medido] golden: \|ΔL\|/max\|L\| = 1,5e-15 (≤ 1e-6); ρ₁ 0,959892 = golden. WAV 24, WAV float32, FLAC 16 e FLAC 24: amostras idênticas. 44,1 kHz recusado com a mensagem da ADR-030. Leitura fora do audio thread (`abrirArquivo` volta em 0,1 ms) |
| AC-5 Teclado e acessibilidade da LUPA | **Pass com ressalva** | Tab cabeçalho → QUEDA → GOLPE → LUPA → TINTA; ←/→, E, F, ↑/↓ testados; AccessibilityHandler. Sem leitor de tela real (fase 06) |
| AC-6 Tempo real e threads | **Pass** | 600 blocos com a LUPA drenando: 0 alocação e saída bit a bit igual. FIFO cheia: 288 descartes contados. TSan 0 avisos. RT aprovado, 0 S1/S2/S3 (`05-07-RT-REPORT.md`) |

**Auditoria de skills (SPECIAL-FLOWS):** `plugin-test-harness` e `rt-safety-reviewer` aplicadas (relatório RT anexo). `dsp-implementer` e `aliasing-auditor` não se aplicam (nada em `src/core/`, sem reamostragem).

## Realizações
- **`lupa/Revelacao`** (C++ sem dependências de UI): anel de 64 s, STFT com Hann periódica e hop N/4, só a faixa da vista, medianas por bin para Normalizar.
- **Fluxo da LUPA sem custo com o editor fechado:** a FIFO de `PedacoLupa` (512 entradas) só recebe dados quando o editor está aberto. A ImageTable chega à UI por `ligarImagensUi`, sem um terceiro leitor no triplo buffer.
- **PNG próprio:** cerca de 150 linhas, com CRC-32 pela PNG spec e conferido por dois leitores independentes.
- **`lupa/ArquivoLupa`:**
  - formatos: WAV/FLAC, inteiro ou float, com mono = média dos canais;
  - thread com cancelamento entre blocos, em que o último pedido vence;
  - soltar o arquivo sobre a LUPA e voltar com "◂ ao vivo".
- **Capturas E2** geradas pelo plugin: os 5 quadros em Fósforo, mais um em Caderno, e a tira `revelacao_lupa.png`.

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-030 (PLAN) | Escopo do 05-07 | AC-L2 sem [pendente]; F4/F5 no 05-08 |
| D11: Contraste contado do topo da vista (Carlos, checkpoint) | [medido] a banda da TINTA fica entre −72 e −56 dBFS, com ~30 dB de faixa; com piso absoluto, o canvas sai preto ou todo claro | O pixel e a tela usam dB − topo; o tEXt `CIPHRA:topo_db` permite recuperar o dB absoluto; o padrão continua −60 dB. AC-L1 inalterado ("piso" segue nos metadados) |
| Matriz em double | float dava 3,8e-6 dB | AC-1 verde |

## Desvios
13 desvios no APPLY-LOG (D1–D13). Os relevantes:
- **D1:** `Fundicao` (`ligarImagensUi`) fora de `files_modified`.
- **D2:** bug de arredondamento em `comVirgula(v, 0)`, latente desde o 05-06.
- **D3:** layout da LUPA difere do canvas: a linha de Contraste fica separada e o espectro tem 140 px.
- **D7:** escritor PNG próprio no lugar do `PNGImageFormat`.
- **D8:** arquivo limitado aos primeiros 64 s, com aviso.
- **D11:** Contraste contado do topo da vista, aprovado.
- **D12:** capturas 4 e 5 em −24/−18 dB.

## Pendências
- **D12:** o rosto aparece no quadro 4, mas as faixas verticais dos golpes ainda dominam. Liga-se ao risco "Legibilidade insuficiente sob portador denso" e à recalibração no M5.
- **SIGSEGV único sob TSan** no teste de recusas, sem aviso de corrida, que não se repetiu em 5 rodadas: investigar na fase 06.
- **Leitor de tela real e pluginval com o editor:** fase 06.
- **Arquivo com fs ≠ 48 kHz:** reamostrar fica para o M5 (ADR-030).

## Próximo
**05-08:** cargas de imagem (F4) e de amostra (F5) com ZonaSoltar, e presets de fábrica (AC-F3). É o último plano da fase 05; o fechamento da fase roda o `rt-safety-reviewer`.

---
*Fase: 05-plugin, plano: 07 · concluído em 2026-12-26*
