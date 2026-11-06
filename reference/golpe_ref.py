#!/usr/bin/env python3
"""golpe_ref.py — referência da voz do GOLPE (uma voz, um golpe). SPEC §3.6. Plano 03-01.

Oráculo em double para os golden files da voz (gen_golden.py). O pool de 32 vozes, a variação por
golpe e o mapeamento v·Peso → corte/ganho são do plano 03-02 e não estão aqui.

Equações:
  * razão de leitura r = 2^(cents/1200) · fs_amostra/fs (reamostragem: altura e formantes juntos, ADR-005);
  * posição p[n] = (n − atraso)·r para n ≥ atraso (n = amostra desde o disparo); antes disso, saída 0;
  * leitura Hermite cúbica de 4 pontos em i = ⌊p⌋, η = p − i sobre x[i−1..i+2], com x = 0 fora de
    [0, L) (base 10 §7: margem de amostras válidas, nunca leitura fora do buffer);
  * fim da voz quando p ≥ L + 1 (a partir daí os 4 pontos são zero); a cauda do filtro é cortada aí;
  * passa-baixa de 1 polo TPT (base 10 §4, Zavalishin cap. 3): g = tan(π·fc/fs), G = g/(1+g),
    v = (x − s)·G, y = v + s, s ← y + v; fc ≤ 0 ou fc ≥ fs/2 → sem filtro;
  * saída = ganho · fade[n] · y, fade linear de 1 ms (SPEC §3.6) a partir de `fade_em`:
    fade[fade_em + k] = 1 − (k+1)/F, F = round(0,001·fs); a voz acaba depois da última amostra do fade.
"""
import numpy as np


def amostra_teste(fs_amostra, dur_s=0.12, tau_s=0.018, seed=11):
    """Golpe sintético: ruído gaussiano com decaimento exponencial (como tinta_ref.rolo_portador)."""
    rng = np.random.default_rng(seed)
    n = int(round(dur_s * fs_amostra))
    env = np.exp(-np.arange(n) / (tau_s * fs_amostra))
    x = env * rng.standard_normal(n)
    return (x / np.max(np.abs(x)) * 0.9).astype(np.float32)


def hermite4(xm1, x0, x1, x2, eta):
    """Hermite cúbica de 4 pontos e 3.ª ordem (forma Catmull-Rom); fonte em docs/FONTES.md."""
    c0 = x0
    c1 = 0.5 * (x1 - xm1)
    c2 = xm1 - 2.5 * x0 + 2.0 * x1 - 0.5 * x2
    c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1)
    return ((c3 * eta + c2) * eta + c1) * eta + c0


def razao(cents, fs_amostra, fs):
    return 2.0 ** (cents / 1200.0) * fs_amostra / fs


def voz(amostra, fs_amostra, fs, cents, atraso, corte, ganho, n, fade_em=None):
    """Saída de uma voz disparada em n = 0, com n amostras a fs. Devolve float64."""
    a = np.asarray(amostra, dtype=np.float64)
    L = a.size
    pad = np.concatenate([np.zeros(2), a, np.zeros(4)])   # x[j] = pad[j + 2]
    r = razao(cents, fs_amostra, fs)
    k = np.arange(n, dtype=np.float64)
    p = (k - atraso) * r
    viva = (k >= atraso) & (p < L + 1)
    i = np.floor(np.where(viva, p, 0.0)).astype(np.int64)
    eta = np.where(viva, p, 0.0) - i
    j = np.clip(i, -1, L + 1) + 2
    s = hermite4(pad[j - 1], pad[j], pad[j + 1], pad[j + 2], eta)
    s = np.where(viva, s, 0.0)

    y = s.copy()
    if 0.0 < corte < fs / 2:
        g = np.tan(np.pi * corte / fs)
        G = g / (1.0 + g)
        st = 0.0
        for m in range(n):
            if not viva[m]:
                y[m] = 0.0
                continue
            v = (s[m] - st) * G
            y[m] = v + st
            st = y[m] + v

    out = ganho * y
    if fade_em is not None:
        F = int(round(0.001 * fs))
        f = np.ones(n)
        kk = np.arange(n) - fade_em
        f = np.where(kk >= 0, 1.0 - (kk + 1) / F, 1.0)
        f = np.where(kk >= F - 1, 0.0, f)
        out = out * np.clip(f, 0.0, 1.0)
    return out


# Casos do golden (plano 03-01, AC-2): (fs, amostra, cents, atraso, corte, ganho, fade_em).
# r final = 2^(cents/1200)·fs_amostra/fs; cobre ±30 cents (SPEC §3.6), ±1 oitava, +24 st (PARAMS
# golpe.afinacao) e conversão de taxa 44,1 ↔ 48 ↔ 96 kHz.
CASOS = [
    (48000, 48000, 0.0, 0.0, 0.0, 1.0, None),
    (48000, 48000, -30.0, 37.5, 12000.0, 1.0, None),
    (48000, 48000, 30.0, 0.0, 200.0, 1.0, None),
    (48000, 48000, -1200.0, 0.0, 12000.0, 1.0, None),
    (48000, 48000, 1200.0, 10.0, 0.0, 0.5, None),
    (48000, 48000, 2400.0, 0.0, 12000.0, 1.0, None),
    (44100, 48000, 30.0, 0.0, 12000.0, 1.0, None),
    (96000, 44100, -30.0, 37.5, 200.0, 1.0, None),
    (48000, 44100, 0.0, 0.0, 12000.0, 1.0, 2000),
]
DUR_S = 0.3


if __name__ == "__main__":
    for fsa in (48000, 44100):
        a = amostra_teste(fsa)
        y = voz(a, fsa, fsa, 0.0, 0.0, 0.0, 1.0, a.size + 10)
        assert np.array_equal(y[:a.size], a.astype(np.float64)), "r = 1 deve reproduzir a amostra"
        print(fsa, a.size, "identidade ok")
    for c in CASOS:
        fs, fsa = c[0], c[1]
        y = voz(amostra_teste(fsa), fsa, fs, *c[2:6], int(DUR_S * fs), fade_em=c[6])
        print(c, f"rms {np.sqrt(np.mean(y ** 2)):.4g}", f"últ. não nula {np.flatnonzero(y)[-1] if y.any() else -1}")
