#!/usr/bin/env python3
"""t6_codec.py — AC-T6 normativo (plano 06-03, AC-1): queda de ρ₁ do render do plugin em MP3 e AAC a 128 kbit/s.

Entrada: out/t6/render.wav (float32 mono, 48 kHz) e out/t6/render.json, gravados pelo caso [.codec] de
tests/test_plugin_codec.cpp (preset Padrão, Substituição, rosto64, c = 2 col/s).

Para cada codec:
  * codifica e decodifica com ffmpeg (libmp3lame / aac nativo, 128k), como reference/tinta_ref.codec;
  * alinha o atraso do codificador por correlação cruzada (o mesmo método de tinta_ref.codec);
  * mede ρ₁ com analise_ref.legivel_pos + rho_presentes (o oráculo do Medidor, 05-05) com N = N1 (a CHAVE) e
    o relógio sem host p(n) = n·c/fs (ADR-026).
A queda é ρ₁(render) − ρ₁(decodificado); o AC-T6 passa com queda ≤ 0,05 em cada codec (ACCEPTANCE, [meta]).

Saída: out/t6/t6.json. Código de saída: 0 passa, 1 reprova, 77 sem ffmpeg/encoder (o CTest marca SKIP).
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

import numpy as np
from scipy.io import wavfile

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(AQUI, "..", "..", "reference"))
import analise_ref as A  # noqa: E402
import tinta_ref as T    # noqa: E402

LIMITE = 0.05  # ACCEPTANCE AC-T6, meta ≤ 0,05
CODECS = {
    "mp3_128k": (["-c:a", "libmp3lame", "-b:a", "128k"], "mp3", "libmp3lame"),
    "aac_128k": (["-c:a", "aac", "-b:a", "128k"], "m4a", "aac"),
}
SKIP = 77


def tem_encoder(nome):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-encoders"], capture_output=True, text=True)
    return any(linha.split()[1:2] == [nome] for linha in r.stdout.splitlines() if len(linha.split()) > 1)


def codec(x, fs, args, ext, tmp):
    src, enc, dec = (os.path.join(tmp, n) for n in ("src.wav", "enc." + ext, "dec.wav"))
    # Escala comum ao render e ao decodificado não muda ρ (correlação de Pearson); pico 0,9 evita clipping no codec.
    wavfile.write(src, fs, (x / np.max(np.abs(x)) * 0.9).astype(np.float32))
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", src] + args + [enc], check=True)
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", enc, "-ar", str(fs), "-c:a", "pcm_f32le", dec],
                   check=True)
    _, y = wavfile.read(dec)
    y = y.astype(np.float64)
    if y.ndim > 1:
        y = y.mean(axis=1)
    k = 4096
    c = np.correlate(y[:fs * 2], x[:fs * 2 - k], mode="valid")
    lag = int(np.argmax(np.abs(c)))
    y = y[lag:lag + len(x)] if len(y) - lag >= len(x) else np.pad(y[lag:], (0, len(x) - len(y) + lag))
    return y, lag


def rho1(x, meta, I):
    fs = int(meta["fs"])
    n1 = int(meta["n1"])
    delta = meta["m"] * fs / n1
    freqs = meta["f_lo"] + delta * np.arange(meta["linhas"])
    pos = np.arange(len(x)) * meta["colunas_por_s"] / fs
    L, conta = A.legivel_pos(x, fs, n1, freqs, pos, meta["colunas"], loop=bool(meta["loop"]))
    return A.rho_presentes(L, I, conta), int((conta > 0).sum())


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--dir", default=os.path.join(AQUI, "..", "..", "out", "t6"))
    a = ap.parse_args()
    if shutil.which("ffmpeg") is None:
        print("t6_codec: ffmpeg ausente → SKIP")
        return SKIP
    faltam = [enc for _, (_, _, enc) in CODECS.items() if not tem_encoder(enc)]
    if faltam:
        print(f"t6_codec: encoder ausente no ffmpeg ({', '.join(faltam)}) → SKIP")
        return SKIP

    with open(os.path.join(a.dir, "render.json"), encoding="utf-8") as f:
        meta = json.load(f)
    fs, x = wavfile.read(os.path.join(a.dir, "render.wav"))
    x = x.astype(np.float64)
    if fs != int(meta["fs"]):
        raise SystemExit("t6_codec: fs do WAV difere do JSON")
    if meta["imagem"] != "rosto64":
        raise SystemExit("t6_codec: só a imagem padrão rosto64 é suportada")
    I = T.rosto(64)[::-1, :]  # linha 0 = grave, como a ImageTable (tinta_ref)

    r0, cols = rho1(x, meta, I)
    versao = subprocess.run(["ffmpeg", "-version"], capture_output=True, text=True).stdout.splitlines()[0]
    res = {"ffmpeg": versao, "limite_queda": LIMITE, "rho1_render": r0, "colunas_medidas": cols, "codecs": {}}
    passou = True
    with tempfile.TemporaryDirectory() as tmp:
        for nome, (args, ext, enc) in CODECS.items():
            y, lag = codec(x, fs, args, ext, tmp)
            r, _ = rho1(y, meta, I)
            queda = r0 - r
            ok = queda <= LIMITE
            passou &= ok
            res["codecs"][nome] = {"encoder": enc, "args": args, "atraso_amostras": lag, "rho1": r,
                                   "queda": queda, "veredito": "aprovado" if ok else "reprovado"}
            print(f"[medido] {nome}: ρ₁ {r:.4f} (render {r0:.4f}), queda {queda:.4f} → {'aprovado' if ok else 'REPROVADO'}")
    res["veredito"] = "aprovado" if passou else "reprovado"
    with open(os.path.join(a.dir, "t6.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=2, ensure_ascii=False)
    print(f"AC-T6: {res['veredito']} (ρ₁ do render {r0:.4f}, {cols} colunas)")
    return 0 if passou else 1


if __name__ == "__main__":
    sys.exit(main())
