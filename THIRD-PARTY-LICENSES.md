# CIPHRA — Licenças de terceiros (beta 0.9.0)

O CIPHRA é distribuído sob a **GPLv3** (`LICENSE`, ADR-001). Este arquivo lista o código e as fontes de terceiros que
**entram no binário** do plugin (VST3, AU, Standalone). Os textos completos das licenças vão no pacote, na pasta
`licencas/` (gerada por `scripts/empacotar.sh`).

**Como a lista foi feita** (plano 06-03, 2026-12-26):
- Ponto de partida: o inventário SPDX do JUCE 9.0.5 (`JUCE.spdx.json` na árvore do JUCE).
- Inclusão no binário conferida pelos símbolos do `CIPHRA.so` (VST3, Linux, `nm -C`), por exemplo `FLAC__`, `hb_buffer` e
  `png_create`.
- As fontes vêm de `resources/fontes/` (ADR-029).
- [pendente] 06-05: conferir no macOS (AU, AudioUnitSDK) e no Windows.

## Código

| Componente | Versão | Licença (SPDX) | Origem | Texto no pacote |
|---|---|---|---|---|
| JUCE | 9.0.5 | AGPL-3.0-only (opção escolhida; ADR-001) | github.com/juce-framework/JUCE | `licencas/JUCE-LICENSE.md` |
| zlib | 1.3.2 | Zlib | zlib.net | `licencas/zlib.txt` |
| HarfBuzz | 15.0.0 | MIT-Modern-Variant | harfbuzz.github.io | `licencas/HarfBuzz.txt` |
| SheenBidi | 2.9.0 | Apache-2.0 | github.com/Tehreer/SheenBidi | `licencas/SheenBidi.txt` |
| LunaSVG | 3.5.0 | MIT | github.com/sammycage/lunasvg | `licencas/LunaSVG.txt` |
| PlutoVG | 1.3.2 | MIT | github.com/sammycage/plutovg | `licencas/PlutoVG.txt` |
| libpng | 1.6.58 | libpng-2.0 | libpng.org | `licencas/libpng.txt` |
| jpeglib (IJG) | 10.0 | IJG | ijg.org | `licencas/jpeglib-README.txt` (seção LEGAL ISSUES) |
| libwebp | 1.6.0 | BSD-3-Clause | developers.google.com/speed/webp | `licencas/libwebp.txt` |
| FLAC | 1.5.0 | BSD-3-Clause | xiph.org/flac | `licencas/FLAC.txt` |
| libogg | 1.3.6 | BSD-3-Clause | xiph.org/ogg | `licencas/libogg.txt` |
| libvorbis | 1.3.7 | BSD-3-Clause | xiph.org/vorbis | `licencas/libvorbis.txt` |
| Opus | 1.6.1 | BSD-3-Clause | opus-codec.org | `licencas/Opus.txt` |
| opusfile | 0.12-59-g6dfd29e | BSD-3-Clause | opus-codec.org | `licencas/opusfile.txt` |
| libopusenc | 0.3 | BSD-3-Clause | opus-codec.org | `licencas/libopusenc.txt` |
| VST3 SDK (wrapper VST3) | 3.8.0 | MIT | github.com/steinbergmedia/vst3sdk | `licencas/VST3_SDK.txt` |
| AudioUnitSDK (só macOS, AU) | 1.1.0 | Apache-2.0 | github.com/apple/AudioUnitSDK | `licencas/AudioUnitSDK.txt` (pacote macOS) |
| clap-juce-extensions (só nos `.clap`) | commit `b37119e` (2026-12-24) | MIT | github.com/free-audio/clap-juce-extensions | `licencas/clap-juce-extensions.txt` |
| CLAP (só nos `.clap`) | 1.2.10 | MIT | github.com/free-audio/clap | `licencas/clap.txt` |
| clap-helpers (só nos `.clap`) | commit `a380c97` | MIT | github.com/free-audio/clap-helpers | `licencas/clap-helpers.txt` |

## Fontes da interface (ADR-029)

| Família | Licença | Texto no pacote |
|---|---|---|
| Archivo Narrow | SIL OFL 1.1 | `licencas/fonte-archivo-narrow-OFL.txt` |
| Caveat | SIL OFL 1.1 | `licencas/fonte-caveat-OFL.txt` |
| IBM Plex Mono | SIL OFL 1.1 | `licencas/fonte-ibm-plex-mono-OFL.txt` |
| IBM Plex Sans Condensed | SIL OFL 1.1 | `licencas/fonte-ibm-plex-sans-condensed-OFL.txt` |
| JetBrains Mono | SIL OFL 1.1 | `licencas/fonte-jetbrains-mono-OFL.txt` |

## O que não entra no binário

- **Do inventário do JUCE, ausentes no `CIPHRA.so` pelos símbolos:**
  - LV2/lilv/serd/sord/sratom (o CIPHRA não gera LV2);
  - Box2D, QuickJS, CHOC, Oboe (Android) e o cubic_bezier do Chromium;
  - ASIO SDK, porque `JUCE_ASIO` fica desligado;
  - AAX SDK (AAX fora da v1).
- **Ferramentas de teste e validação**, que não são distribuídas:
  - Catch2 (BSL-1.0);
  - pluginval 1.0.4 (GPLv3);
  - clap-validator 0.4.1;
  - o VST3 SDK v3.8.1 do validator;
  - ffmpeg.
- **Bibliotecas do sistema** (ALSA, X11, freetype etc. no Linux; frameworks da Apple; Windows SDK). O Standalone liga a
  elas dinamicamente, e elas não vão no pacote.

## Compatibilidade com a GPLv3

Lista de licenças da FSF (gnu.org/licenses/license-list.html), lida em 2026-12-26 (docs/FONTES.md):
- [fato] **Compatíveis com a GPL, pela FSF:**
  - Apache-2.0: "compatible with version 3 of the GNU GPL", mas não com a GPLv2;
  - zlib, Modified BSD (BSD-3-Clause), Expat (MIT, que cobre clap, clap-helpers e clap-juce-extensions) e ISC;
  - IJG, com a condição de documentar as mudanças.
- [fato] **AGPLv3 (JUCE):** pela FSF, não é estritamente compatível com a GPLv3. A seção 13 das duas licenças permite
  combinar módulos sob cada uma num mesmo programa, e é essa a base da ADR-001.
- [pendente] **Não encontradas no trecho lido da lista** (a página veio truncada):
  - libpng-2.0;
  - MIT-Modern-Variant (HarfBuzz);
  - SIL OFL 1.1 (licença de fontes; as fontes vão como dados embutidos com o texto da licença, condição 2 da OFL,
    ADR-029).
  São licenças permissivas `[recomendação]`; conferir numa leitura completa antes do release público (M5).

Nenhuma licença incompatível foi encontrada.
