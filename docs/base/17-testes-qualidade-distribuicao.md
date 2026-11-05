# 17 — Testes, qualidade e distribuição (área H)

**Escopo.** Testes de DSP (golden files, null tests, testes de propriedade, testes de real-time safety); validadores (pluginval, auval, VST3 validator, clap-validator); profiling; CI multiplataforma; assinatura e notarização (macOS), assinatura Windows; instaladores; implicações de licença. Base da skill `plugin-test-harness`.

**Data de verificação.** 2026-11-04.

**Convenções.** `[fato]` com fonte; `[recomendação]` opinião minha com justificativa; `[pendente]` não verificado.

**Lista de fontes.**
- H1. Tracktion, repositório `pluginval` (README, seção "Third-party Installation" sobre strictness levels; seção sobre inclusão como target CMake em projetos JUCE 8): https://github.com/Tracktion/pluginval (lido em 2026-11-04). Acesso: aberta. Licença: **[pendente]** ler LICENSE (GPLv3 segundo memória).
- H2. Tracktion, `pluginval` release v2.0.0-beta3 (2026-10-14) e change list (1.0.0 → 2.0.0): https://github.com/Tracktion/pluginval/releases/tag/v2.0.0-beta3 (lido em 2026-11-04). Último release estável: 1.0.3.
- H3. Apple, "Customizing the notarization workflow" (documentação do `notarytool`): https://developer.apple.com/documentation/security/customizing-the-notarization-workflow; e TN3147 "Migrating to the latest notarization tool": https://developer.apple.com/documentation/technotes/tn3147-migrating-to-the-latest-notarization-tool (TN3147 lida em 2026-11-04; a página principal apenas referenciada). Acesso: aberta.
- H4. Sudara, template `pamplejuce` (JUCE + CMake + Catch2 + GitHub Actions com pluginval, codesign e notarização): https://github.com/sudara/pamplejuce (workflow lido em 2026-11-04 via forks derivados). Acesso: aberta (MIT, **[pendente]** confirmar).
- H5. Steinberg, VST3 SDK 3.8.1 release notes — VST3PluginTestHost v3.11.0 e validator (ver `21`, S5).
- H6. CLAP, README oficial — `clap-validator` e `clap-wrapper` (ver `21`, S7).
- H7. R1 (Bencina), R6 (Doumler), R8 (denormais) como em `20`.
- H8. Licenças e compatibilidade GPLv3: ver `21` (S1–S21).

---

## 1. Pirâmide de testes para um plugin

| Nível | O que testa | Ferramenta | Quando roda |
|---|---|---|---|
| T1 Unitário de DSP | Um módulo (filtro, oscilador) contra referência numérica | Catch2/GoogleTest + golden files | cada commit |
| T2 Propriedade | Invariantes (estabilidade, ausência de NaN, linearidade de ganho, null test) sob entradas aleatórias | Catch2 generators / RapidCheck | cada commit |
| T3 Real-time safety | Ausência de alocação/lock no `process` | hook de `operator new`; RADSan (ver §4) | cada commit |
| T4 Conformidade de formato | Contratos VST3/AU/CLAP (flush, in-place, estado, threads) | pluginval (nível 10), auval, VST3 validator, clap-validator | cada PR e release |
| T5 Desempenho | Pior caso por bloco (p99,9), com e sem FTZ | benchmark próprio (ver `15` §5) | nightly / release |
| T6 Escuta | ABX / MUSHRA para mudanças de DSP | ferramentas externas | por milestone |

## 2. Golden files e null tests

`[recomendação]` **Golden file** = par (entrada, saída esperada) gravado em WAV float32 ou .npy, com tolerância absoluta (ex.: 1e-6 para filtros lineares; 1e-4 para não lineares com transcendentais, porque `tanh`/`exp` variam entre libm/plataforma) e **sem** comparação bit-exata entre arquiteturas (x86 vs ARM, FMA ligado/desligado). Justificativa: diferenças de arredondamento SIMD/FMA são esperadas; bit-exatidão só vale dentro da mesma plataforma e flags.

