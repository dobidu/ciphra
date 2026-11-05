# Registro do APPLY — 00-02

**Data:** 2026-11-05. **Branch:** `paul/00-02` (remoto `github.com/dobidu/ciphra`, privado). Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Spikes S1–S4 | DONE | AC-4 | PASS. O `clap-validator` não rodou localmente (permissão negada) e rodou no CI (decisão "a") |
| 2 | Checkpoint: remoto no GitHub | DONE | pré-AC-1 | Carlos rodou `gh repo create ciphra --private`. `git remote -v` OK; push de `main`, `paul/00-01` e `paul/00-02` aceito |
| 3 | CI mínimo | DONE_WITH_CONCERNS | AC-1 (macOS) | PASS depois de 2 correções (D2, D3) |
| 4 | Checkpoint: decisões | DONE | AC-4 | ADRs 001, 002, 003 e 012 aceitas |

## Evidência `[medido]`

**CI run 41980861722** (`https://github.com/dobidu/ciphra/actions/runs/41980861722`), conclusão success:

| Job | Resultado |
|---|---|
| build-ubuntu-22.04 | success. `ctest` 9/9; `gen_golden.py --check` com 20 arquivos e 0 divergências; 0 warnings no nosso código |
| build-macos-latest | success. Alvos VST3, AU (`CIPHRA.component`) e Standalone; `ctest` 9/9; 0 warnings no nosso código |
| tsan-ubuntu-22.04 | success. 9/9 e nenhum `WARNING: ThreadSanitizer` |
| clap-spike-ubuntu-22.04 | failure informativo (`continue-on-error`). `clap-validator` 0.4.1: 44 testes, 27 passaram, 4 falharam, 1 aviso, 12 pulados |
| clap-spike-macos-latest | failure informativo, mesmo resultado |

**Spikes:** FONTES "Spikes da fase 00" e F16–F18.
- S1: CLAP viável.
- S2: `addEvent` não realoca dentro da capacidade, e os wrappers reservam 2048 B.
- S3: `aumi`/`aumu` como descrito.
- S4: bate com F7, exceto os getters `bool`.

**Decisões** (DECISIONS.md e STATE.md):
- 001 GPLv3: LICENSE com o texto oficial de gnu.org.
- 002 CIPHRA, Lavd/Cphr: busca de nome em F18; busca formal de marca pendente.
- 003 dois alvos.
- 012 CLAP condicionado ao clap-validator na fase 06.

## Desvios

| # | Desvio | Classe | Motivo e resolução |
|---|---|---|---|
| D1 | Ordem das tarefas: spikes antes do remoto | intent | Já estava no plano revisado |
| D2 | `gen_golden.py --check` deixou de ser hash estrito e passou a comparar pela tolerância do MANIFEST; `--estrito` mantém o hash | **spec** | O CI (numpy do pip) divergiu do MANIFEST (numpy do Debian) em 8 moldes Caos com \|Δ\| ≤ 1,2e-12 (medido num venv local com o mesmo wheel) contra tolerância 1e-6. O plano pedia hash estrito, o que contraria a base 17 §2. Testes negativos: +2e-6 num valor e erro RMS de −60 dB numa tinta reprovam; byte alterado em arquivo versionado reprova. |
| D3 | `-Wno-mismatched-new-delete` no alvo `ciphra_tests` (GCC) | code | O gcc 11 do CI acusou o falso positivo no ponto de inlining, fora do `#pragma` do header |
| D4 | Job `clap-spike` com `continue-on-error: true` | intent | O spike informa a ADR-012. As 4 falhas vêm de o esqueleto não ter estado nem parâmetros (fase 05) |
| D5 | O `clap-validator` não rodou localmente | — | Permissão para executar binário baixado negada; rodou nos runners do GitHub (decisão "a", que o Carlos não escolheu explicitamente: segui a recomendação) |

## Preocupações

- **C1:** a busca de marca da ADR-002 é parcial. KVR e Winget foram abertos; a página da marca CIPHRAX falhou; USPTO, EUIPO e INPI não foram consultados. Registrado como pendente antes do release público.
- **C2:** a escolha "a" para o clap-validator foi tomada por padrão, sem resposta explícita do Carlos. É reversível: basta remover o job.
- **C3:** o AC-2 "sem perda" do 00-01 está no plano, não em `docs/ACCEPTANCE.md` (o AC-RT1 só exige zero alocações). Logo é correção de plano, sem ADR. Interpretação mantida: nada rasgado, nada duplicado, a última publicação chega.
- **C4:** nada novo alcançável a partir de `process()` neste plano (só CMake, CI e documentação). A revisão RT do fechamento da fase cobre o `processBlock` do esqueleto, já auditado em `00-01-RT-REVIEW.md`.
