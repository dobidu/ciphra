---
phase: 05-plugin
plan: 06
subsystem: ui (editores E1/E6) + plugin (alimento da UI) + núcleo (EventoGolpe)
tags: [juce, lookandfeel, ofl, fontes, acessibilidade, fifo-spsc, triplo-buffer, rolo, medidor, estado-ui]
requires:
  - phase: 05-plugin
    provides: "05-01 a 05-04: adaptador, APVTS, estado CPHS com bloco ui reservado, CIPHRA-Q; 05-05: Medidor (numerosMedidor, seqlock), segunda ImageTable da FUNDIÇÃO"
provides:
  - "EditorCIPHRA (E1, 960 × 600) e EditorQ (E6, 600 × 360) seguindo docs/ui/canvas"
  - "Temas Fósforo (padrão) e Caderno com 5 famílias OFL 1.1 embutidas (resources/fontes, BinaryData CiphraFontes)"
  - "Componentes E5 com attachments por ID, teclado de E7 e acessibilidade"
  - "AlimentoUi: FIFO SPSC de golpes audio → UI, triplo buffer do Molde publicado pela FUNDIÇÃO, atômicos de carga/rolos/transporte"
  - "Tema no bloco ui do CPHS (CPUI v1); ADR-029; VOCABULARIO v1.2"
  - "Capturas do editor geradas pelo plugin (ciphra_capturas, ciphra_capturas_q)"
affects: [05-07 (LUPA na área reservada, Legibilidade "nesta lente", Exportar revelação, cargas na ZonaSoltar), 05-08 (Preset no cabeçalho), 06 (benchmark com editor: RT-30; pluginval com editor)]
tech-stack:
  added: ["fontes: Archivo Narrow, JetBrains Mono, Caveat, IBM Plex Sans Condensed, IBM Plex Mono (SIL OFL 1.1, google/fonts ba5b6e57)"]
  patterns: ["contrato processor ↔ editor por interface (FonteEditor) implementada pelos dois processors", "UI ligada por contador: nada é escrito para a UI com o editor fechado", "componentID = ID de PARAMS (teste de um controle por parâmetro)", "cache de typefaces como singleton DeletedAtShutdown"]
key-files:
  created: [src/plugin/AlimentoUi.h, src/plugin/EstadoUi.h, src/plugin/FonteEditor.h, src/plugin/ui/Tema.h, src/plugin/ui/Tema.cpp, src/plugin/ui/Componentes.h, src/plugin/ui/Componentes.cpp, src/plugin/ui/Paineis.h, src/plugin/ui/Paineis.cpp, src/plugin/ui/EditorCIPHRA.h, src/plugin/ui/EditorQ.h, src/plugin/ui/Editores.cpp, resources/fontes/, tests/test_plugin_ui.cpp, tools/docs/capturas_q.cpp, .paul/phases/05-plugin/05-06-RT-REPORT.md, .paul/phases/05-plugin/05-06-APPLY-LOG.md]
  modified: [src/core/queda/Agendador.h, src/core/queda/Agendador.cpp, src/fundicao/Fundicao.h, src/fundicao/Fundicao.cpp, src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/CIPHRAQProcessor.h, src/plugin/CIPHRAQProcessor.cpp, src/plugin/CMakeLists.txt, src/plugin/README-Plugin.md, tests/plugin_teste.h, tests/test_plugin_q.cpp, tests/CMakeLists.txt, tools/docs/capturas.cpp, tools/docs/figuras.py, tools/docs/CMakeLists.txt, docs/DECISIONS.md, docs/VOCABULARIO.md, docs/FONTES.md, docs/SPEC.md, docs/USAGE.md, docs/ui/README.md, docs/img/, README.md]
key-decisions:
  - "ADR-029: ROLO e editor do Q no 05-06; fontes embutidas (OFL verificada); Margem como 3.º medidor; VOCABULARIO v1.2"
  - "Carga do bloco por EMA atômica própria (AudioProcessLoadMeasurer trava SpinLock)"
  - "EventoGolpe ganha indice/rolo para o ROLO agrupar golpes por rolo"
  - "Avançado ▸ = painel sobreposto com todos os parâmetros fora da tela, por seção [recomendação]"
  - "Texto de valor formatado na UI, sem mudar os parâmetros (o host segue com o texto do JUCE)"
