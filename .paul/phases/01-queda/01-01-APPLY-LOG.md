# Registro do APPLY — 01-01

**Data:** 2026-11-05. **Branch:** `paul/01-01`. **Skill:** `/dsp-implementer` (invocada). Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Checkpoint: ADR-015 | DONE | pré-AC-1 | Carlos escolheu (a). DECISIONS 015 aceita; o AC-Q1 foi editado só na contagem (commit `4daf41f`) |
| 2 | Golpe, Molde, molde Plano | DONE | AC-1, AC-3 | PASS |
| 3 | Velocity | DONE | AC-2 | PASS |

## Evidência `[medido]`, 2026-11-05, Linux x86_64, gcc 13.3

- `ctest --test-dir build`: **15/15** passaram (9 de comum e 6 de queda).
- **AC-1:** `ciphra_tests_queda "Molde Plano bate com o golden em amostras (AC-Q1)"`, **3504 asserções**, igual a 230 golpes × 3 fs × 5 verificações + 27 × 2 contagens. As 27 combinações (e, L, fs) rodaram.
  - Contagem igual ao golden e à fórmula da ADR-015 em todos os casos.
  - n_k ± 1 amostra; |t − t_ref| ≤ 1e-12; |v − v_ref| ≤ 1e-6 (v é float).
- **Recorrência e^k:** pior erro relativo contra `std::pow` < 1e-12 para e ∈ [0,05; 0,98] em 256 passos.
- **AC-2:**
  - monotonia e faixa [1, 127] em 81 combinações (Peso × γ × D × e);
  - igualdade exata com `vel_midi` do golden em 230 golpes, tanto com v em double quanto em float;
  - total do grupo `[velocity]`: 8570 asserções.
- **Custo:** `velocidadeMidi` = **7,2 ns/chamada** (10⁶ chamadas, RelWithDebInfo). Não justifica tabela; decisão final no 01-02 contra o AC-P1.
- **AC-3:**
  - `moldePlano` sem alocação em 1000 chamadas sob o guarda;
  - `static_assert(is_trivially_copyable_v<Molde>)`;
  - `nm -C libciphra_core.a | grep -c juce::` = 0; símbolos T: `versaoCore`, `queda::moldePlano`.
- **CI:** run 42055183403 (`paul/01-01`), success.
  - ubuntu: 15/15, `--check` com 0 divergências, 0 warnings nossos;
  - TSan: 15/15;
  - macOS: 15/15 no rerun;
  - clap-spike: falha informativa, como esperado.
  - Na 1ª tentativa o job macOS foi **cancelado sem rodar**: "The job was not acquired by Runner of type hosted even after multiple attempts" (falta de capacidade de runners macOS arm64 no GitHub). Infraestrutura, não código. `gh run rerun --failed` resolveu.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | Executável de teste separado `ciphra_tests_queda` (prefixo `queda.`) | code | Com um executável só, o prefixo `comum.` rotularia os testes de QUEDA. Cada executável tem sua única TU com a implementação do guarda. |
| D2 | `velocidadeMidi` usa `std::nearbyint` (metade para par) e clamp em [1, 127] | spec (lacuna) | A SPEC §3.5, item 8, diz "1 + 126·u" sem arredondamento nem clamp. Segui o oráculo (`round()` do Python 3 é half-even) e o AC-Q8 (faixa). Registrado no comentário do código. Candidato a nota na SPEC, por ADR, se o Carlos quiser. |
| D3 | API `moldePlano(e, L, dtMin, Molde&)` com saída por referência | code | Evita devolver 6 KB por valor; o plano não fixava a assinatura. |

## Preocupações

Nenhuma aberta. A lacuna de arredondamento (D2) está documentada, e o teste contra o oráculo cobre o comportamento.
