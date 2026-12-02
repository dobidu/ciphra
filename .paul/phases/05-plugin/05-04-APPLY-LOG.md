# APPLY-LOG — 05-04 (CIPHRA-Q e MIDI)

Branch `paul/05-04`. Data: 2026-12-01. Skills required já carregadas na sessão.

## Task 1 — SaidaMidi, RT-20, ponte por subconjunto, ADR-024: DONE · qualify PASS

**Implementação:**
- `plugin::SaidaMidi` extraída do processor: orçamento de 2048 B menos o MIDI in, note-off em off + 1, pendente com prioridade, contador de descartes. O CIPHRA usa a `SaidaMidi`, e `processBlockBypassed` chama `liberarPendentes` (RT-20).
- `Parametros`: `criarParametros()` como fonte única; `criarLayout()` (42) e `criarLayoutQ()` (21, `pertenceAoQ`).
- `Ponte::ligar`: o padrão de PARAMS sai da mesma lista; parâmetro ausente usa o padrão.
- ADR-024 aplicada: `Agendador.h` (NOTA_TRANSPORTE), `README-Queda` (nota 36 e BPM 120), `Ponte.h` (BPM_SEM_HOST), sem `[pendente]`.

**Teste:** RT-20 com blocos de 1 amostra (todo note-off fica pendente). Com o bypass por parâmetro e por `processBlockBypassed`: o note-off sai na amostra 0 e os pendentes zeram, com 0 alocações.

`ciphra_tests_plugin`: 19 casos, 672 753 asserções; os testes do 05-01 ao 05-03 seguem verdes. Commit `79a…` (ver `git log`).

## Task 2 — CIPHRA-Q: DONE · qualify PASS

**Target e processor:**
- `juce_add_plugin(CIPHRAQ)`: "CIPHRA-Q", Lavd/CphQ, `IS_MIDI_EFFECT`, VST3 (+ AU no macOS). Gera `CIPHRA-Q.vst3`.
- `CIPHRAQProcessor`:
  - sem barramentos;
  - Agendador + FUNDIÇÃO (molde e MESA com o rosto64);
  - ponte com subconjunto;
  - `SaidaMidi`;
  - estado pelo mesmo formato "CPHS" (só imagem).

**Ajuste de build:** os `get/setStateInformation` do CIPHRA saíram do `Estado.cpp` para o `CIPHRAProcessor.cpp`, senão o target Q puxaria símbolos do CIPHRA. O `Estado.cpp` ficou só com o formato, comum aos dois.

**Testes:**
- `params_md.h` (parser comum) e helpers de `plugin_teste.h` em template;
- `ciphra_tests_q`, executável próprio:
  - AC-2: 21 IDs = PARAMS filtrado; nome, faixa, padrão e passos iguais aos da lista validada; MIDI FX, 0 canais, bypass;
  - AC-3: MIDI out **idêntico** a `queda::Agendador` + `SaidaMidi` de referência em blocos de 1, 64, 512 e variáveis, com 0 alocações;
  - gatilho Transporte → nota 36;
  - estado volta igual (mesmo MIDI);
  - RT-20 no Q.

  Resultado: 4 casos, 590 asserções, todos passando de primeira.

**Documentos:** SPEC §7 (CIPHRA-Q implementado), USAGE (seção CIPHRA-Q), README-Plugin. Suíte 145/145. Commit `a7761a4`.

## Task 3 — Avisos de compilação; RT: DONE · qualify PASS

**Errata dos planos 05-01 a 05-03.** Os APPLY-LOGs e SUMMARYs afirmavam "sem avisos nos arquivos do plugin". **Estava errado.**
- O filtro usado, `grep 'warning: .*src/plugin'`, procura o caminho depois de "warning:". O GCC imprime o caminho antes, então o filtro nunca casava.
- A contagem real, com o filtro certo (`grep warning: | grep '/ciphra/(src|tests|tools)/'`) e todos os fontes recompilados, deu **58 avisos**:
  - 14 em `src/plugin/Ponte.cpp`;
  - 28 em headers do núcleo;
  - 16 em testes.
- Tipos: 31 `-Wfloat-equal` e 27 `-Wsign-conversion`, todos das flags recomendadas do JUCE.

**Correções:**
- **`src/core/comum/Exato.h`:** `comum::igualExato`, igualdade exata **intencional**, com o `-Wfloat-equal` desligado só dentro da função, não no projeto (ADR-027). Usado em:
  - caches de c, versão e loop (`EnvelopeColunas`, `RelogioImagem::mudarC`);
  - detecção de mudança de parâmetro (`Ponte`: pedidos, c, B, VÉU, PINCEL, CHAVE);
  - asserções bit a bit nos testes.
- **Laços com `std::size_t`:** `BancoBP` (dois laços quentes), `DetectorBanda`, `EnvelopeColunas`; índice explícito em `ImageTable::amp`; índice com sinal em `test_plugin_tempo`.

**Resultado:** com todos os fontes nossos recompilados, **0 avisos** em `src/`, `tests/` e `tools/` (o mesmo filtro achava os 58 antes).

**Revisão RT** (`05-04-RT-REPORT.md`): aprovado com S3; RT-20 fechado; RT-26 aberto (o Q aloca um buffer de amostra que nunca usa; é só memória).

## Verificação do plano

| Verificação | Resultado |
|---|---|
| `ctest --test-dir build` | **145/145** |
| `gen_golden.py --check` | 41 arquivos, 0 divergências (comportamento intacto) |
| TSan do núcleo | 122/122, 0 avisos |
| TSan do plugin | 19 casos (17 ✓, 2 pulados por sanitizer), 0 avisos |
| TSan do CIPHRA-Q | 4 casos, 0 avisos |
| Avisos de compilação nossos | 0 |
| `CIPHRA-Q.vst3` | gerado |

## Resumo

| Task | Status | Qualify |
|---|---|---|
| 1 SaidaMidi + RT-20 + ADR-024 | DONE | PASS |
| 2 CIPHRA-Q | DONE | PASS (estado movido para o processor) |
| 3 Avisos + RT | DONE | PASS (errata dos planos anteriores) |

**Desvios:**
- Estado do CIPHRA movido para o `CIPHRAProcessor.cpp`.
- `params_md.h` e helpers em template (reuso entre os dois executáveis de teste).
- `comum/Exato.h` novo.

**Fora do escopo** (como previsto): UI do Q, auval/hosts reais, RT-21.