patterns-established:
  - "Testes de editor sem display (createComponentSnapshot funciona sem DISPLAY) e tique() direto, sem timer"
  - "Harness de teste ancora os caches estáticos do JUCE (fontes, texto) antes do inicializador estático"
duration: "~6h"
started: 2026-12-25
completed: 2026-12-25
description: "Editores próprios do CIPHRA (E1) e do CIPHRA-Q (E6) com temas Fósforo/Caderno e fontes OFL embutidas, ROLO ao vivo por FIFO e triplo buffer, três medidores ao vivo e teclado/acessibilidade de E7, sem mudar áudio nem MIDI out"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 06: editores E1 e E6, temas, ROLO e medidores

**O editor genérico do JUCE deu lugar aos editores do canvas.**
- **CIPHRA (E1, 960 × 600):** cabeçalho com o indicador CHAVE/δ, QUEDA, GOLPE, ROLO ao vivo, a área reservada da LUPA com os três medidores (Legibilidade, Ocultação, Margem) e TINTA, com a correção da CHAVE inviável em um clique.
- **CIPHRA-Q (E6, 600 × 360):** QUEDA e ROLO.
- **Temas:** Fósforo (padrão) e Caderno, com as cinco famílias OFL 1.1 embutidas. O tema fica salvo com a sessão.
- **Garantias com a janela aberta:** a saída e o MIDI out ficam bit a bit iguais, o `processBlock` não aloca e o TSan não acusa nada.

## Desempenho
| Métrica | Valor |
|---|---|
| Tarefas | 3/3 + checkpoint human-verify (aprovado pelo Carlos, 2026-12-25) |
| Commits | `528d388` (PLAN), `dc5c859` (T1+T2), `dd74427` (T3), `c48abac` (STATE no checkpoint), UNIFY (este) |
| Testes | ctest **172/172** (161 + 11), também sem `DISPLAY`; TSan plugin `[ui],[medidor]` 12 casos e Q 6 casos, **0 avisos**; build 0 avisos nos nossos fontes |
| Arquivos | 59 alterados (+5323/−78), dos quais 8 TTF e 5 OFL.txt |
| `[medido]` | carga do bloco (EMA) com o editor aberto ≈ 1,2 % (WSL2, Substituição, bloco 512) |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 E1 conforme o canvas | **Pass** | 960 × 600. Um controle por ID dos 42 de PARAMS, contando o Avançado, e nenhum fora (teste). Duplo clique = padrão. Indicador CHAVE viável/inviável testado (o estado "ativo" existe no componente, mas o cabeçalho não o usa no 05-06). Correção N1 = 16384 em um clique (teste). Aviso de transporte parado (captura). LUPA reservada com texto |
| AC-2 Medidores ao vivo | **Pass** | Formatação "ρ 0,64", "+3,2 dB", "⚠ −0,8 dB", "12 % perturbado". "—" com motivo: medindo (8 s e troca de CHAVE), sem coluna da imagem, só a 48 kHz (teste com Medidor falso). Ocultação hachurada; alerta com ⚠ e tracejado. A Legibilidade não tem o valor "nesta lente" (D5, 05-07) |
| AC-3 ROLO ao vivo | **Pass** | Marcas do rolo atual crescentes em [0, 1]. Molde do triplo buffer da UI. FIFO cheia descarta e conta sem alocar. 0 alocação e saída bit a bit igual com o editor aberto: 600 blocos no CIPHRA, 400 no Q (MIDI out) |
| AC-4 Temas e fontes | **Pass** | Paletas e fontes do canvas, conferidas nas capturas. Tema no bloco `ui`: ida e volta, blob sem bloco → Fósforo, blob igual depois de recarregar. Cinco famílias OFL 1.1 em FONTES. AC-F2 coberto por `test_plugin_estado` (inalterado, passa) |
| AC-5 Acessibilidade e teclado | **Pass com ressalva** | Ordem de Tab cabeçalho → QUEDA → GOLPE → TINTA (ROLO e LUPA ainda não têm controle com foco). Setas, Page ±10 e Home/End testados. Nome, faixa (help text) e valor com unidade pelo `getTextFromValue`, que o handler do JUCE lê; o valor foi corrigido no UNIFY, ver abaixo. **Não foi verificado com leitor de tela real** (NVDA/VoiceOver) |
| AC-6 E6 conforme o canvas | **Pass** | 600 × 360. Os 21 parâmetros, um controle cada. Nenhum de TINTA/GOLPE na tela; `tinta.linhas` só no Avançado. Dois temas (teste e captura) |
| AC-7 Tempo real e threads | **Pass** | TSan 0 avisos (plugin e Q, com editor aberto). O editor só lê por atômicos, FIFO, triplo buffer e o seqlock do Medidor. RT aprovado com S3 (`05-06-RT-REPORT.md`: RT-30 aberto, RT-31 corrigido) |

