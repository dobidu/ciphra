#!/usr/bin/env python3
"""relogio_ref.py — tempo da tinta (ADR-026, plano 05-03): envelope pela posição da imagem e ganho de tinta w.

Posição p (em colunas) por amostra, dada (relógio externo) ou integrada de c (relógio interno). Envelope de coluna:
    pos = p − 0,5; dentro da imagem 0 ≤ p < C (com loop: p ≥ 0, tomada mod C, transição C−1 → 0 em cosseno elevado);
    sem loop, bordas presas como em bancobp_ref.env_colunas.
Ganho de tinta: y = x + w·(molhado − x); w vai a alvo = [p dentro] por rampa linear de 50 ms (sem trocas pendentes).
O molhado é a Substituição causal (bancobp_ref.substituicao) com o envelope acima; Ē e os BP rodam sempre.
"""
import numpy as np

import bancobp_ref as BB

RAMPA_FORA_S = 0.05  # ADR-026


def env_posicao(I, p, loop):
    """Envelope (R × n) e máscara 'dentro' (n) para posições p (colunas)."""
    R, C = I.shape
    p = np.asarray(p, dtype=np.float64)
    dentro = (p >= 0) & (loop | (p < C))
    E = np.empty((R, p.size))
    if loop:
        pl = np.where(p >= 0, p - C * np.floor(p / C), p)
        pos = pl - 0.5
        fl = np.floor(pos)
        frac = pos - fl
        k = fl.astype(int)
        lp = p >= 0
        i0 = np.where(lp, (k + C) % C, np.clip(k, 0, C - 1))
        i1 = np.where(lp, (k + 1) % C, np.clip(k + 1, 0, C - 1))
        frac = np.where(lp, frac, np.clip(frac, 0, 1))
        # p < 0 com loop: bordas presas (como sem loop)
        i0 = np.where(lp, i0, np.clip(np.floor(p - 0.5), 0, C - 1).astype(int))
        i1 = np.where(lp, i1, np.minimum(i0 + 1, C - 1))
    else:
        pos = p - 0.5
        fl = np.floor(pos)
        i0 = np.clip(fl, 0, C - 1).astype(int)
        i1 = np.minimum(i0 + 1, C - 1)
        frac = np.clip(pos - fl, 0, 1)
    w = 0.5 - 0.5 * np.cos(np.pi * frac)
    E[:] = (1 - w) * I[:, i0] + w * I[:, i1]
    return E, dentro


def substituicao_posicao(x, fs, freqs, B, E, fases):
    """bancobp_ref.substituicao causal com o envelope E (R × n) dado."""
    x = np.asarray(x, dtype=np.float64)
    R = len(freqs)
    bp = BB.banco_bp(x, fs, freqs, B)
    from scipy.signal import sosfilt
    lp = sosfilt(BB.sos_lp_envelope(freqs, fs), np.sum(bp ** 2, axis=0) / R)
    env = np.sqrt(np.clip(lp, 0, None) + 1e-20)
    t = np.arange(x.size) / fs
    ink = np.zeros(x.size)
    for r in range(R):
        ink += E[r] * np.sin(2 * np.pi * freqs[r] * t + fases[r])
    return x - np.sum(bp, axis=0) + np.sqrt(2) * env * ink


def rampa_w(dentro, fs):
    """w[n] com alvo dentro[n] e passo 1/round(0,05·fs) por amostra; w[−1] = dentro[0] (ADR-026)."""
    passo = 1.0 / max(1, int(round(RAMPA_FORA_S * fs)))
    w = np.empty(dentro.size)
    wa = 1.0 if dentro[0] else 0.0
    for n, d in enumerate(dentro):
        alvo = 1.0 if d else 0.0
        wa = min(alvo, wa + passo) if wa < alvo else max(alvo, wa - passo)
        w[n] = wa
    return w


def com_tinta(x, fs, freqs, B, I, p, loop, fases):
    E, dentro = env_posicao(I, p, loop)
    m = substituicao_posicao(x, fs, freqs, B, E, fases)
    w = rampa_w(dentro, fs)
    return x + w * (m - x), w
