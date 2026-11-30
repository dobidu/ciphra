#!/usr/bin/env python3
"""analisar.py — análise do AC-E1 pela ADR-019 (plano 04-06; docs/escuta/PROTOCOLO-AC-E1.md §2, §8).

Por ouvinte: binomial unilateral exato, H₀ p = 0,5, α = 0,05/n_ouvintes (Bonferroni; 0,01 com 5 ouvintes).
Agregado: o mesmo teste sobre todas as tentativas, α = 0,05.
AC-E1 passa se nenhum ouvinte e nem o agregado rejeitam H₀. O poder é registrado.

AC-E1b (ADR-020, plano 04-07): `--autor` analisa um único JSON (n = 1, informativo). Usa o mesmo
crítico por ouvinte do AC-E1 com 5 ouvintes (α = 0,01 → 14/16): atingir o crítico conta como detecção
e aciona a ADR de recalibração; abaixo dele, "sem detecção" não aprova nada (n = 1).

Uso:
  python3 tools/escuta/analisar.py out/escuta/resultados/*.json [--saida relatorio.md]
  python3 tools/escuta/analisar.py --autor out/escuta/resultados/abx_carlos.json [--saida relatorio.md]
  python3 tools/escuta/analisar.py --autoteste
"""
import argparse
import json
import sys

from scipy.stats import binom

ALFA_FAMILIA = 0.05


def critico(n, alfa):
    """Menor k com P(X ≥ k | n, ½) ≤ alfa."""
    for k in range(n + 1):
        if binom.sf(k - 1, n, 0.5) <= alfa:
            return k
    return n + 1


def p_valor(k, n):
    return float(binom.sf(k - 1, n, 0.5))  # P(X ≥ k | ½)


def poder(n, alfa, p):
    return float(binom.sf(critico(n, alfa) - 1, n, p))


def analisar(ouvintes):
    """ouvintes: lista de (id, acertos, tentativas). Devolve dict com o veredito e as linhas do relatório."""
    m = len(ouvintes)
    alfa_ind = ALFA_FAMILIA / m
    linhas, rejeitados = [], []
    for ident, k, n in ouvintes:
        p = p_valor(k, n)
        rej = p < alfa_ind
        if rej:
            rejeitados.append(ident)
        linhas.append({"ouvinte": ident, "acertos": k, "tentativas": n, "critico": critico(n, alfa_ind), "p": p, "rejeita": rej})
    K, N = sum(o[1] for o in ouvintes), sum(o[2] for o in ouvintes)
    p_ag = p_valor(K, N)
    ag = {"acertos": K, "tentativas": N, "critico": critico(N, ALFA_FAMILIA), "p": p_ag, "rejeita": p_ag < ALFA_FAMILIA}
    n0 = ouvintes[0][2] if ouvintes else 16
    pod = {"ouvinte_0.7": poder(n0, alfa_ind, 0.7), "ouvinte_0.8": poder(n0, alfa_ind, 0.8),
           "agregado_0.6": poder(N, ALFA_FAMILIA, 0.6), "agregado_0.7": poder(N, ALFA_FAMILIA, 0.7)}
    passa = not rejeitados and not ag["rejeita"] and m >= 5
    return {"alfa_ouvinte": alfa_ind, "ouvintes": linhas, "agregado": ag, "poder": pod, "rejeitados": rejeitados,
            "n_ouvintes": m, "passa": passa}


def relatorio(r):
    out = ["# AC-E1 — resultado da escuta ABX (ADR-019)", "",
           f"Ouvintes: {r['n_ouvintes']} · α por ouvinte = {r['alfa_ouvinte']:.4f} (Bonferroni) · α agregado = {ALFA_FAMILIA}", "",
           "| Ouvinte | Acertos | Crítico | p | Rejeita H₀ |", "|---|---|---|---|---|"]
    for o in r["ouvintes"]:
        out.append(f"| {o['ouvinte']} | {o['acertos']}/{o['tentativas']} | {o['critico']} | {o['p']:.4f} | {'sim' if o['rejeita'] else 'não'} |")
    a = r["agregado"]
    out += ["", f"**Agregado:** {a['acertos']}/{a['tentativas']} (crítico {a['critico']}), p = {a['p']:.4f}, "
            f"rejeita H₀: {'sim' if a['rejeita'] else 'não'}.", "",
            "**Poder** (chance de detectar, se a diferença for audível):",
            f"- um ouvinte com taxa real 0,7: {r['poder']['ouvinte_0.7']:.3f}; com 0,8: {r['poder']['ouvinte_0.8']:.3f}",
            f"- todos com taxa real 0,6: {r['poder']['agregado_0.6']:.3f}; com 0,7: {r['poder']['agregado_0.7']:.3f}", ""]
    if r["n_ouvintes"] < 5:
        out.append("**Veredito: INVÁLIDO** — menos de 5 ouvintes (AC-E1).")
    elif r["passa"]:
        out.append("**Veredito: AC-E1 PASSA** — nenhum ouvinte nem o agregado distinguem a tinta. "
                   "Não prova inaudibilidade; ver o poder acima (Leventhal 1986).")
    else:
        quem = ", ".join(r["rejeitados"]) or "agregado"
        out.append(f"**Veredito: AC-E1 REPROVA** ({quem}). Abrir ADR para recalibrar B, R ou banda (ACCEPTANCE).")
    return "\n".join(out) + "\n"


