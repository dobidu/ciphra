"""Variante B (mitigação da dobra): pré-filtro por oitava na FUNDIÇÃO, sem decimar,
nível escolhido no disparo (r fixo por golpe). Mesma métrica do measure_aliasing_golpe.py (A)."""
import sys, numpy as np
from scipy.signal import firwin, resample_poly
sys.path.insert(0, sys.argv[1]); sys.path.insert(0, __import__("os").path.dirname(__file__)); import golpe_ref as G
import measure_aliasing_golpe as M
def nivel(r): return 0 if r <= 1 else int(np.ceil(np.log2(r)))
def mip(x, L):
    # Variante B: só pré-filtra (sem decimar), corte fs_a/2^(L+1); Hermite lê na taxa original.
    if L == 0: return x
    h = firwin(255, 1.0 / 2 ** L, window=("kaiser", 10.0))  # corte normalizado a Nyquist
    return np.convolve(x, h, mode="same")
print("fsa fs cents f0 fe L SAR_antes SAR_depois alias_pico_antes alias_pico_depois")
for fsa, fs in ((48000, 48000), (48000, 44100), (44100, 48000)):
    for cents in (100, 1200, 2400):
        for f0 in (2000, 5000, 10000, 15000, 19000):
            r = G.razao(cents, fsa, fs); L = nivel(r); fe = f0 * 2 ** (cents / 1200)
            ns = int(1.2 * fsa); x = np.sin(2 * np.pi * f0 * np.arange(ns) / fsa)
            res = []
            for usar in (0, L):
                xs = mip(x, usar); fsl = fsa
                nout = int(xs.size / G.razao(cents, fsl, fs)) - 8
                y = G.voz(xs.astype(np.float32), fsl, fs, cents, 0.0, 0.0, 1.0, nout)
                a, b = int(0.05 * fs), min(nout - int(0.05 * fs), int(0.05 * fs) + 32768)
                f, Y = M.espectro(y[a:b], fs)
                banda = (f >= 20) & (f <= 20000); sinal = np.abs(f - fe) <= 8 * fs / (b - a)
                ps = np.sum(Y[banda & sinal] ** 2); pa = np.sum(Y[banda & ~sinal] ** 2)
                sar = 10 * np.log10(ps / pa) if (fe < min(fs / 2, 20000) and ps > 1e-20) else float("-inf")
                res += [sar, 20 * np.log10(max(Y[banda & ~sinal].max(), 1e-12))]
            print(fsa, fs, cents, f0, round(fe), L, *[f"{v:.1f}" for v in (res[0], res[2], res[1], res[3])])
