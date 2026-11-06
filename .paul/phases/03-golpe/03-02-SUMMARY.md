---
phase: 03-golpe
plan: 02
subsystem: dsp-core
tags: [golpe, aliasing, mip-map, niveis-por-oitava, fir-kaiser, sobreamostragem, hermite, rt-safety]

requires:
  - phase: 03-golpe
    provides: "Voz, Hermite, Amostra, golpe_ref e auditoria de aliasing com decisão 'mitigar' (03-01)"
provides:
  - "golpe::construirNiveis: 4 níveis por oitava (FIR sinc-Kaiser β = 10), nível 0 sobreamostrado 2×, níveis ≥ 1 a 8 × o corte; fora do audio thread, sem alocação"
  - "golpe::nivelPara: menor nível cuja dobra cai acima da banda audível"
  - "Voz escolhe o nível no disparo; caminho bruto (carregar) preservado para os golden do 03-01"
  - "Aliasing medido no C++: dobra ≤ −105,8 dBFS, SAR ≥ 46,5 dB (f0 e fe ≤ 10 kHz)"
affects: [03-golpe (03-03), 04-acoplamentos (FUNDIÇÃO chama construirNiveis), 05-plugin]

tech-stack:
  added: []
  patterns:
    - "Mip-map de amostra com escolha de nível por golpe (r fixo por disparo, sem crossfade)"
    - "Critério de aliasing verificado por teste C++ com FFT de teste, não só no oráculo"

key-files:
  created: [src/core/golpe/Niveis.h, src/core/golpe/Niveis.cpp, tests/test_golpe_niveis.cpp, .paul/phases/03-golpe/aliasing/saida_cpp_03-02.txt]
  modified: [src/core/golpe/Amostra.h, src/core/golpe/Voz.h, src/core/golpe/Voz.cpp, src/core/golpe/README-Golpe.md, src/core/CMakeLists.txt, tests/CMakeLists.txt, tests/test_golpe_rt.cpp, .paul/phases/03-golpe/03-01-ALIASING.md]

key-decisions:
  - "Níveis ≥ 1 a 8 × o corte (memória 5,5× em vez de 3,75×): decimar a 4× deixava SAR de 29 dB"
  - "Nível pela dobra audível (r·fs·k_L ≤ fs − 20 kHz), não ⌈log₂ r⌉: +30 cents a 48/48 mantém banda cheia"
  - "AMOSTRA_MAX 2^18 → 2^17 (≈ 8,7 MB no triplo buffer)"
  - "AC-1 refinado: SAR exigido com f0 e fe ≤ 10 kHz"

patterns-established:
  - "Plano grande demais é dividido na revisão antes do APPLY (03-02 → 03-02 + 03-03)"

duration: "~1h30"
started: 2026-11-06
completed: 2026-11-06
description: "Aliasing da leitura do GOLPE mitigado com níveis por oitava sobreamostrados escolhidos no disparo: dobra de 0 dBFS para ≤ −105,8 dBFS e SAR ≥ 46,5 dB no C++, sem custo extra no audio thread; CI não rodou (startup_failure da conta)"
type: Summary
about: "CIPHRA"
---

# Fase 03 Plano 02: níveis por oitava contra aliasing — Summary

**A Amostra agora tem 4 níveis por oitava, sobreamostrados e construídos fora do audio thread. A Voz escolhe o nível no disparo. A dobra em pitch-up caiu de até 0 dBFS para ≤ −105,8 dBFS e o SAR (f0 e fe ≤ 10 kHz) subiu para ≥ 46,5 dB, com o mesmo custo por amostra. Validado só em Linux local: o CI da conta parou de iniciar.**

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~1h30 (incluindo a revisão e a divisão do plano) |
| Tarefas | 2/2 (1 com preocupação) |
| Testes | 71/71 local (6 novos); CI não rodou |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: aliasing mitigado no C++ | **Pass** (critério refinado, D2) | 162 casos. Dobra ≤ −105,8 dBFS (limite −60). SAR ≥ 46,5 dB com f0 e fe ≤ 10 kHz (limite 40). Tabela "antes × depois" em `03-01-ALIASING.md` §7 |
| AC-2: níveis corretos e caminho bruto | **Pass** | Comprimentos e taxas conferidos. Passagem ≤ 0,0014 dB. Rejeição ≤ −96,2 dB. Recusa de entradas. Testes do 03-01 verdes |
| AC-3: RT e custo | **Pass** (só Linux) | 0 alocações (10 000 blocos, r de 0,25 a 4,35). Blocos: max \|Δ\| = 0. Custo com níveis igual ao do caminho bruto (6,2–7,6 × 6,2–7,8 ns). Revisão RT sem achado novo |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Revisão e divisão do plano | `b4db33c` | 03-02: planeja mitigação de aliasing e renumera pool para 03-03 |
| Tarefas 1–2 | `619defc` | 03-02: implementa níveis por oitava da Amostra contra aliasing da leitura |
| Registro do CI | `cb106fd` | 03-02: registra falha de início do CI no APPLY-LOG e em STATE |

