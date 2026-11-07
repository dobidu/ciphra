# Registro do APPLY — 04-05

**Data:** 2026-11-07. **Branch:** `paul/04-05`, a partir de `paul/04-04`.

**Skills:**
- `/rt-safety-reviewer`: carregada nesta sessão; aplicada na tarefa 2 e no lado audio da FUNDIÇÃO.
- `/dsp-implementer` (opcional): aplicada à ReamostraImagem.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | FUNDIÇÃO e ReamostraImagem | DONE_WITH_CONCERNS → resolvido | AC-1, AC-2, AC-3 | PASS depois de 2 correções de desenho (D1, D2) |
| 2 | Revisão RT da fase 04 e checklist do gate M2 | DONE | AC-4 | PASS: `04-05-RT-REPORT.md`, aprovado com S3 |

## Evidência `[medido]`, 2026-11-07, Linux x86_64 (WSL2), gcc 13.3

**Testes**
- `ctest` 115/115.
- TSan local (clang 18): 115/115, 0 avisos.
- `nm` de `ciphra_core` e `ciphra_fundicao`: 0 símbolos `juce::`.

**AC-1**
- As publicações são iguais campo a campo às funções do núcleo:
  - Molde Plana;
  - Molde Caos (MESA da imagem 2000 × 300 reamostrada para 64 × 1024; 13 golpes);
  - ImageTable 64 × 64 e 2000 × 300 (C = 1024);
  - Amostra (4800 amostras, 44,1 kHz).
- ReamostraImagem: identidade exata quando W × H já é C × R; média preservada (pior |Δ| = 1,5e-10); valores em [0, 1].
- Recusas (CHAVE com N1 = 1000, e = 1,5): contadas (+2) e sem publicação; cargas nulas recusadas.

**AC-2**
- Rajada de 1000 pedidos em 20 ms:
  - 258 drenados, 257 coalescidos, 743 pendentes substituídos na FIFO;
  - **1 construção**, com a última configuração;
  - publicada **56,6 ms** depois do último pedido (limite do teste: 50 a 80 ms; polling de 5 ms).
- Lado audio: 0 alocações; `pedir` + `bombear` ≤ 0,25 µs.
- `parar()` com pendentes: < 200 ms, sem publicar.

**AC-3**
- Stress de 2 s: o audio pede a cada ~3,5 ms e lê os três triplos buffers a cada 0,5 ms; a UI carrega imagens e amostras a cada 60–110 ms.
  - Publicações lidas: 9 moldes, 9 ImageTables, 27 Amostras.
  - 0 leituras incoerentes; TSan com 0 avisos.
- Determinismo: duas execuções da mesma sequência deram publicações iguais.

**AC-4:** `04-05-RT-REPORT.md`.
- 0 S1, 0 S2, 11 S3 abertos.
- RT-09 fechado.
- RT-17 novo (contrato de produtor único e `bombear` por bloco).
- Checklist do gate M2: AC-T4 ✓, AC-E1 pendente.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | FIFOs com política **Coalescer** e `bombear()` por bloco, e não "descarta o mais novo" como dizia o AC-2 | spec (plano) | Para pedidos de estado, descartar o mais novo perde a configuração final (o último pedido de uma rajada podia sumir). A SPEC §5 já diz "coalescer (só o último pedido vale)". O descarte segue contado (pendentes substituídos) |
| D2 | **Espera máxima de 200 ms** além do debounce de 50 ms | code (desenho) | Achado no stress: com pedidos contínuos (automação) o debounce puro nunca vencia, e nada era construído em 2 s. `[recomendação]` 4 × debounce; documentado no README e na SPEC §5 |
| D3 | Folga de 20 ms no limite superior do debounce (50 + 2 × 5 + 20 ms) | spec (plano) | O plano pedia 50 + 2 × período; o agendador do SO no WSL acrescenta atraso. Medido: 56,6 ms |
| D4 | `Fundicao::bombear()` na API (não estava no plano) | code | Necessário para a política Coalescer (D1) |
| D5 | Teste de stress exige ≥ 5 publicações de Molde e ImageTable | code (teste) | Garante a regressão do D2 |

## Preocupações

- **Nenhuma em aberto.**
- O valor de 200 ms da espera máxima é `[recomendação]`. Sob automação contínua, o molde e a tabela mudam no máximo a cada 200 ms; a escuta (04-06/AC-E1) ou a fase 05 podem rever esse valor.
