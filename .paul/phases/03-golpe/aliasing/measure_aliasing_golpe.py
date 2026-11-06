#!/usr/bin/env python3
"""Medição de aliasing da leitura Hermite do GOLPE (plano 03-01, tarefa 3; skill aliasing-auditor).
Uso: python measure_aliasing_golpe.py <caminho de reference/>  (lê golpe_ref.py sem alterar)
A) tons: SAR e maior alias abaixo de 2 kHz (A2k), Blackman-Harris, banda 20 Hz–20 kHz.
B) portador real: amostra de teste do golden vs leitura quase ideal (sinc janelado Kaiser, 512 taps,
   corte min(1, 1/ρ)·fs_a/2, ρ = 2^(c/1200)), erro na banda audível.
"""
import sys, numpy as np
from scipy.signal.windows import blackmanharris, kaiser
sys.path.insert(0, sys.argv[1]); import golpe_ref as G

def ler(x, fsa, fs, cents, n):
    return G.voz(x, fsa, fs, cents, 0.0, 0.0, 1.0, n)

def espectro(y, fs):
    w = blackmanharris(y.size); Y = np.abs(np.fft.rfft(y * w)) / (np.sum(w) / 2)  # seno de pico 1 → 1
    return np.fft.rfftfreq(y.size, 1 / fs), Y

def tons():
    linhas = []
    for fsa, fs in ((48000, 48000), (44100, 48000), (48000, 44100)):
        for cents in (0, 30, 100, -100, 1200, -1200, 2400, -2400):
            for f0 in (1000, 2000, 5000, 10000, 15000, 19000):
                if f0 >= fsa / 2: continue
                ns = int(1.2 * fsa); x = np.sin(2 * np.pi * f0 * np.arange(ns) / fsa).astype(np.float32)
                fe = f0 * 2 ** (cents / 1200)
                nout = int(ns / G.razao(cents, fsa, fs)) - 8
                y = ler(x, fsa, fs, cents, nout)
                a, b = int(0.05 * fs), min(nout - int(0.05 * fs), int(0.05 * fs) + 32768)
                f, Y = espectro(y[a:b], fs)
                banda = (f >= 20) & (f <= 20000)
                sinal = np.abs(f - fe) <= 8 * fs / (b - a)
                ps = np.sum(Y[banda & sinal] ** 2); pa = np.sum(Y[banda & ~sinal] ** 2)
                sar = 10 * np.log10(ps / pa) if fe < min(fs / 2, 20000) and pa > 0 else (np.inf if pa == 0 else -np.inf)
                m2 = (f < 2000) & (f >= 20) & ~sinal
                a2k = 20 * np.log10(max(Y[m2].max(), 1e-12))
                pico = 20 * np.log10(max(Y[banda & ~sinal].max(), 1e-12))
                n90 = int(np.sum((Y[banda & ~sinal] > 10 ** (-90 / 20)) & (np.r_[0, np.diff(Y[banda & ~sinal])] > 0)))
                ganho = 10 * np.log10(max(ps, 1e-30))  # nível do tom na saída (0 dB = sem perda)
                linhas.append((fsa, fs, cents, f0, fe, sar, pico, a2k, n90, ganho))
    return linhas

def sinc_ideal(x, fsa, fs, cents, n, taps=512):
    r = G.razao(cents, fsa, fs); rho = 2 ** (cents / 1200)
    corte = min(1.0, 1.0 / rho) * 0.5 * min(1.0, fs * rho / fsa if False else 1.0)
    corte = min(1.0, fs / (fsa * r)) * 0.5     # em ciclos por amostra da fonte: min(fs_a, fs/r... )/2
    xp = np.concatenate([np.zeros(taps), x.astype(float), np.zeros(taps)])
    p = np.arange(n) * r; i = np.floor(p).astype(int); eta = p - i
    k = np.arange(-taps // 2 + 1, taps // 2 + 1)
    t = k[None, :] - eta[:, None]
    h = 2 * corte * np.sinc(2 * corte * t) * kaiser(taps, 10.0)[None, :]
    idx = i[:, None] + k[None, :] + taps
    ok = (idx >= 0) & (idx < xp.size)
    return np.sum(np.where(ok, xp[np.clip(idx, 0, xp.size - 1)], 0) * h, axis=1)

def portador():
    linhas = []
    for fsa, fs in ((48000, 48000), (44100, 48000), (48000, 44100)):
        x = G.amostra_teste(fsa)
        for cents in (0, 30, 100, -100, 1200, -1200, 2400, -2400):
            r = G.razao(cents, fsa, fs); n = int(x.size / r)
            yh = ler(x, fsa, fs, cents, n); yi = sinc_ideal(x, fsa, fs, cents, n)
            e = yh - yi
            f, E = espectro(e, fs); _, Yi = espectro(yi, fs)
            banda = (f >= 20) & (f <= 20000)
            snr = 10 * np.log10(np.sum(Yi[banda] ** 2) / np.sum(E[banda] ** 2))
            m2 = banda & (f < 2000)
            snr2k = 10 * np.log10(np.sum(Yi[m2] ** 2) / max(np.sum(E[m2] ** 2), 1e-30))
            linhas.append((fsa, fs, cents, r, snr, snr2k))
    return linhas

if __name__ == "__main__":
    print("A) tons: fsa fs cents f0 fe SAR_dB pico_alias_dBFS A2k_dBFS n>-90 ganho_tom_dB")
    for l in tons(): print("A", *[f"{v:.1f}" if isinstance(v, float) else v for v in l])
    print("B) portador: fsa fs cents r SNR_banda_dB SNR_<2k_dB")
    for l in portador(): print("B", *[f"{v:.4f}" if isinstance(v, float) else v for v in l])
