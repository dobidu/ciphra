# Registro do APPLY — 01-02

**Data:** 2026-11-05. **Branch:** `paul/01-02`. **Skills:** `/dsp-implementer` (início do APPLY) e `/rt-safety-reviewer` (tarefa 3), ambas invocadas. Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Transporte e host simulado | DONE | infra de AC-1, AC-3 | PASS: 4 seções de teste do host (PPQ contínuo, loop, degrau, ausências determinísticas) |
| 2 | Agendador | DONE | AC-1 a AC-4 | PASS (1 ajuste de limiar de teste, ver D4) |
| 3 | Guarda RT, README e revisão da fase | DONE | AC-5 | PASS. A revisão achou o RT-04 (S2) e ele foi corrigido na hora |

## Evidência `[medido]`, 2026-11-05, Linux x86_64 (WSL2), gcc 13.3, RelWithDebInfo

- `ctest --test-dir build`: **31/31** passaram (9 de comum, 22 de queda; 16 são novos do 01-02).
- **AC-1 (= AC-Q2):** 5 configurações × blocos {1, 7, 64, 512, 4096}, lista (amostra, nota, velocity) idêntica. 5964 asserções.
  - Configurações: nota sync; nota sync inv q 0,7; nota livre q 1; transporte; transporte inv q 0,3.
  - `descartados() == 0` em todas.
- **AC-2 (= AC-Q3, Q4):**
  - **Inversão:** último golpe em T + L ± 1, intervalos espelhados ± 1, com e sem sync.
  - **Quantização:** q ∈ {0; 0,3; 0,7; 1} × inv. Estritamente crescente, piso Δt_min − 1 amostra, e com q = 1 todos na grade (± 1).
  - **Contra `queda_ref.agendar`:** 16 casos (Δt_min ∈ {3, 10} ms × inv × q), contagem exata, t ± 1e-9, v ± 1e-6. Os valores estão embutidos no teste com a origem citada; o oráculo rodou só para leitura.
  - **Contra o oráculo em tempo real** (sem sync): mesmas 16 listas ± 1 amostra; velocity igual a `velocidadeMidi`.
- **AC-3 (= AC-Q7):**
  - **Campos ausentes** (10 % sem `timeInSamples`, 1 % sem `PositionInfo`): saída **idêntica** à do transporte limpo, nos gatilhos Transporte e Nota.
  - **Loop de 1 compasso**, com o rolo direto de 1,5 compasso atravessando o ponto de loop, e invertido: voltas 2–4 iguais à volta 1 (± 1), sem duplicata, ≤ 2 golpes em 3 ms.
  - **Salto para trás:** sem duplicata nem rajada; o rolo seguinte começa no PPQ 4,0 esperado (± 1 amostra).
  - **Degrau 90 → 150 BPM:** todos os golpes do rolo seguinte no PPQ esperado ao novo BPM (± 1).
  - **Combinado** (loop + degrau + ausências + parada), blocos 64/512/4096: sem duplicata nem rajada, 0 rolos ativos depois da parada.
- **AC-4 (R3a):** pior caso de 4 rolos com Δt_min = 1 ms e e = 0,98 num bloco de 4096.
  - O cenário passa de 113 golpes por bloco sem limite.
  - Com B ∈ {113, 16}: cada bloco emite min(B, livre); `descartados()` = soma exata do excedente; os emitidos são os primeiros de cada bloco.
- **AC-5 (= AC-RT1, RT2):**
  - **Alocação:** 0 alocações em 10 080 blocos (24 combinações × 420), com loop, ausências e orçamento estourado (`descartados() > 0`).
  - **Contrato:** `static_assert(noexcept(process))`; `n = 0`, saída nula, `dados` nulo e Molde ausente sem falha.
  - **Triplo buffer:** `atualizar()` no início do bloco; `prepare()` só fora do laço RT.
- **Robustez (RT-04):** PPQ NaN, |PPQ| 1e12/1e308 e BPM 0/1e-300/1e300 tratados como campo ausente; todo offset fica em [0, n).
- **Custo:** ~0,56 µs/bloco médio e ~44 ns/golpe no pior caso denso; pior bloco isolado 30–125 µs (ruído do WSL; o benchmark formal é da fase 06).
- **Sem JUCE:** `nm -C libciphra_core.a | grep -c juce::` = 0.
- **CI:** run 42085495549 (`62440a4`), success.
  - ubuntu: 31/31, `--check` com 0 divergências, 0 warnings;
  - macOS: 31/31, 1 warning, da JUCE (`JUCE_DISPLAY_SPLASH_SCREEN` ignorado), não nosso;
  - TSan: 31/31;
  - clap-spike: falha informativa, como esperado.
  - O run 42084694314 (`3256616`) foi cancelado pelo push seguinte (TSan já tinha passado nele).

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | `setParametros(const Parametros&)` no lugar de `setParam(id, v)` | code | Ainda não há enum de IDs no núcleo; o adaptador da fase 05 lê o APVTS e preenche a struct (cópia trivial no início do bloco) |
| D2 | `process(Transporte, notas*, nNotas, n, SaidaEventos*)` | code | O plano dava a forma geral; a assinatura concreta aceita ponteiros nulos (AC-RT2) |
| D3 | Gatilho Transporte e BPM sem host: `NOTA_TRANSPORTE = 36` e 120 BPM como `[pendente]` | spec (lacuna) | A SPEC não fixa nenhum dos dois; registrados no STATE para a fase 05 |
| D4 | Limiar `> 40` golpes do AC-Q2 relaxado para `> 20` quando q = 1 | code (teste) | Com q = 1 numa grade de 62,5 ms, um rolo de 700 ms funde em ~11 golpes; o limiar era do teste, não da implementação |
| D5 | Fórmula de compasso ausente → 4/4; grade de quantização relativa ao início do rolo | spec (lacuna) | Segue o oráculo (`agendar` quantiza t relativo ao rolo); documentado no README-Queda |
| D6 | RT-04 corrigido dentro do APPLY (validação de PPQ/BPM do host) | code | Achado da revisão RT da tarefa 3; correção pequena, com teste |
| D7 | Teste de custo informativo em `test_queda_rt.cpp` | code | O README pede custo medido; segue o padrão do 01-01 |

## Preocupações

- **DONE_WITH_CONCERNS: nenhuma em aberto.**
- **Notas para o UNIFY:**
  - O AC-Q2 vale sem descarte e com BPM constante; isso foi decidido na revisão do plano.
  - A ordenação do Molde Caos (fase 04) precisa vir pronta da FUNDIÇÃO; senão a inserção vira O(K²) (registrado no RT-REPORT).
