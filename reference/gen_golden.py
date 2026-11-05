#!/usr/bin/env python3
"""gen_golden.py — gera tests/golden/ a partir dos oráculos queda_ref e tinta_ref (plano 00-01, AC-3).

Só importa as referências: a matemática fica em queda_ref.py e tinta_ref.py (reference/README.md).
Determinismo: toda aleatoriedade vem das sementes explícitas das referências; nada depende de relógio.

Uso:
    python3 reference/gen_golden.py            # (re)gera tests/golden/ e MANIFEST.json
    python3 reference/gen_golden.py --check    # regenera num diretório temporário e compara os
                                               # SHA-256 com o MANIFEST; sai com 1 se divergir

Tolerâncias (base 17 §2: nunca bit-exato entre plataformas; o hash vale só para a mesma plataforma):
    queda_*  : ±1 amostra no tempo agendado / 1e-6 nos valores normalizados
    tinta_*  : erro RMS ≤ −80 dB relativo ao RMS do golden  [pendente: confirmar na fase 02]
    rosto64  : exato (imagem de entrada)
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

RAIZ = os.path.dirname(AQUI)
DESTINO = os.path.join(RAIZ, "tests", "golden")

TOL_QUEDA = {"tempo_amostras": 1, "valor_abs": 1e-6}
TOL_TINTA = {"rms_relativo_db": -80.0, "status": "[pendente] confirmar na fase 02"}
TOL_EXATA = {"exato": True}

FS = 48000          # fs_ref (SPEC §4.1)
N1, M = 16384, 4    # ADR-008: N1 = 16384, m = 4 (δ = 11,72 Hz)
F_LO = 3000.0       # linha mais grave padrão (ciphra_ui_ux.md, tabela de parâmetros; PARAMS.md)
COLS_POR_S = 2.0    # ADR-009: c = 2 col/s
RECORTE_S = 4.0     # primeiros 4 s de um render de 64 colunas (= 32 s); ver plano 00-01, tarefa 3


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

    # ---- TINTA: imagem de entrada e modo Positivo (SPEC §4.4)
    rosto = tinta_ref.rosto(64)
    saidas.append(("rosto64.f32", rosto.astype("<f4").tobytes(order="C"), "f32 64x64 row-major, linha 0 = topo",
                   TOL_EXATA, {"funcao": "tinta_ref.rosto", "params": {"n": 64}}))

    y, freqs, dur = tinta_ref.tinta(rosto, FS, N1, M, F_LO, cols_por_s=COLS_POR_S)
    n = int(RECORTE_S * FS)
    origem = {"funcao": "tinta_ref.tinta", "params": {"fs": FS, "n1": N1, "m": M, "f_lo": F_LO,
              "cols_por_s": COLS_POR_S, "seed": 7, "brilho": "linear"},
              "render_s": dur, "recorte": [0, n], "recorte_s": RECORTE_S,
              "banda_Hz": [float(freqs[0]), float(freqs[-1])]}
    saidas.append(("tinta_positivo_rosto64_c2_0a4s.f32", y[:n].astype("<f4").tobytes(),
                   f"f32 mono, {FS} Hz, {n} amostras", TOL_TINTA, origem))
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


def checar():
    caminho = os.path.join(DESTINO, "MANIFEST.json")
    if not os.path.exists(caminho):
        print("ERRO: tests/golden/MANIFEST.json não existe; rode sem --check primeiro.")
        return 1
    with open(caminho, encoding="utf-8") as f:
        esperado = {a["arquivo"]: a["sha256"] for a in json.load(f)["arquivos"]}
    falhas = 0
    with tempfile.TemporaryDirectory() as tmp:
        obtido = {a["arquivo"]: a["sha256"] for a in escrever(gerar(), tmp)}
    for nome in sorted(set(esperado) | set(obtido)):
        e, o = esperado.get(nome), obtido.get(nome)
        if e != o:
            falhas += 1
            print(f"DIVERGE  {nome}: manifest={e} gerado={o}")
        # o arquivo versionado também precisa bater com o manifest
        p = os.path.join(DESTINO, nome)
        if e and (not os.path.exists(p) or sha256(open(p, "rb").read()) != e):
            falhas += 1
            print(f"ALTERADO {nome}: arquivo em tests/golden/ não bate com o MANIFEST")
    print(f"{len(obtido)} arquivos, {falhas} divergência(s)")
    return 1 if falhas else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true", help="compara com o MANIFEST e sai com 1 se divergir")
    args = ap.parse_args()
    if args.check:
        sys.exit(checar())
    arquivos = escrever(gerar(), DESTINO)
    for a in arquivos:
        print(f"{a['sha256'][:16]}  {a['bytes']:>8}  {a['arquivo']}")


if __name__ == "__main__":
    main()
