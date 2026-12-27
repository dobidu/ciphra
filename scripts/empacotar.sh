#!/usr/bin/env bash
# Kit do beta (plano 06-03, AC-3): build Release e pacote ZIP do CIPHRA para o SO atual.
#
#   bash scripts/empacotar.sh [--build-dir DIR] [--sem-build] [--sufixo -beta.N]
#
# Saída: out/beta/CIPHRA-<versão><sufixo>-<so>-<arch>/ e out/beta/CIPHRA-<versão>-<so>-<arch>.zip, com o SHA-256 impresso.
# Linux: verificado no 06-03. macOS (Terminal) e Windows (Git Bash, com o Visual Studio 2022): revistos no 06-05,
# [pendente] até o Carlos rodar (docs/beta/ROTEIRO-06-05.md). Desde o 06-06 o CI roda este script nos 3 SOs
# (.github/workflows/release.yml); o sufixo de pré-lançamento vem da tag (v0.9.0-beta.1 → --sufixo -beta.1).
# Sem notarização e sem identidade de assinatura (ADR-020): no macOS só assinatura ad hoc.
set -euo pipefail

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$RAIZ/build-beta"
COMPILAR=1
SUFIXO=""
while [ $# -gt 0 ]; do
    case "$1" in
        --build-dir) BUILD="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"; shift 2 ;;
        --sem-build) COMPILAR=0; shift ;;
        --sufixo) SUFIXO="$2"; shift 2 ;;
        -h|--help) sed -n '2,11p' "$0"; exit 0 ;;
        *) echo "opção desconhecida: $1" >&2; exit 2 ;;
    esac
done

VERSAO="$(sed -n 's/^project(CIPHRA VERSION \([0-9.]*\).*/\1/p' "$RAIZ/CMakeLists.txt")"
[ -n "$VERSAO" ] || { echo "versão não encontrada no CMakeLists.txt" >&2; exit 1; }

case "$(uname -s)" in
    Linux*) SO=linux ;;
    Darwin*) SO=macos ;;
    MINGW*|MSYS*|CYGWIN*) SO=windows ;;
    *) echo "SO não suportado: $(uname -s)" >&2; exit 1 ;;
esac
ARCH="$(uname -m)"
case "$ARCH" in x86_64|amd64|AMD64) ARCH=x86_64 ;; esac
[ "$SO" = windows ] && [ "$ARCH" = x86_64 ] && ARCH=x64  # nome usual no Windows (06-06)
[ "$SO" = macos ] && ARCH=universal  # CMAKE_OSX_ARCHITECTURES abaixo; conferir com lipo -archs (roteiro)

ALVOS=(CIPHRA_VST3 CIPHRA_Standalone CIPHRAQ_VST3 CIPHRA_CLAP CIPHRAQ_CLAP)  # CLAP: plano 06-04 (ADR-012, ADR-034)
[ "$SO" = macos ] && ALVOS+=(CIPHRA_AU CIPHRAQ_AU)

