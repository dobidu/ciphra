# Revisão RT — plano 05-04 (CIPHRA-Q, SaidaMidi)

Data: 2026-12-01. Skill `rt-safety-reviewer` (base 20 A–D).

**Escopo:**
- `CIPHRAQProcessor::processBlock` e `processBlockBypassed`;
- `plugin::SaidaMidi` (comum aos dois alvos);
- `Ponte::aplicar` com parâmetros ausentes;
- `comum::igualExato`.

O núcleo só ganhou casts e comparações explícitas, sem mudança de comportamento (golden e testes).

## Call graph do CIPHRA-Q

| Função | Auditada |
|---|---|
| `ScopedNoDenormals`, `AudioBuffer::clear` | ✓ |
| `getPlayHead()->getPosition()` | caixa-preta (host), como no CIPHRA |
| `Ponte::aplicar` (padrões em array fixo quando o parâmetro falta) | ✓ |
| `queda::Agendador::process` | ✓ (01-02, 05-01) |
| `SaidaMidi::liberarPendentes/escrever` | ✓ arrays fixos (CAPACIDADE = 113), `MidiBuffer::addEvent` dentro dos 2048 B (FONTES S2) |
| `Fundicao::pedir*/bombear` | ✓ (04-05) |

## Achados

```
RT-26 [S3] src/plugin/CIPHRAQProcessor.cpp — o CIPHRA-Q aloca o triplo buffer de Amostra (3 × ~2,9 MB) só porque a
  FUNDIÇÃO exige os três buffers, e nunca carrega amostra
  Regra: 20 §A (memória); fora do audio thread (prepareToPlay), sem efeito em tempo real
  Correção proposta: FUNDIÇÃO aceitar amostras nulo (sem construção de amostra). ABERTO, baixo impacto (memória).
```

**Fechados:**
- **RT-20** (note-offs pendentes em bypass): `liberarPendentes` nos dois caminhos de bypass, nos dois alvos. Testes `AC-1 (05-04, RT-20)` (CIPHRA) e `RT-20 no CIPHRA-Q` com 0 alocações.

**Contratos:**
- B3: CIPHRA-Q com n = 0 retorna com o MIDI intacto.
- Buffer com canais: o MIDI FX limpa (silêncio).
- Bloco variável: MIDI idêntico em blocos de 1, 64, 512 e variáveis.

## Evidência

| Item | Resultado |
|---|---|
| Alocação | 0 em `processBlock` do CIPHRA-Q (todos os tamanhos de bloco) e no bypass |
| MIDI out | idêntico ao `queda::Agendador` + `SaidaMidi` de referência |
| TSan | ver o APPLY-LOG |

## Contagem e veredito

| Severidade | Abertos | Fechados |
|---|---|---|
| S1 | 0 | — |
| S2 | 0 | — |
| S3 | 1 (RT-26) | RT-20 |

**Veredito: aprovado com S3** (AC-RT3).
