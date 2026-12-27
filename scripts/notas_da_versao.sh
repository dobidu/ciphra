#!/usr/bin/env bash
# Plano 06-06 (AC-2): imprime a seção "## [X.Y.Z-sufixo]" do CHANGELOG.md (até a próxima "## [").
#   bash scripts/notas_da_versao.sh v0.9.0-beta.1 CHANGELOG.md
# Sai com 1 se a seção não existe (a Release não sai sem notas).
set -euo pipefail
V="${1#v}"; ARQ="${2:-CHANGELOG.md}"
saida="$(awk -v v="$V" '
    index($0, "## [" v "]") == 1 { dentro = 1; next }
    dentro && /^## \[/ { exit }
    dentro { print }' "$ARQ")"
[ -n "$(echo "$saida" | tr -d '[:space:]')" ] || { echo "seção [$V] ausente em $ARQ" >&2; exit 1; }
printf '%s\n' "$saida"
