#!/usr/bin/env python3
"""gravura_ref.py — compara os três modos de escrita da TINTA sobre o portador QUEDA:
  P  positivo aditivo (tinta somada, nível pelo VÉU/SMR)      — proposta original do EQUATION
  N  negativo (entalhe): y = x - sum_r d_r(t) * BP_r(x), d_r = imagem; energia só é REMOVIDA
  S  substituição: y = x - sum_r BP_r(x) + sum_r a_r(t) sin(...), a_r casado à energia removida
BP_r = passa-banda de 2.ª ordem (equivalente ao SVF TPT, base 10 §5) centrado em f_r, banda B.
Ver docs/SPEC.md §4.4 e docs/DECISIONS.md ADR-006.
"""
import json, os
import numpy as np
from scipy.signal import iirpeak, sosfilt, tf2sos, butter, sosfiltfilt
import tinta_ref as T

def banco_bp(x, fs, freqs, B):
    out = np.zeros((len(freqs), len(x)))
    for r, f in enumerate(freqs):
        b, a = iirpeak(f, Q=f / B, fs=fs)            # pico unitário em f (ganho 0 dB)
        out[r] = sosfilt(tf2sos(b, a), x)
    return out

def env_colunas(img_rows, n, fs, cols_por_s):
    R, C = img_rows.shape
    t = np.arange(n) / fs
    pos = t * cols_por_s - 0.5
    i0 = np.clip(np.floor(pos).astype(int), 0, C - 1); i1 = np.clip(i0 + 1, 0, C - 1)
    w = 0.5 - 0.5 * np.cos(np.pi * np.clip(pos - np.floor(pos), 0, 1))
    return (1 - w) * img_rows[:, i0] + w * img_rows[:, i1]

def db(p): return 10 * np.log10(p + 1e-30)

if __name__ == "__main__":
    fs, N1, N2, m, cps = 48000, 16384, 1024, 4, 4.0
    img = T.rosto(64); I = img[::-1, :]; R, C = I.shape
    df = fs / N1; k0 = int(round(3000 / df)); freqs = (k0 + m * np.arange(R)) * df
    dur = C / cps; n = int(dur * fs)
    car = T.rolo_portador(fs, dur)[:n]
    sos_band = butter(4, [freqs[0] - 20, freqs[-1] + 20], btype="band", fs=fs, output="sos")
    p_car_band = np.mean(sosfiltfilt(sos_band, car) ** 2); p_car = np.mean(car ** 2)
    res = {}
    for B in (2.0, 4.0):
        bp = banco_bp(car, fs, freqs, B)
        E = env_colunas(I, n, fs, cps)
        # N — entalhe (imagem escura sobre o ruído)
        yN = car - np.sum(E * bp, axis=0)
        # S — substituição: retira todas as linhas e repõe tinta com a mesma potência média do que saiu
        env_bp = np.sqrt(sosfiltfilt(butter(2, df * m / 4, fs=fs, output="sos"), np.sum(bp ** 2, axis=0) / R).clip(0) + 1e-20)
        rng = np.random.default_rng(7); ph = rng.uniform(0, 2 * np.pi, R)
        t = np.arange(n) / fs
        ink = np.sum(E * np.sin(2 * np.pi * freqs[:, None] * t + ph[:, None]), axis=0)
        yS = car - np.sum(bp, axis=0) + np.sqrt(2) * env_bp * ink
        for nome, y, sinal in (("N_entalhe", yN, -1), ("S_substituicao", yS, +1)):
            r1 = sinal * T.rho(T.legivel(y, fs, N1, freqs, dur, C), I)
            r2 = sinal * T.rho(T.legivel(y, fs, N2, freqs, dur, C, 4), I)
            dband = db(np.mean(sosfiltfilt(sos_band, y) ** 2)) - db(p_car_band)
            dall = db(np.mean(y ** 2)) - db(p_car)
            res[f"{nome}_B{B:g}Hz"] = {"rho_chave_N1": round(r1, 3), "rho_comum_N2": round(r2, 3),
                                       "delta_energia_banda_dB": round(dband, 2), "delta_energia_total_dB": round(dall, 2)}
            if B == 4.0 and nome == "N_entalhe":
                for cod, args, ext in [("mp3_128", ["-c:a", "libmp3lame", "-b:a", "128k"], "mp3"),
                                       ("aac_128", ["-c:a", "aac", "-b:a", "128k"], "m4a")]:
                    yc = T.codec(y, fs, args, ext)
                    res[f"{nome}_B{B:g}Hz_{cod}"] = {"rho_chave_N1": round(-T.rho(T.legivel(yc, fs, N1, freqs, dur, C), I), 3)}
                yN4 = y
    json.dump(res, open(os.path.join(T.OUT, "metricas_gravura.json"), "w"), indent=2, ensure_ascii=False)
    print(json.dumps(res, indent=2, ensure_ascii=False))
    from scipy.signal import stft
    import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
    fig, ax = plt.subplots(1, 2, figsize=(12, 4.5))
    for a, nn, tit in [(ax[0], N2, f"Comum (N={N2})"), (ax[1], N1, f"Chave (N={N1})")]:
        f, tt, Z = stft(yN4, fs=fs, window="hann", nperseg=nn, noverlap=nn - nn // 8, boundary=None)
        sel = (f > freqs[0] - 150) & (f < freqs[-1] + 150)
        a.pcolormesh(tt, f[sel], 20 * np.log10(np.abs(Z[sel]) + 1e-9), shading="auto", cmap="magma")
        a.set_title(tit); a.set_xlabel("s"); a.set_ylabel("Hz")
    fig.suptitle("CIFRA — modo ENTALHE (B = 4 Hz): nenhuma energia somada, só removida")
    fig.tight_layout(); fig.savefig(os.path.join(T.OUT, "entalhe_chave_vs_comum.png"), dpi=110)
    from scipy.io import wavfile
    wavfile.write(os.path.join(os.path.dirname(__file__), "out/entalhe_demo.wav"), fs,
                  (yN4 / np.max(np.abs(yN4)) * 0.9).astype(np.float32))
