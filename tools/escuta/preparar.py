#!/usr/bin/env python3
"""preparar.py — nivela os estímulos do AC-E1 e monta a página ABX de cada ouvinte (plano 04-06).

Protocolo: docs/escuta/PROTOCOLO-AC-E1.md. Fontes em docs/FONTES.md ("Escuta (plano 04-06)").

Passos:
  1. Lê os WAV de `ciphra_render --saida DIR` (pares 1–4 e treino).
  2. Nivela cada par: o "tinta" recebe o ganho que iguala sua loudness integrada à do "puro"
     (ITU-R BS.1770 pelo pyloudnorm 0.2.0, que implementa a -4; ver ressalva em FONTES). O resíduo fica em LU.
  3. Escala o conjunto inteiro por um único fator para pico ≤ −1 dBFS (mantém as relações entre pares).
  4. Grava WAV PCM 24 bits em DIR_SAIDA/nivelado/ e o manifest.json (ganhos, loudness, resíduo, SHA-256).
  5. Para cada --ouvinte ID:SEMENTE: sorteia 16 tentativas (pares 1–4 × 4; ordem, lado de A/B e X por tentativa) e
     grava DIR_SAIDA/abx_<ID>.html a partir de abx_modelo.html, com o áudio embutido em base64 (sem rede).

Uso:
  python3 tools/escuta/preparar.py --render out/escuta/render --saida out/escuta \\
          --ouvinte o1:101 --ouvinte o2:202 ...
"""
import argparse
import base64
import hashlib
import io
import json
import os
import sys

import numpy as np
import pyloudnorm as pyln
from scipy.io import wavfile

AQUI = os.path.dirname(os.path.abspath(__file__))
FS = 48000
PARES = [f"par{k}" for k in range(1, 5)] + ["treino"]
TENTATIVAS_POR_PAR = 4          # 4 pares × 4 = 16 tentativas (AC-E1)
PICO_ALVO = 10 ** (-1.0 / 20)   # −1 dBFS
TOL_LU = 0.1                    # resíduo máximo de loudness por par (plano 04-06, AC-3)


def ler(caminho):
    fs, x = wavfile.read(caminho)
    if fs != FS:
        raise SystemExit(f"{caminho}: fs {fs} ≠ {FS}")
    return x.astype(np.float64)


def wav24(x):
    """WAV PCM 24 bits mono (bytes). Quantização a 24 bits: ruído ≈ −144 dBFS, muito abaixo da tinta."""
    q = np.clip(np.round(x * (2 ** 23 - 1)), -(2 ** 23), 2 ** 23 - 1).astype(np.int32)
    dados = np.frombuffer(q.astype("<i4").tobytes(), dtype=np.uint8).reshape(-1, 4)[:, :3].tobytes()
    cab = io.BytesIO()
    cab.write(b"RIFF")
    cab.write((36 + len(dados)).to_bytes(4, "little"))
    cab.write(b"WAVEfmt ")
    cab.write((16).to_bytes(4, "little"))
    cab.write((1).to_bytes(2, "little"))       # PCM
    cab.write((1).to_bytes(2, "little"))       # mono
    cab.write(FS.to_bytes(4, "little"))
    cab.write((FS * 3).to_bytes(4, "little"))
    cab.write((3).to_bytes(2, "little"))
    cab.write((24).to_bytes(2, "little"))
    cab.write(b"data")
    cab.write(len(dados).to_bytes(4, "little"))
    return cab.getvalue() + dados


def nivelar(dir_render):
    medidor = pyln.Meter(FS)  # BS.1770 (K-weighting, gating de 400 ms)
    sinais, info = {}, {}
    for par in PARES:
        puro = ler(os.path.join(dir_render, f"{par}_puro.wav"))
        tinta = ler(os.path.join(dir_render, f"{par}_tinta.wav"))
        lp, lt = medidor.integrated_loudness(puro), medidor.integrated_loudness(tinta)
        ganho_db = lp - lt
        tinta = tinta * 10 ** (ganho_db / 20)
        residuo = medidor.integrated_loudness(tinta) - lp
        sinais[f"{par}_puro"], sinais[f"{par}_tinta"] = puro, tinta
        info[par] = {"loudness_puro_LUFS": lp, "loudness_tinta_antes_LUFS": lt, "ganho_tinta_dB": ganho_db,
                     "residuo_LU": residuo}
    pico = max(np.max(np.abs(v)) for v in sinais.values())
    fator = PICO_ALVO / pico
    for k in sinais:
        sinais[k] = sinais[k] * fator
    return sinais, info, 20 * np.log10(fator)


def sortear(semente):
    rng = np.random.default_rng(semente)
    tentativas = [p for p in PARES[:4] for _ in range(TENTATIVAS_POR_PAR)]
    rng.shuffle(tentativas)
    return [{"par": p, "a_puro": bool(rng.integers(2)), "x_eh_a": bool(rng.integers(2))} for p in tentativas]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--render", required=True, help="diretório de saída do ciphra_render")
    ap.add_argument("--saida", required=True)
    ap.add_argument("--ouvinte", action="append", default=[], help="ID:SEMENTE (repetível)")
    a = ap.parse_args()

    sinais, info, escala_db = nivelar(a.render)
    dir_niv = os.path.join(a.saida, "nivelado")
    os.makedirs(dir_niv, exist_ok=True)
    blobs, hashes = {}, {}
    for nome, x in sinais.items():
        b = wav24(x)
        with open(os.path.join(dir_niv, nome + ".wav"), "wb") as f:
            f.write(b)
        blobs[nome] = base64.b64encode(b).decode("ascii")
        hashes[nome] = hashlib.sha256(b).hexdigest()
    pior = max(abs(v["residuo_LU"]) for v in info.values())
    manifest = {"gerador": "tools/escuta/preparar.py (plano 04-06)", "pyloudnorm": pyln.__version__ if hasattr(pyln, "__version__") else "0.2.0",
                "norma": "ITU-R BS.1770 (pyloudnorm implementa a -4)", "pares": info, "escala_global_dB": escala_db,
                "pico_alvo_dBFS": -1.0, "pior_residuo_LU": pior, "sha256": hashes}
    with open(os.path.join(a.saida, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2, ensure_ascii=False)
    for par, v in info.items():
        print(f"{par}: ganho da tinta {v['ganho_tinta_dB']:+.3f} dB, resíduo {v['residuo_LU']:+.4f} LU")
    print(f"escala global {escala_db:+.2f} dB; pior resíduo {pior:.4f} LU")
    if pior > TOL_LU:
        raise SystemExit(f"resíduo de loudness {pior:.3f} LU > {TOL_LU} LU")

    modelo = open(os.path.join(AQUI, "abx_modelo.html"), encoding="utf-8").read()
    for item in a.ouvinte:
        ident, semente = item.split(":")
        dados = {"ouvinte": ident, "semente": int(semente), "tentativas": sortear(int(semente)),
                 "treino": "treino", "audio": blobs, "sha256": hashes, "versao_protocolo": "1.0"}
        html = modelo.replace("/*__DADOS__*/null", json.dumps(dados))
        caminho = os.path.join(a.saida, f"abx_{ident}.html")
        with open(caminho, "w", encoding="utf-8") as f:
            f.write(html)
        print(f"página: {caminho} ({len(html) / 1e6:.1f} MB)")


if __name__ == "__main__":
    sys.exit(main())
