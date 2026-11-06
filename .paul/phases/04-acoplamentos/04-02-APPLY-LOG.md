# Registro do APPLY — 04-02

**Data:** 2026-11-06. **Branch:** `paul/04-02`, a partir de `paul/04-01`. **Skills:** `/dsp-implementer` (PassaBaixaTPT, Substituição) e `/rt-safety-reviewer` (Substituição), carregadas nesta sessão e aplicadas. `/aliasing-auditor` não se aplica: o plano só tem filtros lineares, e o quadrado em Ē passa pela LP em δ/4. Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Oráculo causal, golden e métricas | DONE | AC-1 | PASS |
| 2 | PassaBaixaTPT, EscritaSubstituicao e testes | DONE_WITH_CONCERNS → resolvido | AC-2, AC-3, AC-4 | PASS, com o teste RT ajustado (D2) e a preocupação C1 registrada |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3

**Testes e golden**
- `ctest` 93/93.
- TSan local (clang 18): 93/93, 0 avisos. Os 2 testes da guarda de alocação ficam pulados sob sanitizer, como já registrado na issue 00-01 C1.
- `nm` do núcleo: 0 símbolos `juce::`.
- `gen_golden.py --check`: 35 arquivos, 0 divergências.

**AC-1** (`reference/out/metricas_substituicao.json`): portador de 32 s, rosto64, B = 4, c = 2.

| Caso | ρ₁ | ρ₂ | ΔE butter4 filtfilt | ΔE por bins da FFT |
|---|---|---|---|---|
| Ē filtfilt (como a referência) | 0,8096 | 0,4515 | −2,12 dB | −1,93 dB |
| Ē causal (oráculo novo) | 0,8072 | 0,4418 | −2,11 dB | −1,92 dB |

- **AC-T6** (Substituição causal): ρ₁ fica em 0,7957 depois de MP3 128k (queda de 0,011) e em 0,7943 depois de AAC 128k (queda de 0,013). A meta é queda ≤ 0,05.
- **Schroeder sob portador** (φ_r = −π·r(r−1)/R): ρ₁ = 0,8096 e ρ₂ = 0,3691, ou seja, ρ₂ cai 0,073 em relação às fases pseudoaleatórias. Sem portador, no 02-02, a queda era 0,05. **Fica para decisão do Carlos; a ADR-014 não foi reaberta.**

**AC-2**
- PassaBaixaTPT contra `butter(2)` em DF2T (3 fs × fc ∈ {δ/4; 100; 5000} Hz): pior −173,3 dB.
- Substituição contra o golden de 16 s: −152,1 dB.
- Blocos {1, 7, 64, 4096, variável}: max |Δ| = 4,7e-10.
- Entalhe e Positivo continuam verdes; o teste do Entalhe agora lê os 16 s iniciais do portador de 32 s.

**AC-3 (= AC-T4)**, render C++ de 32 s em blocos de 512, dentro de todos os limites:

| Métrica | C++ | Δ do oráculo causal | Limite |
|---|---|---|---|
| ρ₁ | 0,8072 | −3,4e-8 | ≥ 0,78 |
| ρ₂ | 0,4418 | −2,2e-8 | ≤ 0,50 |
| ΔE na banda (FFT) | −1,92 dB | −9e-8 | \|ΔE\| ≤ 3 dB |

**AC-4**
- 0 alocações em 3 fs × 1 e 2 canais, com troca de tabela, io nulo, canal nulo e n = 0.
- `noexcept` garantido por `static_assert`.
- Impulso + 60 s com FTZ desligado, 2 canais, 48 e 96 kHz: 0 estados subnormais no BP e na LP. Sem proteção, a LP fica com 2/2 estados subnormais.
- Custo com 2 canais:
  - R = 64: 198 ns/amostra, 0,95 % de um núcleo a 48 kHz;
  - R = 128: 395 ns/amostra, 1,90 %.

## Revisão RT de `EscritaSubstituicao::process` (skill `rt-safety-reviewer`)

