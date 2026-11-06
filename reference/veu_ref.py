#!/usr/bin/env python3
"""veu_ref.py — oráculo causal do VÉU e do PINCEL no modo Positivo (SPEC §4.3, §4.4; ADR-018; plano 04-03).

Positivo com VÉU:  y = x + G·tinta,  tinta = tinta_ref.tinta(...) (já com 1/√R),
    G   = env·10^(SMR/20)/RMS_tinta
    env = (1 − p)·E_lento + p·E_rápido                      (PINCEL p ∈ [0, 1])
    E_* = √max(LP_*{(BP(x))²}, 0)
    BP  = butter(4, [f_0, f_{R−1}], 'band') por sosfilt (causal)
    LP_rápido = butter(2, δ/4) (SPEC §4.3), LP_lento = butter(2, 0,1 Hz) [recomendação, ADR-018], ambos sosfilt.
RMS_tinta: média analítica de Σ_r env_r²/(2R) ao longo da imagem (envelope em cosseno elevado de
tinta_ref.tinta), independente de c: (3/8)(a² + b²) + (1/4)·a·b por transição, mais as meias colunas das
pontas. A referência (tinta_ref.__main__) usa a média numérica do render e filtros não causais
(banda_rms com filtfilt e média móvel centrada, LP filtfilt): irrealizáveis no audio thread.

Uso: python3 reference/veu_ref.py  → out/metricas_veu.json
"""
import json
import os
import sys

import numpy as np
from scipy.signal import butter, sosfilt

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import tinta_ref as T  # noqa: E402

FC_LENTO = 0.1  # Hz, ADR-018 [recomendação]


def rms_tinta_analitico(A):
    """A: R × C (linha 0 = grave), amplitudes já com o brilho. RMS de Σ_r env_r·sin(·)/√R."""
    A = np.asarray(A, dtype=np.float64)
    R, C = A.shape
    a, b = A[:, :-1], A[:, 1:]
    soma = 0.5 * A[:, 0] ** 2 + 0.5 * A[:, -1] ** 2 + np.sum(0.375 * (a ** 2 + b ** 2) + 0.25 * a * b, axis=1)
    media_env2 = soma / C
    return float(np.sqrt(np.sum(media_env2) / (2 * R)))


def sos_detector(freqs, fs):
    return butter(4, [freqs[0], freqs[-1]], btype="band", fs=fs, output="sos")


def envelopes(x, fs, freqs):
    delta = float(freqs[1] - freqs[0])
    pot = sosfilt(sos_detector(freqs, fs), np.asarray(x, dtype=np.float64)) ** 2
    e_rap = np.sqrt(np.clip(sosfilt(butter(2, delta / 4, fs=fs, output="sos"), pot), 0, None))
    e_len = np.sqrt(np.clip(sosfilt(butter(2, FC_LENTO, fs=fs, output="sos"), pot), 0, None))
    return e_rap, e_len


def positivo_veu(x, fs, freqs, tinta, A, smr_db, p):
    e_rap, e_len = envelopes(x, fs, freqs)
    env = (1 - p) * e_len + p * e_rap
    G = env * 10 ** (smr_db / 20) / rms_tinta_analitico(A)
    return np.asarray(x, dtype=np.float64) + G * tinta


def main():
    fs, N1, N2, m = 48000, 16384, 1024, 4
    img = T.rosto(64)
    R, C = img.shape
    I = img[::-1, :]
    car32 = T.rolo_portador(fs, 32.0).astype("<f4").astype(np.float64)
    res = {"params": {"fs": fs, "N1": N1, "N2": N2, "m": m, "fc_lento_Hz": FC_LENTO,
                      "detector": "butter(4, [f_0, f_{R-1}], band), sosfilt", "lp_rapido": "butter(2, δ/4)",
                      "portador": "rolo_portador(48000, 32) em float32, recortado"}}
    for cps in (4.0, 2.0):
        tinta, freqs, dur = T.tinta(img, fs, N1, m, 3000.0, cols_por_s=cps)
        n = tinta.size
        x = car32[:n]
        rms_num = float(np.sqrt(np.mean(tinta ** 2)))
        rms_an = rms_tinta_analitico(I)
        res[f"rms_tinta_c{cps:g}"] = {"analitico": rms_an, "numerico": rms_num, "dif_relativa": rms_an / rms_num - 1}
        for smr in (-24, -12, 0):
            for p in (0.0, 0.5, 1.0):
                y = positivo_veu(x, fs, freqs, tinta, I, smr, p)
                res[f"c{cps:g}_SMR{smr:+d}_p{p:g}"] = {
                    "rho_chave_N1": T.rho(T.legivel(y, fs, N1, freqs, dur, C), I),
                    "rho_comum_N2": T.rho(T.legivel(y, fs, N2, freqs, dur, C, 4), I)}
    os.makedirs(T.OUT, exist_ok=True)
    with open(os.path.join(T.OUT, "metricas_veu.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=2, ensure_ascii=False)
        f.write("\n")
    print(json.dumps(res, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
