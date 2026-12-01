# Revisão RT e de aliasing — plano 05-02 (portador e guarda)

Data: 2026-12-01.
- **Skill `rt-safety-reviewer`:** checklist base 20, A–D.
- **Skill `aliasing-auditor`:** base 13.

**Escopo:** o que o 05-02 acrescentou ao `processBlock` (cópia do sidechain, mistura do portador, guarda de segurança). O resto continua como em `05-01-RT-REPORT.md`, aprovado com S3. O núcleo não mudou: a ADR-025 trocou o teto de Ē pela guarda no adaptador.

## Call graph novo

| Função | Auditada |
|---|---|
| `getBus(true, 0)->isEnabled()`, `getChannelCountOfBus`, `getChannelIndexInProcessBlockBuffer` | ✓ leituras de layout já resolvido. Sem `AudioBuffer` construído no audio thread (`getBusBuffer` foi evitado) |
| Cópia do sidechain para `sidechain_` (2 × maxBlock, alocado no `prepare`) | ✓ `std::copy_n` |
| Mistura do portador (voz, sidechain, média para saída mono) | ✓ laços sobre buffers pré-alocados |
| Guarda: varredura `!(|y| <= 8)`; `buffer.clear`; `Escrita::reset()` | ✓ `reset()` é `noexcept`, só zera estados (Escrita.cpp:33–46); sem alocação |

## Achados

```
RT-23 [S3] src/plugin/CIPHRAProcessor.cpp (guarda) — quando dispara, o bloco vira silêncio de uma vez (corte abrupto)
  e a TINTA reinicia (a coluna volta a 0 até a âncora do 05-03)
  Regra: 20 §D (continuidade); é a escolha da ADR-025 (proteção > continuidade em laço divergente)
  Correção: nenhuma neste plano; o corte só ocorre fora do uso normal (teste "a guarda nunca dispara em uso normal").
  Revisitar no 05-03 (a âncora devolve a coluna certa depois do reset).
```

Nenhum S1 ou S2.

**Contratos:**
- B3/B4: inalterados.
- B5: o sidechain com bloco variável está coberto pelo teste AC-2 do 05-02.
- In-place: a entrada é copiada **antes** de qualquer escrita na saída; o teste do AC-1 usa os mesmos canais para entrada e saída.

## Aliasing (`aliasing-auditor`)

| Item | Classificação (base 13 §1) | Conclusão |
|---|---|---|
| Teto de Ē (planejado) | — | **Não implementado** (ADR-025): não há não linearidade nova no DSP |
| Guarda de segurança | Descontinuidade (silenciar o bloco) | Ocorre só sob divergência (|y| > +18 dBFS ou NaN). Em uso normal, nunca dispara (teste). Não há medição de SAR porque não é processamento de sinal em operação normal; é proteção |
| Mistura do portador | Linear (soma, cópia, média) | Sem fonte de alias |

**Veredito de aliasing:** não se aplica medição. Nenhuma não linearidade nova no caminho de sinal normal.

## Evidência

- **Alocação:** 0 alocações em `processBlock` trocando o portador (teste "AC-2: Ambos… não aloca").
- **Guarda:** laço a 0 dB pelo plugin dá saída finita e ≤ +18 dBFS, com a guarda disparando; a −3 dB e em uso normal, 0 disparos.
- **TSan:** ver o APPLY-LOG.

## Contagem e veredito

| Severidade | Novos abertos | Fechados |
|---|---|---|
| S1 | 0 | — |
| S2 | 0 | — |
| S3 | 1 (RT-23) | — |

Caixas-pretas: as mesmas do 05-01 (`getPosition()` do host).

**Veredito: aprovado com S3** (AC-RT3).
