# APPLY-LOG — 05-03 (tempo da tinta)

Branch `paul/05-03`. Data: 2026-12-01. Skills required já carregadas na sessão (dsp-implementer, rt-safety-reviewer, plugin-test-harness; aliasing-auditor opcional).

## Task 1 — Relógio da imagem, envelope por posição, fora/loop, rampa de w: DONE · qualify PASS

**Núcleo:**
- `Colunas.h`: `envelopePosicao(t, p, loop)` (fora/loop) e `RelogioImagem` (p = p_A + (g − n_A)·c/fs; `mudarC` reancora; `ancorar`). `envelopeExato` virou invólucro **bit-exato**: com âncora (0, 0), `0.0 + double(g)·c/fs` é a conta anterior.
- `EnvelopeColunas::pontos(t, rel, loop, g)`: cache por (g, versão, c, loop); a sobrecarga antiga ficou para os modos isolados.
- `EscritaPositivo`: `ligarRelogio`, `usarLeitorExterno`, `tabelaNova`; o relógio próprio integra c.
- `Escrita`:
  - relógios interno e externo, mais o ativo, cuja versão usa paridade para distinguir os dois;
  - `atualizarTempo` (c efetivo, saltos > ½ coluna, troca interno ↔ externo, trocas adiadas);
  - `aplicarRampa` (y = x + w·(molhado − x), 50 ms fora e 25 ms para trocas; w = 1 não toca o molhado).

**Oráculo e golden:**
- `reference/relogio_ref.py`.
- `gen_golden.py` gera `tinta_relogio_fora_c4_0a7s.f32`, `tinta_relogio_loop_c4_0a10s.f32` e `tinta_relogio_interno_c2a4_0a6s.f32`, com 16 colunas do rosto64, c = 4, Substituição padrão, tolerância −90 dB.
- `queda_caos_seed*` restaurados de HEAD; MANIFEST juntado no formato canônico.
- **Correção no meio:** a primeira junção apagou as notas históricas do MANIFEST. Foram restauradas, com a `nota_05_03` acrescentada.

**AC-1:** os 50 testes antigos da TINTA (791 933 asserções), inclusive os golden, passam **sem regenerar**.

**Testes `test_tinta_relogio`:**

| Cenário | Resultado |
|---|---|
| Relógio externo fora/dentro contra golden | **−142,5 dB** |
| Loop contra golden | **−140,6 dB** |
| Relógio interno, c 2 → 4, contra golden | **−144,3 dB** |
| Fora da imagem | y = x bit a bit |
| Blocos 7/64/4096/variável | max \|Δ\| = 0 |
| Alocações | 0 |

**Correções no qualify (todas do teste, não do código):**
1. O evento de troca não caía em limite de bloco (93952 não é múltiplo de 512).
2. O `wMin` do relógio interno incluía a saída da imagem.
3. O critério de degrau no arquivo inteiro ficava mascarado pelo portador: passou a usar uma janela em torno do evento.

## Task 2 — Saltos e troca de CHAVE/B pela rampa (RT-08, RT-15): DONE · qualify PASS

Implementado junto da Task 1 (mesmo `atualizarTempo`).
- A Escrita é a **única leitora** do triplo buffer.
- CHAVE nova só é adotada com w = 0, depois do aviso `avisarChaveNova()` de quem pede a tabela. O triplo buffer não permite espiar a tabela pendente sem tomar o slot, por isso o aviso.
- B novo com o banco rodando também só com w = 0.

**Testes** (janela em torno do evento, max |Δ(y − x)|):

| Caso | Resultado |
|---|---|
| Salto externo (−5 colunas) | 0,158 (sem salto 0,158); w chega a 0 |
| CHAVE R 64 → 48 | 0,086 (sem troca 0,154) |
| B 4 → 3 | 0,092 |
| Mesma CHAVE, outra imagem | sem rampa (wMin = 1) |
| Positivo | CHAVE com rampa; B sem rampa (não usa o banco) |
| NaN | nenhum |
| Alocações | 0 |

**Documentos:** SPEC §4.3 (tempo da tinta), README-Tinta (eqs. 25–28, leitor único), `reference/README.md`.

**TSan do núcleo:** 122/122, **0 avisos**. A 1.ª tentativa pareceu falhar, mas era o `grep -c` saindo com código 1 ao contar zero; rodada de novo com o resumo completo.

Commit `9fd1207`.

## Task 3 — Plugin segue o compasso do host; RT: DONE · qualify PASS

**Ponte:**
- `setLoop(tinta.loop)`;
- relógio externo quando o transporte toca com PPQ e BPM; posição = (PPQ − (inicio − 1)·4·num/den)·60/BPM·c;
- `avisarChaveNova()` quando o pedido de imagem muda N1, m, f_lo, R ou a semente de fase.

**Processor:** passa o `Transporte` à ponte.

**Teste `test_plugin_tempo`** (playhead que avança o PPQ por bloco, 120 BPM em 4/4, `tinta.inicio` = 3, c = 5):
- **Antes do compasso 3:** saída idêntica ao modo Desligada (mesma voz), bit a bit.
- **Início da tinta:** primeira amostra com tinta ∈ [4 s, 4 s + 1 bloco].
- **Render repetido:** idêntico.
- **Loop do host para trás** (−1 compasso aos 6 s): max |Δ tinta| na janela = 0,032 (sem salto 0,049).
- **Transporte parado aos 6 s:** o relógio interno assume e a tinta segue, finita.
- **Alocações:** 0.

**Revisão RT** (`05-03-RT-REPORT.md`): aprovado com S3.
- Fechados: RT-08, RT-15, RT-23, RT-24.
- Aberto: RT-25 (CHAVE nova sem aviso cai no caminho antigo; sem produtor assim hoje).

## Verificação do plano

| Verificação | Resultado |
|---|---|
| `ctest --test-dir build` | **140/140** |
| `gen_golden.py --check` | 41 arquivos (38 + 3 novos), 0 divergências |
| TSan do núcleo | 122/122, 0 avisos |
| TSan do plugin | 18 casos: 16 ✓, 2 pulados (alocação), 0 avisos |
| Relatório RT | aprovado com S3 |
| SPEC §4.3 | ADR-026 refletida |

## Resumo

| Task | Status | Qualify |
|---|---|---|
| 1 Relógio + fora/loop + w | DONE | PASS (3 correções de teste; MANIFEST corrigido) |
| 2 Saltos + troca de CHAVE/B | DONE | PASS |
| 3 Plugin + RT | DONE | PASS |

**Desvios:**
- Task 2 feita junto da Task 1 (mesmo código).
- O aviso de CHAVE nova (`avisarChaveNova`) não estava no PLAN; a necessidade veio da restrição do triplo buffer.
- Golden com 16 colunas (mais curtos) em vez da imagem inteira.

**Pendente:** BPM variável dentro do trecho usa o BPM do bloco.

> **Errata (2026-12-01, plano 05-04):** a afirmação "sem avisos nos arquivos do plugin" estava errada. O filtro usado (`grep 'warning: .*src/plugin'`) nunca casava, porque o GCC imprime o caminho antes de "warning:". Havia 58 avisos (`-Wfloat-equal`, `-Wsign-conversion`) sob as flags do JUCE, corrigidos no 05-04 (ver `05-04-APPLY-LOG.md`).
