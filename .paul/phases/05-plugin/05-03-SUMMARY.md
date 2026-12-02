---
phase: 05-plugin
plan: 03
subsystem: tinta (núcleo) + plugin (tempo do host) + documentação
tags: [relogio, tempo-da-tinta, rampa, troca-de-chave, documentacao, capturas]
requires:
  - phase: 05-plugin
    provides: "05-01/05-02: adaptador, ponte, sidechain, guarda"
provides:
  - "relógio da imagem em colunas (interno integra c; externo pelo compasso do host)"
  - "fora da imagem sem tinta; tinta.inicio e tinta.loop funcionando"
  - "rampa de ganho de tinta para saltos, troca de CHAVE e de B (RT-08, RT-15)"
  - "Escrita como leitor único do triplo buffer; avisarChaveNova()"
  - "oráculo relogio_ref.py e golden tinta_relogio_*"
  - "tools/docs (capturas do plugin) e docs/img; documentação revista"
affects: [05-04 (CIPHRA-Q), 05-07 (LUPA usa a posição da imagem), M5]
tech-stack:
  added: []
  patterns: ["relógio com âncora (p_A, n_A) e versão por paridade", "troca adiada até w = 0", "imagens da documentação geradas pelo próprio plugin"]
key-files:
  created: [reference/relogio_ref.py, tests/test_tinta_relogio.cpp, tests/test_plugin_tempo.cpp, tests/golden/tinta_relogio_fora_c4_0a7s.f32, tests/golden/tinta_relogio_loop_c4_0a10s.f32, tests/golden/tinta_relogio_interno_c2a4_0a6s.f32, tools/docs/capturas.cpp, tools/docs/figuras.py, docs/img/editor.png, docs/img/revelacao.png, docs/img/tempo.png, .paul/phases/05-plugin/05-03-RT-REPORT.md]
  modified: [src/core/tinta/Colunas.h, src/core/tinta/EnvelopeColunas.h, src/core/tinta/Escrita.h, src/core/tinta/Escrita.cpp, src/core/tinta/EscritaPositivo.h, src/core/tinta/EscritaPositivo.cpp, src/plugin/Ponte.h, src/plugin/Ponte.cpp, src/plugin/CIPHRAProcessor.cpp, reference/gen_golden.py, tests/golden/MANIFEST.json, README.md, docs/USAGE.md, docs/SPEC.md, docs/PARAMS.md, docs/FONTES.md, docs/ui/README.md, CLAUDE.md]
key-decisions:
  - "ADR-026: fora sem tinta; com host presa à timeline; sem host integra c; rampa 25 + 25 ms"
  - "CHAVE nova adotada só com w = 0, por aviso de quem pede a tabela (o triplo buffer não deixa espiar o slot pendente)"
duration: "~4h (com a revisão da documentação)"
started: 2026-12-01
completed: 2026-12-01
description: "Imagem presa ao compasso do host (tinta.inicio, tinta.loop), sem tinta fora dela, e sem cliques em mudança de c, saltos e troca de CHAVE; golden antigos intactos; README com capturas geradas pelo plugin"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 03: tempo da tinta

**A imagem ocupa o trecho certo da timeline e repete com loop. Fora dela, o som passa sem tinta, e a troca de CHAVE deixou de dar clique. Sem host, o comportamento é bit a bit o de antes, e os golden antigos passam sem regenerar. A documentação foi revista, e o README ganhou capturas geradas pelo próprio plugin.**

