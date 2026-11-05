#!/usr/bin/env python3
"""tinta_ref.py — referência do motor TINTA (escrita oculta) + métricas de legibilidade/ocultação.
Ver docs/SPEC.md §4. Gera reference/out/tinta_demo.wav, metricas.json e chave_vs_comum.png.

Escolhas (todas justificadas em SPEC §4):
  * banco de osciladores (fase contínua por construção; sem PGHI no caminho RT);
  * linhas centradas em bins da chave: f_r = (k0 + m r) fs/N1;
  * envelope de coluna em cosseno elevado com taxa de colunas c <= delta/2 (banda do envelope
    não cria linhas fantasmas entre linhas vizinhas na chave);
  * fases iniciais pseudoaleatórias (semente) para evitar trem de pulsos a 1/delta.
"""
import os, subprocess, json
import numpy as np
from scipy.signal import stft, butter, sosfiltfilt
from scipy.io import wavfile
import queda_ref as Q

OUT = os.path.join(os.path.dirname(__file__), "out"); os.makedirs(OUT, exist_ok=True)

def rosto(n=64):
    """Imagem procedural (não é foto de ninguém): anel, olhos, sorriso. 0..1, linha 0 = topo."""
    y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
    r = np.hypot(x, y)
    img = ((r > 0.78) & (r < 0.92)).astype(float)
    for ex in (-0.35, 0.35):
        img += (np.hypot(x - ex, y + 0.3) < 0.13)
    sorriso = (np.abs(np.hypot(x, y + 0.05) - 0.5) < 0.07) & (y > 0.15)
    img += sorriso
    return np.clip(img, 0, 1)

def tinta(img, fs, n1, m, f_lo, cols_por_s, seed=7, brilho="linear"):
    R, C = img.shape
    df = fs / n1
    k0 = int(round(f_lo / df))
    freqs = (k0 + m * np.arange(R)) * df            # linha r=0 -> f mais grave
    A = img[::-1, :]                                 # topo da imagem = agudo
    if brilho == "log":   A = np.where(A > 0, 10 ** (-(1 - A) * 3), 0.0)   # 60 dB de faixa
    elif brilho == "gama": A = A ** 2.2
    dur = C / cols_por_s
    n = int(dur * fs)
    t = np.arange(n) / fs
    # envelope por coluna: interpolação em cosseno elevado entre centros de coluna
    pos = t * cols_por_s - 0.5
    i0 = np.clip(np.floor(pos).astype(int), 0, C - 1); i1 = np.clip(i0 + 1, 0, C - 1)
    w = 0.5 - 0.5 * np.cos(np.pi * np.clip(pos - np.floor(pos), 0, 1))
    rng = np.random.default_rng(seed)
    ph = rng.uniform(0, 2 * np.pi, R)
    y = np.zeros(n)
    for r in range(R):
        env = (1 - w) * A[r, i0] + w * A[r, i1]
        y += env * np.sin(2 * np.pi * freqs[r] * t + ph[r])
    return y / np.sqrt(R), freqs, dur

def rolo_portador(fs, dur, L=1.0, e=0.8, seed=3):
    """Portador: rolos QUEDA planos de duração L repetidos, golpes = ruído com decaimento."""
    rng = np.random.default_rng(seed)
    n = int(dur * fs); x = np.zeros(n)
    golpe_n = int(0.06 * fs)
    env = np.exp(-np.arange(golpe_n) / (0.018 * fs))
    for t0 in np.arange(0, dur - L, L):
        for tn, v, _, _ in Q.molde_plano(e, L):
            i = int((t0 + tn * L) * fs)
            if i + golpe_n < n:
                x[i:i + golpe_n] += v * env * rng.standard_normal(golpe_n)
    return x

def banda_rms(x, fs, f_lo, f_hi, tau_s):
    sos = butter(4, [f_lo, f_hi], btype="band", fs=fs, output="sos")
    b = sosfiltfilt(sos, x)
    k = int(tau_s * fs)
    return np.sqrt(np.convolve(b * b, np.ones(k) / k, mode="same") + 1e-20)

def legivel(x, fs, n, freqs, dur, C, hop_frac=8):
    """Reconstrói a imagem a partir de |STFT_n|: magnitude interpolada nas frequências das
    linhas, média temporal por coluna. Retorna matriz R x C (linha 0 = grave)."""
    f, tt, Z = stft(x, fs=fs, window="hann", nperseg=n, noverlap=n - n // hop_frac, boundary=None)
    M = np.abs(Z)
    Mi = np.stack([np.interp(freqs, f, M[:, j]) for j in range(M.shape[1])], axis=1)
    out = np.zeros((len(freqs), C))
    edges = np.linspace(0, dur, C + 1)
    for c in range(C):
        sel = (tt >= edges[c]) & (tt < edges[c + 1])
        if sel.any(): out[:, c] = Mi[:, sel].mean(axis=1)
    return out

def rho(a, b):
    a = a.ravel() - a.mean(); b = b.ravel() - b.mean()
    return float(a @ b / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-20))