`[recomendação]` **Null test**: processar com parâmetros "neutros" (bypass, ganho 0 dB) e exigir saída − entrada < −120 dBFS; para plugins com latência, alinhar pelo `getLatencySamples()` antes de subtrair — isto também testa se a latência reportada está certa.

`[recomendação]` Para a **clonagem** (`14`): golden = gravação do dispositivo real; métrica = ESR e erro espectral multi-resolução, não tolerância amostra a amostra.

Referências de dados: código MATLAB/VST do compressor de Giannoulis (`11` B1), TSM Toolbox (`11` B10), Dattorro com coeficientes publicados (`11` B2) — todos servem como oráculos.

## 3. Testes de propriedade (invariantes de DSP)
`[recomendação]` Propriedades que vale codificar:
1. Nunca NaN/Inf na saída para qualquer entrada finita (inclui entrada com denormais e com ±1e30).
2. Silêncio → silêncio (ou cauda que decai abaixo de −120 dBFS em N segundos; testa denormais e feedback).
3. Para módulos lineares: homogeneidade (2x → 2y) e superposição dentro da tolerância.
4. Determinismo: mesma entrada, mesmo estado → mesma saída, com `reset()` entre execuções (testa estado residual).
5. Independência do tamanho de bloco: processar em blocos de 1, 7, 64, 512 e 4096 amostras produz a mesma saída (`20` B6) — este é o teste que mais encontra bugs de smoothing por sub-bloco.
6. Independência de in-place vs out-of-place (`20` B4).
7. `process` com 0 amostras e buffers nulos não quebra (`20` B3).

## 4. Testes de real-time safety
- `[recomendação]` Substituir `operator new/delete` em build de teste por versão que incrementa contador atômico; `REQUIRE(allocations == 0)` ao redor de `process`. Cobre A1 de `20`.
- `[fato]` RTNeural anuncia no README integração com **RADSan** (sanitizer de tempo real para clang que detecta chamadas bloqueantes/alocações em funções marcadas `[[clang::nonblocking]]`) (F6/README em `15`). **[pendente]** fonte primária do RADSan (repositório realtime-sanitizer) e estado no LLVM upstream (`-fsanitize=realtime`).
- `[recomendação]` Teste de FTZ: rodar T5 com `ScopedNoDenormals` desativado e comparar tempo (`13` §5).

## 5. Validadores

`[fato]` pluginval valida VST3, AU, LV2 e CLAP (binários pré-compilados incluem VST2 se SDK disponível); `strictness-level` vai de 1 a 10, sendo 5 o mínimo "geralmente reconhecido" para compatibilidade com hosts; níveis altos incluem fuzz de parâmetros e múltiplas restaurações de estado; retorna código de saída 0/1 para CI (H1, README). `[fato]` A partir da 1.0.0, pluginval roda `auval` (AU) e o validator do VST3 como sub-testes nos níveis ≥ 5 (H2, change list 1.0.0). `[fato]` A 2.0.0 (beta3, 2026-10-14; JUCE 9.0.3) acrescenta `--junit-xml` e `--json-results`, duas GitHub Actions (`Tracktion/pluginval/validate` e `.../acceptance`), subcomandos `validate`/`run-tests`/`strictness-help`, módulo CMake para registrar testes no CTest, e mínimo Ubuntu 22.04 (H2). `[fato]` pluginval pode ser adicionado como target CMake ao projeto JUCE (`add_subdirectory` após `juce_add_plugin`), o que dá stack traces melhores em falhas — só JUCE 8 testado (H1).

`[recomendação]` Pipeline mínimo: nível 10 em headless no Linux/macOS (precisa de `Xvfb`/`DISPLAY` no Linux, H4) e nível 10 com GUI no Windows; publicar o relatório JUnit como artefato. Adotar 2.0.0 assim que sair do beta pelas Actions oficiais e pelo CTest.

