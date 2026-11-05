# QUEDA: núcleo (fase 01)

Rolo por física, superfície Plana, agendado no tempo do host. DSP puro, sem JUCE (CLAUDE.md). Planos 01-01 (Molde, Plano, Velocity) e 01-02 (Transporte, Agendador). Formato da skill `dsp-implementer`.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `Golpe.h`, `Molde.h` | `Golpe {t, v, x, zona}`; `Molde` = `std::array<Golpe, 256>` + `n`, trivialmente copiável |
| `Plano.{h,cpp}` | `moldePlano(e, L, Δt_min, Molde&)`: forma fechada (SPEC §3.1, ADR-015) |
| `Velocity.h` | `velocidadeMidi(v, Peso, γ, D)`: SPEC §3.5 item 8 |
| `Transporte.h` | Espelho de `PositionInfo` sem JUCE; todo campo pode faltar (SPEC §3.5, FONTES S4) |
| `Agendador.{h,cpp}` | `agendarMolde` (= `queda_ref.agendar`) e `Agendador` (tempo do host, gatilhos, orçamento) |

## Equações e escolhas

`[fato]` = está na SPEC ou no oráculo; `[recomendação]` = escolha deste núcleo onde a SPEC não fixa.

1. **Molde Plano** (SPEC §3.1) `[fato]`: t_k/L = 1 − e^k, v_k = e^k; para no primeiro k com Δt₀·e^k < Δt_min. Número de golpes = k_max + 1 (ADR-015).
2. **Inversão** (SPEC §3.5 item 4) `[fato]`: t′ = (1 − t_norm)·L, com v acompanhando o golpe (espelhado no tempo).
3. **Quantização morfável** (SPEC §3.5 item 6) `[fato]`: t_f = (1 − q)·t + q·round(t/G)·G.
   - O `round` é "metade para par", como o `round()` do Python 3 (`std::nearbyint`).
   - A grade é relativa ao início do rolo, como no oráculo. No gatilho Transporte o rolo começa num passo do compasso, então isso equivale à grade absoluta.
4. **Fusão** (SPEC §3.5 item 6; `queda_ref.agendar`) `[fato]`: ordenação estável; golpe a menos de Δt_min do último mantido é absorvido, e fica o de maior v.
5. **Unidade do rolo** (SPEC §3.5 item 2) `[fato]`: com `queda.sync`, os golpes ficam em PPQ e Δt_min vira PPQ pelo BPM do gatilho; sem sync, ficam em segundos.
6. **Âncora absoluta** `[recomendação]`: amostra(i) = amostraBase + round((t_i − posBase)·spu), com spu = 60·fs/BPM (sync) ou fs.
   - Arredonda uma vez por golpe, sobre a linha do tempo interna contínua. Por isso a lista não depende do tamanho do bloco (AC-Q2).
   - Mudança de BPM reancora no início do bloco: posBase += (s₀ − amostraBase)/spu; amostraBase = s₀ (SPEC §3.5 item 2, aproximação documentada).
7. **Descontinuidade** (SPEC §3.5 item 3) `[fato]`: |PPQ − PPQ esperado|·spu > 1 amostra, ou `timeInSamples` fora de ±1 amostra, ou início do transporte.
   - Rolos de gatilho Transporte são cancelados e reconstruídos a partir do PPQ atual; golpes anteriores ao bloco não saem.
   - Rolos de gatilho Nota seguem a linha do tempo interna e não são afetados.
   - Golpe que cair antes do trecho é pulado e contado em `atrasados()`, nunca disparado em rajada.
8. **Campo ausente** (SPEC §3.5 item 1) `[fato]`: sem PPQ/BPM ou sem `PositionInfo`, extrapola pelo bloco anterior. `timeInSamples` só serve para detectar salto.
9. **Gatilho Transporte** (SPEC §3.5 item 5; PARAMS `queda.padrao`):
   - Grade de compasso/16 a partir de `ppqUltimoCompasso`; bit j = passo j + 1.
   - Com Inverter, o rolo começa em alvo − L.
   - Fórmula de compasso ausente → 4/4 `[recomendação]`.
