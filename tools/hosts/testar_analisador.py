#!/usr/bin/env python3
"""testar_analisador.py — prova que analisar_loop.py aprova o certo e reprova o errado (plano 06-05, AC-1).

Entrada: o WAV de referência do host simulado (tests/test_plugin_hosts.cpp com CIPHRA_WAV_AC_Q7).
Monta "gravações" a partir dele e confere o veredito de cada uma:

  limpa      atraso de 0,73 s, −3 dB, quantizada em 24 bits, 10 voltas         → APROVA
  duplicado  golpe forte repetido 3 ms depois (Δt_min) numa volta              → REPROVA
  ppq        uma volta 1 ms atrasada                                           → REPROVA
  rajada     5 golpes da cauda empilhados logo depois do ponto de loop         → REPROVA
  buraco     uma volta em silêncio no meio                                     → REPROVA
  fraco      o golpe mais fraco da volta repetido 3 ms depois                  → informativo: imprime o resíduo e
                                                                                 a margem até o limiar
  limpa 44k  a limpa, a 44,1 kHz contra a referência de 44,1 kHz                → APROVA
  taxa       gravação a 44,1 kHz contra a referência de 48 kHz                 → entrada inválida (código 2)

Uso: python3 tools/hosts/testar_analisador.py PASTA_DAS_REFERENCIAS [pasta_temporaria]
(PASTA_DAS_REFERENCIAS tem referencia_loop_48000.wav e referencia_loop_44100.wav.)
Saída 0 se todos os vereditos batem; 77 sem numpy/scipy (SKIP no CTest).
"""
from __future__ import annotations

import os
import sys
import tempfile

try:
    import numpy as np
    from scipy.io import wavfile
except ImportError:
    sys.exit(77)

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analisar_loop as al  # noqa: E402

FS = 48000
P = 96000  # 1 compasso a 120 BPM (as funções recebem fs/p quando rodam a 44,1 kHz)
L_S, E, DT_MIN = 4.0, 0.95, 0.003  # patch do roteiro (tests/test_plugin_hosts.cpp)


def golpes_na_volta(fs: int = FS) -> list[tuple[int, float]]:
    """(amostra na volta, v = e^k) pela forma fechada + reconstrução no salto (SPEC §3.1, §3.5)."""
    p = 2 * fs
    out = []
    for k in range(256):
        s = round(L_S * (1.0 - E ** k) * fs)
        if s < 2 * p:
            out.append((s % p, E ** k))
        if L_S * (1.0 - E) * E ** k < DT_MIN:
            break
    return sorted(out)


def gravar(pasta: str, nome: str, x: np.ndarray, fs: int = FS) -> str:
    c = os.path.join(pasta, nome + ".wav")
    wavfile.write(c, fs, x.astype(np.float32))
    return c


def main() -> int:
    refs = sys.argv[1]
    ref_wav = os.path.join(refs, "referencia_loop_48000.wav")
    ref44_wav = os.path.join(refs, "referencia_loop_44100.wav")
    pasta = sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp(prefix="ciphra_acq7_")
    os.makedirs(pasta, exist_ok=True)
    _, ref = al.ler_mono(ref_wav)
    _, ref44 = al.ler_mono(ref44_wav)
    volta = ref[P:2 * P]
    golpes = golpes_na_volta()

    def base(n_voltas: int = 10, r: np.ndarray = ref, fs: int = FS) -> np.ndarray:
        p = 2 * fs
        corpo = np.concatenate([r[:p]] + [r[p:2 * p]] * (n_voltas - 1))
        g = 10 ** (-3 / 20)
        x = np.concatenate([np.zeros(int(0.73 * fs)), g * corpo, np.zeros(fs)])
        return np.round(x * 2 ** 23) / 2 ** 23  # 24 bits

    def somar_golpe(x: np.ndarray, k_volta: int, s: int, atraso: int, escala: float = 1.0) -> None:
        ini = int(0.73 * FS) + k_volta * P
        trecho = 10 ** (-3 / 20) * volta[s:s + FS // 100]
        x[ini + s + atraso:ini + s + atraso + len(trecho)] += escala * trecho

    casos = []
    x = base()
    casos.append(("limpa", gravar(pasta, "limpa", x), 0))
    casos.append(("limpa 44k", gravar(pasta, "limpa44", base(r=ref44, fs=44100), 44100), 0))

    x = base()
    s_forte = max(golpes, key=lambda g: g[1] if g[0] > 0 else -1)[0]
    somar_golpe(x, 4, s_forte, int(DT_MIN * FS))
    casos.append(("duplicado", gravar(pasta, "duplicado", x), 1))

    x = base()
    ini = int(0.73 * FS) + 5 * P
    x[ini:ini + P] = np.concatenate([np.zeros(48), x[ini:ini + P - 48]])
    casos.append(("ppq", gravar(pasta, "ppq", x), 1))

    x = base()
    s_cauda = [s for s, v in golpes if v < 0.2][0]
    for j in range(5):  # cópias em 1, 2, … 5 ms depois do ponto de loop
        somar_golpe(x, 6, s_cauda, (j + 1) * FS // 1000 - s_cauda)
    casos.append(("rajada", gravar(pasta, "rajada", x), 1))

    x = base()
    ini = int(0.73 * FS) + 5 * P
    x[ini:ini + P] = 0.0
    casos.append(("buraco", gravar(pasta, "buraco", x), 1))

    ok = True
    for nome, caminho, esperado in casos:
        rc = al.main([caminho, "--referencia", ref44_wav if nome.endswith("44k") else ref_wav])
        bate = rc == esperado
        ok &= bate
        print(f"[{'ok' if bate else 'FALHA'}] {nome}: código {rc}, esperado {esperado}\n")

    # Informativo: sensibilidade ao golpe mais fraco.
    x = base()
    s_fraco, v_fraco = min(golpes, key=lambda g: g[1])
    somar_golpe(x, 4, s_fraco, int(DT_MIN * FS))
    _, xx = al.ler_mono(gravar(pasta, "fraco", x))
    r = al.analisar(xx, volta, FS, 8, 0, -60.0)  # a cópia é o trecho de 10 ms do golpe (com as caudas vizinhas)
    pior = max((v["residuo_db"] for v in r["voltas"] if v.get("ativa") and "residuo_db" in v), default=float("nan"))
    print(f"[info] golpe mais fraco (v = {v_fraco:.4f}) repetido: pior resíduo {pior:.1f} dB, "
          f"{pior + 60.0:.1f} dB acima do limiar de −60 dB → {r['veredito']}")

    x44 = gravar(pasta, "fs44", base(r=ref44, fs=44100), 44100)
    rc = al.main([x44, "--referencia", ref_wav])
    bate = rc == 2
    ok &= bate
    print(f"[{'ok' if bate else 'FALHA'}] taxa diferente da referência: código {rc}, esperado 2")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
