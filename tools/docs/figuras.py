#!/usr/bin/env python3
"""figuras.py — figuras do README a partir das capturas do plugin (tools/docs/capturas.cpp).

    xvfb-run -a ./build/tools/docs/ciphra_capturas --saida out/docs
    python3 tools/docs/figuras.py --entrada out/docs --saida docs/img

Gera:
  editor.png       editor E1 do CIPHRA (tema Fósforo); editor_{fosforo,caderno,q_fosforo,q_caderno}.png;
  revelacao.png    32 s do plugin (Substituição padrão): janela comum N = 1024 × CHAVE N1 = 16384, banda da tinta,
                   normalização por fileira (subtrai a mediana temporal de cada bin, SPEC §4.7 / LUPA);
  revelacao_lupa.png  a sequência E2 da LUPA ao vivo (plano 05-07), 5 quadros lado a lado em Fósforo, e os quadros
                   revelacao_lupa_{1..5}_fosforo.png / revelacao_lupa_5_caderno.png;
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
    # Plano 06-06: superfície Caos (USAGE) e a "anatomia da janela" numerada, neutra de idioma (a legenda fica no texto
    # do USAGE.md / USAGE.en.md, na mesma ordem).
    Image.open(os.path.join(entrada, "editor_caos.png")).convert("RGB").save(
        os.path.join(saida, "editor_caos.png"), optimize=True)
    anotar_editor(os.path.join(entrada, "editor_fosforo.png"), os.path.join(saida, "editor_anotado.png"))


# Marcadores da anatomia (coordenadas no editor E1 de 960 × 600 px do capturas.cpp): número → (x, y).
# 1 preset · 2 CHAVE · 3 saída, MIDI out, CPU, Bypass · 4 menu · 5 QUEDA · 6 GOLPE · 7 ROLO · 8 LUPA · 9 medidores · 10 TINTA
MARCADORES = {1: (122, 22), 2: (262, 22), 3: (550, 22), 4: (912, 22), 5: (18, 60), 6: (18, 458),
              7: (276, 58), 8: (276, 268), 9: (308, 532), 10: (744, 60)}


def anotar_editor(origem, destino):
    from PIL import ImageDraw, ImageFont
    im = Image.open(origem).convert("RGB")
    esc = 2  # desenha em 2x para o círculo sair liso
    im = im.resize((im.width * esc, im.height * esc), Image.LANCZOS)
    d = ImageDraw.Draw(im)
    fonte = os.path.join(os.path.dirname(__file__), "..", "..", "resources", "fontes", "ibm-plex-mono",
                         "IBMPlexMono-Medium.ttf")
    f = ImageFont.truetype(fonte, 15 * esc)
    r = 12 * esc
    for n, (x, y) in MARCADORES.items():
        cx, cy = x * esc, y * esc
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(245, 162, 91), outline=(12, 14, 13), width=2 * esc)
        d.text((cx, cy), str(n), font=f, fill=(12, 14, 13), anchor="mm")
    im.save(destino, optimize=True)


def lupa(entrada, saida):
    # Plano 05-07: quadros E2 da LUPA (capturas.cpp) e a tira dos 5 quadros em Fósforo para o README.
    quadros = []
    for k in range(1, 6):
        im = Image.open(os.path.join(entrada, f"revelacao_lupa_{k}_fosforo.png")).convert("RGB")
        im.save(os.path.join(saida, f"revelacao_lupa_{k}_fosforo.png"), optimize=True)
        quadros.append(im)
    Image.open(os.path.join(entrada, "revelacao_lupa_5_caderno.png")).convert("RGB").save(
        os.path.join(saida, "revelacao_lupa_5_caderno.png"), optimize=True)
    gap = 8
    w = sum(q.width for q in quadros) + gap * (len(quadros) - 1)
    h = max(q.height for q in quadros)
    tira = Image.new("RGB", (w, h), (12, 14, 13))
    x = 0
    for q in quadros:
        tira.paste(q, (x, 0))
        x += q.width + gap
    tira.save(os.path.join(saida, "revelacao_lupa.png"), optimize=True)


def cargas(entrada, saida):
    # Plano 05-08: estados E4 (capturas.cpp) nos dois temas e uma tira F4 + F5 em Fósforo para o README.
    tinta = ["arraste", "recorte", "grande", "colunas", "erro", "escrita"]
    golpe = ["aviso", "longa", "normal"]
    for tema in ("fosforo", "caderno"):
        for nome in [f"cargas_tinta_{k}" for k in tinta] + [f"cargas_golpe_{k}" for k in golpe]:
            Image.open(os.path.join(entrada, f"{nome}_{tema}.png")).convert("RGB").save(
                os.path.join(saida, f"{nome}_{tema}.png"), optimize=True)
    quadros = [Image.open(os.path.join(saida, f"cargas_tinta_{k}_fosforo.png")) for k in ("recorte", "grande", "colunas")]
    quadros += [Image.open(os.path.join(saida, f"cargas_golpe_{k}_fosforo.png")) for k in ("aviso", "normal")]
    gap = 8
    w = sum(q.width for q in quadros) + gap * (len(quadros) - 1)
    h = max(q.height for q in quadros)
    tira = Image.new("RGB", (w, h), (12, 14, 13))
    x = 0
    for q in quadros:
        tira.paste(q, (x, 0))
        x += q.width + gap
    tira.save(os.path.join(saida, "cargas.png"), optimize=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--entrada", default="out/docs")
    ap.add_argument("--saida", default="docs/img")
    a = ap.parse_args()
    os.makedirs(a.saida, exist_ok=True)
    editor(a.entrada, a.saida)
    lupa(a.entrada, a.saida)
    cargas(a.entrada, a.saida)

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
    print("docs/img: editor*.png, revelacao_lupa*.png, cargas*.png, revelacao.png, tempo.png")


if __name__ == "__main__":
    main()
