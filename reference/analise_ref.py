#!/usr/bin/env python3
"""analise_ref.py — Legibilidade numa janela com a posição do relógio da imagem (plano 05-05, AC-2, ADR-028).

Generaliza tinta_ref.legivel / tinta_ref.rho, que ficam intocados (são o oráculo do AC-T4):
  * a coluna de cada quadro STFT vem da posição da imagem p (em colunas) na amostra do centro do quadro,
    não de t·c fixo: coluna = ⌊p⌋ (sem loop, 0 ≤ p < C) ou ⌊p mod C⌋ (loop, p ≥ 0) — o relógio do 05-03
    (ADR-026, tinta/Colunas.h envelopePosicao). Com p(n) = n·c/fs dá as mesmas colunas que tinta_ref.legivel
    (bordas linspace(0, dur, C+1)); gen_golden confere isso a cada geração;
  * quadro cujo centro cai fora do trecho (padding do fim) é ignorado;
  * rho só nas colunas com pelo menos um quadro (numa janela de 8 s nem todas passaram).

Margem de mascaramento: mascaramento_ref.nmr / movs, sem mudança. A estatística do medidor (ADR-028) está em
margem_medidor().
"""
import numpy as np
from scipy.signal import stft

import mascaramento_ref as MR


def colunas_de(pos, C, loop=False):
    """Coluna (int) por amostra a partir da posição p em colunas; −1 = fora da imagem."""
    pos = np.asarray(pos, dtype=np.float64)
    if loop:
        dentro = pos >= 0.0
        col = np.floor(pos - C * np.floor(pos / C)).astype(np.int64)
    else:
        dentro = (pos >= 0.0) & (pos < C)
        col = np.floor(np.where(dentro, pos, 0.0)).astype(np.int64)
    col = np.clip(col, 0, C - 1)
    return np.where(dentro, col, -1)


def legivel_pos(x, fs, n, freqs, pos, C, loop=False, hop_frac=8):
    """|STFT_n| (Hann, como tinta_ref.legivel) interpolada nas linhas e média por coluna; coluna pelo relógio.

    Devolve (L, conta): L é R × C (linha 0 = grave), conta é o número de quadros por coluna."""
    f, tt, Z = stft(x, fs=fs, window="hann", nperseg=n, noverlap=n - n // hop_frac, boundary=None)
    M = np.abs(Z)
    hop = n - (n - n // hop_frac)
    centros = n // 2 + np.arange(M.shape[1]) * hop      # tt·fs (scipy: tt = (n/2 + j·hop)/fs)
    if not np.allclose(centros / fs, tt):
        raise SystemExit("analise_ref.legivel_pos: centros dos quadros não batem com o scipy")
    cols = colunas_de(pos, C, loop)
    R = len(freqs)
    soma = np.zeros((R, C))
    conta = np.zeros(C, dtype=np.int64)
    for j in range(M.shape[1]):
        c = centros[j]
        if c >= len(pos) or cols[c] < 0:
            continue
        soma[:, cols[c]] += np.interp(freqs, f, M[:, j])
        conta[cols[c]] += 1
    L = np.where(conta[None, :] > 0, soma / np.maximum(conta, 1)[None, :], 0.0)
    return L, conta


def rho_presentes(L, I, conta):
    """tinta_ref.rho restrito às colunas com conta > 0 (todas presentes → igual a tinta_ref.rho)."""
    sel = conta > 0
    a = L[:, sel].ravel(); b = I[:, sel].ravel()
    a = a - a.mean(); b = b - b.mean()
    return float(a @ b / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-20))


def margem_medidor(ref, teste, lp_db=MR.LP_PADRAO):
    """Números do medidor (ADR-028): por variante, Margem p5 = percentil 5 de −NMR_max por quadro (dB; positivo =
    abaixo do limiar) e fração de quadros perturbados (NMR_max > 1,5 dB, Kabal eq. 118); a pior das variantes M e C
    (menor p5, maior fração), como o AC-E1a toma a pior variante. None se não há quadro dentro da borda dos dados."""
    r = MR.nmr(ref, teste, lp_db)
    out = {}
    for v in ("M", "C"):
        if r[v].shape[0] == 0:
            return None
        nmax_db = 10.0 * np.log10(np.max(r[v], axis=1))
        out[v] = {"p5_db": float(np.percentile(-nmax_db, 5)),
                  "fracao": float(np.mean(nmax_db > MR.LIMIAR_PERTURBADO_DB))}
    out["pior"] = {"p5_db": min(out["M"]["p5_db"], out["C"]["p5_db"]),
                   "fracao": max(out["M"]["fracao"], out["C"]["fracao"])}
    out["n_quadros"] = int(r["n_quadros"])
    return out
