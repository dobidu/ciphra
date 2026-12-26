---
phase: 05-plugin
plan: 08
subsystem: ui
tags: [juce, cargas, png, jpg, wav, aiff, flac, presets, programas, bt709, tsan]
requires:
  - phase: 05-07
    provides: LUPA, LeitorArquivo (padrão de thread de leitura), CPUI v2, capturas pelo plugin
  - phase: 05-06
    provides: editor E1, ZonaSoltar, FonteEditor, cabeçalho com o lugar do preset
  - phase: 04-05
    provides: FUNDIÇÃO com área de preparo (carregarImagem/carregarAmostra) e triplo buffer de slots fixos
provides:
  - Carga de imagem F4 (PNG/JPG → luminância BT.709, recorte 64/96/128, grande demais, colunas demais)
  - Carga de amostra F5 (WAV/AIFF/FLAC, qualquer fs, até 2^17 amostras, energia na banda e aviso de portador fraco)
  - 7 presets de fábrica como programas do AudioProcessor, seletor no cabeçalho (AC-F3)
  - CPUI v3 (nomes das cargas, índice do preset)
  - Revisão RT da fase 05 inteira (aprovada com S3)
affects: [06 (pluginval, leitor de tela, RT-21/25/26/27/28/30), M5 (recalibração; presets C1/C2)]
tech-stack:
  added: []
  patterns: ["TarefaFundo: thread de trabalho por painel em que o último pedido vence", "Sobreposicao: quadro de decisão com saída proposta, nunca só recusa", "tabela do manual gerada por teste (out/docs/presets.md)"]
key-files:
  created: [src/plugin/cargas/CargaImagem.h, src/plugin/cargas/CargaImagem.cpp, src/plugin/cargas/CargaAmostra.h, src/plugin/cargas/CargaAmostra.cpp, src/plugin/cargas/TarefaFundo.h, src/plugin/Presets.h, src/plugin/Presets.cpp, tests/test_plugin_cargas.cpp, tests/test_plugin_presets.cpp, docs/img/cargas*.png, .paul/phases/05-plugin/05-08-RT-REPORT.md, .paul/phases/05-plugin/05-08-APPLY-LOG.md]
  modified: [src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/EstadoUi.h, src/plugin/FonteEditor.h, src/plugin/CMakeLists.txt, src/plugin/ui/Componentes.h, src/plugin/ui/Componentes.cpp, src/plugin/ui/Paineis.h, src/plugin/ui/Paineis.cpp, src/plugin/ui/Editores.cpp, tests/CMakeLists.txt, tools/docs/capturas.cpp, tools/docs/figuras.py, docs/DECISIONS.md, docs/FONTES.md, docs/SPEC.md, docs/USAGE.md, docs/ui/README.md, src/plugin/README-Plugin.md, README.md]
key-decisions:
  - "ADR-031: amostra até 2^17; portador fraco < 2 %; presets só de fábrica como programas; qualquer fs sem reamostrar; BT.709 sobre sRGB; recorte define tinta.linhas; grande demais = lado > 2048 px"
  - "Nenhum preset precisou de saida.ganho ≠ 0 (pico −6,2 a −3,6 dBFS medido)"
  - "Checkpoint aprovado pelo Carlos em 2026-12-26 sem mexer nos presets (C1/C2 ficam pendentes)"
patterns-established:
  - "Cargas pela message thread → área de preparo da FUNDIÇÃO; nada novo no grafo do audio thread"
  - "Imagem do usuário salva já reduzida a C × R (a fonte do estado é o que a FUNDIÇÃO recebeu)"
duration: "~5h"
started: 2026-12-26
completed: 2026-12-26
description: "Cargas F4/F5 no E1 (PNG/JPG com recorte e saídas propostas; WAV/AIFF/FLAC em qualquer fs com energia na banda e aviso de portador fraco), 7 presets de fábrica como programas do processor com pico e ρ medidos no USAGE, e fechamento RT da fase 05 sem S1/S2"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 08: cargas F4/F5, presets de fábrica e fechamento da fase 05

**O usuário escreve a própria imagem e toca a própria amostra.**
- **Imagem:** arrasta um PNG/JPG para a TINTA ou usa Escolher arquivo…, recorta em 64, 96 ou 128 fileiras e escreve. Imagem grande ou larga demais sempre recebe uma saída proposta.
- **Amostra:** arrasta um WAV/AIFF/FLAC para o GOLPE, com a energia na banda da TINTA e aviso abaixo de 2 %.
- **Presets:** 7 de fábrica no cabeçalho e na lista de programas do host.
- **Estado:** as cargas voltam com a sessão, com saída bit a bit igual.

