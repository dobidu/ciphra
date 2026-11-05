# Registro do APPLY — 00-01

**Data:** 2026-11-05. **Branch:** `paul/00-01`. **Commits:** `05e31ca`, `b8b643e`, `95b50db`, `2dc512e`. Este registro alimenta o UNIFY.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Esqueleto CMake, CPM e alvos | DONE | AC-1 | PASS |
| 2 | Primitivas de comunicação, PRNG, infraestrutura de teste | DONE_WITH_CONCERNS | AC-2 | PASS (preocupações C1 e C2 abaixo) |
| 3 | Gerador de golden files | DONE_WITH_CONCERNS | AC-3 | PASS (preocupações C3 e C4 abaixo) |

## Evidência `[medido]`, 2026-11-05, Linux x86_64 (WSL2), gcc 13.3 e clang 18.1

**AC-1, build reprodutível**
- Build limpo, `rm -rf build`, sem cache do CPM.
- Comandos: `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build -j 20`.
- Resultado: exit 0 em 7 min 42 s.
- Artefatos: `CIPHRA_artefacts/RelWithDebInfo/{VST3,Standalone}` e `libciphra_core.a`.
- Warnings no nosso código: **0**.
- Warnings em dependência: 1, em `juce_LookAndFeel_V2.cpp:413` (`-Wdangling-reference`, código do JUCE).
- `nm -C build/src/core/libciphra_core.a | grep -c "juce::"` → **0**. Único símbolo T: `ciphra::versaoCore()`.

**AC-2, primitivas RT-safe**
- `ctest --test-dir build` → `100% tests passed, 0 tests failed out of 9`.
- Os estresses (TriploBuffer, FifoSpsc DescartarMaisNovo, FifoSpsc Coalescer) rodam 10⁶ operações com o guarda ativo no lado RT e exigem `alocRt == 0`.
- Build TSan (`CIPHRA_TSAN=ON`, clang 18, `-DCIPHRA_BUILD_PLUGIN=OFF`):
  - 9/9: 8 passaram e 1 foi pulado (autoteste do guarda; ver C1).
  - `grep -c "WARNING: ThreadSanitizer"` → **0**.
  - O binário tem 172 símbolos `__tsan_`, confirmando a instrumentação.

**AC-3, golden files**
- 20 arquivos (852 KB).
- Duas execuções seguidas de `gen_golden.py` → `sha256sum` idêntico nos 20.
- `python3 -m json.tool` passa em todos os JSON.
- `gen_golden.py --check` → exit 0 (`20 arquivos, 0 divergência(s)`).
- Com 1 byte de `rosto64.f32` alterado → exit 1 (`ALTERADO rosto64.f32`).

**Fechamento:** relatório do `rt-safety-reviewer` em `00-01-RT-REVIEW.md`. Veredito: aprovado com S3. RT-01 foi corrigido. RT-02 e RT-03 são contrato, para a fase 01.

## Desvios do plano

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | AU fora do alvo (só VST3 + Standalone) | intent | O plano já previa: AU entra no 00-02 com o macOS. |
| D2 | `rt_alloc_guard.h` fica desligado nos builds com sanitizer (`CIPHRA_SANITIZER_SUBSTITUI_NEW`) | code | O runtime do TSan já define `operator new/delete`, e o link falhou com símbolos duplicados. A contagem de alocações vale no build normal; o TSan cobre data races. |
| D3 | Autoteste do guarda usa `::operator new` direto | code | O gcc elidiu a alocação de `make_unique` (permitido para new-expression), e o teste falhou com `0 == 1`. |
| D4 | `#pragma` suprime `-Wmismatched-new-delete` só dentro da implementação do guarda | code | Falso positivo do GCC 13 ao inlinar new/delete substituídos sobre malloc/free. |
| D5 | `.gitignore`: `out/` virou `/out/` | code | O padrão sem âncora ignorava `reference/out/`, que é protegido e versionado. |
| D6 | Commit extra `00-01: importa planejamento, base e referências` | intent | O repositório nasceu neste plano; os documentos existentes precisavam de um commit base. |
| D7 | RT-01 corrigido durante o APPLY (ordem de leitura em `FifoSpsc::tamanhoAproximado`) | code | Achado da revisão RT. Testes e TSan rodados de novo depois da correção: verdes. |

## Preocupações (DONE_WITH_CONCERNS)

- **C1:** no build TSan o autoteste do guarda é pulado, então a contagem de alocações só é verificada no build normal (gcc). Para cobrir os dois, um build ASan/RADSan na fase 06 precisaria de outro mecanismo (`__sanitizer_install_malloc_and_free_hooks`). [recomendação]
- **C2, interpretação de "sem perda" no AC-2 para o TriploBuffer:**
  - Por projeto (SPEC §5), o triplo buffer é "o mais novo vence": publicações intermediárias não vistas são substituídas.
  - O teste exige leitura sem rasgo, nenhuma entrega duplicada e que a **última** publicação chegue.
  - A FIFO `DescartarMaisNovo` exige recebidos + descartes = enviados.
  - Se "sem perda" significava toda publicação entregue, o AC está mal formulado para triplo buffer → classe **spec**.
- **C3, hash entre plataformas:**
  - O `--check` compara SHA-256 de forma estrita.
  - No CI macOS (00-02), `sin`/`exp` do numpy podem divergir no último bit, e o check falharia mesmo dentro da tolerância (base 17 §2).
  - O MANIFEST registra a plataforma: x86_64, numpy 1.26.4, Python 3.12.3.
  - Decisão no 00-02: rodar `--check` só no Linux, ou adicionar um modo `--tolerante` que compare numericamente.
- **C4, moldes Caos do oráculo:**
  - O número de golpes não cresce de forma monotônica com `e_base`. Exemplo: seed 3 dá 27 golpes com e = 0,85 e 11 com e = 0,97.
  - Com β = 0,5 e a imagem-degrau, os quiques alternam entre o patamar e o chão.
  - O golden só registra o comportamento de `queda_ref.molde_caos` (que não foi alterado: boundary).
  - Vale revisar se é o comportamento físico desejado antes de AC-Q5/Q6 (fase 01/04).
- **C5, tolerância da TINTA:** −80 dB RMS relativo continua `[pendente]` (plano), a confirmar na fase 02.
- **C6:** `PLUGIN_MANUFACTURER_CODE Lavd` / `PLUGIN_CODE Cphr` são `[pendente]` até o ADR-002.
