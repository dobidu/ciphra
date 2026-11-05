#!/usr/bin/env python3
"""queda_ref.py — referência em double (NumPy) do motor QUEDA (rolo por física).
Serve de oráculo para golden files (tests/golden/queda_*.json). Ver docs/SPEC.md §3.

Saída de toda função: MOLDE normalizado = lista de golpes (t_norm in [0,1], v_norm in (0,1],
x_norm in [0,1], zona int). O audio thread só escala o molde (SPEC §3.5).
"""
import json, math
import numpy as np

DT_MIN_S = 0.003   # piso de intervalo (SPEC §3.4) [recomendação]
K_MAX = 256        # golpes por molde (pré-alocação; SPEC §3.4)

# ---------- §3.1 Superfície plana (forma fechada) ----------
def molde_plano(e: float, L_s: float, dt_min_s: float = DT_MIN_S, k_max: int = K_MAX):
    """Intervalos dt_k = dt0 * e^k, com dt0 = L (1 - e)  (soma geométrica = L).
    Golpe k ocorre em t_k = dt0 (1 - e^k) / (1 - e) = L (1 - e^k); v_k = e^k.
    Trunca quando dt_k < dt_min (o resto da série cai no último golpe)."""
    assert 0.0 < e < 1.0
    dt0 = L_s * (1.0 - e)
    golpes = []
    for k in range(k_max):
        t = L_s * (1.0 - e ** k)
        dt_k = dt0 * e ** k
        golpes.append((t / L_s, e ** k, 0.5, 0))
        if dt_k < dt_min_s:
            break
    return golpes

# ---------- §3.2 Caos: caixa 2D com gravidade e piso h(x) ----------
def piso_de_imagem(img: np.ndarray, amp: float, sigma_px: float = 1.5):
    """Piso h(x) = amp * luminância média por coluna (0..1), suavizada por gaussiana
    (sigma em pixels; evita degraus com normal indefinida) e interpolada linearmente.
    A derivada é diferença finita da PRÓPRIA h (consistência normal/contato).
    Restituição local e(x) também vem da imagem (SPEC §5.1, acoplamento MESA)."""
    perfil = img.mean(axis=0).astype(float)
    if sigma_px > 0:
        r = int(3 * sigma_px) + 1
        k = np.exp(-0.5 * (np.arange(-r, r + 1) / sigma_px) ** 2); k /= k.sum()
        perfil = np.convolve(np.pad(perfil, r, mode="edge"), k, mode="valid")
    xs = np.linspace(0.0, 1.0, len(perfil))
    h = lambda x: amp * float(np.interp(x, xs, perfil))
    eps = 1e-5
    dh = lambda x: (h(min(x + eps, 1.0)) - h(max(x - eps, 0.0))) / (min(x + eps, 1.0) - max(x - eps, 0.0))
    lum = lambda x: float(np.interp(x, xs, perfil))
    return h, dh, lum, float(perfil.min())