**Auditoria de skills (SPECIAL-FLOWS):**
- `rt-safety-reviewer`: aplicada no relatório RT. A ferramenta Skill foi carregada nesta sessão no 05-05 e as regras foram seguidas no 05-06 sem nova invocação.
- `plugin-test-harness`: mesma situação.
- `dsp-implementer` e `aliasing-auditor`: não se aplicam (nenhum módulo DSP novo, nenhuma não linearidade nem reamostragem nova).

## Realizações
- **Contrato processor ↔ editor** (`FonteEditor`), igual nos dois alvos. O editor liga a FIFO de golpes e o Medidor só enquanto existe.
- **ROLO a partir do Molde real:** trajetória balística com pico H·(Δt/2t₀)²; no Caos, o chão é o perfil da imagem; os golpes chegam com amostra absoluta e slot do rolo.
- **Fontes:** licença verificada nos OFL.txt. Os arquivos não foram modificados, então o RFN "Plex" não pesa. Os créditos aparecem no "Sobre".
- **Capturas do README geradas pelo próprio plugin:** cinco estados do E1 e o E6 nos dois temas.

## Desvios
13 desvios no APPLY-LOG (D1–D13). Os que mudam algo fora do escopo planejado:
- **D1:** `EventoGolpe.indice/rolo`. É uma mudança no núcleo, fora de `files_modified`; golden e testes do núcleo ficam iguais.
- **D2:** EMA própria no lugar do `AudioProcessLoadMeasurer`.
- **D6:** conteúdo do Avançado `[recomendação]`.
- **D10:** formatação dos valores na UI.
- **D11:** âncora dos caches estáticos do JUCE no harness de teste.

**Correção no UNIFY:**
- **Achado:** ao conferir o AC-5, o valor lido pelo leitor de tela (`getTextFromValue`, que o `SliderAccessibilityHandler` usa) era o texto padrão do parâmetro, com até 7 casas e sem a unidade curta.
- **Correção:** `SliderCiphra` instala `textFromValueFunction` = o mesmo texto da tela, e `valueFromTextFunction` aceita vírgula e o "−" tipográfico.
- **Verificação:** teste acrescentado; ctest 172/172.

## Pendências
- Limiar de alerta da Ocultação `[pendente]`, sem fonte (D13).
- RT-30: custo de `getHighResolutionTicks` no Windows e no macOS, a medir no benchmark da fase 06.
- Leitor de tela real (NVDA/VoiceOver) e pluginval com o editor: fase 06.
- Redimensionar o editor: fora do 05-06 `[pendente]`.
- O indicador CHAVE "ativo" (Componentes) ainda não tem uso no cabeçalho: definir no 05-07, com a lente da LUPA.

## Próximo
**05-07:** LUPA na área reservada (N selecionável, Enquadrar, Contraste, Normalizar por fileira), Legibilidade "nesta lente" com o traço da CHAVE, Exportar revelação (PNG), cargas de imagem e amostra (ZonaSoltar) e LUPA sobre arquivo (R12, AC-L1/L2).

---
*Fase: 05-plugin, plano: 06 · concluído em 2026-12-25*
