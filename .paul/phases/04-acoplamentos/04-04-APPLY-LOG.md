# Registro do APPLY — 04-04

**Data:** 2026-11-06. **Branch:** `paul/04-04`, a partir de `paul/04-03`.

**Skills:**
- `/dsp-implementer`: carregada nesta sessão e aplicada ao PerfilMesa e ao moldeCaos (oráculo → C++, README com equação → linha, custo).
- `/rt-safety-reviewer`: não se aplica, porque o moldeCaos roda na FUNDIÇÃO. Mesmo assim o moldeCaos é `noexcept` e não aloca, e o caminho do Agendador com o molde Caos foi testado com a guarda de alocação.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Golden de x0, PerfilMesa e moldeCaos iguais à referência | DONE | AC-1 | PASS |
| 2 | Regressões de física, Agendador, custo e documentação | DONE | AC-2, AC-3 | PASS |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3

**Testes e golden**
- `ctest` 110/110.
- TSan local (clang 18): 110/110, 0 avisos.
- `nm` do núcleo: 0 símbolos `juce::`.
- `gen_golden.py --check`: 38 arquivos, 0 divergências.

**AC-1 (= AC-Q5)**
- PerfilMesa contra `piso_de_imagem` em 101 pontos: |Δh| e |Δp| ≤ 2,8e-17. h′ fica dentro de 1e-9 relativo.
- 9 golden (sementes 1–3 × e = 0,85/0,95/0,97, β = 0,5), com x0 de `queda_caos_x0.json`: a contagem é igual em todos.

  | Grandeza | Pior diferença |
  |---|---|
  | t_norm | 7,5e-13 |
  | v | 2,9e-8 (`Golpe::v` é float) |
  | x | 2,7e-8 (`Golpe::x` é float) |
  | zona | igual em todos |

**AC-2 (= AC-Q6)**
- v_saída·n ≥ 0 em todos os golpes:
  - nas sementes do golden;
  - em 200 sementes de `x0DeSemente` × 3 e_base × β ∈ {0,2; 0,5}.
- t_norm é estritamente crescente, com 0 no primeiro golpe e 1 no último; v ∈ (0, 1].
- Sementes 1–3: todas com ≥ 5 golpes, entre 7 e 28.
- Distribuição de golpes em 200 sementes:

  | β | e = 0,85 (mín/mediana/máx) | e = 0,95 | e = 0,97 |
  |---|---|---|---|
  | 0,2 (padrão de PARAMS) | 10/15/34 | 12/21/46 | 14/23/72 |
  | 0,5 | 5/9/22 | 5/9/31 | 4/10/79 |

- Exceções com β = 0,5 e e = 0,97:
  - semente 65: 4 golpes, parada por v_stop;
  - semente 35: 9 golpes, parada por "rolando" (contato persistente, regra da referência).

**AC-3**
- `agendarMolde` com o molde Caos (semente 2, e = 0,97, 28 golpes): ordenado e com piso de 3 ms para q ∈ {0; 0,7}, com e sem inversão.
- Agendador em tempo real (gatilho Nota, sem host): blocos {1, 7, 64, 512, variável} idênticos ao de 4096, com 0 alocações.
- Recusas: imagem nula, 0 linhas ou colunas, amp < 0, perfil vazio, e_base fora de 0,05–0,98, zonas > 8, deriva > 1.
- Pior caso (v_stop = 0, e = 0,98, deriva 1): 256 golpes e 290 eventos em ≤ 149 µs, com o limite de 4·K_MAX eventos respeitado.

**Pendência fechada.** A não monotonia em e_base vem do caos combinado com a MESA. A explicação ficou na SPEC §3.2 e no README-Queda.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | x0 injetado do golden nos testes; em produção, `comum::Prng` | plano (previsto) | O PCG64 do numpy não é replicado (mesmo critério das fases no 02-01) |
| D2 | `queda_caos_x0.json` também leva o perfil da MESA em 101 pontos | code | Permite o teste do PerfilMesa contra `piso_de_imagem` sem Python |
| D3 | `queda_caos_seed*` restaurados de HEAD; MANIFEST com `nota_04_04` | code | Mesmo caso dos planos anteriores |
| D4 | `PerfilMesa::construir` recebe a imagem R × C sem reamostrar | plano (previsto) | A reamostragem da imagem da UI é da FUNDIÇÃO (04-05) |
| D5 | Uma semente com β = 0,5 e e = 0,97 para por "rolando" (9 golpes) | — (registro) | Regra da referência; não é falha |

## Preocupações

- **Nenhuma em aberto.**
- Pergunta para o Carlos no UNIFY: exigir ≥ 5 golpes para qualquer semente (hoje 1 em 200 dá 4 com β = 0,5) pediria uma ADR que mude a parada. Por exemplo: não parar por v_stop antes do 5.º golpe.