Outros validadores: `auval -v <type> <subtype> <manufacturer>` (macOS, embutido); VST3 `validator` e `VST3PluginTestHost` (acompanham o SDK, H5); `clap-validator` (H6). `[recomendação]` rodar os quatro mesmo com pluginval, pois o clap-validator cobre o contrato de threads do CLAP que pluginval não exercita.

## 6. CI multiplataforma
`[fato]` O template pamplejuce usa matriz Linux/macOS/Windows no GitHub Actions, CMake + CTest, ccache/sccache, importação de certificados Apple (`apple-actions/import-codesign-certs`), download do pluginval por release e validação em nível 10, codesign e notarização por `xcrun notarytool submit --wait` + `stapler staple` (H4, workflow). `[recomendação]` Usar pamplejuce como ponto de partida para BAQUE/Grano/AutoRemix, trocando o JUCE para 9.0.5 (`21`) e adicionando os testes T1–T3 como targets CTest.

## 7. Assinatura e notarização

**macOS.** `[fato]` A ferramenta corrente é `notarytool` (Xcode 13+); `altool` está descontinuado e a TN3147 descreve a migração; credenciais guardadas com `xcrun notarytool store-credentials <perfil> --apple-id … --team-id … --password <app-specific>`; quem não vem do altool deve começar por "Notarizing macOS software before distribution" e "Customizing the notarization workflow" (H3). `[fato]` Há uma Notary REST API para notarizar de plataformas não-Apple (H3, TN3147). `[recomendação]` Sequência: `codesign --timestamp --options runtime` em cada binário (VST3, AU, standalone), empacotar (.pkg ou .dmg), `notarytool submit --wait`, `stapler staple`; ler o log mesmo em sucesso (H3). **[pendente]** verificar a lista de entitlements necessários para AU/AUv3 e a exigência de hardened runtime em cada formato.

**Windows.** **[pendente]** verificar requisitos atuais de Authenticode/EV e certificação em hardware (mudanças de 2023–2024 na política de certificados).

**AAX.** Assinatura PACE obrigatória para Pro Tools de varejo (ver `21` §3.3).

## 8. Instaladores
`[recomendação]` macOS: `pkgbuild` + `productbuild` com componentes por formato (VST3 em `/Library/Audio/Plug-Ins/VST3`, AU em `/Library/Audio/Plug-Ins/Components`, CLAP em `/Library/Audio/Plug-Ins/CLAP`); Windows: Inno Setup ou WiX, instalando em `%COMMONPROGRAMFILES%\VST3` e `…\CLAP`; Linux: tarball ou pacote da distro com `~/.vst3`, `~/.clap`, `~/.lv2` e, para o sistema, `/usr/lib64/vst3` (caminho adicionado no SDK 3.8.1, `21`). Caminhos padrão confirmados pelo README do PeakEater (GPLv3) usado como exemplo de projeto aberto que valida com pluginval nível 10 em três plataformas (visto em 2026-11-04).

## 9. Implicações de licença na distribuição
Resumo (detalhe e fontes em `21`):
- GPLv3 (BAQUE) + JUCE AGPLv3: permitido por GPLv3 §13; publicar fonte completo, inclusive scripts de build.
- VST3 e CLAP MIT: sem obrigação além do aviso.
- AAX: lado GPLv3 disponível; assinatura PACE é o gargalo.
- Distribuição **fechada** de qualquer plugin: exige licença comercial JUCE 9 (`21`, S2/S3).
- `[recomendação]` Gerar um `THIRD-PARTY-LICENSES.md` automaticamente a partir do `JUCE.spdx.json` (`21`, S2) e das dependências CPM; incluir no instalador.

## 10. Lacunas (vão para `99`)
- Licença do pluginval e do pamplejuce; fonte primária do RADSan e seu estado no LLVM.
- Entitlements macOS por formato; política atual de certificados Windows.
- Lista oficial de caminhos de instalação (VST3: documentação Steinberg "Plug-in Locations"; CLAP: `clap/entry.h`).
