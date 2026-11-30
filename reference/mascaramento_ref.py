#!/usr/bin/env python3
"""Margem de mascaramento (VOCABULARIO v1.1, ADR-020): NMR do modelo FFT do PEAQ básico.

Oráculo do plano 04-07 (AC-E1a). Reimplementação própria, em double, a partir de
Kabal, "An Examination and Interpretation of ITU-R BS.1387: PEAQ", McGill TSP Lab,
v2, 2003-12-08 (FONTES, "Mascaramento (plano 04-07)"). Só o caminho até a NMR:
sem ODG, sem rede neural, sem as outras MOVs. Nenhum código de terceiros copiado
(GstPEAQ e PQevalAudio servem só de comparação numérica / leitura).

Margem de mascaramento = −NMR (dB), por banda e por quadro. Duas variantes de ruído:
  M  diferença de magnitudes ponderadas (a do PEAQ, Kabal eq. 115);
  C  espectro ponderado de (teste − referência) no mesmo quadro (descarta menos: mantém a fase).
O AC-E1a usa a pior das duas (PLAN do 04-07).

Uso:
  mascaramento_ref.py --autoteste
  mascaramento_ref.py --pares DIR [--ganho-db G] [--saida JSON]
    DIR contém {par}_puro.wav e {par}_tinta.wav (par1..par4, treino); o controle negativo
    é par1_puro × par1_puro.
"""
import argparse
import hashlib
import json
import os
import sys

import numpy as np
from scipy.io import wavfile

VERSAO = "04-07.1"

FS = 48000.0
NF = 2048                     # Kabal §2.1: quadros de 2048, avanço de 1024
PASSO = NF // 2
LP_PADRAO = 92.0              # Kabal §2.4: SPL de um seno em escala cheia, na falta de outra informação
GAMMA_FC = 0.8497             # Kabal §2.4: γ(f_c) para o seno de teste de 1019,5 Hz
F_L, F_U, DZ = 80.0, 18000.0, 0.25   # Kabal §2.6: versão Básica, Δz = 1/4 Bark
E_MIN = 1e-12                 # Kabal eq. 16
TAU_100, TAU_MIN = 0.030, 0.008      # Kabal §2.9.1, eq. 32
LIMIAR_PERTURBADO_DB = 1.5    # Kabal eq. 118 e texto seguinte (RelDistFrames_B)


# ---------------------------------------------------------------- escala Bark e bandas
def bark(f):                  # Kabal eq. 9
    return 7.0 * np.arcsinh(f / 650.0)


def bark_inv(z):              # Kabal eq. 10
    return 650.0 * np.sinh(z / 7.0)


def bandas():
    """Bordas e centros das bandas da versão Básica (Kabal eqs. 11–12).

    Interpretação: o centro em Bark é a média das bordas. Kabal imprime a diferença
    dividida por 2, o que daria a meia-largura e não um centro; os centros plotados
    nas Figs. 2, 5 e 12 só batem com a média."""
    zl0, zu0 = bark(F_L), bark(F_U)
    n = int(np.ceil((zu0 - zl0) / DZ))
    i = np.arange(n)
    zl = zl0 + i * DZ
    zu = np.minimum(zl0 + (i + 1) * DZ, zu0)
    zc = 0.5 * (zl + zu)
    return bark_inv(zl), bark_inv(zc), bark_inv(zu)


FL, FC, FU = bandas()
NC = len(FC)                  # 109 na versão Básica (Kabal §2.6)


