#!/usr/bin/env python3
"""realimentacao_ref.py — Substituição sob realimentação externa e candidatos de teto de Ē (plano 05-02, AC-3). Só medição.

Laço externo: x[n] = fonte[n] + g·y[n − D] (envio com feedback numa DAW). Dois cenários:
  contínuo:      fonte = portador o tempo todo. Com g = 0 dB QUALQUER efeito transparente diverge (pente de ganho 1);
                 por isso o critério é o crescimento EXCEDENTE sobre a linha de base transparente (y = x) no mesmo laço.
  recirculação:  fonte = portador só nos 2 s iniciais; depois só o laço (o caso do 04-02 C1: o teste reaproveitava
                 o buffer de saída como entrada). Um efeito transparente fica constante com g = 0 dB; a Substituição,
                 sem teto, cresce: a tinta reposta re-entra pelos BP das linhas e soma ao Ē a cada volta.
Primeira rodada (05-02, APPLY-LOG): só o cenário contínuo, sem linha de base — todos divergiam a 0 dB, inclusive o
Entalhe de controle; modelo corrigido aqui.

Substituição com estado (igual a bancobp_ref.substituicao causal, processada em blocos de D para fechar o laço):
    Ē = √(LP_{δ/4}{(1/R)·Σ_r BP_r(x)²} + 1e-20),   y = x − Σ_r BP_r(x) + √2·Ē_teto·Σ_r E_r·sin(2π f_r t + φ_r)

Candidatos de teto (Ē_teto = min(Ē, T)):
  nenhum   T = ∞ (comportamento atual).
  banda_k  T = k·√(P_banda/R), P_banda = LP_{δ/4}{(butter(4, [f_0, f_{R−1}])·x)²} (o detector do VÉU, veu_ref).
           Derivação: com realimentação P_banda/R ≈ P_port/R + Ē²·⟨E²⟩, porque a tinta re-entra na banda; então
           Ē² ≤ k²(P_port/R + Ē²⟨E²⟩) ⇒ Ē² ≤ k²·P_port/R / (1 − k²⟨E²⟩), limitado se k²⟨E²⟩ < 1. Sem realimentação,
           num portador de banda larga, Ē/√(P_banda/R) ≈ √((π/2)·B/δ) (banda equivalente de ruído do BP de 2.ª
           ordem = (π/2)·B; derivação própria) ≈ 0,73 para B = 4, δ = 11,72: o teto com k ≥ 0,8 quase não atua.
  larga_k  T = k·√(P_x/R), P_x = LP_{δ/4}{x²} (banda inteira do sinal): mais frouxo; comparação.
Controle: Entalhe sob o mesmo laço (só tira energia; não deve divergir).

Saída: reference/out/metricas_realimentacao.json. Escolha da regra: checkpoint do PLAN do 05-02 (ADR-025).
"""
import json
import os
import sys
import time

import numpy as np
from scipy.signal import butter, sosfilt, sosfiltfilt

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import bancobp_ref as BB  # noqa: E402
import tinta_ref as T  # noqa: E402

FS, N1, N2, M, B, CPS, F_LO = 48000, 16384, 1024, 4, 4.0, 2.0, 3000.0
DUR_LACO = 30.0


