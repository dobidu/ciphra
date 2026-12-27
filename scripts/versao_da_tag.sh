#!/usr/bin/env bash
# Plano 06-06 (AC-2): confere a tag contra project(CIPHRA VERSION ...) e imprime tag= e sufixo= (formato GITHUB_OUTPUT).
#   bash scripts/versao_da_tag.sh v0.9.0-beta.1   →  tag=v0.9.0-beta.1 / sufixo=-beta.1
# Sai com 1 se a tag não tem a forma vX.Y.Z[-sufixo] ou se X.Y.Z difere da versão do CMake.
set -euo pipefail
TAG="${1:?uso: versao_da_tag.sh <tag>}"
RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CMAKE_V="$(sed -n 's/^project(CIPHRA VERSION \([0-9.]*\).*/\1/p' "$RAIZ/CMakeLists.txt")"
if [[ ! "$TAG" =~ ^v([0-9]+\.[0-9]+\.[0-9]+)(-[0-9A-Za-z.]+)?$ ]]; then
    echo "tag fora do formato vX.Y.Z[-sufixo]: $TAG" >&2; exit 1
fi
V="${BASH_REMATCH[1]}"; SUF="${BASH_REMATCH[2]:-}"
if [ "$V" != "$CMAKE_V" ]; then
    echo "versão da tag ($V) diferente do CMakeLists.txt ($CMAKE_V)" >&2; exit 1
fi
echo "tag=$TAG"
echo "sufixo=$SUF"
