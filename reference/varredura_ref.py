#!/usr/bin/env python3
"""varredura_ref.py — efeito da taxa de colunas (c) no modo S (substituição, B = 4 Hz)
e no modo P (positivo, SMR 0 dB). Hipótese: c menor => mais quadros independentes da
chave por coluna => menos speckle do portador => maior rho na chave. Ver SPEC §4.5."""
import json, os, numpy as np
from scipy.signal import butter, sosfiltfilt
import tinta_ref as T, gravura_ref as G

fs, N1, N2, m, B = 48000, 16384, 1024, 4, 4.0
img = T.rosto(64); I = img[::-1, :]; R, C = I.shape
df = fs / N1; k0 = int(round(3000 / df)); freqs = (k0 + m * np.arange(R)) * df
res = {}
for cps in (4.0, 2.0):
    dur = C / cps; n = int(dur * fs); t = np.arange(n) / fs
    car = T.rolo_portador(fs, dur)[:n]
    bp = G.banco_bp(car, fs, freqs, B); E = G.env_colunas(I, n, fs, cps)
    env_bp = np.sqrt(sosfiltfilt(butter(2, df * m / 4, fs=fs, output="sos"), np.sum(bp ** 2, axis=0) / R).clip(0) + 1e-20)
    ph = np.random.default_rng(7).uniform(0, 2 * np.pi, R)
    ink = np.sum(E * np.sin(2 * np.pi * freqs[:, None] * t + ph[:, None]), axis=0)
    yS = car - np.sum(bp, axis=0) + np.sqrt(2) * env_bp * ink
    res[f"S_B4_c{cps:g}"] = {"rho_chave_N1": round(T.rho(T.legivel(yS, fs, N1, freqs, dur, C), I), 3),
                             "rho_comum_N2": round(T.rho(T.legivel(yS, fs, N2, freqs, dur, C, 4), I), 3)}
    if cps == 2.0:
        from scipy.io import wavfile
        wavfile.write(os.path.join(os.path.dirname(__file__), "out/substituicao_demo.wav"), fs,
                      (yS / np.max(np.abs(yS)) * 0.9).astype(np.float32))
        from scipy.signal import stft
        import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
        fig, ax = plt.subplots(1, 2, figsize=(12, 4.5))
        for a, nn, tit in [(ax[0], N2, f"Comum (N={N2})"), (ax[1], N1, f"Chave (N={N1})")]:
            f, tt, Z = stft(yS, fs=fs, window="hann", nperseg=nn, noverlap=nn - nn // 8, boundary=None)
            sel = (f > freqs[0] - 120) & (f < freqs[-1] + 120)
            a.pcolormesh(tt, f[sel], 20 * np.log10(np.abs(Z[sel]) + 1e-9), shading="auto", cmap="magma")
            a.set_title(tit); a.set_xlabel("s"); a.set_ylabel("Hz")
        fig.suptitle("CIPHRA — modo SUBSTITUIÇÃO (B = 4 Hz, c = 2 col/s): energia na banda −2 dB")
        fig.tight_layout(); fig.savefig(os.path.join(T.OUT, "substituicao_chave_vs_comum.png"), dpi=110)
json.dump(res, open(os.path.join(T.OUT, "metricas_varredura.json"), "w"), indent=2)
print(json.dumps(res, indent=2))
