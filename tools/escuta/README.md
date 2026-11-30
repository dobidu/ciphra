# Kit de escuta do AC-E1 (plano 04-06)

O protocolo está em `docs/escuta/PROTOCOLO-AC-E1.md` e o critério estatístico na ADR-019. Os áudios ficam fora do git (`out/`).

## Gerar

```bash
cmake -B build && cmake --build build -j                                   # inclui tools/render (CIPHRA_BUILD_TOOLS=ON)
./build/tools/render/ciphra_render --saida out/escuta/render               # estímulos (WAV float32, 48 kHz, mono)
pip install numpy scipy pyloudnorm==0.2.0                                   # pyloudnorm: MIT (FONTES)
python3 tools/escuta/preparar.py --render out/escuta/render --saida out/escuta \
        --ouvinte o1:101 --ouvinte o2:202 --ouvinte o3:303 --ouvinte o4:404 --ouvinte o5:505
```

O `preparar.py`:
- nivela cada par por loudness (BS.1770) e falha se o resíduo passar de 0,1 LU;
- escala o conjunto para pico de −1 dBFS;
- grava `out/escuta/nivelado/*.wav` (PCM 24 bits) e `out/escuta/manifest.json` (ganhos, resíduos, SHA-256);
- gera uma página `out/escuta/abx_<ouvinte>.html` por ouvinte, com cerca de 11,5 MB e o áudio embutido. A semente do ouvinte fixa a ordem, o lado A/B e o X das 16 tentativas.

## Aplicar

1. Entregar a cada ouvinte a sua página `abx_<id>.html`. Ela abre direto do disco, sem rede (Firefox ou Chrome).
2. O ouvinte faz o treino (com retorno, até 4 acertos seguidos) e as 16 tentativas (sem retorno).
3. No fim, a página baixa `abx_<id>.json`.
4. Quem conduz junta os JSON em `out/escuta/resultados/`.

## Analisar

```bash
python3 tools/escuta/analisar.py out/escuta/resultados/*.json --saida out/escuta/relatorio.md
python3 tools/escuta/analisar.py --autoteste      # críticos 12/16, 14/16, 48/80; poder; casos sintéticos
```

O relatório traz, por ouvinte, os acertos, o crítico (α = 0,05/n de ouvintes) e o p; depois o agregado (α = 0,05), o poder e o veredito. Copiar o relatório e o `manifest.json` para `.paul/phases/` quando registrar o gate M2.

## Escuta do autor (AC-E1b, ADR-020)

Até o beta não há ouvintes externos. O Carlos faz a escuta com uma página de semente própria (`--ouvinte carlos:777`, gerada no plano 04-07) e analisa só o próprio JSON:

```bash
python3 tools/escuta/analisar.py --autor out/escuta/resultados/abx_carlos.json
```

O crítico é o mesmo do AC-E1 com 5 ouvintes: 14/16 (α = 0,01). Atingi-lo é detecção e aciona a ADR de recalibração. Abaixo dele, o resultado é "sem detecção", que com n = 1 não aprova nada. O `analisar.py` não confere o hash do JSON contra o manifest; conferir à mão.

## Exploratórios (sem estatística)

`out/escuta/render/explora_*.wav` (protocolo §9): PINCEL p = 0 × 1, troca fria Positivo → Substituição e pitch-up de +12 st. Ouvir e anotar.

## Verificação feita (2026-11-07)

- `analisar.py --autoteste` ok.
- `preparar.py`: resíduo de 0,0000 LU nos 5 pares; escala global de +2,85 dB.
- O fluxo da página (treino → 16 tentativas → JSON → `analisar.py`) foi simulado em Node com o DOM e o Web Audio falsos.
- **Não verificado:** a reprodução real num navegador e a decodificação de WAV de 24 bits no Safari. Testar no equipamento da sessão antes.
