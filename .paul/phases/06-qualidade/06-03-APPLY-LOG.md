# APPLY-LOG — 06-03 (AC-T6 no plugin, presets C1/C2/C4, kit do beta 0.9.0)

Data: 2026-12-26. Branch `paul/06-03`. Skill aplicada: plugin-test-harness (passos 1, 6 e 7). Nenhuma mudança alcançável
de `process()`: presets e UI rodam na message thread, e a revisão RT não se aplica.

## Task 1 — AC-T6 normativo no plugin (AC-1)

**Status: DONE.** Commit `3f4e6f9`.

**Entregas:**
- `tests/test_plugin_codec.cpp` (caso oculto `[.codec]`): render de 33 s do preset Padrão, gravado em
  `out/t6/render.wav` e `render.json`.
- `tools/codec/t6_codec.py`: codificação com ffmpeg, alinhamento e ρ₁ pelo oráculo `analise_ref`.
- `tools/codec/t6.sh` e o CTest `ciphra.t6.codec` (rótulo `codec`, SKIP 77).

**[medido]** ρ₁ do render 0,860 (64 colunas):

| Codec | ρ₁ | Queda | Veredito |
|---|---|---|---|
| MP3 128k (libmp3lame) | 0,853 | 0,007 | aprovado |
| AAC 128k (aac do ffmpeg 6.1.1) | 0,848 | 0,012 | aprovado |

A meta é queda ≤ 0,05.

**Qualify:**
- **Relógio sem host:** p(n) = n·c/fs confirmado. Deslocar ±0,25 e ±0,5 coluna baixa ρ₁ (0,843/0,848 e 0,795/0,822),
  então o máximo fica em 0.
- **ρ₁ do render:** 0,860, perto do 0,84 do Medidor na janela de 8 s (presets).
- **SKIP:** com o PATH sem ffmpeg, o ctest marca "Skipped".
- **Atraso do codec:** 0 nos dois. O ffmpeg 6.1.1 já desconta o priming (FONTES).
- **Docs:** FONTES, TESTING (T2b) e SPEC §4.5 (4).

## Task 2 — presets C1/C2/C4 (AC-2)

**Status: DONE_WITH_CONCERNS.** Commit `101cdd8`.

- **C1:** o Véu baixo deu ρ₁ 0,12 a −18 dB, 0,22 a −15 dB (medida extra, informativa) e 0,37 a −12 dB. Pela regra do
  plano, fica **−12 dB**.
  - **Preocupação:** −12 dB é o **padrão** do `tinta.veu` (PARAMS). O "Véu baixo" virou Positivo com o VÉU padrão a
    2 col/s: o nome não é mais verdadeiro e o preset não tem mais "véu baixo".
  - A regra do plano não considerou o padrão: é falha de spec. Decisão no checkpoint.
- **C2:** "Positivo legível" virou "Positivo lento" no índice 1. O teste dos nomes foi atualizado; o estado guarda o
  índice.
- **C4:** na `ZonaSoltar`, um nome que não cabe em 12 px agora quebra em 2 ou 3 linhas a 11 px, e o detalhe desce.
  - Captura conferida nos estados arraste e erro, nos dois temas: "Solte para escrever" e "⚠ arquivo ilegível
    (PNG/JPG)" aparecem inteiros.
  - O ramo compacto (GOLPE) não muda.
- **Tabela de presets remedida** (`out/docs/presets.md`) e levada ao USAGE. AC-F3 verde: picos de −6,2 a −3,6 dBFS,
  CHAVE válida, AC-F2 bit a bit.
- ctest 210/210.

## Task 3 — kit do beta 0.9.0 (AC-3, AC-4)

**Status: DONE.** Commit `1204175`.

- **Versão:** `project(CIPHRA VERSION 0.9.0)`. `juce_add_plugin` herda a `PROJECT_VERSION` (JUCEUtils.cmake:1800).
- **`scripts/empacotar.sh`:**
  - build Release em `build-beta/`, sem testes nem tools;
  - cópia dos artefatos, dos documentos e de `licencas/` (16 textos de terceiros mais as 5 OFL = 21 arquivos);
  - ZIP por `cmake -E tar --format=zip` e SHA-256 por `cmake -E sha256sum`, que funcionam nos 3 sistemas;
  - ramos de macOS (AU, assinatura ad hoc) e Windows `[pendente]` até o 06-05.
- **[medido] ZIP Linux:** `out/beta/CIPHRA-0.9.0-linux-x86_64.zip`, SHA-256 `5831d5ab…c83c`. Descompactado num
  diretório novo:
  - pluginval 1.0.4 nível 10 com editor (25 grupos): **SUCCESS** no CIPHRA.vst3 e no CIPHRA-Q.vst3, com logs "0.9.0";
  - o Standalone ficou 8 s aberto sob xvfb e saiu pelo timeout, sem crash;
  - `ldd` sem bibliotecas faltando.
- **`THIRD-PARTY-LICENSES.md`:**
  - inventário do `JUCE.spdx.json`, conferido pelos símbolos do `CIPHRA.so`: 16 componentes entram, e
    LV2/Box2D/QuickJS/CHOC/Oboe/ASIO não;
  - compatibilidade pela lista da FSF lida: libpng, MIT-Modern-Variant e OFL ficaram `[pendente]` porque a página veio
    truncada.
- **`docs/INSTALAR.md`:** caminhos VST3 da Steinberg ("Plug-in Locations"); AU `[recomendação]`; quarentena do macOS e
  Windows `[pendente]` até o 06-05; limites do beta; como relatar problemas.
- **USAGE v1.0 (beta):** cabeçalho novo, MIDI out do Standalone corrigido (ADR-032), AC-T6 do plugin, tabela de
  presets nova.
- **TESTING v1.2:** seção "Kit do beta".
- **Verificação:**
  - ctest 210/210;
  - `gen_golden --check`: 45 arquivos, 0 divergência;
  - build do projeto sem avisos. A mudança de versão recompilou os módulos do JUCE, que emitem
    `-Wdangling-reference` no `juce_LookAndFeel_V2.cpp:413` (código de terceiros, já existia).

## Desvios

- **D1:** o `ciphra.t6.codec` roda no ctest padrão (~5 s; SKIP sem ffmpeg). Só o caso Catch `[.codec]` é oculto. O
  plano dizia "fora da execução padrão", mas o teste é barato e o AC é normativo.
- **D2:** medida extra do VÉU a −15 dB, fora da regra do plano, só como informação para o checkpoint.
- **D3:** `src/plugin/ui/Editores.cpp` (fora dos arquivos da Task 3): o "Sobre" passa a mostrar a versão e aponta
  `licencas/`, para o INSTALAR poder pedir a versão. O texto antigo apontava `resources/fontes`, que não existe no
  pacote.
- **D4:** o `versaoCore()` de `src/core/ciphra_core.cpp` continua "0.0.1". Não é usado e está em `src/core`, fora do
  limite do plano.
- **D5:** os arquivos saem do ZIP com permissão 777, herdada do NTFS (/mnt/e). O executável funciona; normalizar no
  06-05, se incomodar.

## Para o checkpoint

1. **C1, Véu baixo** (−12 dB = padrão do VÉU). Opções:
   - (a) manter −12 dB e renomear para "Positivo", o Positivo padrão, que hoje não tem preset próprio;
   - (b) voltar a −18 dB (ρ₁ 0,12) e chamar de "Véu no limiar", documentando que é quase ilegível de propósito;
   - (c) −15 dB (ρ₁ 0,22) com o nome "Véu baixo".
2. Tabela de presets nova, capturas da zona da TINTA, INSTALAR e USAGE.