def molde_caos(e_base, beta, deriva, img, amp=0.15, seed=1, k_max=K_MAX,
               v_stop=0.02, n_amostras=32, n_bissec=20, zonas=4):
    """Integração guiada por eventos (sem passo fixo). Unidades adimensionais: g = 1,
    caixa x in [0,1], queda inicial de y0 = 1. O tempo absoluto é irrelevante: o molde é
    reescalado para a duração L (SPEC §3.3, análise dimensional).
    Busca de raiz do contato com o piso: amostragem fixa (n_amostras) + bissecção (n_bissec)
    => pior caso limitado e determinístico (20 §D3)."""
    rng = np.random.default_rng(seed)
    h, dh, lum, pmin = piso_de_imagem(img, amp)
    h_min = amp * pmin
    x, y = float(rng.uniform(0.2, 0.8)), 1.0
    vx, vy = deriva, 0.0
    t = 0.0
    golpes = []
    v_ref = None
    for _ in range(4 * k_max):          # inclui eventos de parede, que não geram golpe
        # tempo até parede lateral
        tw = math.inf
        if vx > 1e-12: tw = (1.0 - x) / vx
        elif vx < -1e-12: tw = -x / vx
        # tempo de voo máximo: até y cair abaixo do ponto mais baixo do piso (h_min - 0.01)
        if y < h(x) - 1e-9:               # numericamente abaixo do piso: bola em repouso
            break
        disc = max(vy * vy + 2.0 * (y - (h_min - 0.01)), 0.0)
        tfall = vy + math.sqrt(disc)
        tmax = min(tw, tfall)
        f = lambda s: (y + vy * s - 0.5 * s * s) - h(min(max(x + vx * s, 0.0), 1.0))
        # bracketing por amostragem fixa (o primeiro intervalo começa em 1e-9 para sair do contato)
        s_prev, f_prev, raiz = 1e-9, f(1e-9), None
        if f_prev <= 0.0:                 # contato persistente (rolando): encerra o molde
            break
        for i in range(1, n_amostras + 1):
            s = tmax * i / n_amostras
            fs_ = f(s)
            if fs_ <= 0.0:
                a, b = s_prev, s
                for _ in range(n_bissec):
                    mid = 0.5 * (a + b)
                    if f(mid) > 0.0: a = mid
                    else: b = mid
                raiz = 0.5 * (a + b)
                break
            s_prev, f_prev = s, fs_
        if raiz is None:                  # bate na parede primeiro
            x += vx * tw; y += vy * tw - 0.5 * tw * tw; vy -= tw; t += tw
            vx = -vx * 0.9                # parede com restituição fixa (SPEC §3.2)
            x = min(max(x, 0.0), 1.0)
            continue
        s = raiz
        x = min(max(x + vx * s, 0.0), 1.0); vy -= s; y = h(x); t += s
        # reflexão em relação à normal do piso
        n = np.array([-dh(x), 1.0]); n /= np.linalg.norm(n)
        v = np.array([vx, vy]); vn = float(v @ n)
        e_loc = e_base * (1.0 - beta + beta * lum(x))
        if vn < 0.0:                      # só reflete se aproximando (evita 'entrar' no piso)
            v = v - (1.0 + e_loc) * vn * n
        vx, vy = float(v[0]), float(v[1])
        imp = abs(vn)
        if v_ref is None: v_ref = imp
        golpes.append((t, imp / v_ref, x, min(int(x * zonas), zonas - 1)))
        if imp / v_ref < v_stop or len(golpes) >= k_max:
            break
    t_last = golpes[-1][0] if golpes else 1.0
    t0 = golpes[0][0] if golpes else 0.0
    span = max(t_last - t0, 1e-12)
    return [((g[0] - t0) / span, min(g[1], 1.0), g[2], g[3]) for g in golpes]

# ---------- §3.4 Agendamento: escala, inversão, quantização morfável ----------
def agendar(molde, L_s, q=0.0, grade_s=None, inverter=False, dt_min_s=DT_MIN_S):
    """t_fis = t_norm * L (ou L - t_norm*L se inverter, com v espelhado);
    t_final = (1-q) t_fis + q * round_grade(t_fis). Garante monotonia e piso dt_min:
    golpes que colidem após a quantização são fundidos (fica o de maior v)."""
    ev = []
    for tn, v, x, z in molde:
        tf = (1.0 - tn) * L_s if inverter else tn * L_s
        if grade_s:
            tg = round(tf / grade_s) * grade_s
            tf = (1.0 - q) * tf + q * tg
        ev.append([tf, v, x, z])
    ev.sort(key=lambda r: r[0])
    out = []
    for r in ev:
        if out and r[0] - out[-1][0] < dt_min_s:
            if r[1] > out[-1][1]: out[-1] = r
            continue
        out.append(r)
    return out

def vel_midi(v_norm, curva=1.0, faixa_db=36.0):
    """v_norm -> dB relativo -> velocity 1..127; curva > 1 comprime o fim do rolo."""
    db = 20.0 * math.log10(max(v_norm, 1e-6))
    u = max(0.0, 1.0 + db / faixa_db) ** curva
    return max(1, min(127, int(round(1 + 126 * u))))

if __name__ == "__main__":
    m = molde_plano(0.8, 1.0)
    print("plano e=0.8 L=1s: golpes =", len(m), " primeiros t:", [round(g[0], 4) for g in m[:5]])
    img = np.zeros((32, 32)); img[:, 8:24] = 1.0
    c = molde_caos(0.85, 0.5, 0.35, img)
    print("caos: golpes =", len(c))
    ev = agendar(m, 0.5, q=0.7, grade_s=0.5 / 16)
    print("agendado q=0.7: golpes =", len(ev))
    import os; os.makedirs(os.path.join(os.path.dirname(os.path.abspath(__file__)), "out"), exist_ok=True)
    json.dump({"plano_e08_L1": m, "caos_seed1": c},
              open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "out", "queda_ref.json"), "w"))
