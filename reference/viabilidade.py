#!/usr/bin/env python3
"""viabilidade.py — janela de espaçamento de linhas (delta) para a chave N1 e a
resolução comum N2. Derivação em docs/SPEC.md §4.2.

Critérios (janela de Hann; lóbulo principal = 4 bins, base 10 §8):
  resolúvel na chave:  delta >= KAPPA_RES * fs / N1   (KAPPA_RES = 2.5: meia-largura do lóbulo
                                                       principal da Hann = 2 bins, + 25 % de margem)
  fundido no comum:    (4*fs/N2) / delta >= LINHAS_POR_LOBULO
  linhas em bins:      delta = m * fs / N1, m inteiro
"""
KAPPA_RES = 2.5
LINHAS_POR_LOBULO = 8

def janela(fs, n1, n2):
    dmin = KAPPA_RES * fs / n1
    dmax = 4.0 * fs / n2 / LINHAS_POR_LOBULO
    ms = [(m, m * fs / n1) for m in range(1, 64) if dmin <= m * fs / n1 <= dmax]
    return dmin, dmax, ms

if __name__ == "__main__":
    print(f"{'fs':>6} {'N1':>6} {'N2':>5} {'dmin':>7} {'dmax':>7}  m:delta(Hz) viáveis")
    for fs in (44100, 48000, 96000):
        for n1 in (8192, 16384, 32768):
            for n2 in (1024, 2048):
                dmin, dmax, ms = janela(fs, n1, n2)
                s = ", ".join(f"{m}:{d:.2f}" for m, d in ms) or "INVIÁVEL"
                print(f"{fs:>6} {n1:>6} {n2:>5} {dmin:7.2f} {dmax:7.2f}  {s}")
    print("\nDocumento de origem: delta = 5 Hz exige N1 >=", KAPPA_RES * 48000 / 5, "amostras a 48 kHz")
