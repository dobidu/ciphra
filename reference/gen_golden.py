#!/usr/bin/env python3
"""gen_golden.py — gera tests/golden/ a partir dos oráculos queda_ref e tinta_ref (plano 00-01, AC-3).

Só importa as referências: a matemática fica em queda_ref.py e tinta_ref.py (reference/README.md).
Determinismo: toda aleatoriedade vem das sementes explícitas das referências; nada depende de relógio.

Uso:
    python3 reference/gen_golden.py            # (re)gera tests/golden/ e MANIFEST.json
    python3 reference/gen_golden.py --check    # regenera num diretório temporário e compara com
                                               # tests/golden/ pela tolerância de cada arquivo
                                               # (MANIFEST); sai com 1 se divergir além dela
    python3 reference/gen_golden.py --check --estrito   # exige SHA-256 idêntico (mesma máquina)

Tolerâncias (base 17 §2: nunca bit-exato entre plataformas; o hash vale só para a mesma plataforma):
    queda_*  : ±1 amostra no tempo agendado / 1e-6 nos valores normalizados
    tinta_*.f32  : erro RMS ≤ −80 dB relativo ao RMS do golden (AC-T3; confirmado no plano 02-01)
    tinta_linhas : 1e-12 em freqs (Hz) e fases (rad)
    rosto64  : exato (imagem de entrada)
    analise_*: 1e-9 nos números (dB, ρ, frações), plano 05-05
"""
import argparse
import hashlib
import json
import os
import platform
import sys
import tempfile

import numpy as np

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import queda_ref  # noqa: E402
import tinta_ref  # noqa: E402
import golpe_ref  # noqa: E402
import bancobp_ref  # noqa: E402
import veu_ref  # noqa: E402
import relogio_ref  # noqa: E402
import mascaramento_ref  # noqa: E402
import analise_ref  # noqa: E402

RAIZ = os.path.dirname(AQUI)
DESTINO = os.path.join(RAIZ, "tests", "golden")

TOL_QUEDA = {"tempo_amostras": 1, "valor_abs": 1e-6}
TOL_TINTA = {"rms_relativo_db": -80.0, "status": "confirmada no plano 02-01 (AC-T3)"}
TOL_LINHAS = {"valor_abs": 1e-12}
TOL_EXATA = {"exato": True}
# GOLPE (plano 03-01): float32 contra double; −100 dB é o limite do AC-2 do 03-01 (a confirmar no APPLY).
TOL_GOLPE = {"rms_relativo_db": -100.0, "status": "confirmada no plano 03-01 (AC-2): pior caso medido −153 dB"}
TOL_ENTALHE = {"rms_relativo_db": -100.0, "status": "plano 04-01 (AC-2)"}
TOL_SUBSTITUICAO = {"rms_relativo_db": -100.0, "status": "plano 04-02 (AC-2)"}
TOL_RELOGIO = {"rms_relativo_db": -90.0, "status": "plano 05-03 (ADR-026): envelope do C++ interpolado a cada 32 amostras"}
TOL_VEU = {"rms_relativo_db": -100.0, "status": "plano 04-03 (AC-2)"}
TOL_SOS = {"valor_abs": 1e-12}
TOL_PORTADOR = {"rms_relativo_db": -140.0, "status": "entrada sintética; só arredondamento de float32"}
TOL_GOLPE_AMOSTRA = {"rms_relativo_db": -140.0, "status": "entrada sintética; só arredondamento de float32"}
# ANÁLISE (plano 05-05): números em double do mesmo Python; entre plataformas só a FFT muda (~1e-12).
TOL_ANALISE = {"valor_abs": 1e-9, "status": "plano 05-05"}
# LUPA sobre arquivo (plano 05-07): WAV int16 do mesmo numpy (arredondamento pode diferir em 1 LSB entre plataformas)
# e a leitura em double do mesmo Python.
TOL_LUPA_WAV = {"lsb_max": 1, "status": "plano 05-07 (AC-4)"}
TOL_LUPA = {"valor_abs": 1e-9, "status": "plano 05-07 (AC-4)"}

