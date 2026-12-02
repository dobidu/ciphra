# Revisão RT — plano 05-03 (tempo da tinta)

Data: 2026-12-01. Skill `rt-safety-reviewer` (base 20 A–D).

**Escopo:**
- `Escrita::atualizarTempo` e `Escrita::aplicarRampa` (novos);
- `EnvelopeColunas::pontos` pela posição, `envelopePosicao`, `RelogioImagem`;
- `EscritaPositivo` com relógio e leitor externos;
- `Ponte::aplicar` com o relógio do host.

Tudo é alcançável de `processBlock`. O resto segue `05-01`/`05-02-RT-REPORT.md`.

## Call graph novo

| Função | Auditada |
|---|---|
| `RelogioImagem::posicao/mudarC/ancorar` | ✓ aritmética; sem estado compartilhado |
| `envelopePosicao` | ✓ floor, cos, laço em R; sem alocação |
| `EnvelopeColunas::pontos(t, rel, loop, g)` | ✓ arrays fixos (R_MAX) |
| `Escrita::atualizarTempo` | ✓ `TriploBuffer::temNovo` (load acquire) e `atualizar` (exchange), só no audio thread (leitor único) |
| `Escrita::aplicarRampa` | ✓ laço n × canais; lambda sem alocação (captura por referência, inline) |
| `EscritaPositivo::tabelaNova` | ✓ `aplicarTabela` já auditada (02-01, 04-03) |
| `Ponte`: `std::optional::value_or`, aritmética | ✓ |

## Achados

```
RT-24 [S3] src/core/tinta/Escrita.cpp (leitor único) — o contrato do triplo buffer passa a exigir que só a Escrita
  chame atualizar(); o EscritaPositivo usado DENTRO da Escrita não chama mais (usarLeitorExterno). Usado isolado,
  continua leitor próprio.
  Regra: 20 §C3 (um leitor por triplo buffer)
  Estado: cumprido e documentado (README-Tinta). FECHADO.

RT-25 [S3] Ponte — o aviso de CHAVE nova depende de a ponte ver a mudança do pedido. Uma ImageTable publicada com
  CHAVE diferente SEM aviso (ex.: um produtor futuro fora da ponte) cai no caminho antigo: banco zerado na hora (o
  degrau do RT-15).
  Regra: 20 §D (continuidade)
  Correção proposta: se um produtor novo surgir, ele avisa (avisarChaveNova) ou a ImageTable passa a levar uma
  versão de CHAVE. ABERTO (sem produtor assim hoje).
```

**Fechados neste plano:**
- **RT-08** (troca de CHAVE: fade e salto de fase): rampa de w, adoção com w = 0.
- **RT-15** (troca de linhas, fases, B ou δ zera BP/LP/fasores): mesma rampa; B novo com o banco rodando só com w = 0.
- **RT-23** (a guarda reinicia a coluna): com o host tocando, o bloco seguinte reancora no compasso. Sem host, a coluna volta a 0 (relógio interno desde o reset), como antes.

## Evidência

| Item | Resultado |
|---|---|
| Alocação | 0 em `test_tinta_relogio` (todos os cenários) e em `test_plugin_tempo` |
| Bloco | relógio externo idêntico em blocos 7, 64, 4096 e variável (max \|Δ\| = 0) |
| TSan | ver o APPLY-LOG |

## Contagem e veredito

| Severidade | Abertos | Fechados |
|---|---|---|
| S1 | 0 | — |
| S2 | 0 | — |
| S3 | 1 (RT-25) | RT-08, RT-15, RT-23, RT-24 |

**Veredito: aprovado com S3** (AC-RT3).