def codec(x, fs, args, ext):
    src = os.path.join(OUT, "_tmp.wav"); enc = os.path.join(OUT, "_tmp." + ext); dec = os.path.join(OUT, "_dec.wav")
    wavfile.write(src, fs, (x / np.max(np.abs(x)) * 0.9).astype(np.float32))
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", src] + args + [enc], check=True)
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", enc, "-ar", str(fs), dec], check=True)
    _, y = wavfile.read(dec); y = y.astype(float)
    if y.ndim > 1: y = y.mean(axis=1)
    # alinhar atraso do codificador por correlação cruzada
    k = 4096; c = np.correlate(y[:fs * 2], x[:fs * 2 - k], mode="valid"); lag = int(np.argmax(np.abs(c)))
    return y[lag:lag + len(x)] if len(y) - lag >= len(x) else np.pad(y[lag:], (0, len(x) - len(y) + lag))

if __name__ == "__main__":
    fs, N1, N2, m = 48000, 16384, 1024, 4
    img = rosto(64)
    ink, freqs, dur = tinta(img, fs, N1, m, 3000.0, cols_por_s=4.0)
    R, C = img.shape
    I = img[::-1, :]
    car = rolo_portador(fs, dur)
    res = {"fs": fs, "N1": N1, "N2": N2, "delta_Hz": m * fs / N1,
           "banda_Hz": [float(freqs[0]), float(freqs[-1])], "duracao_s": dur}
    # VÉU: nível da tinta relativo à energia do portador na banda (SMR alvo, dB)
    env_car = banda_rms(car, fs, freqs[0], freqs[-1], 0.25)
    ink_rms = np.sqrt(np.mean(ink ** 2))
    casos = {}
    for smr in (-24, -12, 0):
        g = env_car * 10 ** (smr / 20) / ink_rms
        g_lp = sosfiltfilt(butter(2, (m * fs / N1) / 4, fs=fs, output="sos"), g)   # fc <= delta/4
        mix = car + g_lp * ink
        r1 = rho(legivel(mix, fs, N1, freqs, dur, C), I)
        r2 = rho(legivel(mix, fs, N2, freqs, dur, C, hop_frac=4), I)
        casos[f"SMR{smr:+d}dB"] = {"rho_chave_N1": round(r1, 3), "rho_comum_N2": round(r2, 3)}
        if smr == -12: mix12, g12 = mix, g_lp
    r1s = rho(legivel(ink, fs, N1, freqs, dur, C), I); r2s = rho(legivel(ink, fs, N2, freqs, dur, C, 4), I)
    casos["tinta_sozinha"] = {"rho_chave_N1": round(r1s, 3), "rho_comum_N2": round(r2s, 3)}
    # robustez a codecs com perdas (SMR -12 dB)
    for nome, args, ext in [("mp3_320", ["-c:a", "libmp3lame", "-b:a", "320k"], "mp3"),
                            ("mp3_128", ["-c:a", "libmp3lame", "-b:a", "128k"], "mp3"),
                            ("aac_128", ["-c:a", "aac", "-b:a", "128k"], "m4a")]:
        y = codec(mix12, fs, args, ext)
        casos[f"SMR-12dB_{nome}"] = {"rho_chave_N1": round(rho(legivel(y, fs, N1, freqs, dur, C), I), 3)}
    res["casos"] = casos
    json.dump(res, open(os.path.join(OUT, "metricas.json"), "w"), indent=2, ensure_ascii=False)
    print(json.dumps(res, indent=2, ensure_ascii=False))
    wavfile.write(os.path.join(os.path.dirname(__file__), "out/tinta_demo.wav"), fs,
                  (mix12 / np.max(np.abs(mix12)) * 0.9).astype(np.float32))
    # figuras: chave vs comum
    import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
    fig, ax = plt.subplots(1, 2, figsize=(12, 4.5))
    for a, n, tit in [(ax[0], N2, f"Espectrograma comum (N={N2})"), (ax[1], N1, f"Com a chave (N={N1})")]:
        f, tt, Z = stft(mix12, fs=fs, window="hann", nperseg=n, noverlap=n - n // 8, boundary=None)
        sel = (f > freqs[0] - 150) & (f < freqs[-1] + 150)
        a.pcolormesh(tt, f[sel], 20 * np.log10(np.abs(Z[sel]) + 1e-9), shading="auto", cmap="magma")
        a.set_title(tit); a.set_xlabel("s"); a.set_ylabel("Hz")
    fig.suptitle("CIPHRA — tinta a SMR −12 dB sob rolos QUEDA (fs = 48 kHz, δ = 11,72 Hz)")
    fig.tight_layout(); fig.savefig(os.path.join(OUT, "chave_vs_comum.png"), dpi=110)
