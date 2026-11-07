---
phase: 04-acoplamentos
plan: 06
subsystem: escuta
tags: [ac-e1, abx, adr-019, bonferroni, loudness, bs1770, bs1116, render, gate-m2]

requires:
  - phase: 04-acoplamentos
    provides: "tinta::Escrita (04-03), Agendador + PoolVozes (fases 01/03)"
provides:
  - "ADR-019: AC-E1 por ouvinte a α = 0,01 (14/16) + agregado a 0,05 (48/80); falsa reprovação 5,3 %"
  - "docs/escuta/PROTOCOLO-AC-E1.md com fontes verificadas (FONTES, seção Escuta)"
  - "tools/render: ciphra_render (só núcleo) com pares, treino e exploratórios"
  - "tools/escuta: preparar.py (BS.1770, pyloudnorm), página ABX autocontida, analisar.py (binomial exato)"
affects: [gate M2 (escuta humana), fase 05 (o adaptador pode reusar o render para testes de integração)]

tech-stack:
  added: ["pyloudnorm 0.2.0 (MIT), só nas ferramentas de escuta"]
  patterns:
    - "Estatística de aceite calculada exatamente (distribuição conjunta), com o poder registrado"
    - "Kit de escuta reproduzível: render determinístico → nivelamento com hashes → página por semente → análise"

key-files:
  created: [docs/escuta/PROTOCOLO-AC-E1.md, tools/render/Render.h, tools/render/Render.cpp, tools/render/Wav.h, tools/render/ciphra_render.cpp, tools/render/CMakeLists.txt, tools/escuta/preparar.py, tools/escuta/abx_modelo.html, tools/escuta/analisar.py, tools/escuta/README.md, tests/test_render.cpp]
  modified: [docs/DECISIONS.md, docs/ACCEPTANCE.md, docs/FONTES.md, CMakeLists.txt, tests/CMakeLists.txt]

key-decisions:
  - "ADR-019 (Carlos): Bonferroni por ouvinte + teste agregado"
  - "Escuta por página ABX local (Carlos)"

patterns-established: []

duration: "~2h"
started: 2026-11-07
completed: 2026-11-07
description: "Kit do AC-E1 pronto: ADR-019 (falsa reprovação 17,8 % → 5,3 %), protocolo com fontes, render C++ determinístico igual ao modo isolado, nivelamento com resíduo 0,0000 LU, página ABX autocontida e análise binomial com autoteste; a escuta com ouvintes fica com o Carlos"
type: Summary
about: "CIPHRA"
---

# Fase 04 Plano 06: preparo do AC-E1 — Summary

**O kit da escuta do gate M2 está pronto, com o critério estatístico corrigido:**
- a ADR-019 baixa a falsa reprovação de 17,8 % para 5,3 %;
- o protocolo tem fontes verificadas;
- os estímulos são renderizados pelo núcleo C++ e nivelados por loudness;
- cada ouvinte recebe uma página ABX autocontida;
- a análise binomial tem autoteste.

**A escuta com ouvintes não foi feita**: ela é humana e fica com o Carlos.

## Desempenho

| Métrica | Valor |
|---|---|
| Duração | ~2h (incluindo a pesquisa de fontes por subagente) |
| Tarefas | 3/3 (2 com preocupações resolvidas) |
| Testes | 116/116 local; 116/116 TSan local, 0 avisos; CI não rodou |

## Critérios de aceite

| Critério | Status | Evidência `[medido]` |
|---|---|---|
| AC-1: ADR-019, ACCEPTANCE, FONTES | **Pass** | Críticos 14/16 e 48/80; falsa reprovação 5,3 % (exata); poder 0,56/0,98 com 5 ouvintes a 0,6/0,7. 7 fontes registradas com o grau de leitura |
| AC-2: render | **Pass** (critério revisto, D2) | Determinístico; Escrita × EscritaSubstituicao com max \|Δ\| = 0; diferença em ±1 kHz da banda = 96,8 % |
| AC-3: kit | **Pass** (lógica; reprodução real não verificada, C1) | Resíduo de loudness de 0,0000 LU; páginas de 11,5 MB sem rede; autoteste ok; fluxo simulado em Node até o relatório |

## Commits

| Etapa | Commit | Descrição |
|---|---|---|
| Plano | `71e6ebb` | 04-06: planeja o preparo do AC-E1 |
| Tarefa 1 | `92aa503` | ADR-019, AC-E1 por Bonferroni + agregado, fontes e protocolo |
| Tarefa 2 | `fb73bfd` | ciphra_render |
| Tarefa 3 | `85dc6f2` | kit de escuta ABX |
| APPLY-LOG | `cbfdac2` | registro e STATE |

## Desvios

| # | Desvio | Impacto |
|---|---|---|
| D1 | Falsa reprovação de 5,3 %, e não "~1 %" como dito no PLAN | Corrigido na ADR-019; a decisão continua de pé |
| D2 | "Tinta na banda" medido em ±1 kHz (≥ 95 %) | Os BP de 2.ª ordem mexem no portador perto da banda (77,7 % na banda estrita) |
| D3 | Biblioteca `Render.{h,cpp}` | Para o teste |
| D4 | SHA-256 no `preparar.py` | Hashes dos arquivos entregues |
| D5 | WAV de 24 bits embutido | Página menor |
| D6 | Fases do Positivo por semente no render | Só treino e exploratórios |

## Preocupações para a escuta

- **C1:** a reprodução real da página (navegador, crossfade, Safari com 24 bits) não foi verificada. Testar no equipamento da sessão.
- **Mudança perto da banda:** a Substituição muda o portador fora da banda estrita; a diferença fica em −14,3 dB do portador, 97 % dela em ±1 kHz. É o primeiro suspeito se o AC-E1 reprovar.

## Auditoria de skills

Nenhuma obrigatória para este plano. `/plugin-test-harness` (opcional) não foi invocada; o T6 da base 17 §1 foi seguido diretamente.

---
*Fase: 04-acoplamentos, Plano: 06 (último da fase)*
*Concluído: 2026-11-07*