def matriz_agrupamento():
    """U[i, k]: fração do bin k (largura Fs/NF centrada em k·Fs/NF) dentro da banda i (Kabal eq. 13)."""
    k = np.arange(NF // 2 + 1)
    df = FS / NF
    lo = (k - 0.5) * df
    hi = (k + 0.5) * df
    u = np.minimum(FU[:, None], hi[None, :]) - np.maximum(FL[:, None], lo[None, :])
    return np.maximum(u, 0.0) / df


U = matriz_agrupamento()


# ---------------------------------------------------------------- orelha e calibração
def peso_orelha():
    """W[k] linear da orelha externa e média (Kabal eqs. 6–7); W[0] = 0."""
    f = np.arange(NF // 2 + 1) * FS / NF
    w = np.zeros_like(f)
    fk = f[1:] / 1000.0
    adb = -2.184 * fk ** -0.8 + 6.5 * np.exp(-0.6 * (fk - 3.3) ** 2) - 0.001 * fk ** 3.6
    w[1:] = 10.0 ** (adb / 20.0)
    return w


W = peso_orelha()
JANELA = np.sqrt(8.0 / 3.0) * 0.5 * (1.0 - np.cos(2.0 * np.pi * np.arange(NF) / (NF - 1)))  # Kabal eqs. 1, 3


def ganho_gl(lp_db, amax=1.0):
    """Fator de escala de loudness G_L (Kabal eq. 5): o radical cobre só 3/8, multiplicado por N_F.

    Conferência: com A_max = 32768 dá 3,504, o valor citado por Kabal (§2.4); o autoteste confere
    que o seno de calibração dá 92 dB SPL."""
    return 10.0 ** (lp_db / 20.0) / (GAMMA_FC * amax / 4.0 * (NF - 1)) * np.sqrt(3.0 / 8.0) * NF


def dft_quadros(x, n_quadros):
    """X[k] por quadro com a janela de Kabal e a escala 1/NF (Kabal eq. 4), quadros a partir da amostra 0."""
    pad = np.zeros(max(n_quadros * PASSO + NF, len(x)))
    pad[: len(x)] = x
    idx = np.arange(n_quadros)[:, None] * PASSO + np.arange(NF)[None, :]
    return np.fft.rfft(pad[idx] * JANELA[None, :], axis=1) / NF


# ---------------------------------------------------------------- padrões de excitação
EIN = 10.0 ** (1.456 * (FC / 1000.0) ** -0.8 / 10.0)   # ruído interno (Kabal eqs. 17–18)


def _espalhamento_normalizado(e):
    """Matriz S(i, l, E[l]) normalizada por A(l, E) (Kabal eqs. 21–22), para um vetor E de um quadro."""
    i = np.arange(NC)[:, None]
    l = np.arange(NC)[None, :]
    d = (i - l) * DZ
    inf_ = 27.0 * d                                                   # i ≤ l
    sup = (-24.0 - 230.0 / FC[None, :] + 2.0 * np.log10(e[None, :])) * d   # i ≥ l
    sdb = np.where(i <= l, inf_, sup)
    s = 10.0 ** (sdb / 10.0)
    return s / s.sum(axis=0, keepdims=True)          # A(l, E) = soma em i (área unitária por l)


_BS = (np.sum(_espalhamento_normalizado(np.ones(NC)) ** 0.4, axis=1)) ** (1.0 / 0.4)   # Kabal eq. 20 (E0 = 1)


def excitacao(eb):
    """Padrões de excitação a partir das energias por banda Eb[n, i] (quadros × bandas).

    Pitch pattern E = Eb + EIN (eq. 17), espalhamento em frequência com a soma de potência
    0,4 (eqs. 19–20), espalhamento no tempo por 1.ª ordem com seguidor de subida (eqs. 30–33)."""
    e = eb + EIN[None, :]
    es = np.empty_like(e)
    for n in range(e.shape[0]):
        s = _espalhamento_normalizado(e[n])
        es[n] = (np.sum((e[n][None, :] * s) ** 0.4, axis=1)) ** (1.0 / 0.4) / _BS
    fss = FS / PASSO                                  # eq. 29
    tau = TAU_MIN + 100.0 / FC * (TAU_100 - TAU_MIN)  # eq. 32
    alfa = np.exp(-1.0 / (fss * tau))                 # eq. 33
    ef = np.zeros(NC)                                 # condição inicial E_f[i, −1] = 0 (Kabal §2.9)
    et = np.empty_like(es)
    for n in range(es.shape[0]):
        ef = alfa * ef + (1.0 - alfa) * es[n]
        et[n] = np.maximum(ef, es[n])                 # eq. 30
    return et


def g_mascara():
    """g_m[k] = 10^(−m_dB[k]/10), com m_dB = 3 dB até 12 Bark acima de z_L e 0,25·k·Δz depois (Kabal eqs. 112, 114)."""
    k = np.arange(NC)
    mdb = np.where(k <= 12.0 / DZ, 3.0, 0.25 * k * DZ)
    return 10.0 ** (-mdb / 10.0)


GM = g_mascara()


# ---------------------------------------------------------------- borda dos dados
def borda_dados(x, amax=1.0):
    """Primeira e última amostra com média de |x| em 5 amostras acima de 40/32768·Amax (Kabal §5.1, eq. 72)."""
    lim = 200.0 / 32768.0 * amax / 5.0
    m = np.convolve(np.abs(x), np.ones(5) / 5.0, mode="valid")
    ok = np.nonzero(m > lim)[0]
    if len(ok) == 0:
        return None
    return int(ok[0]), int(ok[-1] + 4)


# ---------------------------------------------------------------- NMR
def nmr(ref, teste, lp_db=LP_PADRAO):
    """NMR por banda e por quadro nas variantes M e C, mais as MOVs Total NMR_B e RelDistFrames_B.

    Devolve dict com 'tempo_s' (início do quadro), 'fc_hz' e, por variante, 'nmr' [quadros × bandas] (linear)."""
    n = max(len(ref), len(teste))
    r = np.zeros(n); r[: len(ref)] = ref
    t = np.zeros(n); t[: len(teste)] = teste
    # Último quadro: o que ainda contém mais de meio quadro de dados (Kabal §6.8, primeira opção de início em 0).
    n_quadros = max(1, int(np.ceil((n - NF // 2) / PASSO)))
    gl = ganho_gl(lp_db)
    xr = dft_quadros(r, n_quadros)
    xt = dft_quadros(t, n_quadros)
    peso2 = (gl * W) ** 2                                       # eq. 8
    pr = peso2[None, :] * np.abs(xr) ** 2
    pt = peso2[None, :] * np.abs(xt) ** 2
    eb_ref = np.maximum(pr @ U.T, E_MIN)                        # eqs. 14–16
    mascara = GM[None, :] * excitacao(eb_ref)                   # eq. 114 (excitação da referência)
    ruido = {
        "M": pt - 2.0 * np.sqrt(pt * pr) + pr,                  # eq. 115
        "C": peso2[None, :] * np.abs(xt - xr) ** 2,             # variante complexa (PLAN do 04-07)
    }
    # Quadros dentro da borda dos dados da referência (Kabal §5.1).
    b = borda_dados(r)
    inicio = np.arange(n_quadros) * PASSO
    if b is None:
        sel = np.zeros(n_quadros, bool)
    else:
        sel = (inicio + NF - 1 >= b[0]) & (inicio <= b[1])
    out = {"tempo_s": inicio[sel] / FS, "fc_hz": FC, "n_quadros": int(sel.sum())}
    for v, p in ruido.items():
        # Agrupamento nas bandas como em §2.6, com o piso E_min da eq. 16 [interpretação: Kabal só diz "agrupado"].
        ebn = np.maximum(p @ U.T, E_MIN)
        out[v] = (ebn / mascara)[sel]                           # eq. 116
    return out


def movs(nmr_lin):
    """Total NMR_B (eq. 117), RelDistFrames_B (eq. 118, 1,5 dB) e estatísticas da NMR máxima por quadro."""
    if nmr_lin.shape[0] == 0:
        return None
    tot = 10.0 * np.log10(np.mean(np.mean(nmr_lin, axis=1)))
    nmax_db = 10.0 * np.log10(np.max(nmr_lin, axis=1))
    return {
        "total_nmr_db": float(tot),
        "quadros_perturbados": int(np.sum(nmax_db > LIMIAR_PERTURBADO_DB)),
        "rel_dist_frames": float(np.mean(nmax_db > LIMIAR_PERTURBADO_DB)),
        "nmr_max_quadro_db": {"max": float(nmax_db.max()), "p95": float(np.percentile(nmax_db, 95)),
                              "mediana": float(np.median(nmax_db))},
        "margem_min_db": float(-nmax_db.max()),
    }


def piores(res, v, quantos=5):
    db = 10.0 * np.log10(res[v])
    ordem = np.argsort(db, axis=None)[::-1][:quantos]
    lista = []
    for o in ordem:
        q, k = np.unravel_index(o, db.shape)
        lista.append({"tempo_s": round(float(res["tempo_s"][q]), 4), "banda": int(k),
                      "fc_hz": round(float(FC[k]), 1), "nmr_db": round(float(db[q, k]), 2)})
    return lista


# ---------------------------------------------------------------- E/S
def ler_wav(caminho):
    fs, x = wavfile.read(caminho)
    if fs != FS:
        raise SystemExit(f"{caminho}: fs = {fs}, o modelo exige 48 kHz (Kabal §2.1)")
    if x.ndim > 1:
        x = x.mean(axis=1)
    if x.dtype == np.int16:
        x = x / 32768.0
    elif x.dtype == np.int32:            # scipy devolve PCM 24 bits alinhado à esquerda em int32
        x = x / 2147483648.0
    return x.astype(np.float64)


def sha256(caminho):
    with open(caminho, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def medir_par(ref, teste, ganhos):
    res = {}
    for g in ganhos:
        r = nmr(ref, teste, LP_PADRAO + g)
        ent = {v: movs(r[v]) for v in ("M", "C")}
        for v in ("M", "C"):
            if ent[v] is not None:
                ent[v]["piores"] = piores(r, v)
        ent["n_quadros"] = r["n_quadros"]
        res[f"{g:+.0f}dB"] = ent
    return res


def pares(diretorio, ganhos, saida):
    nomes = ["par1", "par2", "par3", "par4", "treino"]
    sinais = {}
    hashes = {}
    for p in nomes:
        for lado in ("puro", "tinta"):
            c = os.path.join(diretorio, f"{p}_{lado}.wav")
            sinais[(p, lado)] = ler_wav(c)
            hashes[f"{p}_{lado}.wav"] = sha256(c)
    resultado = {"gerador": f"reference/mascaramento_ref.py {VERSAO} (plano 04-07)",
                 "fonte": "Kabal 2003 (PEAQ básico, modelo FFT), §2, §5.1, §5.5",
                 "lp_padrao_db": LP_PADRAO, "limiar_perturbado_db": LIMIAR_PERTURBADO_DB,
                 "sha256": hashes, "medidas": {}}
    casos = [("controle_negativo", "par1", "puro")] + [(p, p, "tinta") for p in nomes]
    for nome, p, lado in casos:
        resultado["medidas"][nome] = medir_par(sinais[(p, "puro")], sinais[(p, lado)], ganhos)
    # Veredito do AC-E1a (PLAN do 04-07): 0 quadros perturbados nos 4 pares, na pior variante, calibração padrão.
    neg = resultado["medidas"]["controle_negativo"]["+0dB"]
    pos = resultado["medidas"]["treino"]["+0dB"]
    neg_ok = all(neg[v]["quadros_perturbados"] == 0 for v in ("M", "C"))
    pos_ok = any(pos[v]["quadros_perturbados"] > 0 for v in ("M", "C"))
    pert = {p: max(resultado["medidas"][p]["+0dB"][v]["quadros_perturbados"] for v in ("M", "C"))
            for p in ("par1", "par2", "par3", "par4")}
    if not (neg_ok and pos_ok):
        veredito = "INVALIDO"
    elif all(v == 0 for v in pert.values()):
        veredito = "PASSA"
    else:
        veredito = "REPROVA"
    resultado["ac_e1a"] = {"controle_negativo_ok": neg_ok, "controle_positivo_ok": pos_ok,
                           "quadros_perturbados_pior_variante": pert, "veredito": veredito}
    texto = json.dumps(resultado, sort_keys=True, indent=1)
    if saida:
        with open(saida, "w") as f:
            f.write(texto + "\n")
    print(f"AC-E1a: {veredito}  controles neg={neg_ok} pos={pos_ok}  perturbados={pert}")
    return resultado


# ---------------------------------------------------------------- autoteste
def autoteste():
    rng = np.random.default_rng(404)
    falhas = []

    # 1. Bandas da versão Básica (Kabal §2.6).
    if NC != 109:
        falhas.append(f"número de bandas {NC} ≠ 109")
    if abs(FL[0] - F_L) > 1e-9 or abs(FU[-1] - F_U) > 1e-9:
        falhas.append("bordas extremas ≠ 80 Hz / 18 kHz")
    if not np.all(np.diff(FC) > 0) or not np.allclose(FU[:-1], FL[1:]):
        falhas.append("bandas não contíguas ou centros não crescentes")
    # A soma de U por bin dentro de [F_L, F_U] é 1 (cada bin interior é repartido entre bandas).
    k_int = np.arange(int(np.ceil(F_L * NF / FS)) + 1, int(F_U * NF / FS) - 1)
    if not np.allclose(U[:, k_int].sum(axis=0), 1.0):
        falhas.append("agrupamento U não conserva energia nos bins interiores")

    # 2. Calibração (Kabal §2.4): seno de 1019,5 Hz em escala cheia → pico de |G_L·X|² ≈ 92 dB SPL.
    t = np.arange(int(FS)) / FS
    x = np.sin(2 * np.pi * 1019.5 * t)
    xq = dft_quadros(x, 10)
    pico = 10 * np.log10(np.max(np.abs(xq) ** 2) * ganho_gl(LP_PADRAO) ** 2)
    if abs(pico - LP_PADRAO) > 0.1:
        falhas.append(f"calibração: pico {pico:.3f} dB ≠ 92 dB")

    # 3. Sinal idêntico → nenhum quadro perturbado nas duas variantes.
    ruido = 10 ** (-30 / 20) * rng.standard_normal(int(2 * FS))
    r = nmr(ruido, ruido)
    for v in ("M", "C"):
        if movs(r[v])["quadros_perturbados"] != 0:
            falhas.append(f"idêntico perturbado na variante {v}")

    # 4. Tom de 3 kHz somado ao ruído branco: a NMR máxima cresce com o nível do tom (−40 → 0 dB
    #    relativo ao RMS do ruído, passos de 10 dB) e o nível mais alto produz quadros perturbados.
    tt = np.arange(len(ruido)) / FS
    tom = np.sqrt(2) * np.sin(2 * np.pi * 3000.0 * tt) * 10 ** (-30 / 20)
    maxs = {"M": [], "C": []}
    pert_topo = {}
    for nivel in (-40, -30, -20, -10, 0):
        rr = nmr(ruido, ruido + tom * 10 ** (nivel / 20))
        for v in ("M", "C"):
            m = movs(rr[v])
            maxs[v].append(m["nmr_max_quadro_db"]["max"])
            if nivel == 0:
                pert_topo[v] = m["quadros_perturbados"]
    for v in ("M", "C"):
        if not np.all(np.diff(maxs[v]) > 0):
            falhas.append(f"variante {v}: NMR máxima não monotônica {np.round(maxs[v], 2)}")
        if pert_topo[v] == 0:
            falhas.append(f"variante {v}: tom a 0 dB sem quadros perturbados")

    # 5. Borda dos dados: silêncio no início é excluído (Kabal §5.1).
    x = np.concatenate([np.zeros(int(FS)), ruido])
    b = borda_dados(x)
    if b is None or not (int(FS) - 5 <= b[0] <= int(FS)):   # 1.º grupo de 5 que passa pode começar até 4 antes
        falhas.append(f"borda dos dados {b}")

    print("NMR máxima por quadro (dB), tom −40..0 dB:",
          {v: [round(m, 2) for m in maxs[v]] for v in maxs})
    if falhas:
        for f in falhas:
            print("FALHA:", f)
        return 1
    print("autoteste ok")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--autoteste", action="store_true")
    ap.add_argument("--pares", help="diretório com {par}_puro.wav e {par}_tinta.wav")
    ap.add_argument("--ganho-db", type=float, action="append",
                    help="sensibilidade de calibração em dB (repetível); 0 é sempre incluído")
    ap.add_argument("--saida", help="JSON de métricas")
    a = ap.parse_args()
    if a.autoteste:
        sys.exit(autoteste())
    if a.pares:
        ganhos = sorted(set([0.0] + (a.ganho_db or [])))
        pares(a.pares, ganhos, a.saida)
        return
    ap.print_help()


if __name__ == "__main__":
    main()