## Desempenho
| Métrica | Valor |
|---|---|
| Tarefas | 3/3 + checkpoint human-verify (aprovado pelo Carlos, 2026-12-26) |
| Commits | `f8cf106` (PLAN), `9be4074` (T1+T2), `7975077` (T3), UNIFY (este) |
| Testes | ctest **199/199** (186 + 11 casos `[cargas]` + 2 `[presets]`); `gen_golden --check` 45 arquivos, 0 divergências; TSan `[cargas],[presets],[lupa],[ui],[medidor]` 38 casos, **0 avisos** em 2 rodadas |
| Arquivos | 65 alterados (+3302/−65) |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 Carga de imagem (F4) | **Pass** | Recorte 640 × 480 → 64 × 85 e 96 × 128 ao vivo (colunas, banda, duração). Escrever põe `tinta.linhas` e publica a ImageTable R × C, com `amp(c, R−1−y)` = lum reduzida \|Δ\| ≤ 1e-6. Cancelar deixa o XML do APVTS e a fonte iguais. Casos do canvas: 4000 × 3000 → "Reduzir para 128 × 171"; 8000 × 400 → "Usar 51 fileiras" / "Recortar em 1024 colunas". Arquivo inválido mostra o motivo e não muda nada. BT.709 em pixels conhecidos. **Limiar de grande demais em 2048 px, não 4096** (D6, ADR-031 (7)) |
| AC-2 Carga de amostra (F5) | **Pass** | WAV 16/24/float, AIFF 16/24, FLAC 16/24: mono = média, \|Δ\| ≤ 1e-4 (16 bits) e 1e-6. Energia contra DFT direta do mesmo tamanho: \|Δ\| ≤ 1e-3 (0,1 pp). Aviso < 2 % com Manter/Trocar. Longa demais → "Usar os 2,73 s iniciais". [medido] altura a 44,1 e 96 kHz: ±1 cent |
| AC-3 Estado com cargas (AC-F2) | **Pass** | Dois processors do mesmo blob com imagem e amostra do usuário: 10 s bit a bit iguais. O editor novo mostra nome, dimensões e energia sem reabrir o arquivo. CPUI v2 → v3 lido |
| AC-4 Presets (AC-F3) | **Pass** | 7 presets: CHAVE válida, 10 s sem NaN/Inf, pico −6,2 a −3,6 dBFS, AC-F2 bit a bit, nome, índice e bypass preservado. Tabela de ρ gerada por `test_plugin_presets` em `out/docs/presets.md` e copiada para o USAGE |
| AC-5 Teclado e acessibilidade | **Pass com ressalva** | Escolher arquivo… (TINTA, GOLPE), botões do recorte e seletor de preset: foco, título e ativação testados (o `onClick`, D9). Sem leitor de tela real (fase 06) |
| AC-6 Tempo real e threads | **Pass** | 0 alocação no processBlock durante as trocas de imagem e amostra e em 10 s de cada preset. Decodificação e espectro na `TarefaFundo`. TSan 0 avisos. RT da fase aprovado com S3, 0 S1/S2 (`05-08-RT-REPORT.md`) |

**Auditoria de skills (SPECIAL-FLOWS):** `plugin-test-harness` e `rt-safety-reviewer` aplicadas, com relatório RT anexo, que é também o da fase. `dsp-implementer` e `aliasing-auditor` não se aplicam: nada em `src/core/` e nenhuma reamostragem nova.

## Realizações
- **`cargas/`** (sem UI):
  - `CargaImagem`: leitura, BT.709, `propor()` e redução por área.
  - `CargaAmostra`: leitura, mono, corte e espectro.
  - `TarefaFundo`: thread de trabalho por painel.
- **`Sobreposicao`:** quadro de decisão com título, pares, seletor de fileiras, botões e Esc, usado nos seis estados de F4 e F5.
- **Processor:**
  - `carregarImagemUsuario` / `carregarAmostraUsuario`, só na message thread;
  - os programas;
  - CPUI v3.
- **Presets** aplicados por `setValueNotifyingHost`. Conferido no código do JUCE 9.0.5 que o VST3 e o AU nunca chamam `setCurrentProgram` no audio thread.
- **Capturas E4** (9 estados × 2 temas) e `docs/img/cargas.png`. **USAGE** ganhou as seções Carregar imagem, Carregar amostra e Presets, esta com pico e ρ medidos.

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-031 (PLAN, escrita no APPLY) | Escopo e limites do 05-08 | SPEC §5/§6; o núcleo não muda |
| Grande demais = lado > 2048 px `[recomendação]` | O canvas manda 4000 × 3000 para "grande demais" e 640 × 480 para o recorte | O AC-1 do PLAN dizia 4096; registrado como D6 |
| Presets sem ajuste de ganho | [medido] margem ≥ 3,6 dB | O comentário de Presets.cpp diz o medido |
| Checkpoint aprovado sem mudar presets | Carlos, 2026-12-26 | C1/C2 em pendências |

## Desvios
São 9 desvios no APPLY-LOG (D1–D9):
- **D1:** `TarefaFundo.h` não estava em `files_modified`.
- **D2:** textos padrão "rosto64 (padrão)" e "amostra de teste (padrão)".
- **D3:** Cancelar a mais em "Colunas demais".
- **D4:** a energia não é salva, é recalculada.
- **D5:** "Recortar" guarda o começo da imagem.
- **D6:** grande demais em 2048 px.
- **D7:** sem ajuste de ganho nos presets.
- **D8:** textos encurtados depois das capturas.
- **D9:** o teste de Enter chama o `onClick`.

## Pendências
- **C1, Véu baixo:** ρ₁ 0,04, quase ilegível. O VÉU a −24 dB fica abaixo do portador. Ajustar (ex.: −18 dB) ou rever na recalibração do M5.
- **C2, "Positivo legível":** ρ₂ 0,65 > ρ₁ 0,44, então o nome engana. Renomear ou trocar o conteúdo.
- **C4:** "Solte para escrever" e "arquivo ilegível" aparecem truncados na zona estreita da TINTA.
- **S3 abertos da fase** (RT-21, 25, 26, 27, 28, 30) → fase 06. RT-32 foi corrigido.
- Leitor de tela real e pluginval com o editor → fase 06.

## Próximo
**Fase 05 completa** (8/8 planos). Próxima: **fase 06**, com validadores (pluginval, auval, clap-validator), benchmark de pior caso, AC-Q7 em hosts reais e os S3 abertos.

---
*Fase: 05-plugin, plano: 08 · concluído em 2026-12-26*
