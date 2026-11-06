# Registro do APPLY — 03-03

**Data:** 2026-11-06. **Branch:** `paul/03-03`. **Skills:** `/dsp-implementer` (pool e variação) e `/rt-safety-reviewer` (fechamento da fase), já carregadas nesta sessão e aplicadas. Este registro alimenta o UNIFY.

## Checkpoint (antes das tarefas)

Respostas do Carlos, 2026-11-06 (ADR-016 em `docs/DECISIONS.md`; SPEC §3.6 atualizada). Todas foram a opção recomendada:

| Item | Escolha |
|---|---|
| Corte | Oitavas pela curva da velocity |
| Ganho | Linear em v·Peso |
| Início ± | Atraso causal 0..var |
| Troca de Amostra | Fade de 1 ms e troca com o pool vazio |

Tabela mostrada na pergunta (lp_base 12 kHz, lp_vel 0,5):

| v·Peso | Corte, potência linear | Corte, curva da velocity | u | Ganho em v·Peso |
|---|---|---|---|---|
| 2 | 16 971 Hz | 15 131 Hz | 1,17 | +6,0 dB |
| 1 | 12 000 Hz | 12 000 Hz | 1,00 | 0 dB |
| 0,3 | 6 573 Hz | 8 022 Hz | 0,71 | −10,5 dB |
| 0,1 | 3 795 Hz | 5 555 Hz | 0,44 | −20 dB |
| 0,0115 | 1 287 Hz | 3 000 Hz | 0 | −38,8 dB |

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 0 | `TriploBuffer::temNovo()` | DONE | AC-4 (pré-requisito) | PASS |
| 1 | PoolVozes e Variacao com testes | DONE | AC-1 a AC-4 | PASS depois de 1 ajuste de teste (bloco do AC-1 longo demais para ver o fade) |
| 2 | Revisão RT da fase 03 | DONE | AC-4 | Aprovado com S3; RT-12 achado e fechado (emenda da ADR-016, Carlos: descartar) |

## Evidência `[medido]`, 2026-11-06

- **Linux** (WSL2, gcc 13.3, RelWithDebInfo): `ctest` **80/80** (com o teste de RT-12); `nm | grep -c juce::` = 0.
- **TSan local** (clang 18, `build-tsan`, `CIPHRA_TSAN=ON`): **80/80**, 0 avisos do ThreadSanitizer.
- **RT-12 (emenda):** golpe a cada 10 amostras com troca pendente, blocos de 64: troca em 2 blocos; golpes durante a troca descartados e contados.
- **AC-1:**
  - 33 golpes em 128 amostras: roubos = 1, descartados = 0, 33 vozes ativas (32 audíveis + 1 em fade); 32 depois do fade.
  - 20 golpes em 20 amostras com o pool cheio: roubos = 10, descartados = 12 (contados).
- **AC-2:**
  - Agendador real (Transporte, sync, molde Plano e = 0,8) + pool, 2 s, blocos {1, 7, 64, 512, 4096, variável}: max |Δ| = 0.
  - `reset()` e repetição: saída idêntica.
  - Variação igual para o mesmo (semente, índice) e diferente para outro índice ou semente.
- **AC-3:**
  - Corte em [200, min(20 kHz, 0,45·fs)] e monotônico em v·Peso de 1e-4 a 4, com 3 fs × 3 lp_base × 3 lp_vel.
  - Valores da tabela conferidos (12 000 / 5 555 / 3 000 Hz).
  - Cents em −2400 ± 100; atraso em [0, 10) ms; ganho linear (v·Peso = 1 com −6 dB → 0,501).
- **AC-4:**
  - Troca de Amostra:
    - a publicação nova deixa a troca pendente;
    - a leitura continua na antiga durante o fade;
    - o golpe novo dispara e solta;
    - `atualizar()` só no primeiro bloco com o pool vazio.
  - 0 alocações em 10 000 blocos (457 130 golpes, 450 642 roubos, 10 trocas).
  - TSan com escritor concorrente: limpo.
- **CI:** GitHub Actions continua em `startup_failure`, igual ao bloqueio do 03-02.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | 8 slots extras só para fade de roubo (40 no total) | code | SPEC §3.6 pede roubo com fade de 1 ms; a voz roubada precisa de um lugar para terminar o fade enquanto o golpe novo toca |
| D2 | Corte limitado a 0,45·fs (não só 20 kHz) | spec (lacuna) | O TPT desliga em fc ≥ fs/2; 0,45 é margem [recomendação] registrada na ADR-016 |
| D3 | Revisão RT e TSan sem CI (só local) | ambiente | GitHub Actions parado |
| D4 | `README-Golpe`: equações 14–19 | code | Documentação |

## Preocupações

- RT-12 resolvido (Carlos, 2026-11-06: descartar os golpes durante a troca; ADR-016 emendada; SPEC §3.6 e README atualizados).
- **macOS e TSan no CI:** sem evidência desde o 03-02.
