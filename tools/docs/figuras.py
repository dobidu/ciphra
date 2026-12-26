#!/usr/bin/env python3
"""figuras.py — figuras do README a partir das capturas do plugin (tools/docs/capturas.cpp).

    xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs
    python3 tools/docs/figuras.py --entrada out/docs --saida docs/img

Gera:
  editor.png       editor E1 do CIPHRA (tema Fósforo); editor_{fosforo,caderno,q_fosforo,q_caderno}.png;
  revelacao.png    32 s do plugin (Substituição padrão): janela comum N = 1024 × CHAVE N1 = 16384, banda da tinta,
                   normalização por fileira (subtrai a mediana temporal de cada bin, SPEC §4.7 / LUPA);
  tempo.png        26 s com o host a 120 BPM: a imagem começa no compasso 3 (tinta.inicio) e repete (tinta.loop).
"""
import argparse
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

FS = 48000
F_LO, F_HI = 2960.0, 3780.0  # banda da tinta com folga (f_0 ≈ 3000, f_63 ≈ 3738 Hz)


def espectrograma(x, n, passo):
    w = np.hanning(n)
    quadros = 1 + (x.size - n) // passo
    idx = np.arange(n)[None, :] + passo * np.arange(quadros)[:, None]
    X = np.fft.rfft(x[idx] * w, axis=1)
    f = np.fft.rfftfreq(n, 1 / FS)
    t = (np.arange(quadros) * passo + n / 2) / FS
    return t, f, 20 * np.log10(np.abs(X).T + 1e-12)


def banda_normalizada(t, f, S, contraste=12.0):
    sel = (f >= F_LO) & (f <= F_HI)
    B = S[sel]
    B = B - np.median(B, axis=1, keepdims=True)  # normalização por fileira (LUPA)
    return f[sel], np.clip(B, -contraste / 2, contraste)


def painel(ax, x, n, passo, titulo):
    t, f, S = espectrograma(x, n, passo)
    fb, B = banda_normalizada(t, f, S)
    ax.imshow(B, origin="lower", aspect="auto", cmap="magma", extent=[t[0], t[-1], fb[0], fb[-1]])
    ax.set_title(titulo, fontsize=10)
    ax.set_xlabel("tempo (s)")
    ax.set_ylabel("Hz")


def editor(entrada, saida):
    # Plano 05-06: editor próprio E1 (Fósforo, padrão) e as variantes do README (Caderno e CIPHRA-Q lado a lado).
    for nome in ("editor_fosforo", "editor_caderno", "editor_q_fosforo", "editor_q_caderno"):
        Image.open(os.path.join(entrada, nome + ".png")).convert("RGB").save(
            os.path.join(saida, nome + ".png"), optimize=True)
    Image.open(os.path.join(entrada, "editor_fosforo.png")).convert("RGB").save(
        os.path.join(saida, "editor.png"), optimize=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--entrada", default="out/docs")
    ap.add_argument("--saida", default="docs/img")
    a = ap.parse_args()
    os.makedirs(a.saida, exist_ok=True)
    editor(a.entrada, a.saida)

    x = np.fromfile(os.path.join(a.entrada, "revelacao_32s.f32"), dtype="<f4").astype(np.float64)
    fig, axs = plt.subplots(1, 2, figsize=(11, 3.6), dpi=110)
    painel(axs[0], x, 1024, 256, "Janela comum (N = 1024): rolo na frente, imagem borrada (ρ₂ ≈ 0,37)")
    painel(axs[1], x, 16384, 1024, "CHAVE (N1 = 16384): a imagem aparece (ρ₁ ≈ 0,81)")
    fig.suptitle("Saída do plugin CIPHRA, 32 s, Substituição padrão — banda da tinta, normalizada por fileira", fontsize=10)
    fig.tight_layout()
    fig.savefig(os.path.join(a.saida, "revelacao.png"))
    plt.close(fig)

    y = np.fromfile(os.path.join(a.entrada, "tempo_26s.f32"), dtype="<f4").astype(np.float64)
    fig, ax = plt.subplots(figsize=(11, 3.2), dpi=110)
    painel(ax, y, 16384, 1024, "CHAVE (N1 = 16384) com o host a 120 BPM: tinta.inicio = 3, tinta.loop ligado, c = 5 col/s")
    for tx, rot in ((4.0, "compasso 3"), (4.0 + 64 / 5.0, "loop")):
        ax.axvline(tx, color="#5BF59A", lw=1.2, ls="--")
        ax.text(tx + 0.15, F_HI - 40, rot, color="#5BF59A", fontsize=9, va="top")
    fig.tight_layout()
    fig.savefig(os.path.join(a.saida, "tempo.png"))
    plt.close(fig)
    print("docs/img: editor*.png, revelacao.png, tempo.png")


if __name__ == "__main__":
    main()