## Desempenho
| Métrica | Valor |
|---|---|
| Tarefas | 3/3 + revisão da documentação (pedido do Carlos antes do UNIFY) |
| Commits | `cb79353` (PLAN + ADR-026), `9fd1207` (núcleo), `f431176` (plugin + RT), `7ae0152` (documentação + tools/docs) |
| Testes | 140/140; TSan do núcleo 122/122 e do plugin 18 casos, 0 avisos; golden 41, 0 divergências |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 Relógio interno = comportamento anterior | **Pass** | 50 testes antigos da TINTA (791 933 asserções) e golden **sem regenerar**; `envelopeExato` bit-exato |
| AC-2 Fora sem tinta; loop contínuo | **Pass** | Golden −142,5 dB (fora/dentro) e −140,6 dB (loop); fora = entrada bit a bit; blocos com max \|Δ\| = 0 |
| AC-3 Mudança de c e saltos | **Pass** | Interno c 2 → 4: −144,3 dB, sem rampa; salto externo: w chega a 0, degrau ≤ caso sem salto |
| AC-4 Troca de CHAVE/B | **Pass** | R 64 → 48 e B 4 → 3 com variação de tinta abaixo do caso sem troca; mesma CHAVE sem rampa; sem NaN; 0 alocações |
| AC-5 Plugin segue o host | **Pass** | Sem tinta antes do compasso 3 (bit a bit); início ∈ [4 s, +1 bloco]; render repetido idêntico; loop do host suave; parado → interno; TSan 0; RT aprovado com S3 |

Skill audit: dsp-implementer, rt-safety-reviewer e plugin-test-harness (required) carregadas na sessão ✓; aliasing-auditor (opcional): a rampa de w é linear e lenta, sem não linearidade no sinal.

## Realizações
- **Relógio da imagem**: um só mecanismo serve ao relógio interno e ao externo (âncora + c). O padrão continua bit-exato porque `0.0 + double(g)·c/fs` é a conta antiga.
- **Troca adiada até w = 0.** A tabela velha continua legível porque o slot do leitor não é tocado pelo escritor. O aviso `avisarChaveNova()` resolveu a impossibilidade de espiar a tabela pendente.
- **Imagens da documentação reais e reprodutíveis.** `ciphra_capturas` abre o plugin sob Xvfb, tira o editor e renderiza 32 s e 26 s; `figuras.py` faz os espectrogramas. A legenda da revelação é honesta: na janela comum a imagem aparece **borrada**, não invisível (ρ₂ ≈ 0,37).

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-026 (Carlos, antes do PLAN) | Imagem presa à timeline; fora sem tinta; sem host contínuo | SPEC §4.3; PARAMS (notas de `tinta.inicio`/`loop`) |
| Aviso de CHAVE nova pela ponte | O triplo buffer não permite espiar o slot pendente sem tomá-lo | RT-25 aberto: CHAVE sem aviso cai no caminho antigo |
| Golden com 16 colunas, c = 4 | Golden curtos (1,2–1,9 MB) cobrindo entrada, saída e loop | 3 arquivos novos |

## Desvios
| Tipo | Quant. | Impacto |
|---|---|---|
| Ordem | 1 | Task 2 feita junto da Task 1 (mesmo `atualizarTempo`) |
| Escopo adicionado | 2 | `avisarChaveNova` (necessário); revisão da documentação e `tools/docs` (pedido do Carlos) |
| Correções | 4 | 3 no teste (evento fora de limite de bloco, janela do `wMin`, janela do degrau); MANIFEST perdeu as notas históricas na junção e foi restaurado |

## Prontidão para o próximo plano
**Pronto:**
- O tempo da tinta está completo.
- A LUPA (05-07) pode usar a posição da imagem (`Escrita::relogio()`).
- A documentação está em dia, e as imagens se regeneram com dois comandos.

**Preocupações:**
- RT-25 (CHAVE sem aviso).
- BPM variável dentro do trecho é `[pendente]`.
- O editor genérico mostra floats crus (ex.: 0.9999999 no Peso), o que é cosmético até a UI própria.

**Bloqueios:** nenhum. Próximo: 05-04 (CIPHRA-Q e MIDI: aplicar NOTA_TRANSPORTE e BPM da ADR-024, RT-20, avisos de headers do núcleo sob as flags do JUCE).

---
*Fase: 05-plugin, plano: 03 · Concluído: 2026-12-01*
