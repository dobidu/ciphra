# tools/hosts — AC-Q7 em host real (plano 06-05)

| Arquivo | Papel |
|---|---|
| `analisar_loop.py` | Julga uma gravação do projeto de teste do AC-Q7. Compara cada volta do loop com a referência do host simulado: posição exata, resíduo ≤ −60 dB depois de ajustar o ganho, ≥ 8 voltas julgadas, ganho constante. Saída 0 aprova, 1 reprova, 2 entrada inválida. |
| `testar_analisador.py` | Autoteste: monta gravações a partir da referência (limpa em 24 bits, 44,1 kHz, golpe duplicado, volta 1 ms fora, rajada no ponto de loop, volta muda, taxa errada) e confere o veredito de cada uma. |
| `acq7.sh` | CTest `ciphra.hosts.analisador`: roda `ciphra_tests_plugin "[hosts]"` com `CIPHRA_WAV_AC_Q7` para gravar `referencia_loop_48000.wav` e `referencia_loop_44100.wav` em `build/tests/hosts/`, e depois o autoteste. |

## Projeto de teste e referência

- **Patch:** `docs/beta/ROTEIRO-06-05.md` §4.2. 120 BPM, loop de 1 compasso, gatilho Transporte, L = 2 compassos,
  e = 0,95, sem variação por golpe, tinta desligada.
- **Referência:** `tests/test_plugin_hosts.cpp` roda esse patch no plugin inteiro, com um host simulado que parte o
  bloco no ponto de loop. Confere o MIDI de cada volta contra o modelo a ±1 amostra:
  - golpes da forma fechada (SPEC §3.1);
  - no salto, reconstrução dos rolos a partir do PPQ atual (SPEC §3.5 item 3). Com L = 2 compassos e loop de 1, a
    volta é a união do rolo do compasso (14 golpes) com a cauda do rolo do compasso anterior (69 golpes).

## Limiar e tolerância

- **Resíduo de −60 dB** `[recomendação]`: limpa em 24 bits −120,6 dB; golpe mais fraco (v = 0,015) duplicado −20,9 dB
  `[medido]`, no autoteste.
- **Posição:** 0 amostras. As duas gravações vêm do mesmo plugin, então qualquer deslocamento é do host.
- **Primeira volta depois do play:** só relatada, não julgada. Ela não tem a cauda das vozes da volta anterior:
  difere nos primeiros 5 ms `[medido]`.
