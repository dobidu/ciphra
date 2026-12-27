#!/bin/sh
# AC-Q7 em host simulado + autoteste do analisador (plano 06-05, AC-1).
# Uso: acq7.sh <ciphra_tests_plugin> <python3> <testar_analisador.py> <pasta>
# Deixa em <pasta> as referências referencia_loop_48000.wav e referencia_loop_44100.wav.
set -e
mkdir -p "$4"
CIPHRA_WAV_AC_Q7="$4" "$1" "[hosts]"
exec "$2" "$3" "$4" "$4/sabotagens"
