#!/usr/bin/env python3
"""analisar_loop.py — julga o AC-Q7 sobre o áudio gravado num host real (plano 06-05, AC-3).

AC-Q7 (docs/ACCEPTANCE.md): loop de 1 compasso com o rolo atravessando o ponto de loop; ao voltar ao início, nenhum
golpe duplicado, preso ou em rajada, e os golpes do rolo seguinte no PPQ correto.

Método. O projeto de teste (docs/beta/ROTEIRO-06-05.md) é determinístico: sem variação por golpe, sem tinta, rolos
presos ao compasso (SPEC §3.5). Então toda volta do loop tem de ser a MESMA forma de onda, igual à volta do plugin
num host simulado (tests/test_plugin_hosts.cpp, que confere a volta contra a forma fechada da SPEC §3.1 a ±1
amostra e grava o WAV de referência). O script:

  1. acha a fase das voltas pela correlação cruzada da gravação com a volta de referência;
  2. em cada volta completa e com sinal, mede:
     - o desvio de posição Δ (amostras) do pico de correlação local em relação a a0 + k·P. P = 1 compasso
       exato no BPM dado. Δ ≠ 0 = volta fora do PPQ;
     - o ganho g por mínimos quadrados (o host pode ter outro ganho de faixa ou outra lei de pan);
     - o resíduo R = ||x − g·ref||² / ||g·ref||² em dB. Golpe a mais, a menos, duplicado ou em rajada aparece aqui;
       a posição do pior trecho de 5 ms é relatada;
  3. aprova se há ≥ --min-voltas voltas julgadas (a primeira com sinal fica de fora: não tem a cauda da anterior), nenhuma volta muda no meio, todo |Δ| ≤ --tol-amostras, todo
     R ≤ --limiar-db e os ganhos ficam a ±0,1 dB da mediana.

Limiar padrão de −60 dB [recomendação]: entre o piso de uma gravação inteira ou float (24 bits: ~−140 dBFS) e o
efeito do golpe mais fraco da volta duplicado. Esse efeito é medido por tools/hosts/testar_analisador.py e
impresso como margem.
Tolerância padrão de posição: 0 amostras. O plugin agenda os golpes na amostra (AC-Q2) e o host simulado dá ±1
amostra contra o modelo, mas aqui as duas gravações saem do mesmo plugin, então Δ ≠ 0 é do host. Um host que não
parte o bloco no ponto de loop atrasa só os golpes do primeiro bloco depois do salto: aparece no resíduo, com a
posição.

Uso:
  python3 tools/hosts/analisar_loop.py GRAVACAO.wav --referencia build/tests/hosts/referencia_loop_48000.wav [--bpm 120]
          [--compassos 1] [--min-voltas 8] [--json saida.json]
Saída: 0 APROVA, 1 REPROVA, 2 entrada inválida.
"""
from __future__ import annotations

import argparse
import json
import math
import sys

import numpy as np
from scipy.io import wavfile
from scipy.signal import fftconvolve


def ler_mono(caminho: str) -> tuple[int, np.ndarray]:
    fs, x = wavfile.read(caminho)
    if x.dtype.kind == "i":
        x = x.astype(np.float64) / float(np.iinfo(x.dtype).max)
    elif x.dtype.kind == "u":
        x = (x.astype(np.float64) - 128.0) / 128.0
    else:
        x = x.astype(np.float64)
    if x.ndim == 2:
        x = x.mean(axis=1)
    return int(fs), x


def correlacao_normalizada(x: np.ndarray, ref: np.ndarray) -> np.ndarray:
    """c[a] = <x[a:a+P], ref> / (||x[a:a+P]|| ||ref||), para a = 0 .. len(x) − P."""
    P = len(ref)
    num = fftconvolve(x, ref[::-1], mode="valid")
    e = np.concatenate(([0.0], np.cumsum(x * x)))
    local = e[P:] - e[:-P]
    den = np.sqrt(np.maximum(local, 1e-300)) * math.sqrt(float(np.dot(ref, ref)))
    return num / den


def db(v: float) -> float:
    return 10.0 * math.log10(v) if v > 0 else -math.inf


