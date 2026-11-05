---
phase: 01-queda
plan: 02
subsystem: dsp-core
tags: [queda, agendador, transporte, ppq, sample-accurate, orcamento-midi, catch2, rt-safety]

requires:
  - phase: 01-queda
    provides: "Molde trivialmente copiável, moldePlano, velocidadeMidi (01-01)"
  - phase: 00-fundacao
    provides: "TriploBuffer, Prng, rt_alloc_guard, CI com TSan"
provides:
  - "queda::Transporte: espelho sem JUCE de PositionInfo, com campos opcionais (SPEC §3.5 item 1)"
  - "queda::agendarMolde: inversão, quantização morfável, ordenação estável e fusão Δt_min, igual a queda_ref.agendar"
  - "queda::Agendador: PPQ → offset sample-accurate, ≤ 4 rolos, gatilhos Nota/Transporte, descontinuidades sem rajada, orçamento B por bloco com descarte contado"
  - "tests/host_simulado.h: host roteirizado (loop, salto, degrau de BPM, campos ausentes com PRNG semeado)"
  - "src/core/queda/README-Queda.md: equações, tabela equação → linha, custo e tolerâncias"
  - "01-02-RT-REPORT.md: revisão RT de fechamento da fase 01 (aprovado com S3)"
affects: [03-golpe, 04-acoplamentos, 05-plugin, 06-qualidade]

tech-stack:
  added: []
  patterns:
    - "Âncora absoluta por rolo: amostra(i) = amostraBase + llround((t_i − posBase)·spu); reancora no início do bloco quando o BPM muda"
    - "Bloco segmentado nos disparos (emite até o disparo, depois dispara) para a lista não depender do tamanho de bloco"
    - "Entrada do host validada como não confiável: campo inválido = campo ausente (extrapolação)"

key-files:
  created: [src/core/queda/Transporte.h, src/core/queda/Agendador.h, src/core/queda/Agendador.cpp, src/core/queda/README-Queda.md, tests/host_simulado.h, tests/test_queda_agendador.cpp, tests/test_queda_rt.cpp, .paul/phases/01-queda/01-02-RT-REPORT.md]
  modified: [src/core/CMakeLists.txt, tests/CMakeLists.txt]

key-decisions:
  - "AC-Q2 vale sem descarte e com BPM constante (revisão do plano); descarte e degrau ficam no AC-3/AC-4"
  - "B = ⌊2048/18⌋ = 113 golpes por bloco (FONTES S2); descarta o mais novo e conta"
  - "setParametros(struct) no lugar de setParam(id, v), até existir enum de IDs no núcleo"
  - "NOTA_TRANSPORTE = 36 e 120 BPM sem host como [pendente] (lacunas da SPEC §3.5)"

patterns-established:
  - "Valores do oráculo sem golden são embutidos no teste com a origem citada (oráculo rodado só para leitura)"
  - "Revisão RT da fase vai em <fase>-<plano>-RT-REPORT.md e é anexada ao SUMMARY"

duration: ~45 min de APPLY (15:10–15:43 -03), mais a revisão do plano
started: 2026-11-05T15:10:55-03:00
completed: 2026-11-05T15:42:58-03:00
description: "Agendador do QUEDA sample-accurate e independente de bloco, com transporte adverso sem rajada, orçamento de 113 golpes por bloco com descarte contado e 0 alocações; revisão RT da fase 01 aprovada com S3"
type: Summary
about: "CIPHRA"
---

# Fase 01, plano 02: Agendador, transporte e orçamento de eventos — Summary

**O QUEDA agora toca no tempo do host.** O `Agendador` converte os golpes do Molde em offsets de amostra, com até 4 rolos, inversão, quantização morfável e fusão Δt_min iguais ao oráculo. A lista de eventos é idêntica nos blocos 1, 7, 64, 512 e 4096. Loop, salto, degrau de BPM e campos ausentes não geram duplicata nem rajada. O orçamento R3a (113 golpes por bloco) é respeitado com descarte contado. A revisão RT de fechamento da fase achou um S2 (RT-04) e ele foi corrigido no APPLY; o veredito final é **aprovado com S3**.

## Performance

| Métrica | Valor |
|---|---|
| Duração | ~45 min de APPLY (inclui 2 execuções de CI), mais a revisão do plano |
| Tarefas | 3 de 3 auto, todas DONE/PASS |
| Testes | 31/31 local e no CI (Linux, macOS, TSan); 16 novos |
| Linhas | +1868 em 12 arquivos (`3256616^..34055be`) |

## Resultado dos critérios de aceite

