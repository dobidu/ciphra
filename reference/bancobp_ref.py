#!/usr/bin/env python3
"""bancobp_ref.py — oráculo do banco de passa-bandas da TINTA e do modo Entalhe. Plano 04-01.

O C++ usa SVF TPT (base 10 §5; Zavalishin cap. 4, Simper) com a saída BP normalizada k·v1. A função de
transferência desse filtro é a bilinear, com pré-distorção na frequência central f_r, do protótipo
analógico normalizado
    H(s) = k·s / (s² + k·s + 1),   k = 1/Q = B/f_r   (Q = f_r/B, como gravura_ref.banco_bp).
Com g = tan(π·f_r/fs) e s = (1/g)·(1 − z⁻¹)/(1 + z⁻¹):
    b = [k·g, 0, −k·g]/a0,   a = [1, 2(g² − 1)/a0, (1 − k·g + g²)/a0],   a0 = 1 + k·g + g².
Ganho 1 em f_r. O oráculo realiza o biquad por scipy.signal.sosfilt (double); o C++, pela estrutura
TPT. Mesma H(z), realizações diferentes: a diferença é só de arredondamento.

gravura_ref.banco_bp usa scipy.signal.iirpeak (projeto com a banda pré-distorcida, não o centro); a
diferença para este oráculo é medida e registrada (plano 04-01, AC-1), não é critério.

Entalhe (SPEC §4.4): y = x − Σ_r E_r(t)·BP_r(x), E_r = envelope de coluna de gravura_ref.env_colunas.

Substituição (SPEC §4.4; plano 04-02): y = x − Σ_r BP_r(x) + √2·Ē·Σ_r E_r·sin(2π·f_r·t + φ_r), com
Ē = √(LP{(1/R)·Σ_r BP_r²} + 1e-20) e LP = Butterworth de 2.ª ordem com corte δ/4 (δ = f_1 − f_0), como
gravura_ref/varredura_ref. A referência filtra com sosfiltfilt (fase zero, não causal, irrealizável no
audio thread); aqui o padrão é causal (sosfilt, o mesmo filtro só no sentido direto). Ver plano 04-02.
"""
import numpy as np
from scipy.signal import butter, sosfilt, sosfiltfilt


def sos_bp(f0, B, fs):
    k = B / f0
    g = np.tan(np.pi * f0 / fs)
    a0 = 1.0 + k * g + g * g
    return np.array([[k * g / a0, 0.0, -k * g / a0, 1.0, 2.0 * (g * g - 1.0) / a0, (1.0 - k * g + g * g) / a0]])


def banco_bp(x, fs, freqs, B):
    x = np.asarray(x, dtype=np.float64)
    return np.stack([sosfilt(sos_bp(f, B, fs), x) for f in freqs])


def env_colunas(img_rows, n, fs, cols_por_s):
    """Igual a gravura_ref.env_colunas (cosseno elevado exato por amostra)."""
    R, C = img_rows.shape
    t = np.arange(n) / fs
    pos = t * cols_por_s - 0.5
    i0 = np.clip(np.floor(pos).astype(int), 0, C - 1)
    i1 = np.clip(i0 + 1, 0, C - 1)
    w = 0.5 - 0.5 * np.cos(np.pi * np.clip(pos - np.floor(pos), 0, 1))
    return (1 - w) * img_rows[:, i0] + w * img_rows[:, i1]


def entalhe(x, fs, freqs, B, img_rows, cols_por_s):
    x = np.asarray(x, dtype=np.float64)
    bp = banco_bp(x, fs, freqs, B)
    E = env_colunas(img_rows, x.size, fs, cols_por_s)
    return x - np.sum(E * bp, axis=0)


def fases_schroeder(R):
    """ADR-017 (plano 04-03): φ_r = −π·r(r−1)/R mod 2π (FONTES "Fases de Schroeder")."""
    r = np.arange(R)
    return np.mod(-np.pi * r * (r - 1) / R, 2 * np.pi)


def sos_lp_envelope(freqs, fs):
    """LP do envelope da Substituição: butter(2, δ/4) (gravura_ref, varredura_ref: df·m/4 = δ/4)."""
    delta = float(freqs[1] - freqs[0])
    return butter(2, delta / 4.0, fs=fs, output="sos")


def substituicao(x, fs, freqs, B, img_rows, cols_por_s, fases, causal=True, devolver_env=False):
    x = np.asarray(x, dtype=np.float64)
    R = len(freqs)
    bp = banco_bp(x, fs, freqs, B)
    E = env_colunas(img_rows, x.size, fs, cols_por_s)
    p = np.sum(bp ** 2, axis=0) / R
    sos = sos_lp_envelope(freqs, fs)
    lp = sosfilt(sos, p) if causal else sosfiltfilt(sos, p)
    env = np.sqrt(lp.clip(0) + 1e-20)
    t = np.arange(x.size) / fs
    ink = np.zeros(x.size)
    for r in range(R):
        ink += E[r] * np.sin(2 * np.pi * freqs[r] * t + fases[r])
    y = x - np.sum(bp, axis=0) + np.sqrt(2) * env * ink
    return (y, env) if devolver_env else y


if __name__ == "__main__":
    import tinta_ref as T
    from scipy.signal import iirpeak, sosfreqz, tf2sos
    fs, N1, m = 48000, 16384, 4
    df = fs / N1
    k0 = int(round(3000 / df))
    freqs = (k0 + m * np.arange(64)) * df
    for B in (1.0, 4.0, m * df / 2):
        pior = -np.inf
        for f in (freqs[0], freqs[-1]):
            w, h = sosfreqz(sos_bp(f, B, fs), worN=[f], fs=fs)
            b, a = iirpeak(f, Q=f / B, fs=fs)
            x = np.random.default_rng(1).standard_normal(fs)
            d = sosfilt(sos_bp(f, B, fs), x) - sosfilt(tf2sos(b, a), x)
            ref = sosfilt(sos_bp(f, B, fs), x)
            pior = max(pior, 20 * np.log10(np.sqrt(np.mean(d ** 2)) / np.sqrt(np.mean(ref ** 2))))
            print(f"B {B:.3f} f {f:.2f}: |H(f)| = {abs(h[0]):.12f}")
        print(f"B {B:.3f}: diferença para iirpeak (pior linha) = {pior:.1f} dB")