class SubstituicaoBlocos:
    """bancobp_ref.substituicao causal com estado entre blocos e teto opcional."""

    def __init__(self, freqs, img_rows, fases, candidato="nenhum", k=1.0, modo="subst"):
        self.f = np.asarray(freqs)
        self.R = len(freqs)
        self.I = img_rows
        self.fases = fases
        self.cand, self.k, self.modo = candidato, k, modo
        self.sos_bp = [BB.sos_bp(f, B, FS) for f in self.f]
        self.zi_bp = np.zeros((self.R, 1, 2))
        self.sos_lp = BB.sos_lp_envelope(self.f, FS)
        self.zi_lp = np.zeros((self.sos_lp.shape[0], 2))
        delta = float(self.f[1] - self.f[0])
        self.sos_band = butter(4, [self.f[0], self.f[-1]], btype="band", fs=FS, output="sos")  # veu_ref
        self.zi_band = np.zeros((self.sos_band.shape[0], 2))
        self.sos_plp = butter(2, delta / 4.0, fs=FS, output="sos")
        self.zi_plp = np.zeros((self.sos_plp.shape[0], 2))
        self.n0 = 0
        self.ativo = 0

    def bloco(self, x):
        n = x.size
        bp = np.empty((self.R, n))
        for r in range(self.R):
            bp[r], self.zi_bp[r] = sosfilt(self.sos_bp[r], x, zi=self.zi_bp[r])
        t = (self.n0 + np.arange(n)) / FS
        pos = t * CPS - 0.5
        C = self.I.shape[1]
        i0 = np.clip(np.floor(pos).astype(int), 0, C - 1)
        i1 = np.clip(i0 + 1, 0, C - 1)
        w = 0.5 - 0.5 * np.cos(np.pi * np.clip(pos - np.floor(pos), 0, 1))
        E = (1 - w) * self.I[:, i0] + w * self.I[:, i1]  # bancobp_ref.env_colunas na grade absoluta
        if self.modo == "transparente":
            self.n0 += n
            return x.copy()
        if self.modo == "entalhe":
            self.n0 += n
            return x - np.sum(E * bp, axis=0)
        p = np.sum(bp ** 2, axis=0) / self.R
        lp, self.zi_lp = sosfilt(self.sos_lp, p, zi=self.zi_lp)
        env = np.sqrt(np.clip(lp, 0, None) + 1e-20)
        if self.cand == "banda":
            pb, self.zi_band = sosfilt(self.sos_band, x, zi=self.zi_band)
            pb, self.zi_plp = sosfilt(self.sos_plp, pb ** 2, zi=self.zi_plp)
            teto = self.k * np.sqrt(np.clip(pb, 0, None) / self.R)
        elif self.cand == "larga":
            px, self.zi_plp = sosfilt(self.sos_plp, x ** 2, zi=self.zi_plp)
            teto = self.k * np.sqrt(np.clip(px, 0, None) / self.R)
        else:
            teto = None
        if teto is not None:
            self.ativo += int(np.sum(env > teto))
            env = np.minimum(env, teto)
        ink = np.zeros(n)
        for r in range(self.R):
            ink += E[r] * np.sin(2 * np.pi * self.f[r] * t + self.fases[r])
        self.n0 += n
        return x - np.sum(bp, axis=0) + np.sqrt(2) * env * ink


def rodar(car, freqs, I, fases, cand, k, D, g_db, modo="subst", fonte_ate=None):
    s = SubstituicaoBlocos(freqs, I, fases, cand, k, modo)
    g = 10 ** (g_db / 20.0) if g_db is not None else 0.0
    fonte = car.copy()
    if fonte_ate is not None:
        fonte[int(fonte_ate * FS):] = 0.0  # recirculação: só o laço depois de fonte_ate s
    y = np.zeros(car.size)
    for a in range(0, car.size, D):
        b = min(a + D, car.size)
        ant = y[a - D:b - D] if a >= D else np.zeros(b - a)
        x = fonte[a:b] + g * ant
        y[a:b] = s.bloco(x)
    return y, s.ativo / car.size


def crescimento(y, freqs):
    """RMS na banda por segundo (dB) e crescimento = máximo − média dos 2 primeiros segundos."""
    sos = butter(4, [freqs[0] - 20, freqs[-1] + 20], btype="band", fs=FS, output="sos")
    yb = sosfilt(sos, y)
    seg = [10 * np.log10(np.mean(yb[i:i + FS] ** 2) + 1e-30) for i in range(0, yb.size - FS + 1, FS)]
    base = float(np.mean(seg[:2]))
    return {"rms_banda_dB_por_s": [round(v, 2) for v in seg], "crescimento_dB": round(float(max(seg) - base), 2),
            "final_menos_inicio_dB": round(float(seg[-1] - base), 2)}


