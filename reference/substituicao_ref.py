#!/usr/bin/env python3
"""substituicao_ref.py — métricas do modo Substituição (SPEC §4.4, §4.5; plano 04-02). Só medição.

Grava reference/out/metricas_substituicao.json com:
  AC-T4  ρ₁ (N1), ρ₂ (N2) e ΔE na banda para Ē filtfilt (como gravura_ref/varredura_ref) e Ē causal
         (bancobp_ref.substituicao, o que o C++ realiza). Desde o plano 04-03 (ADR-017) o caso principal
         ("AC-T4_causal") usa fases de Schroeder; as fases de semente ficam em "AC-T4_causal_fases_semente". ΔE por dois métodos:
           - "filtfilt_butter4": Butterworth de 4.ª ordem [f_0 − 20, f_{R−1} + 20] por sosfiltfilt (gravura_ref);
           - "fft_bins": Σ|X_k|² nos bins da mesma faixa, FFT do sinal inteiro com zero-padding até 2^21
             (o critério do teste C++, sem filtro de fase zero).
  AC-T6  ρ₁ depois de MP3 128k e AAC 128k (tinta_ref.codec, ffmpeg) sobre a Substituição causal.
  Schroeder  ρ₂ (e ρ₁) com fases φ_r = −π·r(r−1)/R (FONTES "Fases de Schroeder"; 02-02) sob o mesmo portador.

Portador: tinta_ref.rolo_portador(48000, 32) em float32 (o mesmo arquivo tinta_portador_0a32s.f32 que o C++ lê).
"""
import json
import os
import sys

import numpy as np
from scipy.signal import butter, sosfiltfilt

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import bancobp_ref as BB  # noqa: E402
import tinta_ref as T  # noqa: E402

FS, N1, N2, M, B, CPS, F_LO, SEMENTE = 48000, 16384, 1024, 4, 4.0, 2.0, 3000.0, 7
NFFT_BANDA = 1 << 21


def delta_e_fft(y, car, f_lo, f_hi, fs):
    Y = np.fft.rfft(y, NFFT_BANDA)
    X = np.fft.rfft(car, NFFT_BANDA)
    f = np.arange(Y.size) * fs / NFFT_BANDA
    sel = (f >= f_lo) & (f <= f_hi)
    return float(10 * np.log10(np.sum(np.abs(Y[sel]) ** 2) / np.sum(np.abs(X[sel]) ** 2)))


def main():
    img = T.rosto(64)
    I = img[::-1, :]
    R, C = I.shape
    df = FS / N1
    freqs = (int(round(F_LO / df)) + M * np.arange(R)) * df
    dur = C / CPS
    n = int(dur * FS)
    car = T.rolo_portador(FS, dur)[:n].astype("<f4").astype(np.float64)
    fases = np.random.default_rng(SEMENTE).uniform(0, 2 * np.pi, R)
    f_lo, f_hi = freqs[0] - 20, freqs[-1] + 20
    sos_band = butter(4, [f_lo, f_hi], btype="band", fs=FS, output="sos")
    p_car_band = np.mean(sosfiltfilt(sos_band, car) ** 2)

    def metricas(y):
        r1 = T.rho(T.legivel(y, FS, N1, freqs, dur, C), I)
        r2 = T.rho(T.legivel(y, FS, N2, freqs, dur, C, 4), I)
        de_ff = 10 * np.log10(np.mean(sosfiltfilt(sos_band, y) ** 2) / p_car_band)
        return {"rho_chave_N1": r1, "rho_comum_N2": r2, "delta_energia_banda_dB": {
            "filtfilt_butter4": float(de_ff), "fft_bins": delta_e_fft(y, car, f_lo, f_hi, FS)}}

    res = {"params": {"fs": FS, "N1": N1, "N2": N2, "m": M, "B": B, "cols_por_s": CPS, "R": int(R), "dur_s": dur,
                      "banda_Hz": [float(f_lo), float(f_hi)], "nfft_banda": NFFT_BANDA,
                      "fases": f"default_rng({SEMENTE}).uniform(0, 2π, R)"}}
    fases_sch = BB.fases_schroeder(R)
    res["params"]["fases"] = "bancobp_ref.fases_schroeder(R) (ADR-017); semente: " + res["params"]["fases"]
    y_ff = BB.substituicao(car, FS, freqs, B, I, CPS, fases_sch, causal=False)
    res["AC-T4_filtfilt"] = metricas(y_ff)
    y_c = BB.substituicao(car, FS, freqs, B, I, CPS, fases_sch, causal=True)
    res["AC-T4_causal"] = metricas(y_c)
    res["AC-T4_causal_fases_semente"] = metricas(BB.substituicao(car, FS, freqs, B, I, CPS, fases, causal=True))

    for cod, args, ext in [("mp3_128k", ["-c:a", "libmp3lame", "-b:a", "128k"], "mp3"),
                           ("aac_128k", ["-c:a", "aac", "-b:a", "128k"], "m4a")]:
        yc = T.codec(y_c, FS, args, ext)
        r1 = T.rho(T.legivel(yc, FS, N1, freqs, dur, C), I)
        res[f"AC-T6_{cod}"] = {"rho_chave_N1": r1, "queda_rho1": res["AC-T4_causal"]["rho_chave_N1"] - r1}

    os.makedirs(T.OUT, exist_ok=True)
    with open(os.path.join(T.OUT, "metricas_substituicao.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=2, ensure_ascii=False)
        f.write("\n")
    print(json.dumps(res, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