**Grafo de chamadas**
- `process` → `TriploBuffer::atualizar/leitura`.
- `aplicarTabela` → `BancoBP::configurar` (R × `tan`), `PassaBaixaTPT::configurar` (1 `tan`) e `BancoOsc::configurar` (R pares sin/cos), mais os `reset`. Tudo isso só roda quando mudam as linhas, as fases, B ou δ.
- `EnvelopeColunas::pontos` (`cos`, `floor`).
- `BancoOsc::gerar/renormalizar`.
- `BancoBP::amostraPorLinha`.
- `PassaBaixaTPT::amostra`.
- `std::sqrt`.
- `limparEstadosPequenos`.

**Resultado por seção**
- **A:** sem alocação (o buffer da tinta é alocado no `prepare`), sem lock, sem I/O, sem exceção; tudo `noexcept`; só `std::array` e `unique_ptr` sem realocação.
- **B:** `n` limitado por clamp; nulos tratados; in-place; bloco variável sem efeito na saída (AC-2).
- **C:** ImageTable chega por triplo buffer. Os setters seguem RT-07/RT-14: são válidos só no audio thread.
- **D:** estados de BP e LP protegidos contra subnormais; fasor renormalizado por bloco (02-01).

**Achado novo**
```
RT-15 (estendido) [S3] src/core/tinta/EscritaSubstituicao.cpp aplicarTabela — troca de linhas/fases/B/δ zera BP e LP
  e reancora os fasores (descontinuidade; R × tan + R × sin/cos no audio thread, sem alocação). Fade de 50 ms no 04-03/fase 05.
```

Caixas-pretas: libm (`tan`, `sin`, `cos`, `floor`, `sqrt`).

**Veredito parcial:** aprovado com S3. O relatório da fase será feito no 04-05.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | Golden do portador `tinta_portador_0a16s.f32` (3 MB) substituído por `0a32s` (6 MB); o repositório cresce 3 MB | plano (previsto) | AC-T4 precisa de 64 colunas a 2 col/s. Os 16 s iniciais são idênticos aos do 04-01 |
| D2 | Teste RT da Substituição reabastece a entrada a cada bloco; o do Entalhe não reabastece | code (teste) | Com o buffer reaproveitado, a saída vira entrada do bloco seguinte, um laço de realimentação que diverge (ver C1). Com entrada nova a cada bloco a saída fica limitada |
| D3 | ΔE do C++ comparado com o ΔE por bins da FFT (−1,92 dB), não com o filtfilt butter4 da referência (−2,11 dB) | plano (previsto) | Previsto no AC-3. Os dois métodos ficam registrados |
| D4 | `queda_caos_*` restaurados de HEAD; MANIFEST com `nota_04_02` no formato canônico (`sort_keys`, `indent=1`) | code | Mesmo caso do 04-01 D6 |
| D5 | Acessor `EscritaSubstituicao::passaBaixa()` (diagnóstico de subnormais) | code | Evidência do AC-RT4 |

## Preocupações

- **C1: realimentação externa diverge.** Se a saída voltar para a entrada sem atenuação (laço no host), o ganho do laço na banda passa de 1. A tinta reposta só sai pelo BP depois do transitório (~1/(π·B) ≈ 80 ms com B = 4 Hz), e cada passagem acrescenta tinta nova proporcional a Ē.
  - `[medido]` buffer reaproveitado, blocos de 1 a 4096: máximo de 1,6e3 em 200 blocos e `inf` em 1398 blocos.
  - Não viola o contrato de `process` (base 20 B), mas é risco de uso, por exemplo num envio com feedback.
  - Proposta para a fase 05, a decidir: limitar Ē a um teto relativo à energia de entrada, ou documentar.
- **Schroeder:** ρ₂ melhora 0,073 sob portador e ρ₁ não piora. É uma decisão do Carlos: manter a ADR-014 ou abrir uma ADR nova.