ALFA_AUTOR = ALFA_FAMILIA / 5  # ADR-020: mesmo crítico por ouvinte do AC-E1 com 5 ouvintes


def analisar_autor(ident, k, n):
    """AC-E1b: veredito de n = 1 (ADR-020)."""
    c = critico(n, ALFA_AUTOR)
    detecta = k >= c
    return {"ouvinte": ident, "acertos": k, "tentativas": n, "critico": c, "p": p_valor(k, n),
            "detecta": detecta,
            "veredito": ("detecção: abrir ADR de recalibração de B, R ou banda" if detecta
                         else "sem detecção (n = 1, informativo; não aprova a inaudibilidade)")}


def relatorio_autor(r):
    return (f"# AC-E1b — escuta cega do autor (ADR-020)\n\n"
            f"Ouvinte {r['ouvinte']}: {r['acertos']}/{r['tentativas']} acertos; crítico {r['critico']}/{r['tentativas']} "
            f"(α = {ALFA_AUTOR:.2f}); p unilateral = {r['p']:.4f}.\n\n**Veredito:** {r['veredito']}.\n")


def autoteste():
    assert critico(16, 0.05) == 12, critico(16, 0.05)
    assert critico(16, 0.01) == 14, critico(16, 0.01)
    assert critico(80, 0.05) == 48, critico(80, 0.05)
    assert abs(p_valor(12, 16) - 0.0384063720703125) < 1e-12
    assert abs(poder(16, 0.01, 0.7) - 0.09935968017237844) < 1e-9
    assert abs(poder(16, 0.01, 0.8) - 0.35184372088832017) < 1e-9
    # Todos no acaso (8/16): passa.
    r = analisar([(f"o{i}", 8, 16) for i in range(5)])
    assert r["passa"] and not r["rejeitados"], r
    # Um ouvinte acerta tudo: reprova e é apontado.
    r = analisar([("o0", 16, 16)] + [(f"o{i}", 8, 16) for i in range(1, 5)])
    assert not r["passa"] and r["rejeitados"] == ["o0"], r
    # Todos levemente acima do acaso (10/16): nenhum individual, mas o agregado 50/80 rejeita.
    r = analisar([(f"o{i}", 10, 16) for i in range(5)])
    assert not r["rejeitados"] and r["agregado"]["rejeita"] and not r["passa"], r
    # Menos de 5 ouvintes: inválido.
    assert not analisar([(f"o{i}", 8, 16) for i in range(4)])["passa"]
    # AC-E1b (--autor): 14/16 detecta, 13/16 não; n = 1.
    assert analisar_autor("c", 14, 16)["detecta"] and analisar_autor("c", 14, 16)["critico"] == 14
    assert not analisar_autor("c", 13, 16)["detecta"]
    assert not analisar_autor("c", 8, 16)["detecta"]
    print("autoteste ok: críticos 12/16 (0,05), 14/16 (0,01), 48/80 (0,05); poder 0,099/0,352; casos sintéticos ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("arquivos", nargs="*")
    ap.add_argument("--saida")
    ap.add_argument("--autoteste", action="store_true")
    ap.add_argument("--autor", action="store_true", help="AC-E1b: um único JSON, veredito de n = 1 (ADR-020)")
    a = ap.parse_args()
    if a.autoteste:
        autoteste()
        return 0
    if a.autor:
        if len(a.arquivos) != 1:
            ap.error("--autor recebe exatamente um JSON")
        d = json.load(open(a.arquivos[0], encoding="utf-8"))
        res = d["resultados"]
        texto = relatorio_autor(analisar_autor(d["ouvinte"], sum(1 for t in res if t["acerto"]), len(res)))
        if a.saida:
            open(a.saida, "w", encoding="utf-8").write(texto)
        print(texto)
        return 0
    ouvintes = []
    for arq in a.arquivos:
        d = json.load(open(arq, encoding="utf-8"))
        res = d["resultados"]
        ouvintes.append((d["ouvinte"], sum(1 for t in res if t["acerto"]), len(res)))
    if not ouvintes:
        ap.error("nenhum arquivo de resultados")
    texto = relatorio(analisar(ouvintes))
    if a.saida:
        open(a.saida, "w", encoding="utf-8").write(texto)
    print(texto)
    return 0


if __name__ == "__main__":
    sys.exit(main())
