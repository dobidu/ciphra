"""Variante C: fonte 2× sobreamostrada na FUNDIÇÃO (resample_poly 2/1, Kaiser β=10) + Hermite."""
import sys, numpy as np
from scipy.signal import resample_poly
sys.path.insert(0, sys.argv[1]); sys.path.insert(0, __import__("os").path.dirname(__file__)); import golpe_ref as G, measure_aliasing_golpe as M
print("fsa fs cents f0 SAR_1x SAR_2x A2k_1x A2k_2x")
for fsa, fs in ((48000, 48000), (44100, 48000), (48000, 44100)):
    for cents in (30, -100):
        for f0 in (2000, 5000, 10000, 15000, 19000):
            fe = f0 * 2 ** (cents / 1200); out = []
            for os_ in (1, 2):
                ns = int(1.2 * fsa); x = np.sin(2 * np.pi * f0 * np.arange(ns) / fsa)
                xs = x if os_ == 1 else resample_poly(x, 2, 1, window=("kaiser", 10.0))
                fsl = fsa * os_
                nout = int(xs.size / G.razao(cents, fsl, fs)) - 8
                y = G.voz(xs.astype(np.float32), fsl, fs, cents, 0.0, 0.0, 1.0, nout)
                a, b = int(0.05 * fs), min(nout - int(0.05 * fs), int(0.05 * fs) + 32768)
                f, Y = M.espectro(y[a:b], fs)
                banda = (f >= 20) & (f <= 20000); sinal = np.abs(f - fe) <= 8 * fs / (b - a)
                sar = 10 * np.log10(np.sum(Y[banda & sinal] ** 2) / np.sum(Y[banda & ~sinal] ** 2))
                m2 = (f < 2000) & (f >= 20) & ~sinal
                out += [sar, 20 * np.log10(max(Y[m2].max(), 1e-12))]
            print(fsa, fs, cents, f0, *[f"{v:.1f}" for v in (out[0], out[2], out[1], out[3])])