| Critério | Status | Evidência `[medido]` 2026-11-05 |
|---|---|---|
| AC-1 (= AC-Q2): independência de bloco | **Pass** | 5 configurações × blocos {1, 7, 64, 512, 4096}: lista (amostra, nota, velocity) idêntica; 5964 asserções; `descartados() == 0` |
| AC-2 (= AC-Q3, Q4): inversão e quantização | **Pass** | Último golpe em T + L ± 1; intervalos espelhados ± 1. Contra `queda_ref.agendar`: 16 casos, contagem exata, t ± 1e-9, v ± 1e-6. Em tempo real: as mesmas 16 listas ± 1 amostra |
| AC-3 (= AC-Q7): transporte | **Pass** (host simulado) | Ausências: saída idêntica à limpa. Loop de 1 compasso: voltas iguais ± 1. Salto para trás e degrau 90 → 150: rolo seguinte no PPQ esperado ± 1. Combinado com parada: 0 rolos ativos |
| AC-4 (R3a): orçamento por bloco | **Pass** | Cenário passa de 113 sem limite. Com B ∈ {113, 16}: emite min(B, livre); `descartados()` = excedente exato; ficam os primeiros do bloco |
| AC-5 (= AC-RT1, RT2): RT | **Pass** | 0 alocações em 10 080 blocos (24 combinações); `static_assert(noexcept(process))`; `n = 0` e saída nula sem falha; in-place = N/A (sem buffer de áudio) |

**Gate parcial do M1 (fase 01):** AC-Q1–Q4, Q7 e Q8 verdes em Linux e macOS. A ressalva de AC-Q7: o AC pede ≥ 3 hosts reais, e isso só é possível com o adaptador (fases 05 e 06). Aqui ele foi provado contra o host simulado.

## Verificação

```
ctest --test-dir build                     → 100% tests passed, 0 tests failed out of 31
CI run 42085495549 (62440a4)               → success
  build-ubuntu-22.04                       → 31/31; gen_golden --check: 20 arquivos, 0 divergência(s)
  build-macos-latest                       → 31/31 (1 warning da JUCE: JUCE_DISPLAY_SPLASH_SCREEN)
  tsan-ubuntu-22.04                        → 31/31
  clap-spike-*                             → failure (informativo, como na fase 00)
nm -C libciphra_core.a | grep -c juce::    → 0
```

Custo `[medido]` (WSL2, RelWithDebInfo): ~0,56 µs por bloco de 512 e ~44 ns por golpe no pior caso denso. O pior bloco isolado ficou em 30–125 µs, ruído do WSL; o benchmark formal é da fase 06.

## Realizações

- **Independência de bloco por construção.** Âncora absoluta por rolo mais segmentação do bloco nos disparos. A lista não depende de onde o host corta os blocos.
- **Transporte hostil tratado como entrada não confiável.** Campos ausentes são extrapolados. Descontinuidades cancelam e reconstroem os rolos de Transporte a partir do PPQ atual, sem rajada. Valores absurdos (NaN, 1e308, BPM 0) contam como ausentes (RT-04).
- **R3a fechado no núcleo.** B golpes por bloco, descarte do mais novo e contador atômico lido pela UI.

## Commits

| Tarefa | Commit | Descrição |
|---|---|---|
| Revisão do plano | `9efb6e6` | AC-1 com nota e sob orçamento; âncora absoluta; RT-03 fechado pelo Molde |
| 1 e 2: código e testes | `3256616` | Transporte, Agendador, host simulado, testes AC-1 a AC-5 |
| 3: RT-04 e revisão | `62440a4` | Validação de PPQ/BPM do host; RT-REPORT da fase 01 |
| Metadados | `34055be` | APPLY-LOG e STATE |

## Arquivos

| Arquivo | Mudança | Propósito |
|---|---|---|
| `src/core/queda/Transporte.h` | Criado (40 linhas) | Tempo do host sem JUCE, campos opcionais |
| `src/core/queda/Agendador.{h,cpp}` | Criado (185 + 468) | Agendamento SPEC §3.5 |
| `src/core/queda/README-Queda.md` | Criado (92) | Equações 1–13, tabela equação → linha, custo, tolerâncias, limites |
| `tests/host_simulado.h` | Criado (137) | Host roteirizado e determinístico |
| `tests/test_queda_agendador.cpp` | Criado (573) | AC-1 a AC-4 |
| `tests/test_queda_rt.cpp` | Criado (190) | AC-5, robustez RT-04, custo informativo |
| `src/core/CMakeLists.txt`, `tests/CMakeLists.txt` | Modificado | `Agendador.cpp`; testes no `ciphra_tests_queda` |
| `.paul/phases/01-queda/01-02-RT-REPORT.md` | Criado | Revisão RT da fase 01 (anexo) |

## Decisões tomadas