def main():
    t0 = time.time()
    img = T.rosto(64)
    I = img[::-1, :]
    R, C = I.shape
    df = FS / N1
    freqs = (int(round(F_LO / df)) + M * np.arange(R)) * df
    fases = BB.fases_schroeder(R)
    dur = C / CPS
    n = int(dur * FS)
    car = T.rolo_portador(FS, dur)[:n].astype("<f4").astype(np.float64)
    car_laco = car[: int(DUR_LACO * FS)]
    E2 = float(np.mean(I ** 2))

    # Sanidade: a versão em blocos, sem teto e sem laço, é a bancobp_ref.substituicao causal.
    y_ref = BB.substituicao(car, FS, freqs, B, I, CPS, fases, causal=True)
    y_blk, _ = rodar(car, freqs, I, fases, "nenhum", 1.0, 512, None)
    dif = float(np.max(np.abs(y_blk - y_ref)) / np.max(np.abs(y_ref)))
    assert dif < 1e-9, f"blocos ≠ bancobp_ref: {dif}"

    sos_band = butter(4, [freqs[0] - 20, freqs[-1] + 20], btype="band", fs=FS, output="sos")
    p_car_band = np.mean(sosfiltfilt(sos_band, car) ** 2)

    def metricas(y):
        return {"rho_chave_N1": round(T.rho(T.legivel(y, FS, N1, freqs, dur, C), I), 4),
                "rho_comum_N2": round(T.rho(T.legivel(y, FS, N2, freqs, dur, C, 4), I), 4),
                "delta_E_banda_dB": round(float(10 * np.log10(np.mean(sosfiltfilt(sos_band, y) ** 2) / p_car_band)), 2)}

    candidatos = [("nenhum", 1.0), ("banda", 1.0), ("banda", 0.8), ("larga", 1.0)]
    linha_base = {}
    res = {"params": {"fs": FS, "B": B, "c": CPS, "R": int(R), "dur_laco_s": DUR_LACO, "E2_medio_imagem": round(E2, 4),
                      "razao_ruido_teorica_sqrt(pi/2*B/delta)": round(float(np.sqrt(np.pi / 2 * B / (M * df))), 3),
                      "sanidade_blocos_vs_bancobp_ref": dif},
           "sem_realimentacao": {}, "com_realimentacao": {}}
    for cand, k in candidatos:
        nome = cand if cand == "nenhum" else f"{cand}_k{k}"
        y, frac = rodar(car, freqs, I, fases, cand, k, 512, None)
        m = metricas(y)
        m["fracao_teto_ativo"] = round(frac, 4)
        res["sem_realimentacao"][nome] = m
        for cen, ate, ganhos in (("continuo", None, (-1.0, -3.0, -6.0)), ("recirculacao", 2.0, (0.0, -1.0, -3.0, -6.0))):
            for g_db in ganhos:
                chave = f"{cen}|D512|g{g_db:+.0f}dB"
                base = linha_base.setdefault(chave, crescimento(rodar(car_laco, freqs, I, fases, "nenhum", 1.0, 512, g_db,
                                                                      "transparente", ate)[0], freqs))
                yl, frac = rodar(car_laco, freqs, I, fases, cand, k, 512, g_db, fonte_ate=ate)
                c = crescimento(yl, freqs)
                res["com_realimentacao"][f"{nome}|{chave}"] = {**c, "fracao_teto_ativo": round(frac, 4),
                                                              "excedente_dB": round(c["crescimento_dB"] - base["crescimento_dB"], 2)}
        chave = "recirculacao|D64|g+0dB"
        base = linha_base.setdefault(chave, crescimento(rodar(car_laco, freqs, I, fases, "nenhum", 1.0, 64, 0.0,
                                                              "transparente", 2.0)[0], freqs))
        yl, frac = rodar(car_laco, freqs, I, fases, cand, k, 64, 0.0, fonte_ate=2.0)
        c = crescimento(yl, freqs)
        res["com_realimentacao"][f"{nome}|{chave}"] = {**c, "fracao_teto_ativo": round(frac, 4),
                                                      "excedente_dB": round(c["crescimento_dB"] - base["crescimento_dB"], 2)}
        print(f"{nome}: sem laço {m}; {time.time() - t0:.0f} s", flush=True)
    yl, _ = rodar(car_laco, freqs, I, fases, "nenhum", 1.0, 512, 0.0, modo="entalhe", fonte_ate=2.0)
    c = crescimento(yl, freqs)
    res["com_realimentacao"]["controle_entalhe|recirculacao|D512|g+0dB"] = {
        **c, "excedente_dB": round(c["crescimento_dB"] - linha_base["recirculacao|D512|g+0dB"]["crescimento_dB"], 2)}
    res["linha_base_transparente"] = linha_base

    with open(os.path.join(T.OUT, "metricas_realimentacao.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, sort_keys=True, indent=1, ensure_ascii=False)
        f.write("\n")
    for kk, v in res["com_realimentacao"].items():
        print(f"{kk:42s} crescimento {v['crescimento_dB']:+9.2f} dB  excedente {v.get('excedente_dB', 0):+9.2f} dB  "
              f"teto ativo {v.get('fracao_teto_ativo', '-')}")
    print(f"total {time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()