FS = 48000          # fs_ref (SPEC §4.1)
N1, M = 16384, 4    # ADR-008: N1 = 16384, m = 4 (δ = 11,72 Hz)
F_LO = 3000.0       # linha mais grave padrão (ciphra_ui_ux.md, tabela de parâmetros; PARAMS.md)
COLS_POR_S = 2.0    # ADR-009: c = 2 col/s
RECORTE_S = 16.0    # primeiros 16 s de um render de 64 colunas (= 32 s); AC-T3 pede 16 s (plano 02-01)
SEMENTE_FASE = 7    # padrão de tinta_ref.tinta e de PARAMS tinta.semente_fase


def _json_bytes(obj):
    return (json.dumps(obj, ensure_ascii=False, sort_keys=True, indent=1) + "\n").encode("utf-8")


def _imagem_degrau():
    # Mesma imagem do __main__ de queda_ref.py: faixa clara nas colunas 8–23 de 32.
    img = np.zeros((32, 32))
    img[:, 8:24] = 1.0
    return img


def gerar():
    """Devolve lista de (nome, bytes, formato, tolerancia, origem)."""
    saidas = []

    # ---- QUEDA, superfície Plana (SPEC §3.1)
    for e in (0.3, 0.8, 0.95):
        for L in (0.25, 1, 2):
            molde = queda_ref.molde_plano(e, float(L))
            vel = [queda_ref.vel_midi(g[1]) for g in molde]
            origem = {"funcao": "queda_ref.molde_plano", "params": {"e": e, "L_s": float(L),
                      "dt_min_s": queda_ref.DT_MIN_S, "k_max": queda_ref.K_MAX},
                      "vel_midi": {"funcao": "queda_ref.vel_midi", "params": {"curva": 1.0, "faixa_db": 36.0}}}
            corpo = {"origem": origem, "colunas": ["t_norm", "v_norm", "x_norm", "zona"],
                     "molde": [list(g) for g in molde], "vel_midi": vel}
            saidas.append((f"queda_plano_e{e}_L{L}.json", _json_bytes(corpo), "json", TOL_QUEDA, origem))

    # ---- QUEDA, superfície Caos (SPEC §3.2), imagem-degrau 32×32
    img = _imagem_degrau()
    for seed in (1, 2, 3):
        for e in (0.85, 0.95, 0.97):
            params = {"e_base": e, "beta": 0.5, "deriva": 0.35, "amp": 0.15, "seed": seed}
            molde = queda_ref.molde_caos(e, 0.5, 0.35, img, amp=0.15, seed=seed)
            origem = {"funcao": "queda_ref.molde_caos", "params": params,
                      "imagem": "degrau 32x32, colunas 8..23 = 1 (queda_ref.__main__)"}
            corpo = {"origem": origem, "colunas": ["t_norm", "v_norm", "x_norm", "zona"],
                     "molde": [list(g) for g in molde]}
            saidas.append((f"queda_caos_seed{seed}_e{e}.json", _json_bytes(corpo), "json", TOL_QUEDA, origem))

    # x0 de cada semente (primeira chamada de default_rng(seed) em molde_caos) e o perfil da MESA da
    # imagem-degrau em 101 pontos: o C++ não replica o PCG64 do numpy e injeta x0 (plano 04-04).
    corpo_x0 = {"x0": {str(seed): float(np.random.default_rng(seed).uniform(0.2, 0.8)) for seed in (1, 2, 3)}}
    h_, dh_, lum_, _ = queda_ref.piso_de_imagem(img, 0.15)
    xs_ = [i / 100 for i in range(101)]
    corpo_x0["perfil"] = {"amp": 0.15, "sigma_px": 1.5, "x": xs_, "h": [h_(x) for x in xs_],
                          "dh": [dh_(x) for x in xs_], "lum": [lum_(x) for x in xs_]}
    origem_x0 = {"funcao": "numpy.random.default_rng(seed).uniform(0.2, 0.8); queda_ref.piso_de_imagem",
                 "imagem": "degrau 32x32, colunas 8..23 = 1"}
    corpo_x0["origem"] = origem_x0
    saidas.append(("queda_caos_x0.json", _json_bytes(corpo_x0), "json", TOL_LINHAS, origem_x0))

    # ---- TINTA: imagem de entrada e modo Positivo (SPEC §4.4)
    rosto = tinta_ref.rosto(64)
    saidas.append(("rosto64.f32", rosto.astype("<f4").tobytes(order="C"), "f32 64x64 row-major, linha 0 = topo",
                   TOL_EXATA, {"funcao": "tinta_ref.rosto", "params": {"n": 64}}))

    y, freqs, dur = tinta_ref.tinta(rosto, FS, N1, M, F_LO, cols_por_s=COLS_POR_S, seed=SEMENTE_FASE)
    n = int(RECORTE_S * FS)
    origem = {"funcao": "tinta_ref.tinta", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO,
              "cols_por_s": COLS_POR_S, "seed": SEMENTE_FASE, "brilho": "linear"},
              "render_s": dur, "recorte": [0, n], "recorte_s": RECORTE_S,
              "banda_Hz": [float(freqs[0]), float(freqs[-1])]}
    saidas.append((f"tinta_positivo_rosto64_c2_0a{int(RECORTE_S)}s.f32", y[:n].astype("<f4").tobytes(),
                   f"f32 mono, {FS} Hz, {n} amostras", TOL_TINTA, origem))

    # Linhas (freqs e fases iniciais) do mesmo render, para o C++ injetar as fases do oráculo
    # (plano 02-01: o C++ não replica o PCG64 do numpy). A expressão das fases é a de
    # tinta_ref.tinta; a reconstrução abaixo confere que ela continua igual à do oráculo.
    R = rosto.shape[0]
    fases = np.random.default_rng(SEMENTE_FASE).uniform(0, 2 * np.pi, R)
    k = 2000
    t = np.arange(k) / FS
    A = rosto[::-1, :]
    pos = t * COLS_POR_S - 0.5
    i0 = np.clip(np.floor(pos).astype(int), 0, A.shape[1] - 1)
    i1 = np.clip(i0 + 1, 0, A.shape[1] - 1)
    w = 0.5 - 0.5 * np.cos(np.pi * np.clip(pos - np.floor(pos), 0, 1))
    rec = sum(((1 - w) * A[r, i0] + w * A[r, i1]) * np.sin(2 * np.pi * freqs[r] * t + fases[r])
              for r in range(R)) / np.sqrt(R)
    if np.max(np.abs(rec - y[:k])) > 1e-12:
        raise SystemExit("gen_golden: fases/freqs não reconstroem tinta_ref.tinta; revisar a expressão")
    origem_l = {"funcao": "tinta_ref.tinta (fases = default_rng(seed).uniform(0, 2π, R))",
                "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO, "seed": SEMENTE_FASE, "R": int(R)}}
    corpo = {"origem": origem_l, "freqs": [float(f) for f in freqs], "fases": [float(f) for f in fases]}
    saidas.append(("tinta_linhas_rosto64.json", _json_bytes(corpo), "json", TOL_LINHAS, origem_l))

    # ---- GOLPE: amostras de teste e casos da voz (SPEC §3.6; plano 03-01)
    amostras = {}
    for fsa in (48000, 44100):
        a = golpe_ref.amostra_teste(fsa)
        amostras[fsa] = a
        saidas.append((f"golpe_amostra_{fsa // 1000}k.f32", a.astype("<f4").tobytes(),
                       f"f32 mono, {fsa} Hz, {a.size} amostras", TOL_GOLPE_AMOSTRA,
                       {"funcao": "golpe_ref.amostra_teste", "params": {"fs_amostra": fsa}}))
    for i, (fs, fsa, cents, atraso, corte, ganho, fade_em) in enumerate(golpe_ref.CASOS):
        n = int(golpe_ref.DUR_S * fs)
        y = golpe_ref.voz(amostras[fsa], fsa, fs, cents, atraso, corte, ganho, n, fade_em=fade_em)
        origem = {"funcao": "golpe_ref.voz", "params": {"fs": fs, "fs_amostra": fsa, "cents": cents,
                  "atraso": atraso, "corte": corte, "ganho": ganho, "fade_em": fade_em, "n": n}}
        saidas.append((f"golpe_voz_c{i}.f32", y.astype("<f4").tobytes(), f"f32 mono, {fs} Hz, {n} amostras",
                       TOL_GOLPE, origem))

    # ---- TINTA: portador de referência e modos Entalhe e Substituição (SPEC §4.4; planos 04-01, 04-02)
    n16 = int(RECORTE_S * FS)
    n32 = int(2 * RECORTE_S * FS)
    car = tinta_ref.rolo_portador(FS, 2 * RECORTE_S)[:n32]  # mesmo portador de gravura_ref/varredura_ref (32 s)
    origem_c = {"funcao": "tinta_ref.rolo_portador", "params": {"fs": FS, "dur": 2 * RECORTE_S, "L": 1.0, "e": 0.8, "seed": 3},
                "recorte": [0, n32], "nota": "32 s inteiros desde o plano 04-02 (AC-T4: 64 colunas a 2 col/s); os 16 s iniciais são os do 04-01"}
    saidas.append((f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32", car.astype("<f4").tobytes(), f"f32 mono, {FS} Hz, {n32} amostras",
                   TOL_PORTADOR, origem_c))
    car32 = car[:n16].astype("<f4").astype(np.float64)  # o C++ lê o portador em float32
    R = rosto.shape[0]
    freqs_e = (int(round(F_LO / (FS / N1))) + M * np.arange(R)) * (FS / N1)
    B_PADRAO = 4.0                                     # tinta.banda_bp padrão (PARAMS)
    yE = bancobp_ref.entalhe(car32, FS, freqs_e, B_PADRAO, rosto[::-1, :], COLS_POR_S)
    origem_e = {"funcao": "bancobp_ref.entalhe", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO, "B": B_PADRAO,
                "cols_por_s": COLS_POR_S}, "entrada": f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32 [0, {n16}) (float32)",
                "imagem": "rosto(64)"}
    saidas.append((f"tinta_entalhe_rosto64_c2_B4_0a{int(RECORTE_S)}s.f32", yE.astype("<f4").tobytes(),
                   f"f32 mono, {FS} Hz, {n16} amostras", TOL_ENTALHE, origem_e))
    yS = bancobp_ref.substituicao(car32, FS, freqs_e, B_PADRAO, rosto[::-1, :], COLS_POR_S,
                                  bancobp_ref.fases_schroeder(R), causal=True)  # ADR-017 (plano 04-03)
    origem_s = {"funcao": "bancobp_ref.substituicao", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO, "B": B_PADRAO,
                "cols_por_s": COLS_POR_S, "causal": True, "lp_envelope": "butter(2, δ/4)"},
                "fases": "bancobp_ref.fases_schroeder(R) (ADR-017)", "entrada": f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32 [0, {n16}) (float32)",
                "imagem": "rosto(64)"}
    saidas.append((f"tinta_substituicao_rosto64_c2_B4_0a{int(RECORTE_S)}s.f32", yS.astype("<f4").tobytes(),
                   f"f32 mono, {FS} Hz, {n16} amostras", TOL_SUBSTITUICAO, origem_s))

    # ---- TINTA: VÉU causal e PINCEL no Positivo (SPEC §4.3, §4.4; ADR-018; plano 04-03)
    CPS_VEU, SMR_VEU, P_VEU = 4.0, -12.0, 0.5
    tinta_v, freqs_v, dur_v = tinta_ref.tinta(rosto, FS, N1, M, F_LO, cols_por_s=CPS_VEU, seed=SEMENTE_FASE)
    nv = min(n16, tinta_v.size)
    yV = veu_ref.positivo_veu(car32[:nv], FS, freqs_v, tinta_v[:nv], rosto[::-1, :], SMR_VEU, P_VEU)
    origem_v = {"funcao": "veu_ref.positivo_veu", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO,
                "cols_por_s": CPS_VEU, "smr_db": SMR_VEU, "p": P_VEU, "seed": SEMENTE_FASE,
                "fc_lento_Hz": veu_ref.FC_LENTO},
                "entrada": f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32 [0, {nv}) (float32)", "imagem": "rosto(64)",
                "rms_tinta": veu_ref.rms_tinta_analitico(rosto[::-1, :])}
    saidas.append((f"tinta_veu_rosto64_c4_smr-12_p05_0a{int(RECORTE_S)}s.f32", yV.astype("<f4").tobytes(),
                   f"f32 mono, {FS} Hz, {nv} amostras", TOL_VEU, origem_v))
    # SOS do detector do VÉU (scipy.signal.butter(4, banda)) para o teste do DetectorBanda em C++.
    corpo_sos = {"banda_Hz": [float(freqs_v[0]), float(freqs_v[-1])],
                 "sos": {str(fsx): veu_ref.sos_detector(freqs_v, fsx).tolist() for fsx in (44100, 48000, 96000)}}
    origem_sos = {"funcao": "veu_ref.sos_detector", "params": {"fs": [44100, 48000, 96000]}}
    corpo_sos["origem"] = origem_sos
    saidas.append(("tinta_veu_detector_sos.json", _json_bytes(corpo_sos), "json", TOL_SOS, origem_sos))

    # ---- TINTA: tempo da tinta (ADR-026; plano 05-03). Imagem = 16 primeiras colunas do rosto(64), c = 4,
    # Substituição padrão (B = 4, Schroeder), portador de referência. Relógio externo: p(n) = (n − 1 s)·c/fs.
    I16 = rosto[::-1, :16]
    fases_s = bancobp_ref.fases_schroeder(R)
    car_full = car.astype("<f4").astype(np.float64)
    c4, pre = 4.0, int(FS)
    for nome, dur, loop in (("fora", 7.0, False), ("loop", 10.0, True)):
        nn = int(dur * FS)
        p_ext = (np.arange(nn) - pre) * c4 / FS
        y, _ = relogio_ref.com_tinta(car_full[:nn], FS, freqs_e, B_PADRAO, I16, p_ext, loop, fases_s)
        orig = {"funcao": "relogio_ref.com_tinta", "relogio": "externo, p(n) = (n − fs)·c/fs", "c": c4, "loop": loop,
                "imagem": "rosto(64)[:, :16] (16 colunas)", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO, "B": B_PADRAO},
                "entrada": f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32 [0, {nn}) (float32)"}
        saidas.append((f"tinta_relogio_{nome}_c4_0a{int(dur)}s.f32", y.astype("<f4").tobytes(), f"f32 mono, {FS} Hz, {nn} amostras",
                       TOL_RELOGIO, orig))
    # Relógio interno: c = 2 até n1 (limite de bloco de 512), depois c = 4, posição contínua.
    n1, nn = 281 * 512, int(6.5 * FS)
    nv = np.arange(nn)
    p_int = np.where(nv < n1, nv * 2.0 / FS, n1 * 2.0 / FS + (nv - n1) * c4 / FS)
    y, _ = relogio_ref.com_tinta(car_full[:nn], FS, freqs_e, B_PADRAO, I16, p_int, False, fases_s)
    orig = {"funcao": "relogio_ref.com_tinta", "relogio": "interno: c = 2 até n1, depois 4 (posição contínua)", "n1": n1,
            "imagem": "rosto(64)[:, :16] (16 colunas)", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO, "B": B_PADRAO},
            "entrada": f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32 [0, {nn}) (float32)"}
    saidas.append(("tinta_relogio_interno_c2a4_0a6s.f32", y.astype("<f4").tobytes(), f"f32 mono, {FS} Hz, {nn} amostras",
                   TOL_RELOGIO, orig))

    # ---- ANÁLISE (plano 05-05): Margem de mascaramento e Legibilidade numa janela, sobre os golden em float32
    # (o C++ lê os mesmos .f32: portador de referência e Substituição padrão de 16 s).
    car_f = car.astype("<f4").astype(np.float64)
    yS_f = yS.astype("<f4").astype(np.float64)
    n6 = int(6 * FS)
    res = mascaramento_ref.nmr(car_f[:n6], yS_f[:n6])
    corpo_m = {"lp_db": mascaramento_ref.LP_PADRAO, "n_quadros": res["n_quadros"],
               "tempo_s": [float(t) for t in res["tempo_s"]]}
    for v in ("M", "C"):
        mv = mascaramento_ref.movs(res[v])
        corpo_m[v] = {"nmr_max_quadro_db": [float(d) for d in 10.0 * np.log10(np.max(res[v], axis=1))],
                      "total_nmr_db": mv["total_nmr_db"], "rel_dist_frames": mv["rel_dist_frames"],
                      "quadros_perturbados": mv["quadros_perturbados"],
                      # NMR por banda (dB) de um quadro do meio, para conferir o caminho inteiro banda a banda
                      "nmr_db_quadro_140": [float(d) for d in 10.0 * np.log10(res[v][140])]}
    corpo_m["medidor"] = analise_ref.margem_medidor(car_f[:n6], yS_f[:n6])
    origem_m = {"funcao": "mascaramento_ref.nmr / movs; analise_ref.margem_medidor", "versao": mascaramento_ref.VERSAO,
                "ref": f"tinta_portador_0a{int(2 * RECORTE_S)}s.f32 [0, {n6})",
                "teste": f"tinta_substituicao_rosto64_c2_B4_0a{int(RECORTE_S)}s.f32 [0, {n6})"}
    corpo_m["origem"] = origem_m
    saidas.append(("analise_margem_par.json", _json_bytes(corpo_m), "json", TOL_ANALISE, origem_m))

    # Legibilidade: conferência de que legivel_pos com p(n) = n·c/fs é tinta_ref.legivel (16 s, 32 colunas).
    I = rosto[::-1, :]
    n16s = yS_f.size
    p16 = np.arange(n16s) * COLS_POR_S / FS
    Lr = tinta_ref.legivel(yS_f, FS, N1, freqs_e, RECORTE_S, 32)
    Lp, _ = analise_ref.legivel_pos(yS_f, FS, N1, freqs_e, p16, 32)
    if np.max(np.abs(Lr - Lp)) > 1e-12:
        raise SystemExit("gen_golden: analise_ref.legivel_pos ≠ tinta_ref.legivel com relógio n·c/fs")
    # Janela de 8 s, [4 s, 12 s) da Substituição de 16 s: colunas 8..23 da imagem de 64.
    a, b = int(4 * FS), int(12 * FS)
    pw = np.arange(a, b) * COLS_POR_S / FS
    L1, k1 = analise_ref.legivel_pos(yS_f[a:b], FS, N1, freqs_e, pw, I.shape[1])
    L2, k2 = analise_ref.legivel_pos(yS_f[a:b], FS, 1024, freqs_e, pw, I.shape[1], hop_frac=4)  # N2 como no AC-T4
    corpo_r = {"janela_amostras": [a, b], "c": COLS_POR_S, "C": int(I.shape[1]),
               "rho1": analise_ref.rho_presentes(L1, I, k1), "rho2": analise_ref.rho_presentes(L2, I, k2),
               "conta1": [int(k) for k in k1], "conta2": [int(k) for k in k2],
               "n1": N1, "hop1": N1 // 8, "n2": 1024, "hop2": 1024 // 4}
    origem_r = {"funcao": "analise_ref.legivel_pos / rho_presentes", "imagem": "rosto(64)",
                "sinal": f"tinta_substituicao_rosto64_c2_B4_0a{int(RECORTE_S)}s.f32 [{a}, {b})",
                "relogio": "p(n) = n·c/fs, c = 2"}
    corpo_r["origem"] = origem_r
    saidas.append(("analise_rho_janela.json", _json_bytes(corpo_r), "json", TOL_ANALISE, origem_r))

    # ---- LUPA sobre arquivo (plano 05-07, AC-4 = AC-L2): um WAV que o C++ abre como o usuário abriria, e a leitura
    # nas linhas de tinta_ref.legivel sobre as mesmas amostras (int16/32768).
    img16 = tinta_ref.rosto(16)
    c_arq = 4.0
    ink16, freqs16, dur16 = tinta_ref.tinta(img16, FS, N1, M, F_LO, cols_por_s=c_arq)
    car16 = tinta_ref.rolo_portador(FS, dur16)
    mix = 0.5 * car16 / np.max(np.abs(car16)) + 0.25 * ink16 / np.max(np.abs(ink16))
    mix *= 0.9 / np.max(np.abs(mix))
    q16 = np.round(mix * 32767.0).astype("<i2")
    import io
    from scipy.io import wavfile
    buf = io.BytesIO()
    wavfile.write(buf, FS, q16)
    R16, C16 = img16.shape
    I16 = img16[::-1, :]
    xq = q16.astype(np.float64) / 32768.0  # o leitor de WAV do JUCE escala int16 por 1/32768
    Lq = tinta_ref.legivel(xq, FS, N1, freqs16, dur16, C16)
    Lf = tinta_ref.legivel(mix, FS, N1, freqs16, dur16, C16)
    origem_l = {"funcao": "tinta_ref.tinta(rosto(16)) + rolo_portador; tinta_ref.legivel / rho",
                "mistura": "0,5·portador/pico + 0,25·tinta/pico, pico final 0,9, int16 (round·32767)",
                "relogio": f"p(n) = n·c/fs, c = {c_arq:g}"}
    saidas.append(("lupa_arquivo.wav", buf.getvalue(), f"WAV PCM int16 mono, {FS} Hz, {q16.size} amostras",
                   TOL_LUPA_WAV, origem_l))
    corpo_l = {"fs": FS, "n1": N1, "hop1": N1 // 8, "m": M, "f_lo": F_LO, "R": int(R16), "C": int(C16), "c": c_arq,
               "duracao_s": float(dur16), "amostras": int(q16.size),
               "freqs": [float(f) for f in freqs16],
               "I": [float(v) for v in I16.ravel()], "L": [float(v) for v in Lq.ravel()],
               "rho1": tinta_ref.rho(Lq, I16), "rho1_float": tinta_ref.rho(Lf, I16), "origem": origem_l}
    saidas.append(("lupa_arquivo.json", _json_bytes(corpo_l), "json", TOL_LUPA, origem_l))
    return saidas


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def escrever(saidas, destino):
    os.makedirs(destino, exist_ok=True)
    arquivos = []
    for nome, b, formato, tol, origem in saidas:
        with open(os.path.join(destino, nome), "wb") as f:
            f.write(b)
        arquivos.append({"arquivo": nome, "sha256": sha256(b), "bytes": len(b), "formato": formato,
                         "tolerancia": tol, "origem": origem})
    manifest = {
        "gerador": "reference/gen_golden.py",
        "nota": "SHA-256 vale para a mesma plataforma; entre plataformas vale a tolerância (base 17 §2).",
        "ambiente": {"python": platform.python_version(), "numpy": np.__version__,
                     "maquina": platform.machine(), "sistema": platform.system()},
        "arquivos": arquivos,
    }
    with open(os.path.join(destino, "MANIFEST.json"), "wb") as f:
        f.write(_json_bytes(manifest))
    return arquivos


def _comparar_json(a, b, tol, caminho="$"):
    """Compara recursivamente; floats com |a − b| ≤ tol, demais tipos exatos. Devolve (ok, motivo)."""
    if isinstance(a, bool) or isinstance(b, bool) or isinstance(a, str) or a is None:
        return (a == b, f"{caminho}: {a!r} ≠ {b!r}")
    if isinstance(a, (int, float)) and isinstance(b, (int, float)):
        if isinstance(a, int) and isinstance(b, int):
            return (a == b, f"{caminho}: {a} ≠ {b}")
        d = abs(float(a) - float(b))
        return (d <= tol, f"{caminho}: |Δ| = {d:.3e} > {tol:g}")
    if isinstance(a, list) and isinstance(b, list):
        if len(a) != len(b):
            return (False, f"{caminho}: tamanho {len(a)} ≠ {len(b)}")
        for i, (x, y) in enumerate(zip(a, b)):
            ok, m = _comparar_json(x, y, tol, f"{caminho}[{i}]")
            if not ok:
                return (False, m)
        return (True, "")
    if isinstance(a, dict) and isinstance(b, dict):
        if set(a) != set(b):
            return (False, f"{caminho}: chaves diferentes")
        for k in a:
            ok, m = _comparar_json(a[k], b[k], tol, f"{caminho}.{k}")
            if not ok:
                return (False, m)
        return (True, "")
    return (False, f"{caminho}: tipos {type(a).__name__} ≠ {type(b).__name__}")


def _dentro_da_tolerancia(nome, ref_bytes, novo_bytes, tol):
    """Comparação numérica pela tolerância declarada (base 17 §2). Devolve (ok, motivo)."""
    if tol.get("exato"):
        return (ref_bytes == novo_bytes, "conteúdo diferente (tolerância exata)")
    if nome.endswith(".json"):
        return _comparar_json(json.loads(ref_bytes), json.loads(novo_bytes), float(tol["valor_abs"]))
    if nome.endswith(".wav"):
        import io
        from scipy.io import wavfile
        fa, a = wavfile.read(io.BytesIO(ref_bytes))
        fb, b = wavfile.read(io.BytesIO(novo_bytes))
        if fa != fb or a.shape != b.shape or a.dtype != b.dtype:
            return (False, "fs, tamanho ou tipo diferentes")
        d = int(np.max(np.abs(a.astype(np.int64) - b.astype(np.int64)))) if a.size else 0
        return (d <= int(tol["lsb_max"]), f"|Δ| = {d} LSB > {tol['lsb_max']}")
    if nome.endswith(".f32"):
        a = np.frombuffer(ref_bytes, dtype="<f4").astype(np.float64)
        b = np.frombuffer(novo_bytes, dtype="<f4").astype(np.float64)
        if a.shape != b.shape:
            return (False, f"tamanho {a.size} ≠ {b.size}")
        ref = np.sqrt(np.mean(a ** 2))
        err = np.sqrt(np.mean((a - b) ** 2))
        db = -np.inf if err == 0 else 20 * np.log10(err / max(ref, 1e-30))
        lim = float(tol["rms_relativo_db"])
        return (db <= lim, f"erro RMS {db:.1f} dB > {lim:g} dB")
    return (False, "formato sem regra de tolerância")


def checar(estrito=False):
    caminho = os.path.join(DESTINO, "MANIFEST.json")
    if not os.path.exists(caminho):
        print("ERRO: tests/golden/MANIFEST.json não existe; rode sem --check primeiro.")
        return 1
    with open(caminho, encoding="utf-8") as f:
        manifest = {a["arquivo"]: a for a in json.load(f)["arquivos"]}
    falhas = 0
    with tempfile.TemporaryDirectory() as tmp:
        gerados = {a["arquivo"]: a for a in escrever(gerar(), tmp)}
        for nome in sorted(set(manifest) | set(gerados)):
            m, g = manifest.get(nome), gerados.get(nome)
            if m is None or g is None:
                falhas += 1
                print(f"FALTA    {nome}: {'não está no MANIFEST' if m is None else 'não foi gerado'}")
                continue
            p = os.path.join(DESTINO, nome)
            ref = open(p, "rb").read() if os.path.exists(p) else b""
            if sha256(ref) != m["sha256"]:
                falhas += 1
                print(f"ALTERADO {nome}: arquivo em tests/golden/ não bate com o MANIFEST")
                continue
            if g["sha256"] == m["sha256"]:
                continue
            if estrito:
                falhas += 1
                print(f"DIVERGE  {nome}: hash diferente (--estrito)")
                continue
            ok, motivo = _dentro_da_tolerancia(nome, ref, open(os.path.join(tmp, nome), "rb").read(), m["tolerancia"])
            if ok:
                print(f"TOLERA   {nome}: hash diferente, dentro da tolerância")
            else:
                falhas += 1
                print(f"DIVERGE  {nome}: {motivo}")
    print(f"{len(gerados)} arquivos, {falhas} divergência(s){' (estrito)' if estrito else ''}")
    return 1 if falhas else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true", help="compara com tests/golden/ pela tolerância do MANIFEST")
    ap.add_argument("--estrito", action="store_true", help="com --check: exige SHA-256 idêntico")
    args = ap.parse_args()
    if args.check:
        sys.exit(checar(estrito=args.estrito))
    arquivos = escrever(gerar(), DESTINO)
    for a in arquivos:
        print(f"{a['sha256'][:16]}  {a['bytes']:>8}  {a['arquivo']}")


if __name__ == "__main__":
    main()
