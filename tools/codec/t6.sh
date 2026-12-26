#!/bin/sh
# AC-T6 (plano 06-03): render do plugin (caso oculto [.codec]) e depois o teste de codec.
# Uso: t6.sh <ciphra_tests_plugin> <python3> <t6_codec.py>
set -e
"$1" "[.codec]"
exec "$2" "$3"