10. **Sample-accurate** `[recomendação]`: o bloco é partido nos gatilhos. Golpes antes do gatilho saem primeiro, depois o rolo novo é criado, então o roubo de voz cai na mesma amostra em qualquer tamanho de bloco.
11. **Roubo** `[recomendação]`: 4 rolos (SPEC §3.5 item 7); sem slot livre, o rolo com o gatilho mais antigo dá lugar ao novo.
12. **Orçamento B** (R3a; base 20 C5) `[recomendação]`: no máximo B golpes por bloco, em ordem de amostra. O excedente (os mais novos) é descartado e contado em `descartados()` (atômico, lock-free).
    - O adaptador da fase 05 deriva B = ⌊2048 / 18⌋ = 113 (FONTES S2: o wrapper reserva 2048 B; note-on + note-off = 2 × (4 + 2 + 3) B).
    - O mesmo buffer traz o MIDI de entrada (FONTES S2). O adaptador precisa limpar a entrada antes de escrever, como o `CIPHRAProcessor` atual faz, ou descontar de B os bytes que mantiver.
13. **Velocity** (SPEC §3.5 item 8) `[fato]`: u = max(0, 1 + 20·log₁₀(v·Peso)/D)^γ, vel = clamp(nearbyint(1 + 126u), 1, 127).

## Equação → linha (auditoria)

| Equação | Arquivo:linha |
|---|---|
| 1. t_k/L = 1 − e^k | `Plano.cpp:18` (recorrência `ek *= e` em `:26`) |
| 1. truncamento Δt_k < Δt_min | `Plano.cpp:24` |
| 2. inversão | `Agendador.cpp:24` |
| 3. quantização | `Agendador.cpp:29` |
| 4. ordenação estável / fusão | `Agendador.cpp:35` / `Agendador.cpp:53` |
| 5. unidade PPQ × segundo | `Agendador.cpp:175` |
| 6. âncora absoluta | `Agendador.cpp:131`; reancoragem por BPM em `:383` |
| 7. descontinuidade | `Agendador.cpp:349`; reconstrução em `:199`; pulo sem rajada em `:220` |
| 8. campo ausente | `Agendador.cpp:367` |
| 9. grade do Transporte | `Agendador.cpp:272` (laço limitado a 1024 iterações em `:283`) |
| 10. partição nos gatilhos | `Agendador.cpp:455` |
| 11. roubo | `Agendador.cpp:163` |
| 12. orçamento | `Agendador.cpp:257` |
| 13. velocity | `Velocity.h:9`; uso em `Agendador.cpp:249` |

## Custo `[medido]` 2026-11-05, Linux x86_64 (WSL2), gcc 13.3, RelWithDebInfo

| Medida | Valor |
|---|---|
| `velocidadeMidi` | 7–9 ns/chamada |
| `Agendador::process`, pior caso denso (4 rolos, Δt_min = 1 ms, blocos de 512, redisparo a cada 19 blocos) | ~0,56 µs/bloco médio (inclui o host simulado); ~44 ns/golpe |
| Pior bloco isolado na mesma execução | 30–125 µs entre execuções |

O pior bloco isolado não é um p99,9: inclui preempção do WSL e o bloco de disparo, em que 4 × `agendarMolde` rodam O(K). O benchmark formal de pior caso é da fase 06 (AC-P1). Um bloco de 512 a 48 kHz dura 10,7 ms.

`[recomendação]` O disparo custa O(K) por rolo (K ≤ 256): inserção sobre a entrada já monotônica mais uma passada de fusão. A emissão custa O(golpes do bloco × 4).

## Tolerâncias dos testes

| Teste | Tolerância | Por quê |
|---|---|---|
| `agendarMolde` × `queda_ref.agendar` | t ± 1e-9 (unidade), v ± 1e-6, n exato | v é float no Molde |
| Agendador × oráculo (sem sync) | ± 1 amostra; velocity exata | arredondamento t·fs |
| Independência de bloco (AC-Q2) | igualdade exata (amostra, nota, velocity) | âncora absoluta |
| Inversão (AC-Q3) | último golpe em T + L ± 1; intervalos espelhados ± 1 | |
| Quantização (AC-Q4) | piso Δt_min − 1 amostra; grade ± 1 amostra | |
| Transporte (AC-Q7) | ± 1 amostra no PPQ esperado; ≤ 2 golpes em 3 ms | |

## Limites conhecidos

- Mudança de tempo dentro de um bloco é aproximada pelo BPM do início (SPEC §3.5 item 2). Depois de um degrau, Δt_min vale no BPM do gatilho.
- `NOTA_TRANSPORTE = 36` é provisória: a SPEC não fixa a nota dos golpes de gatilho Transporte (`[pendente]`, fase 05).
- BPM sem host antes do primeiro `PositionInfo`: 120 (`[pendente]`, fase 05).
- O orçamento e o degrau de BPM tornam a lista dependente do bloco por construção. O AC-Q2 é verificado sem descarte e com BPM constante (plano 01-02, revisão).
