# APPLY-LOG — 06-04 (CLAP + clap-validator)

Data: 2026-12-26.
- **Branch:** `paul/06-04`.
- **Skills:** plugin-test-harness (Tasks 2 e 3) e rt-safety-reviewer (Task 1).

## Task 1: CLAP nos dois alvos + ADR-034 + revisão RT — DONE
- **Pesquisa:** o `main` do clap-juce-extensions avançou do commit do spike (`7adee3a`) para `b37119e` (2026-12-24). Entraram:
  - CLAP 1.2.10;
  - rescan de parâmetros depois de carregar estado;
  - CI com JUCE 9;
  - bypass com `CLAP_PARAM_IS_BYPASS`;
  - texto em UTF-8.
  - A licença MIT foi conferida no `LICENSE.md` do commit, e os submódulos estão fixados (FONTES "CLAP (plano 06-04)").
- **CMake:**
  - opção `CIPHRA_CLAP` (ON);
  - `CPMAddPackage` com `DOWNLOAD_ONLY` e os submódulos;
  - `clap_juce_extensions_plugin` com `cc.npiq.ciphra` (instrument, drum-machine, stereo) e `cc.npiq.ciphra-q` (note-effect);
  - palavras-chave conferidas em `cmake/ClapTargetHelpers.cmake:3-4`;
  - padrões: resolução de eventos 0 (bloco inteiro) e faixas do JUCE OFF.
- **ADR-034 aceita** (decisão do Carlos no PLAN).
- **Revisão RT:** `06-04-RT-REPORT.md`.
  - Aprovado com S3 no que é nosso.
  - RT-33 (S2, do wrapper): sysex de entrada e entrada acima de 2048 B alocam.
  - RT-34 (S3, do JUCE): `listenerLock` no evento de parâmetro, igual ao VST3.
  - O MIDI out do CLAP usa o `MidiBuffer` com 2048 B reservados no `activate` (l. 945), coerente com o R3a.
  - O `wrapperType` fica Undefined, então o MIDI out continua ligado (ADR-032 só no Standalone).
- **Verificação:**
  - `.clap` dos dois alvos gerados;
  - build sem avisos no nosso código;
  - ctest 212/212;
  - `gen_golden --check` com 45 arquivos e 0 divergência.

## Task 2: clap-validator como alvo CTest — DONE (1 falha achada e corrigida)
- **`Validators.cmake`:**
  - clap-validator 0.4.1, o release mais novo; zip Linux com SHA-256 fixado (F17, conferido de novo);
  - extração dupla, zip e depois `.tar.gz`;
  - alvos `ciphra.clapvalidator.{CIPHRA,CIPHRA-Q}` com o rótulo `validadores`;
  - macOS/Windows avisam e pulam ([pendente] 06-05).
- **Primeiro passe** (direto): CIPHRA 33/44 e CIPHRA-Q 32/44, com 1 falha em cada, `param-conversions`.
  - O validador mostrou "Corte base" `'306.9037476' → 0.2210526466 → '306.9037781'`.
  - **Classificação: code (nosso).** O `AudioParameterFloat` sem `interval` mostra 7 casas (`juce_AudioParameterFloat.cpp:54`), mais do que um float guarda a 20 kHz.
  - O teste novo achou um segundo caso que o validador não chegou a mostrar, porque para no primeiro parâmetro. A `queda.duracao` tinha texto próprio ("c compasso / m ms") sem inversa, e o `getFloatValue` lia os compassos como u.
- **Teste antes da correção:**
  - `tests/test_plugin_clap.cpp` (`[clap]`) entra nos dois executáveis do adaptador, com `CIPHRA_CONTRATOS_Q` escolhendo o processor.
  - Faz valor → texto → valor → texto em todo parâmetro, com 201 pontos de grade e 200 valores "feios".
  - **Reprovou nos dois** (`Duração L | v = 0`).