| Decisão | Justificativa | Impacto |
|---|---|---|
| AC-Q2 sem descarte e com BPM constante | SPEC §3.5 item 2: o BPM é lido no início do bloco, logo um degrau depende do bloco por construção | Degrau e descarte testados no AC-3/AC-4 |
| B = ⌊2048/18⌋ = 113 | FONTES S2: 2048 B reservados pelos wrappers; note-on + off = 18 B | O adaptador deriva B dos bytes e precisa descontar o MIDI de entrada que repassar |
| `setParametros(struct)` (D1) | Ainda não há enum de IDs no núcleo | O adaptador da fase 05 preenche a struct a partir do APVTS |
| `NOTA_TRANSPORTE = 36`, 120 BPM sem host (D3) | A SPEC não fixa nenhum dos dois | `[pendente]` no STATE para a fase 05 |
| Compasso ausente → 4/4; grade relativa ao início do rolo (D5) | Segue o oráculo | Documentado no README-Queda |

## Desvios do plano

| Tipo | Quantidade | Impacto |
|---|---|---|
| Correção automática (code) | 4 (D1, D2, D6, D7) | Assinaturas concretas, RT-04 corrigido, teste de custo |
| Ajuste de teste (code) | 1 (D4) | Limiar `> 40` → `> 20` com q = 1: a quantização funde golpes de propósito |
| Lacuna de spec tratada | 2 (D3, D5) | Valores provisórios citados e registrados |
| Adiado | 3 (RT-02 no adaptador, RT-05, RT-06) | Contratos S3 para a fase 05 |

**Total:** sem aumento de escopo. O que mudou fora dos arquivos previstos foram só os CMakeLists e o RT-REPORT, que o plano já previa. Detalhes de D1–D7 em `01-02-APPLY-LOG.md`.

### Correção da revisão RT (RT-04, S2)
- **Achado em:** tarefa 3 (revisão RT da fase).
- **Problema:** PPQ NaN envenenava a âncora; |PPQ| enorme causava cast double → int64 fora de faixa (UB); BPM ≈ 0 dava spu = inf.
- **Correção:** PPQ finito e |PPQ| < 1e9, BPM ∈ [1, 1000] e `ppqUltimoCompasso` válido; senão o campo conta como ausente.
- **Verificação:** teste "Host com PPQ NaN ou BPM absurdo" (NaN, 0, 1e-300, 1e300, 1e308, 1e12), com todo offset em [0, n).
- **Commit:** `62440a4`.

### Itens adiados
- RT-05 (S3): mais de 64 note-ons por bloco são ignorados sem contador → contador `gatilhosDescartados()` na fase 05.
- RT-06 (S3): `setParametros`/`ligarMoldes` só no audio thread ou no prepare → verificar com TSan no adaptador (fase 05).
- RT-02 (S3): `TriploBuffer::prepare` só em prepareToPlay → reverificar no adaptador (fase 05).

## Problemas encontrados

| Problema | Resolução |
|---|---|
| AC-Q2 falhou em `ref.ev.size() > 40` com q = 1 | Limiar do teste, não bug: a grade de 62,5 ms funde o rolo em ~11 golpes (D4) |
| Teste de loop com blocos de 512 segmentava errado as voltas | Bloco de 480, que divide 96 000; a volta é `s / 96000` |
| CI run 42084694314 cancelado | Cancelado pelo push seguinte; o run 42085495549 passou |

## Anexo: revisão RT da fase 01

Relatório completo em `.paul/phases/01-queda/01-02-RT-REPORT.md` (skill `rt-safety-reviewer`; base 20).

| Severidade | Abertos | Fechados nesta fase |
|---|---|---|
| S1 | 0 | 0 |
| S2 | 0 | 1 (RT-04) |
| S3 | 3 (RT-02 no adaptador, RT-05, RT-06) | RT-03 e RT-02 no núcleo |

**Veredito: aprovado com S3.** Atende à parte QUEDA do gate M1 (zero S1/S2). Caixas-pretas não auditadas: libm e `std::optional`.

## Auditoria de skills

| Esperada | Invocada |
|---|---|
| /dsp-implementer | ✓ (ferramenta Skill, início do APPLY) |
| /rt-safety-reviewer | ✓ (ferramenta Skill, tarefa 3, fechamento da fase) |

Auditoria de skills: todas as skills obrigatórias invocadas ✓

## Prontidão para a próxima fase

**Pronto:**
- Núcleo QUEDA completo para o molde Plano: Molde → agenda → `EventoGolpe` com offset, nota, velocity, v, x e zona.
- `EventoGolpe.v`/`x` prontos para a voz interna (fase 03).
- Host simulado reutilizável nos testes do adaptador (fase 05).

**Preocupações:**
- Fase 04: o Molde Caos precisa chegar ordenado por t da FUNDIÇÃO; senão `agendarMolde` vira O(K²).
- Fase 05: `NOTA_TRANSPORTE`/BPM sem host, RT-05, RT-06, RT-02; conversão de `EventoGolpe` em MidiBuffer dentro de B; AC-Q7 em ≥ 3 hosts reais.
- Não há golden de agendamento em `reference/`; os 16 casos estão embutidos no teste. Acrescentar ao `gen_golden.py` exige plano próprio.

**Bloqueios:** nenhum.

---
*Fase: 01-queda, plano: 02 · concluído em 2026-11-05*