**CI:** os runs 42182740314, 42185005575, 42185220440, 42185278538 e 42185397467 terminaram em `startup_failure`, sem nenhum job. O workflow não mudou, e um re-run em `paul/03-01`, que antes passava, também falhou. Hipótese não verificada: limite de minutos ou gasto da conta.

## Arquivos

| Arquivo | Mudança | Papel |
|---|---|---|
| `src/core/golpe/Niveis.{h,cpp}` | Criado | Projeto dos FIR Kaiser, `construirNiveis`, `nivelPara` |
| `src/core/golpe/Amostra.h` | Modificado | Tabela de até 4 níveis, `base(L)`, capacidade 5,5×, AMOSTRA_MAX = 2^17 |
| `src/core/golpe/Voz.{h,cpp}` | Modificado | Nível e passo escolhidos no disparo; leitura por ponteiro do nível |
| `src/core/golpe/README-Golpe.md` | Modificado | Equações 9–13, equação → linha, números, limites |
| `tests/test_golpe_niveis.cpp` | Criado | AC-1 (FFT de teste) e AC-2 |
| `tests/test_golpe_rt.cpp` | Modificado | AC-3: alocação, blocos e custo com níveis |
| `.paul/phases/03-golpe/03-01-ALIASING.md`, `aliasing/saida_cpp_03-02.txt` | Modificado / Criado | Seção "depois" e tabela completa |

## Desvios

| # | Desvio | Classe | Impacto |
|---|---|---|---|
| D1 | Níveis ≥ 1 a 8 × o corte, escolha pela dobra audível, taps {65, 129, 255, 511} | code (plano) | A 1.ª medição reprovou o desenho do plano. A memória sobe de 3,75× para 5,5× |
| D2 | SAR exigido com f0 **e** fe ≤ 10 kHz | spec (plano) | Tons de 15–19 kHz lidos em pitch-down ficam em 28–37 dB (limiar já era [recomendação]) |
| D3 | AMOSTRA_MAX 2^18 → 2^17 | code | Amostra máxima de 2,73 s a 48 kHz |
| D4 | FFT de 16 384 pontos no teste (o plano dizia 32 768) | code | A amostra de 2^17 não cobre 32 768 saídas com r = 4,35 |
| D5 | Tabela `saida_cpp_03-02.txt` fora de `files_modified` | code | Evidência |

## Preocupações

- **Perda de agudos em pitch-up**, pela granularidade de oitava. Não é aliasing, mas pode ser audível. Pendente de escuta (fase 04). Opção: níveis de meia oitava.
  - +12 st a 48 kHz: −6 dB em 12 kHz.
  - +30 cents com 48 → 44,1 kHz: −6 dB em ≈ 12,2 kHz.
- **CI parado:** sem evidência de macOS e TSan para este plano. Isso bloqueia o fechamento da fase 03, que precisa da revisão RT com TSan.

## Revisão RT (parcial)

Aprovado com S3. Sem achado novo; RT-10 e RT-11 herdados do 03-01. `construirNiveis` é documentada como fora do audio thread (≈ 53 ms no pior caso). O relatório da fase é do 03-03.

## Auditoria de skills

| Skill | Invocada | Nota |
|---|---|---|
| `/dsp-implementer` | ✓ | Carregada nesta sessão (03-01) e aplicada aos FIR e à escolha de nível |
| `/aliasing-auditor` | ✓ | Verificação "depois" no C++ |
| `/rt-safety-reviewer` | ✓ | Revisão da mudança no APPLY-LOG |

Todas as skills obrigatórias aplicáveis foram aplicadas ✓. As três foram invocadas no 03-01, na mesma sessão, e não de novo neste plano.

## Prontidão para o 03-03

**Pronto:** a Voz com níveis é o portador; `construirNiveis` está pronta para a FUNDIÇÃO (fase 04).

**Bloqueio:** CI do GitHub Actions em `startup_failure`. A revisão RT da fase 03, no 03-03, precisa do TSan.

**Lacunas do checkpoint do 03-03:** corte × v·Peso, ganho por golpe, "início ±" e troca de Amostra com vozes ativas (RT-11).

---
*Fase: 03-golpe, Plano: 02*
*Concluído: 2026-11-06*
