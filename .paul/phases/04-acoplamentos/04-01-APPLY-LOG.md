# Registro do APPLY — 04-01

**Data:** 2026-11-06. **Branch:** `paul/04-01`. **Skills:** `/dsp-implementer` (banco BP, Entalhe) e `/rt-safety-reviewer` (Entalhe), carregadas nesta sessão e aplicadas. Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Oráculo bancobp_ref.py, golden e BancoBP | DONE | AC-1 | PASS com critério de largura ajustado (D1) |
| 2 | EnvelopeColunas, EscritaEntalhe e denormais | DONE | AC-2, AC-3, AC-4 | PASS depois de proteção anti-denormal e critério determinístico (D2, D3) |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3

- **Testes:** `ctest` **87/87**; TSan local (clang 18) **87/87**, 0 avisos; `nm | grep -c juce::` = 0. `gen_golden.py --check`: 34 arquivos, 0 divergências.
- **AC-1:**
  - BancoBP contra o oráculo (biquad da mesma H(z) em double), 64 linhas × 3 fs × B ∈ {1; 4; δ/2}: pior −218,9 dB por linha.
  - Ganho em f_r: |g − 1| ≤ 3,6e-8.
  - Largura de −3 dB contra a previsão da bilinear: ≤ 0,012 %. Contra o B nominal: até 4,7 % (D1).
  - Diferença para o `iirpeak` de gravura_ref: ≈ −30 dB (registrada).
- **AC-2:**
  - Entalhe contra o golden de 16 s: −152,0 dB.
  - Blocos {1, 7, 64, 4096, variável}: max |Δ| = 0.
  - ρ₁ = 0,5419, ρ₂ = −0,0033 (sinal invertido), Δ ≤ 4e-8 do oráculo.
  - AC-T3 (Positivo) verde depois da extração do EnvelopeColunas.
- **AC-3 (= AC-RT4):** impulso + 60 s, R = 128, 2 fs × 3 B.
  - Sem proteção e com FTZ off: 256/256 estados subnormais (B ≥ 4); pior janela de 238–251 µs, contra o teto de ruído de ~138 µs.
  - Com a proteção: 0 subnormais em todos os casos; pior janela ≤ 139 µs.
- **AC-4:**
  - 0 alocações (3 fs × 1/2 canais, troca de tabela, io nulo, canal nulo, n = 0).
  - `noexcept` com `static_assert`.
  - Custo com 2 canais: 202 ns/amostra (R = 64) e 326 ns/amostra (R = 128).
- **CI:** GitHub Actions continua em `startup_failure`.

## Revisão RT de `EscritaEntalhe::process` (skill `rt-safety-reviewer`)

- **Grafo:** `process` → `TriploBuffer::atualizar/leitura`; `aplicarTabela` → `BancoBP::configurar` (R × `tan`, só quando mudam as linhas ou B) e `reset`; `EnvelopeColunas::pontos` → `envelopeExato` (`cos`, `floor`); `BancoBP::amostraPonderada` (aritmética); `limparEstadosPequenos`.
- **Seção A:** sem alocação, lock, I/O ou exceção; tudo `noexcept`; só `std::array`.
- **Seção B:** n com clamp; nulos tratados; bloco variável sem efeito.
- **Seção C:** ImageTable por triplo buffer; os setters seguem o contrato RT-07 e ganham o registro RT-14.
- **Seção D:** estado double protegido contra subnormais (AC-RT4).

```
RT-14 [S3] src/core/tinta/EscritaEntalhe.h setColunasPorS()/setBanda() — contrato de thread
  c_ e B_ não são atômicos (mesmo padrão de RT-07). O adaptador chama no início de processBlock.
RT-15 [S3] src/core/tinta/EscritaEntalhe.cpp aplicarTabela — troca de linhas ou de B zera os filtros
  Descontinuidade audível; R × tan no audio thread (≤ 128, sem alocação). Fade de 50 ms na fase 05 (como RT-08).
```

Caixas-pretas: libm (`tan`, `cos`, `floor`). **Veredito parcial: aprovado com S3.** O relatório da fase é do 04-05.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | AC-1: largura de −3 dB comparada com a previsão da bilinear (±0,5 %), não com B ± 2 % | spec (plano) | k = B/f_r (Q = f_r/B, como gravura_ref) define a banda do protótipo analógico; a bilinear alarga até 4,7 % (44,1 kHz, linha de cima). Mantida a convenção da referência |
| D2 | AC-3: critério determinístico (0 estados subnormais com FTZ off, com a proteção) no lugar de "tempo ≤ 2×" | spec (plano) | O tempo por bloco no WSL é bimodal (65/138 µs) sem relação com denormais; o critério de tempo reprovava até sem subnormais. Tempo registrado como informativo |
| D3 | Proteção por limiar (zerar estados < 1e-30 por bloco) no lugar do offset DC de −200 dB da base 13 §5 | code (plano) | O BP tem zero em DC e em Nyquist, e o estado ic1 decai com o offset; o limiar é determinístico e custa R × 2 comparações por bloco |
| D4 | B = 4 e δ/2 também no teste de denormais (o plano pedia B = 1) | spec (plano) | Com B = 1 o estado não chega a subnormal em 60 s (e^(−π·B·t)); B maior chega antes |
| D5 | `BancoBP::estadosSubnormais` (diagnóstico) | code | Evidência do AC-RT4 |
| D6 | `queda_caos_*` restaurados de novo; MANIFEST com `nota_04_01` | code | Mesmo caso do D3 do 02-01 |

## Preocupações

- **DONE_WITH_CONCERNS: nenhuma em aberto.** O tempo por bloco no WSL não serve para critério; o benchmark p99,9 (AC-P1) é da fase 06, numa máquina declarada.