if [ "$COMPILAR" = 1 ]; then
    EXTRA=()
    [ "$SO" = macos ] && EXTRA+=(-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
    # macOS mínimo: sem isto o binário herda a versão do macOS que compila (macos-14 no CI). O JUCE 9.0.5 aceita
    # macOS 10.11 (README do JUCE, "Deployment Targets"); 11.0 = primeiro com Apple Silicon [recomendação] (06-06).
    [ "$SO" = macos ] && EXTRA+=(-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0)
    # Windows: runtime do MSVC estático, para o tester não precisar do Visual C++ Redistributable [recomendação].
    # O JUCE 9.0.5 segue a propriedade MSVC_RUNTIME_LIBRARY (JUCEModuleSupport.cmake); CMP0091 é NEW com
    # cmake_minimum_required 3.25. Gerador: o padrão do CMake no Windows (Visual Studio, multiconfiguração), por
    # isso --config Release no build e as pastas Release/ dos artefatos.
    [ "$SO" = windows ] && EXTRA+=('-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>')
    cmake -S "$RAIZ" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCIPHRA_BUILD_TESTS=OFF -DCIPHRA_BUILD_TOOLS=OFF \
        "${EXTRA[@]+"${EXTRA[@]}"}"
    cmake --build "$BUILD" --config Release --parallel --target "${ALVOS[@]}"
fi

ART="$BUILD/src/plugin"
NOME="CIPHRA-$VERSAO$SUFIXO-$SO-$ARCH"
DEST="$RAIZ/out/beta/$NOME"
rm -rf "$DEST" "$DEST.zip"
mkdir -p "$DEST/licencas"

copiar() { # origem destino; falha se a origem não existe
    [ -e "$1" ] || { echo "artefato ausente: $1" >&2; exit 1; }
    cp -R "$1" "$2"
}

case "$SO" in
    linux)
        copiar "$ART/CIPHRA_artefacts/Release/VST3/CIPHRA.vst3" "$DEST/"
        copiar "$ART/CIPHRAQ_artefacts/Release/VST3/CIPHRA-Q.vst3" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/Standalone/CIPHRA" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/CLAP/CIPHRA.clap" "$DEST/"
        copiar "$ART/CIPHRAQ_artefacts/Release/CLAP/CIPHRA-Q.clap" "$DEST/"
        ;;
    macos) # [pendente] até o roteiro do 06-05
        copiar "$ART/CIPHRA_artefacts/Release/VST3/CIPHRA.vst3" "$DEST/"
        copiar "$ART/CIPHRAQ_artefacts/Release/VST3/CIPHRA-Q.vst3" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/AU/CIPHRA.component" "$DEST/"
        copiar "$ART/CIPHRAQ_artefacts/Release/AU/CIPHRA-Q.component" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/Standalone/CIPHRA.app" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/CLAP/CIPHRA.clap" "$DEST/"      # bundle no macOS
        copiar "$ART/CIPHRAQ_artefacts/Release/CLAP/CIPHRA-Q.clap" "$DEST/"
        for b in "$DEST"/*.vst3 "$DEST"/*.component "$DEST"/*.app "$DEST"/*.clap; do
            codesign --force --deep -s - "$b"   # ad hoc (ADR-020: sem conta Apple Developer)
        done
        ;;
    windows) # [pendente] até o roteiro do 06-05 (no Windows o .vst3 também é uma pasta)
        copiar "$ART/CIPHRA_artefacts/Release/VST3/CIPHRA.vst3" "$DEST/"
        copiar "$ART/CIPHRAQ_artefacts/Release/VST3/CIPHRA-Q.vst3" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/Standalone/CIPHRA.exe" "$DEST/"
        copiar "$ART/CIPHRA_artefacts/Release/CLAP/CIPHRA.clap" "$DEST/"
        copiar "$ART/CIPHRAQ_artefacts/Release/CLAP/CIPHRA-Q.clap" "$DEST/"
        ;;
esac

# Documentos e licenças (GPLv3, ADR-001; textos de terceiros exigidos por BSD/MIT/zlib/IJG/OFL na distribuição binária).
copiar "$RAIZ/LICENSE" "$DEST/LICENSE.txt"
copiar "$RAIZ/THIRD-PARTY-LICENSES.md" "$DEST/"
copiar "$RAIZ/docs/INSTALAR.md" "$DEST/"
copiar "$RAIZ/docs/USAGE.md" "$DEST/"
# Plano 06-06: docs em inglês e guias do testador (pares PT/EN; ADR-035). Os links internos apontam para o repositório.
copiar "$RAIZ/docs/INSTALL.en.md" "$DEST/"
copiar "$RAIZ/docs/USAGE.en.md" "$DEST/"
copiar "$RAIZ/docs/beta/GUIA-DO-TESTADOR.md" "$DEST/"
copiar "$RAIZ/docs/beta/TESTER-GUIDE.en.md" "$DEST/"
copiar "$RAIZ/CHANGELOG.md" "$DEST/"
JUCE_SRC="$(sed -n 's/^JUCE_SOURCE_DIR:[A-Z]*=//p' "$BUILD/CMakeCache.txt" | head -1)"
[ -d "$JUCE_SRC" ] || JUCE_SRC="$BUILD/_deps/juce-src"
M="$JUCE_SRC/modules"
# nome-no-pacote:caminho (lista igual à de THIRD-PARTY-LICENSES.md)
LICENCAS=(
    "JUCE-LICENSE.md:$JUCE_SRC/LICENSE.md"
    "zlib.txt:$M/juce_core/zip/zlib/LICENSE"
    "HarfBuzz.txt:$M/juce_graphics/fonts/harfbuzz/COPYING"
    "SheenBidi.txt:$M/juce_graphics/unicode/sheenbidi/LICENSE"
    "LunaSVG.txt:$M/juce_graphics/drawables/lunasvg/LICENSE"
    "PlutoVG.txt:$M/juce_graphics/drawables/lunasvg/plutovg/LICENSE"
    "libpng.txt:$M/juce_graphics/image_formats/pnglib/LICENSE"
    "jpeglib-README.txt:$M/juce_graphics/image_formats/jpglib/README"
    "libwebp.txt:$M/juce_graphics/image_formats/libwebp/COPYING"
    "FLAC.txt:$M/juce_audio_formats/codecs/flac/Flac Licence.txt"
    "libogg.txt:$M/juce_audio_formats/codecs/ogg/COPYING"
    "libvorbis.txt:$M/juce_audio_formats/codecs/vorbis/COPYING"
    "Opus.txt:$M/juce_audio_formats/codecs/opus/opus/COPYING"
    "opusfile.txt:$M/juce_audio_formats/codecs/opus/opusfile/COPYING"
    "libopusenc.txt:$M/juce_audio_formats/codecs/opus/libopusenc/COPYING"
    "VST3_SDK.txt:$M/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt"
)
# CLAP (plano 06-04): clap-juce-extensions, clap e clap-helpers, todos MIT (FONTES "CLAP (plano 06-04)").
CJE_SRC="$(sed -n 's/^clap-juce-extensions_SOURCE_DIR:[A-Z]*=//p' "$BUILD/CMakeCache.txt" | head -1)"
[ -d "$CJE_SRC" ] || CJE_SRC="$BUILD/_deps/clap-juce-extensions-src"
LICENCAS+=(
    "clap-juce-extensions.txt:$CJE_SRC/LICENSE.md"
    "clap.txt:$CJE_SRC/clap-libs/clap/LICENSE"
    "clap-helpers.txt:$CJE_SRC/clap-libs/clap-helpers/LICENSE"
)
[ "$SO" = macos ] && LICENCAS+=("AudioUnitSDK.txt:$M/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt")
for par in "${LICENCAS[@]}"; do
    copiar "${par#*:}" "$DEST/licencas/${par%%:*}"
done
for f in "$RAIZ"/resources/fontes/*/; do
    copiar "$f/OFL.txt" "$DEST/licencas/fonte-$(basename "$f")-OFL.txt"
done

( cd "$RAIZ/out/beta" && cmake -E tar cf "$NOME.zip" --format=zip "$NOME" )
echo "pacote: $DEST.zip"
cmake -E sha256sum "$DEST.zip"