- **Correção** (`src/plugin/Parametros.cpp`, message thread):
  - `flutuante()` mostra 1/2/3 casas conforme a faixa, com máximo ≥ 1000 / ≥ 10 / menor [recomendação].
  - `duracaoDeTexto()` é a inversa da Duração L. Lê o ms, que é inversível. Se o ms arredondado cair do outro lado de uma borda de passo, salta para a borda e ajusta por ULP até o passo mostrado. A grade passa por u = 0,25 (borda), então o salto foi exercitado.
  - Aceita também só "ms" ou só "compasso", digitado no host.
- **Depois:**
  - `[clap]` verde (16843 + 8422 asserções);
  - clap-validator: CIPHRA 34 passaram / 0 falharam / 1 aviso / 9 pulados; CIPHRA-Q 33 / 0 / 1 / 10;
  - `ctest -L validadores` em `build-validacao`: **6/6** (pluginval ×2, vst3validator ×2, clapvalidator ×2), com 44 testes conferidos na saída `-V`.
- **TESTING v1.3:** T5 com o clap-validator e uma tabela com o motivo de cada pulado e do aviso.

## Task 3: CLAP no kit do beta — DONE
- **`empacotar.sh`:**
  - alvos `CIPHRA_CLAP` e `CIPHRAQ_CLAP`;
  - cópia por SO (bundle no macOS, com assinatura ad hoc junto);
  - licenças de clap-juce-extensions, clap e clap-helpers a partir do source dir do CPM.
- **THIRD-PARTY:** 3 linhas MIT e o clap-validator na lista das ferramentas não distribuídas.
- **INSTALAR:**
  - formatos com CLAP;
  - tabela de caminhos CLAP pelo `include/clap/entry.h` (FONTES), mais `CLAP_PATH`;
  - `xattr` dos `.clap` (macOS, [pendente] 06-05);
  - aviso do Windows sem CLAP.
- **USAGE:** formatos no cabeçalho, MIDI out com CLAP, CIPHRA-Q no CLAP (note-effect).
- **ZIP** `out/beta/CIPHRA-0.9.0-linux-x86_64.zip`, SHA-256 `ad87bdf05d348029860ee59836d39f3fceeac4e9c2c3f15234d954da0e49a4c8`:
  - traz `CIPHRA.clap` e `CIPHRA-Q.clap` e 24 arquivos em `licencas/` (21 + 3);
  - descompactado num diretório novo, o clap-validator dá 0 falhas nos dois `.clap` (34/33 passaram);
  - o pluginval nível 10 dá SUCCESS com 25 grupos nos dois `.vst3`;
  - `nm -DC` mostra 0 símbolos `clap_` no `.so` do VST3, e `clap_entry` no `.clap`.

## Desvios
- **D1. Commit do clap-juce-extensions diferente do spike** (`b37119e` no lugar de `7adee3a`). O plano previa a pesquisa; justificado em FONTES.
- **D2. Segundo defeito achado pelo teste, não pelo validador** (Duração L sem inversa). Corrigido no mesmo passe.
- **D3. Efeito visível:** o texto dos parâmetros float ficou mais curto no host e no editor. Exemplo: a ajuda "faixa 200.0000000 Hz a 20000.0000000 Hz" virou "200.0 Hz a 20000.0 Hz", e os sliders cujo attachment instala o texto do parâmetro mudaram igual (Componentes.cpp:81, :239). Os testes de UI seguem verdes. As capturas do README não foram regeneradas.
- **D4. Alocação do wrapper não medida com o wrapper instanciado,** porque não há host CLAP no harness. A evidência é a leitura com as linhas citadas, que o AC-3 permite. A medição real fica para o host no 06-05.
- **D5. RT-33 (S2) de terceiro aberto:** sem patch local (limite do plano, exigiria ADR).

## Status
3/3 tarefas DONE. Nenhuma DONE_WITH_CONCERNS: as ressalvas são D4/D5, registradas. Checkpoint pendente.