def analisar(x: np.ndarray, ref_volta: np.ndarray, fs: int, min_voltas: int, tol: int, limiar_db: float) -> dict:
    P = len(ref_volta)
    if len(x) < 2 * P:
        return {"veredito": "REPROVA", "motivo": "gravação mais curta que 2 voltas"}
    e_ref = float(np.dot(ref_volta, ref_volta))
    c = correlacao_normalizada(x, ref_volta)
    a_melhor = int(np.argmax(c))
    a0 = a_melhor % P
    W = max(1, P // 40)  # busca local de ±2,5 % da volta (±50 ms a 120 BPM)
    voltas = []
    for k in range((len(x) - a0) // P):
        ini = a0 + k * P
        seg = x[ini:ini + P]
        energia = float(np.dot(seg, seg))
        ativa = energia > 1e-6 * e_ref  # acima de −60 dB da energia da volta de referência (fora do play = silêncio)
        info = {"volta": k, "inicio_amostra": ini, "ativa": bool(ativa)}
        if ativa:
            lo = max(0, ini - W)
            hi = min(len(c) - 1, ini + W)
            delta = int(lo + np.argmax(c[lo:hi + 1]) - ini)
            seg = x[ini + delta:ini + delta + P] if ini + delta + P <= len(x) else seg
            g = float(np.dot(seg, ref_volta)) / e_ref
            r = seg - g * ref_volta
            R = float(np.dot(r, r)) / max(g * g * e_ref, 1e-300)
            # pior trecho de 5 ms do resíduo, relativo à energia média de 5 ms da referência
            jan = max(1, fs // 200)
            n = (P // jan) * jan
            er = (r[:n] ** 2).reshape(-1, jan).sum(axis=1)
            pior = int(np.argmax(er))
            info.update({
                "delta_amostras": delta,
                "ganho_db": 20.0 * math.log10(abs(g)) if g != 0 else -math.inf,
                "residuo_db": db(R),
                "pior_trecho_ms": round(pior * jan * 1000.0 / fs, 1),
                "pior_trecho_db": db(float(er[pior]) / max(g * g * e_ref / (n // jan), 1e-300)),
                "correlacao": float(c[ini + delta]) if ini + delta < len(c) else float("nan"),
            })
        voltas.append(info)

    ativas = [v for v in voltas if v["ativa"]]
    motivos = []
    if not ativas:
        return {"veredito": "REPROVA", "motivo": "nenhuma volta com sinal", "voltas": voltas}
    i0 = voltas.index(ativas[0])
    i1 = voltas.index(ativas[-1])
    buracos = [v["volta"] for v in voltas[i0:i1 + 1] if not v["ativa"]]
    if buracos:
        motivos.append(f"voltas sem sinal no meio da gravação: {buracos}")
    # A primeira volta com sinal não tem a cauda das vozes da volta anterior (golpes antes do ponto de loop soam
    # além dele): só é relatada. [medido] no WAV de referência: a volta 0 difere nos primeiros 5 ms (−41 dB).
    primeira = ativas[0]
    ativas = ativas[1:]
    if len(ativas) < min_voltas:
        motivos.append(f"{len(ativas)} voltas julgadas (completas, com sinal, depois da primeira); "
                       f"o roteiro pede ≥ {min_voltas}")
    if not ativas:
        return {"veredito": "REPROVA", "motivos": motivos, "voltas": voltas}
    fora = [(v["volta"], v["delta_amostras"]) for v in ativas if abs(v["delta_amostras"]) > tol]
    if fora:
        motivos.append(f"voltas fora do PPQ (volta, Δ em amostras): {fora}")
    ruins = [(v["volta"], round(v["residuo_db"], 1), v["pior_trecho_ms"]) for v in ativas if v["residuo_db"] > limiar_db]
    if ruins:
        motivos.append(f"voltas diferentes da referência (volta, resíduo dB, pior trecho em ms): {ruins}")
    ganhos = np.array([v["ganho_db"] for v in ativas])
    med = float(np.median(ganhos))
    desv = [(v["volta"], round(v["ganho_db"] - med, 2)) for v in ativas if abs(v["ganho_db"] - med) > 0.1]
    if desv:
        motivos.append(f"ganho muda entre voltas (volta, dB em relação à mediana): {desv}")
    return {
        "veredito": "REPROVA" if motivos else "APROVA",
        "motivos": motivos,
        "voltas_ativas": len(ativas),
        "primeira_volta": primeira,
        "ganho_mediano_db": med,
        "pior_residuo_db": max(v["residuo_db"] for v in ativas),
        "max_abs_delta": max(abs(v["delta_amostras"]) for v in ativas),
        "voltas": voltas,
    }


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("gravacao")
    ap.add_argument("--referencia", required=True, help="WAV do host simulado na taxa da gravação (CIPHRA_WAV_AC_Q7)")
    ap.add_argument("--bpm", type=float, default=120.0)
    ap.add_argument("--compassos", type=float, default=1.0, help="tamanho do loop em compassos 4/4")
    ap.add_argument("--min-voltas", type=int, default=8)
    ap.add_argument("--tol-amostras", type=int, default=0)
    ap.add_argument("--limiar-db", type=float, default=-60.0)
    ap.add_argument("--json")
    a = ap.parse_args(argv)

    fs, x = ler_mono(a.gravacao)
    fs_r, ref = ler_mono(a.referencia)
    if fs != fs_r or fs not in (44100, 48000):
        print(f"ERRO: gravação a {fs} Hz e referência a {fs_r} Hz; o roteiro pede as duas na mesma taxa, 48 kHz "
              f"(ou 44,1 kHz onde o host não oferece 48)", file=sys.stderr)
        return 2
    P = int(round(a.compassos * 4.0 * 60.0 / a.bpm * fs))
    if len(ref) < 3 * P:
        print("ERRO: referência com menos de 3 voltas", file=sys.stderr)
        return 2
    ref_volta = ref[P:2 * P]  # volta 1 (a volta 0 também é igual; a 1 já tem a cauda do rolo anterior pelo salto)
    res = analisar(x, ref_volta, fs, a.min_voltas, a.tol_amostras, a.limiar_db)
    res.update({"gravacao": a.gravacao, "fs": fs, "volta_amostras": P, "bpm": a.bpm,
                "limiar_db": a.limiar_db, "tol_amostras": a.tol_amostras})
    print(f"{res['veredito']}: {res.get('voltas_ativas', 0)} voltas; pior resíduo "
          f"{res.get('pior_residuo_db', float('nan')):.1f} dB; max |Δ| {res.get('max_abs_delta', '—')} amostras; "
          f"ganho {res.get('ganho_mediano_db', float('nan')):+.2f} dB")
    for m in res.get("motivos", []) + ([res["motivo"]] if "motivo" in res else []):
        print("  -", m)
    if a.json:
        with open(a.json, "w", encoding="utf-8") as f:
            json.dump(res, f, ensure_ascii=False, indent=1, default=float)
    return 0 if res["veredito"] == "APROVA" else 1


if __name__ == "__main__":
    sys.exit(main())
