---
phase: 05-plugin
plan: 02
subsystem: plugin (portador) + medição da TINTA
tags: [sidechain, realimentacao, guarda, oraculo]
requires:
  - phase: 05-plugin
    provides: "05-01: adaptador, ponte, testes de plugin"
provides:
  - "tinta.portador funcionando: GOLPE, Sidechain (ouvido), Ambos (ADR-024)"
  - "barramento de entrada Sidechain (desligado, mono ou estéreo)"
  - "guarda de segurança na saída (ADR-025)"
  - "reference/realimentacao_ref.py: laço externo com linha de base transparente; causa estrutural medida"
  - "abertura de sessão sem crossfade de modo de tinta"
affects: [05-03 (âncora: devolve a coluna depois do reset da guarda), M5 (correção do banco: |1 − ΣH| ≤ 0 dB na borda)]
tech-stack:
  added: []
  patterns: ["entrada copiada antes de escrever a saída (canais compartilhados)", "linha de base transparente em todo experimento de laço"]
key-files:
  created: [reference/realimentacao_ref.py, reference/out/metricas_realimentacao.json, tests/test_plugin_portador.cpp, .paul/phases/05-plugin/05-02-RT-REPORT.md]
  modified: [src/plugin/CIPHRAProcessor.h, src/plugin/CIPHRAProcessor.cpp, src/plugin/README-Plugin.md, tests/CMakeLists.txt, docs/DECISIONS.md, docs/SPEC.md, docs/USAGE.md, src/core/tinta/README-Tinta.md, reference/README.md]
key-decisions:
  - "ADR-024: fase 05 em 8 planos; sidechain ouvido; âncora no compasso do host; NOTA_TRANSPORTE 36 / 120 BPM"
  - "ADR-025: sem teto de Ē; guarda de segurança (+18 dBFS ou não finito → silêncio + reset da TINTA); correção do banco no M5"
duration: "~3h"
started: 2026-12-01
completed: 2026-12-01
description: "Sidechain ouvido como portador (GOLPE, Sidechain, Ambos) e guarda de segurança contra realimentação; o experimento refutou o teto de Ē: a divergência vem do ganho +2,71 dB do banco na borda da banda (ADR-025)"
type: Summary
about: "CIPHRA"
---

# Fase 05, plano 02: portador (sidechain) e realimentação

**O CIPHRA escreve a imagem em qualquer som pelo sidechain. O plano previa um teto de Ē contra a realimentação, mas o experimento mostrou outra causa: a estrutura do banco de passa-bandas tem até +2,71 dB de ganho perto da borda da banda. Por isso entrou uma guarda de segurança no lugar do teto (ADR-025).**

## Desempenho
| Métrica | Valor |
|---|---|
| Duração | ~3h |
| Tarefas | 3/3 + checkpoint |
| Commits | `8dedd2a` (PLAN + ADR-024), `346bc94` (T1), `fe5e10c` (T2), `f518786` (T3 + APPLY) |
| Testes | 132/132; TSan do plugin 0 avisos |

## Critérios de aceitação
| AC | Status | Evidência |
|---|---|---|
| AC-1 Sidechain como portador | **Pass** | Sidechain = Escrita(sc) a ≤ 1e-6, L ≠ R, voz muda, MIDI igual ao GOLPE; GOLPE ignora o sc; Ambos = Escrita(voz + sc) a ≤ 1e-6; sc desligado → silêncio e contagem; layouts aceitos e recusados |
| AC-2 Bloco e RT com sidechain | **Pass** | Ambos igual em blocos de 1, 64, 512 e variável; MIDI idêntico; 0 alocações trocando o portador |
| AC-3 Realimentação no oráculo | **Pass** (com desvio) | Tabela completa (`metricas_realimentacao.json`); divergência reproduzida e explicada; D = 64 e 512 em vez de 1 amostra (Python lento demais) |
| AC-4 Teto no núcleo | **Substituído pela ADR-025** | Sem teto de Ē. Guarda testada: laço a 0 dB pelo plugin → finito, ≤ +18 dBFS, guarda dispara; −3 dB e uso normal → 0 disparos. Núcleo intocado: golden 0 divergências, AC-T4 inalterado |
| AC-5 Revisão RT | **Pass** | `05-02-RT-REPORT.md`: aprovado com S3 (RT-23); aliasing: sem não linearidade nova no sinal normal |

**Skill audit:**
- required carregadas: dsp-implementer, aliasing-auditor, rt-safety-reviewer, plugin-test-harness ✓;
- a dsp-implementer não se aplicou depois da ADR-025, porque não houve DSP novo no núcleo.

## Realizações
- **Sidechain ouvido como portador**, a função de beta que transforma o CIPHRA num "efeito" que esconde a imagem em qualquer faixa.
- **Diagnóstico da realimentação.**
  - A 1.ª rodada do experimento estava mal modelada: com fonte contínua e ganho 0 dB, até um efeito transparente diverge.
  - A 2.ª rodada, com linha de base transparente e recirculação, mostrou:
    - a causa é |1 − Σ H_r| = +2,71 dB na borda da banda;
    - o limiar fica entre −1,5 dB (diverge) e −2,5 dB (estável);
    - o teto de Ē nunca atua nos casos divergentes.
- **Abertura de sessão limpa.** O plugin começava sempre com 50 ms de crossfade de modo de tinta. Achado pelo teste do Ambos e corrigido.

## Decisões
| Decisão | Motivo | Impacto |
|---|---|---|
| ADR-024 (Carlos, antes do PLAN) | Dividir a fase 05; semântica do sidechain; âncora; lacunas da §3.5 | ROADMAP com 8 planos |
| ADR-025 (Carlos, checkpoint) | O teto de Ē não resolve; a causa é estrutural; o beta precisa de proteção já | Guarda no adaptador; USAGE avisa o limite; correção do banco no M5 |
| `LIMIAR_GUARDA` = +18 dBFS `[recomendação]` | Longe do uso normal; segura antes de inf/NaN | Revisitar com testes em host |

## Desvios
| Tipo | Quant. | Impacto |
|---|---|---|
| Spec (premissa refutada) | 1 | Task 3 virou a guarda (ADR-025); o núcleo não mudou |
| Experimento ampliado | 1 | Linha de base e recirculação a mais; D = 1 amostra trocado por 64 e 512 |
| Correção no qualify | 1 | Crossfade na abertura (código) |

## Prontidão para o próximo plano
**Pronto:**
- Portador completo.
- A guarda protege o beta contra laços.
- O oráculo de realimentação serve de métrica para a correção do M5.

**Preocupações:**
- O banco amplifica até +2,71 dB perto da borda da banda, também sem realimentação: um leve realce de ~3,74 kHz no sinal que passa. Medir o impacto audível junto da recalibração (M5).
- A guarda reinicia a coluna da tinta. A âncora do 05-03 deve devolver a posição certa.

**Bloqueios:** nenhum.

---
*Fase: 05-plugin, plano: 02 · Concluído: 2026-12-01*
